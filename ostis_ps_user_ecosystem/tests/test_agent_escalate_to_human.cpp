#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_escalate_to_human.hpp"
#include "agent/agent_publish_result.hpp"
#include "keynodes/integration_keynodes.hpp"

using AgentEscalateToHumanTest = ScMemoryTest;

namespace
{
void LinkByRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstCommonArc, src, dst);
  ctx.GenerateConnector(ScType::ConstPermPosArc, relationAddr, arcAddr);
}

void LinkByRole(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & roleAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstPermPosArc, src, dst);
  ctx.GenerateConnector(ScType::ConstPermPosArc, roleAddr, arcAddr);
}

ScAddr TargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

ScAddr RoleTargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

bool HasRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, dst, ScType::ConstPermPosArc, relationAddr);
  return it5->Next();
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

ScAddr MakeConflict(ScAgentContext & ctx, ScAddr const & initialStatus)
{
  ScAddr const conflictAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_result_conflict, conflictAddr);
  if (initialStatus.IsValid())
    LinkByRelation(ctx, conflictAddr, initialStatus, IntegrationKeynodes::nrel_conflict_status);
  return conflictAddr;
}

ScAddr RunEscalation(
    ScAgentContext & ctx,
    ScAddr const & conflictAddr,
    ScAddr const & responderAddr,
    ScAddr const & explanationAddr,
    ScAddr const & timestampAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(IntegrationKeynodes::action_escalate_to_human);
  action.SetArguments(conflictAddr, responderAddr, explanationAddr, timestampAddr, resultLevelAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  return resultLevelAddr;
}
}  // namespace

TEST_F(AgentEscalateToHumanTest, CreatesEscalationActAndMarksConflictUnresolved)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  ScAddr const conflictAddr = MakeConflict(*m_ctx, IntegrationKeynodes::concept_conflict_status_resolved);
  ScAddr const userAddr = MakeUser(*m_ctx);
  ScAddr const explanationAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const timestampAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAddr const resultLevelAddr = RunEscalation(*m_ctx, conflictAddr, userAddr, explanationAddr, timestampAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  ScIterator3Ptr const actsIt = m_ctx->CreateIterator3(
      IntegrationKeynodes::concept_conflict_resolution_act, ScType::ConstPermPosArc, ScType::Unknown);
  ASSERT_TRUE(actsIt->Next());
  ScAddr const actAddr = actsIt->Get(2);

  EXPECT_TRUE(m_ctx->CheckConnector(
      IntegrationKeynodes::concept_resolution_by_escalation, actAddr, ScType::ConstPermPosArc));
  EXPECT_TRUE(HasRelation(*m_ctx, conflictAddr, actAddr, IntegrationKeynodes::nrel_resolved_by));
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, IntegrationKeynodes::rrel_responder), userAddr);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, IntegrationKeynodes::rrel_payload), explanationAddr);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, IntegrationKeynodes::rrel_timestamp), timestampAddr);
  EXPECT_EQ(
      TargetOf(*m_ctx, conflictAddr, IntegrationKeynodes::nrel_conflict_status),
      IntegrationKeynodes::concept_conflict_status_unresolved);

  ScAddr const auditAddr = TargetOf(*m_ctx, actAddr, IntegrationKeynodes::nrel_recorded_in);
  EXPECT_TRUE(m_ctx->CheckConnector(IntegrationKeynodes::concept_audit_record, auditAddr, ScType::ConstPermPosArc));
  ScAddr const provenanceAddr = TargetOf(*m_ctx, actAddr, IntegrationKeynodes::nrel_has_provenance);
  EXPECT_TRUE(m_ctx->CheckConnector(
      IntegrationKeynodes::concept_provenance_record, provenanceAddr, ScType::ConstPermPosArc));
  EXPECT_TRUE(HasRelation(
      *m_ctx, provenanceAddr, IntegrationKeynodes::agent_result_integrator,
      IntegrationKeynodes::nrel_recorded_by_sc_agent));
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}

TEST_F(AgentEscalateToHumanTest, AcceptsDomainExpertViaUserInclusion)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  ScAddr const expertAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_domain_expert, expertAddr);
  LinkByRelation(*m_ctx, IntegrationKeynodes::concept_user, IntegrationKeynodes::concept_domain_expert,
                 IntegrationKeynodes::nrel_inclusion);
  ScAddr const conflictAddr = MakeConflict(*m_ctx, IntegrationKeynodes::concept_conflict_status_detected);

  ScAddr const resultLevelAddr = RunEscalation(
      *m_ctx, conflictAddr, expertAddr, m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}

TEST_F(AgentEscalateToHumanTest, PublicationStaysBlockedUntilHumanAnswers)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  m_ctx->SubscribeAgent<AgentPublishResult>();
  ScAddr const conflictAddr = MakeConflict(*m_ctx, IntegrationKeynodes::concept_conflict_status_resolved);
  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, resultAddr);
  LinkByRelation(*m_ctx, resultAddr, IntegrationKeynodes::concept_verification_passed,
                 IntegrationKeynodes::nrel_verified);
  LinkByRelation(*m_ctx, resultAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);
  LinkByRelation(*m_ctx, resultAddr, conflictAddr, IntegrationKeynodes::nrel_has_unresolved_conflict);

  ScAddr const escLevelAddr = RunEscalation(
      *m_ctx, conflictAddr, MakeUser(*m_ctx), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_NEAR(ReadIndicator(*m_ctx, escLevelAddr), 1.0f, 0.0001f);

  ScAddr const publishLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction publishAction = m_ctx->GenerateAction(IntegrationKeynodes::action_publish_result);
  publishAction.SetArguments(resultAddr, MakeUser(*m_ctx), publishLevelAddr);
  EXPECT_TRUE(publishAction.InitiateAndWait(2000));
  EXPECT_TRUE(publishAction.IsFinishedSuccessfully());

  EXPECT_NEAR(ReadIndicator(*m_ctx, publishLevelAddr), 0.0f, 0.0001f);
  EXPECT_FALSE(TargetOf(*m_ctx, resultAddr, IntegrationKeynodes::nrel_delivered_to).IsValid());
  m_ctx->UnsubscribeAgent<AgentPublishResult>();
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}

TEST_F(AgentEscalateToHumanTest, FailsWhenResponderIsNotUserOrExpert)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  ScAddr const conflictAddr = MakeConflict(*m_ctx, ScAddr::Empty);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_escalate_to_human);
  action.SetArguments(
      conflictAddr, m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}

TEST_F(AgentEscalateToHumanTest, FailsWhenFirstArgumentIsNotConflict)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_escalate_to_human);
  action.SetArguments(
      m_ctx->GenerateNode(ScType::ConstNode), MakeUser(*m_ctx), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}

TEST_F(AgentEscalateToHumanTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentEscalateToHuman>();
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_escalate_to_human);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentEscalateToHuman>();
}
