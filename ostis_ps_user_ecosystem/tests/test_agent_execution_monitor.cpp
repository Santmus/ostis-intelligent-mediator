#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_execution_monitor.hpp"
#include "agent/agent_record_state_transition.hpp"
#include "keynodes/lifecycle_keynodes.hpp"

using AgentExecutionMonitorTest = ScMemoryTest;

namespace
{
ScAddr MakeLink(ScAgentContext & ctx, std::string const & content)
{
  ScAddr const linkAddr = ctx.GenerateLink(ScType::ConstNodeLink);
  ctx.SetLinkContent(linkAddr, content);
  return linkAddr;
}

void LinkByRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstCommonArc, src, dst);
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

ScAddr MakeRequestInState(ScAgentContext & ctx, ScAddr const & stateClassAddr, float bRem, float dRem, bool working)
{
  ScAddr const requestAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const stateAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, stateClassAddr, stateAddr);
  if (working)
    LinkByRelation(ctx, LifecycleKeynodes::concept_working_state, stateClassAddr, LifecycleKeynodes::nrel_subdividing);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, std::to_string(bRem)), LifecycleKeynodes::nrel_remaining_reassignment_budget);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, std::to_string(dRem)), LifecycleKeynodes::nrel_remaining_replanning_depth);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "1"), LifecycleKeynodes::nrel_remaining_clarification_rounds);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "10"), LifecycleKeynodes::nrel_remaining_phase_transitions);
  LinkByRelation(ctx, requestAddr, stateAddr, LifecycleKeynodes::nrel_has_state);
  return requestAddr;
}

ScAddr RunMonitor(
    ScAgentContext & ctx,
    ScAddr const & requestAddr,
    ScAddr const & deadlineAddr,
    ScAddr const & nowAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(LifecycleKeynodes::action_monitor_request_resources);
  action.SetArguments(requestAddr, deadlineAddr, nowAddr, resultLevelAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());
  return resultLevelAddr;
}

bool HasEventOfClass(ScAgentContext & ctx, ScAddr const & resultLevelAddr, ScAddr const & eventClassAddr)
{
  ScIterator3Ptr const it3 = ctx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::Unknown);
  while (it3->Next())
  {
    if (ctx.CheckConnector(eventClassAddr, it3->Get(2), ScType::ConstPermPosArc))
      return true;
  }
  return false;
}
}  // namespace

TEST_F(AgentExecutionMonitorTest, TimeoutHasPriorityOverBudgetExhaustion)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 0.0f, 0.0f, true);

  ScAddr const resultLevelAddr = RunMonitor(
      *m_ctx, requestAddr, MakeLink(*m_ctx, "2026-12-14T10:00:00Z"), MakeLink(*m_ctx, "2026-12-14T10:00:01Z"));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_TRUE(HasEventOfClass(*m_ctx, resultLevelAddr, LifecycleKeynodes::concept_event_timeout));
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, EmitsBudgetExhaustedWhenReplanningRemains)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 0.0f, 1.0f, true);

  ScAddr const resultLevelAddr = RunMonitor(*m_ctx, requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "500"));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_TRUE(HasEventOfClass(*m_ctx, resultLevelAddr, LifecycleKeynodes::concept_event_budget_exhausted));
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, EmitsDepthExhaustedWhenBothResourcesAreZero)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_replanning, 0.0f, 0.0f, true);

  ScAddr const resultLevelAddr = RunMonitor(*m_ctx, requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "500"));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_TRUE(HasEventOfClass(*m_ctx, resultLevelAddr, LifecycleKeynodes::concept_event_depth_exhausted));
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, NoEventWhenResourcesRemain)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 2.0f, 1.0f, true);

  ScAddr const resultLevelAddr = RunMonitor(*m_ctx, requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "1000"));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, NoResourceEventInTerminalState)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_refusal, 0.0f, 0.0f, false);

  ScAddr const resultLevelAddr = RunMonitor(*m_ctx, requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "500"));

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, FailsWhenTimestampFormatsDiffer)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 1.0f, 1.0f, true);

  ScAction action = m_ctx->GenerateAction(LifecycleKeynodes::action_monitor_request_resources);
  action.SetArguments(
      requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "2026-12-14T10:00:00Z"),
      m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, BudgetExhaustedEventDrivesReplanTransitionAndConsumesDepth)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  m_ctx->SubscribeAgent<AgentRecordStateTransition>();
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 0.0f, 1.0f, true);
  LinkByRelation(
      *m_ctx, LifecycleKeynodes::concept_state_execution, LifecycleKeynodes::concept_state_replanning,
      LifecycleKeynodes::nrel_transitions_to);

  RunMonitor(*m_ctx, requestAddr, MakeLink(*m_ctx, "1000"), MakeLink(*m_ctx, "500"));
  ScIterator3Ptr const eventsIt =
      m_ctx->CreateIterator3(LifecycleKeynodes::concept_event_budget_exhausted, ScType::ConstPermPosArc, ScType::Unknown);
  ASSERT_TRUE(eventsIt->Next());
  ScAddr const budgetEventAddr = eventsIt->Get(2);

  ScAction transitionAction = m_ctx->GenerateAction(LifecycleKeynodes::action_record_state_transition);
  transitionAction.SetArguments(
      requestAddr, LifecycleKeynodes::concept_state_replanning, budgetEventAddr,
      m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(transitionAction.InitiateAndWait(2000));
  EXPECT_TRUE(transitionAction.IsFinishedSuccessfully());

  ScAddr const newStateAddr = TargetOf(*m_ctx, requestAddr, LifecycleKeynodes::nrel_has_state);
  std::string depth;
  EXPECT_TRUE(m_ctx->GetLinkContent(
      TargetOf(*m_ctx, newStateAddr, LifecycleKeynodes::nrel_remaining_replanning_depth), depth));
  EXPECT_FLOAT_EQ(std::stof(depth), 0.0f);
  m_ctx->UnsubscribeAgent<AgentRecordStateTransition>();
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}

TEST_F(AgentExecutionMonitorTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  ScAction action = m_ctx->GenerateAction(LifecycleKeynodes::action_monitor_request_resources);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentExecutionMonitor>();
}
