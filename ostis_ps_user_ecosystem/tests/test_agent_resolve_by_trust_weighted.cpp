#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_publish_result.hpp"
#include "agent/agent_resolve_by_trust_weighted.hpp"
#include "keynodes/integration_keynodes.hpp"
#include "keynodes/trust_keynodes.hpp"

using AgentResolveByTrustWeightedTest = ScMemoryTest;

namespace
{
void LinkByRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & trg, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstCommonArc, src, trg);
  ctx.GenerateConnector(ScType::ConstPermPosArc, relationAddr, arcAddr);
}

ScAddr TargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

// Создаёт результат, произведённый системой с заданным уровнем доверия.
ScAddr MakeResultWithTrust(ScAgentContext & ctx, float trustValue)
{
  ScAddr const resultAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const systemAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, resultAddr, systemAddr, IntegrationKeynodes::nrel_produced_by);

  ScAddr const trustLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, TrustKeynodes::concept_trust_level, trustLevelAddr);
  LinkByRelation(ctx, systemAddr, trustLevelAddr, IntegrationKeynodes::nrel_has_trust_level);

  ScAddr const valueLinkAddr = ctx.GenerateLink(ScType::ConstNodeLink);
  ctx.SetLinkContent(valueLinkAddr, std::to_string(trustValue));
  ctx.GenerateConnector(ScType::ConstPermPosArc, trustLevelAddr, valueLinkAddr);

  return resultAddr;
}

ScAddr MakePreferenceConflict(ScAgentContext & ctx)
{
  ScAddr const conflictAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const valueConflictClass = ctx.GenerateNode(ScType::NodeConstClass);
  ctx.GenerateConnector(ScType::ConstPermPosArc, valueConflictClass, conflictAddr);
  LinkByRelation(ctx, IntegrationKeynodes::concept_preference_conflict, valueConflictClass,
                 IntegrationKeynodes::nrel_subdividing);
  LinkByRelation(ctx, IntegrationKeynodes::concept_result_conflict, IntegrationKeynodes::concept_preference_conflict,
                 IntegrationKeynodes::nrel_inclusion);
  return conflictAddr;
}
}  // namespace

// Три кандидата с разным доверием -- побеждает система с максимальным
// trust (0.95), а не первая/последняя по порядку добавления.
TEST_F(AgentResolveByTrustWeightedTest, PicksResultFromHighestTrustSystem)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const resultLow = MakeResultWithTrust(*m_ctx, 0.60f);
  ScAddr const resultBest = MakeResultWithTrust(*m_ctx, 0.95f);
  ScAddr const resultMid = MakeResultWithTrust(*m_ctx, 0.80f);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultLow);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultBest);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultMid);

  ScAddr const conflictAddr = MakePreferenceConflict(*m_ctx);
  ScAddr const contextAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, contextAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());

  ScStructure const resultStruct = action.GetResult();
  EXPECT_TRUE(resultStruct.Has(resultBest));
  EXPECT_FALSE(resultStruct.Has(resultLow));
  EXPECT_FALSE(resultStruct.Has(resultMid));

  // resolves_conflict теперь ведёт от объяснения к конфликту, а не от
  // интегрированного результата (см. relations/relations_trust.scs:
  // область определения -- concept_explanation).
  ScIterator5Ptr const resolvesIt = m_ctx->CreateIterator5(
      ScType::ConstNode,
      ScType::ConstCommonArc,
      conflictAddr,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_resolves_conflict);
  ASSERT_TRUE(resolvesIt->Next());
  ScAddr const explanationAddr = resolvesIt->Get(0);
  EXPECT_TRUE(
      m_ctx->CheckConnector(IntegrationKeynodes::concept_explanation, explanationAddr, ScType::ConstPermPosArc));

  // Интегрированный результат находится через nrel_integrated_in от
  // победившего кандидата, а не через resolves_conflict.
  ScIterator5Ptr const integratedInIt = m_ctx->CreateIterator5(
      resultBest,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_integrated_in);
  ASSERT_TRUE(integratedInIt->Next());
  ScAddr const integratedResultAddr = integratedInIt->Get(2);
  EXPECT_TRUE(m_ctx->CheckConnector(
      IntegrationKeynodes::concept_integrated_result, integratedResultAddr, ScType::ConstPermPosArc));
  EXPECT_TRUE(resultStruct.Has(integratedResultAddr));
  EXPECT_TRUE(resultStruct.Has(explanationAddr));

  // Конфликт получает акт разрешения (выбор по доверию) и статус resolved.
  ScIterator5Ptr const resolvedByIt = m_ctx->CreateIterator5(
      conflictAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_resolved_by);
  ASSERT_TRUE(resolvedByIt->Next());
  ScAddr const resolutionActAddr = resolvedByIt->Get(2);
  EXPECT_TRUE(m_ctx->CheckConnector(
      IntegrationKeynodes::concept_resolution_by_trust_weighting, resolutionActAddr, ScType::ConstPermPosArc));
  EXPECT_TRUE(resultStruct.Has(resolutionActAddr));

  ScIterator5Ptr const statusIt = m_ctx->CreateIterator5(
      conflictAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_conflict_status);
  ASSERT_TRUE(statusIt->Next());
  EXPECT_EQ(statusIt->Get(2), IntegrationKeynodes::concept_conflict_status_resolved);

  ScIterator5Ptr const explainedByIt = m_ctx->CreateIterator5(
      integratedResultAddr,
      ScType::ConstCommonArc,
      explanationAddr,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_explained_by);
  EXPECT_TRUE(explainedByIt->Next());

  EXPECT_EQ(TargetOf(*m_ctx, integratedResultAddr, IntegrationKeynodes::nrel_generated_in_context), contextAddr);
  ScIterator5Ptr const derivedIt = m_ctx->CreateIterator5(
      integratedResultAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_derived_from);
  ASSERT_TRUE(derivedIt->Next());
  EXPECT_EQ(derivedIt->Get(2), resultLow);
  ASSERT_TRUE(derivedIt->Next());
  EXPECT_EQ(derivedIt->Get(2), resultBest);
  ASSERT_TRUE(derivedIt->Next());
  EXPECT_EQ(derivedIt->Get(2), resultMid);
  EXPECT_FALSE(derivedIt->Next());
  EXPECT_TRUE(m_ctx->IsElement(TargetOf(*m_ctx, integratedResultAddr, IntegrationKeynodes::nrel_has_provenance)));
  EXPECT_TRUE(m_ctx->IsElement(TargetOf(*m_ctx, resolutionActAddr, IntegrationKeynodes::nrel_has_provenance)));

  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}

