#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_publish_result.hpp"
#include "agent/agent_validate_integration.hpp"
#include "keynodes/integration_keynodes.hpp"

using AgentPublishResultTest = ScMemoryTest;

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

size_t CountRelations(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  size_t count = 0;
  while (it5->Next())
    ++count;
  return count;
}

float ReadIndicator(ScAgentContext & ctx, ScAddr const & resultLevelAddr)
{
  ScIterator3Ptr const it3 = ctx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  EXPECT_TRUE(it3->Next());
  std::string content;
  EXPECT_TRUE(ctx.GetLinkContent(it3->Get(2), content));
  return std::stof(content);
}

ScAddr MakeUser(ScAgentContext & ctx)
{
  ScAddr const userAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_user, userAddr);
  return userAddr;
}

ScAddr MakeIntegratedResult(ScAgentContext & ctx, bool verified, bool explained, bool unresolvedConflict)
{
  ScAddr const resultAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  if (verified)
    LinkByRelation(
        ctx, resultAddr, IntegrationKeynodes::concept_verification_passed, IntegrationKeynodes::nrel_verified);
  if (explained)
    LinkByRelation(ctx, resultAddr, ctx.GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  if (unresolvedConflict)
    LinkByRelation(
        ctx, resultAddr, ctx.GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_has_unresolved_conflict);
  return resultAddr;
}

ScAddr RunPublish(ScAgentContext & ctx, ScAddr const & resultAddr, ScAddr const & userAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(IntegrationKeynodes::action_publish_result);
  action.SetArguments(resultAddr, userAddr, resultLevelAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  return resultLevelAddr;
}
}  // namespace

TEST_F(AgentPublishResultTest, PublishesAdmissibleResultAndRecordsDelivery)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/true, /*explained=*/true, /*conflict=*/false);
  ScAddr const userAddr = MakeUser(*m_ctx);

  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, userAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), userAddr);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, BlocksWhenVerificationPredicateIsAbsent)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/false, /*explained=*/true, /*conflict=*/false);

  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, MakeUser(*m_ctx));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(CountRelations(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), 0u);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, BlocksWhenVerificationFailed)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/false, /*explained=*/true, /*conflict=*/false);
  LinkByRelation(
      *m_ctx, resultAddr, IntegrationKeynodes::concept_verification_failed, IntegrationKeynodes::nrel_verified);

  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, MakeUser(*m_ctx));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(CountRelations(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), 0u);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, BlocksWhenUnresolvedConflictPresent)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/true, /*explained=*/true, /*conflict=*/true);

  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, MakeUser(*m_ctx));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(CountRelations(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), 0u);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, KeepsDeliveredToFunctionalOnRepeatedPublication)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/true, /*explained=*/true, /*conflict=*/false);
  ScAddr const firstUserAddr = MakeUser(*m_ctx);
  ScAddr const secondUserAddr = MakeUser(*m_ctx);

  RunPublish(*m_ctx, resultAddr, firstUserAddr);
  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, secondUserAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_EQ(CountRelations(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), 1u);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), secondUserAddr);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, EndToEndAfterAgentValidateIntegration)
{
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  m_ctx->SubscribeAgent<AgentPublishResult>();

  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_has_provenance);
  LinkByRelation(
      *m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_generated_in_context);
  ScAddr const mediatorAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_intelligent_mediator, mediatorAddr);

  ScAction validateAction = m_ctx->GenerateAction(IntegrationKeynodes::action_validate_integration);
  ScAddr const validateLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  validateAction.SetArguments(resultAddr, validateLevelAddr, mediatorAddr);
  EXPECT_TRUE(validateAction.InitiateAndWait(2000));
  EXPECT_TRUE(validateAction.IsFinishedSuccessfully());

  ScAddr const userAddr = MakeUser(*m_ctx);
  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, userAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), userAddr);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
  m_ctx->UnsubscribeAgent<AgentValidateIntegration>();
}

TEST_F(AgentPublishResultTest, PublishesToUserSubclassFromRealKb)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/true, /*explained=*/true, /*conflict=*/false);
  ScAddr const expertAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_domain_expert, expertAddr);
  LinkByRelation(*m_ctx, IntegrationKeynodes::concept_user, IntegrationKeynodes::concept_domain_expert,
                 IntegrationKeynodes::nrel_subdividing);
  LinkByRelation(*m_ctx, IntegrationKeynodes::concept_domain_expert, IntegrationKeynodes::concept_user,
                 IntegrationKeynodes::nrel_inclusion);

  ScAddr const resultLevelAddr = RunPublish(*m_ctx, resultAddr, expertAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to), expertAddr);
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, FailsWhenResultHasWrongType)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const notAResultAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_publish_result);
  action.SetArguments(notAResultAddr, MakeUser(*m_ctx), m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, FailsWhenUserHasWrongType)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const resultAddr = MakeIntegratedResult(*m_ctx, /*verified=*/true, /*explained=*/true, /*conflict=*/false);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_publish_result);
  action.SetArguments(resultAddr, m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}

TEST_F(AgentPublishResultTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_publish_result);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
}
