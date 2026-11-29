#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_validate_integration.hpp"
#include "keynodes/integration_keynodes.hpp"

using AgentValidateIntegrationTest = ScMemoryTest;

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

float ReadIndicator(ScAgentContext & ctx, ScAddr const & resultLevelAddr)
{
  ScIterator3Ptr const it3 = ctx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  EXPECT_TRUE(it3->Next());
  std::string content;
  EXPECT_TRUE(ctx.GetLinkContent(it3->Get(2), content));
  return std::stof(content);
}

ScAddr MakeMediator(ScAgentContext & ctx)
{
  ScAddr const mediatorAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_intelligent_mediator, mediatorAddr);
  return mediatorAddr;
}

ScAddr MakeValidIntegratedResult(ScAgentContext & ctx)
{
  ScAddr const resultAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  LinkByRelation(ctx, resultAddr, ctx.GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(ctx, resultAddr, ctx.GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_has_provenance);
  LinkByRelation(ctx, resultAddr, ctx.GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_generated_in_context);
  return resultAddr;
}

ScAddr RunValidation(ScAgentContext & ctx, ScAddr const & resultAddr, ScAddr const & mediatorAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(IntegrationKeynodes::action_validate_integration);
  action.SetArguments(resultAddr, resultLevelAddr, mediatorAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());
  return resultLevelAddr;
}
}  // namespace

TEST_F(AgentValidateIntegrationTest, ValidatesCompleteResultAndRecordsMediator)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = MakeValidIntegratedResult(*m_ctx);
  ScAddr const mediatorAddr = MakeMediator(*m_ctx);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, mediatorAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_validated_by), mediatorAddr);
  EXPECT_EQ(TargetOf(*m_ctx, mediatorAddr, IntegrationKeynodes::nrel_verifies), resultAddr);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_verified),
            IntegrationKeynodes::concept_verification_passed);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, InvalidWhenNoExplanation)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = MakeValidIntegratedResult(*m_ctx);
  ScAddr const explanationAddr = TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_explained_by);
  ScIterator5Ptr const it5 = m_ctx->CreateIterator5(
      resultAddr,
      ScType::ConstCommonArc,
      explanationAddr,
      ScType::ConstPermPosArc,
      IntegrationKeynodes::nrel_explained_by);
  ASSERT_TRUE(it5->Next());
  m_ctx->EraseElement(it5->Get(1));

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_verified),
            IntegrationKeynodes::concept_verification_failed);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, InvalidWhenNoProvenance)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_generated_in_context);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, InvalidWhenNoContext)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_has_provenance);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, InvalidWhenUnresolvedConflictPresent)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = MakeValidIntegratedResult(*m_ctx);
  LinkByRelation(
      *m_ctx,
      resultAddr,
      m_ctx->GenerateNode(ScType::ConstNode),
      IntegrationKeynodes::nrel_has_unresolved_conflict);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, AllowsResolvedConflictToRemainInGraph)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = MakeValidIntegratedResult(*m_ctx);
  ScAddr const conflictAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, resultAddr, conflictAddr, IntegrationKeynodes::nrel_conflicts_with);
  LinkByRelation(
      *m_ctx,
      conflictAddr,
      IntegrationKeynodes::concept_conflict_status_resolved,
      IntegrationKeynodes::nrel_conflict_status);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, InvalidWhenResultHasWrongType)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_has_provenance);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_generated_in_context);

  ScAddr const resultLevelAddr = RunValidation(*m_ctx, resultAddr, MakeMediator(*m_ctx));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, FailsWhenMediatorHasWrongType)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAddr const resultAddr = MakeValidIntegratedResult(*m_ctx);
  ScAddr const resultLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_validate_integration);
  action.SetArguments(resultAddr, resultLevelAddr, m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentValidateIntegrationTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_validate_integration);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}