// Кандидат без доверительной цепочки (нет producer/trust_level) получает
// вес 0, но не считается ошибкой -- побеждает единственный кандидат
// с реальным доверием.
TEST_F(AgentResolveByTrustWeightedTest, TreatsCandidateWithoutTrustChainAsZero)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const resultNoTrust = m_ctx->GenerateNode(ScType::ConstNode);  // без nrel_produced_by
  ScAddr const resultWithTrust = MakeResultWithTrust(*m_ctx, 0.10f);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultNoTrust);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultWithTrust);

  ScAddr const conflictAddr = MakePreferenceConflict(*m_ctx);
  ScAddr const contextAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, contextAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());

  ScStructure const resultStruct = action.GetResult();
  EXPECT_TRUE(resultStruct.Has(resultWithTrust));
  EXPECT_FALSE(resultStruct.Has(resultNoTrust));

  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}

TEST_F(AgentResolveByTrustWeightedTest, RejectsFactualConflict)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, MakeResultWithTrust(*m_ctx, 0.95f));
  ScAddr const conflictAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const contradictionClass = m_ctx->GenerateNode(ScType::NodeConstClass);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, contradictionClass, conflictAddr);
  LinkByRelation(*m_ctx, IntegrationKeynodes::concept_factual_conflict, contradictionClass,
                 IntegrationKeynodes::nrel_subdividing);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}

TEST_F(AgentResolveByTrustWeightedTest, RejectsUnclassifiedConflict)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, MakeResultWithTrust(*m_ctx, 0.95f));
  ScAddr const conflictAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_result_conflict, conflictAddr);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}

TEST_F(AgentResolveByTrustWeightedTest, ClearsUnresolvedConflictArcSoResultCanBePublished)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();
  m_ctx->SubscribeAgent<AgentPublishResult>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const winnerAddr = MakeResultWithTrust(*m_ctx, 0.90f);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, groupAddr, winnerAddr);
  ScAddr const conflictAddr = MakePreferenceConflict(*m_ctx);

  ScAddr const priorResultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, priorResultAddr);
  LinkByRelation(*m_ctx, priorResultAddr, IntegrationKeynodes::concept_verification_passed,
                 IntegrationKeynodes::nrel_verified);
  LinkByRelation(*m_ctx, priorResultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, priorResultAddr, conflictAddr, IntegrationKeynodes::nrel_has_unresolved_conflict);
  LinkByRelation(*m_ctx, priorResultAddr, conflictAddr, IntegrationKeynodes::nrel_conflicts_with);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, m_ctx->GenerateNode(ScType::ConstNode));
  ASSERT_TRUE(action.InitiateAndWait(2000));
  ASSERT_TRUE(action.IsFinishedSuccessfully());

  ScIterator5Ptr const unresolvedIt = m_ctx->CreateIterator5(
      ScType::Unknown, ScType::ConstCommonArc, conflictAddr, ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_has_unresolved_conflict);
  EXPECT_FALSE(unresolvedIt->Next());
  EXPECT_TRUE(m_ctx->CreateIterator5(
      priorResultAddr, ScType::ConstCommonArc, conflictAddr, ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_conflicts_with)->Next());

  ScAddr const userAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_user, userAddr);
  ScAddr const publishLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction publishAction = m_ctx->GenerateAction(IntegrationKeynodes::action_publish_result);
  publishAction.SetArguments(priorResultAddr, userAddr, publishLevelAddr);
  ASSERT_TRUE(publishAction.InitiateAndWait(2000));
  ASSERT_TRUE(publishAction.IsFinishedSuccessfully());
  EXPECT_EQ(TargetOf(*m_ctx, priorResultAddr, IntegrationKeynodes::nrel_delivered_to), userAddr);

  m_ctx->UnsubscribeAgent<AgentPublishResult>();
  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}

// Пустая группа кандидатов -- ошибка (нечего выбирать), в отличие от
// метрик-агентов, где пустой вход трактуется как 0.
TEST_F(AgentResolveByTrustWeightedTest, FinishesWithErrorOnEmptyCandidatesGroup)
{
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();

  ScAddr const groupAddr = m_ctx->GenerateNode(ScType::ConstNode);  // без кандидатов
  ScAddr const conflictAddr = MakePreferenceConflict(*m_ctx);
  ScAddr const contextAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_resolve_by_trust_weighted);
  action.SetArguments(groupAddr, conflictAddr, contextAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());

  m_ctx->UnsubscribeAgent<AgentResolveByTrustWeighted>();
}
