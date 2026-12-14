#include <algorithm>
#include <string>
#include <vector>

#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_dispatch_ready_subtask.hpp"
#include "agent/agent_reassign_subtask.hpp"
#include "agent/agent_record_state_transition.hpp"
#include "agent/agent_register_partial_result.hpp"
#include "keynodes/allocation_keynodes.hpp"
#include "keynodes/coalition_keynodes.hpp"
#include "keynodes/lifecycle_keynodes.hpp"
#include "keynodes/task_keynodes.hpp"

using AgentReassignSubtaskTest = ScMemoryTest;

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

std::vector<ScAddr> AssigneesOf(ScAgentContext & ctx, ScAddr const & subtaskAddr)
{
  std::vector<ScAddr> assignees;
  ScIterator5Ptr const it5 = ctx.CreateIterator5(
      subtaskAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      CoalitionKeynodes::nrel_assigned_to);
  while (it5->Next())
    assignees.push_back(it5->Get(2));
  return assignees;
}

ScAddr MakeContext(ScAgentContext & ctx)
{
  ScAddr const contextAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const roles[] = {
      AllocationKeynodes::rrel_goal_context,
      AllocationKeynodes::rrel_history_context,
      AllocationKeynodes::rrel_system_context,
      AllocationKeynodes::rrel_domain_context,
      AllocationKeynodes::rrel_user_situation_context,
  };
  for (ScAddr const & roleAddr : roles)
    LinkByRole(ctx, contextAddr, ctx.GenerateNode(ScType::ConstNode), roleAddr);
  return contextAddr;
}

ScAddr MakeCandidate(ScAgentContext & ctx, ScAddr const & subtaskAddr, ScAddr const & contextAddr, std::string const & match)
{
  ScAddr const systemAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const entryAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, systemAddr, AllocationKeynodes::nrel_entry_participant);
  LinkByRelation(ctx, entryAddr, AllocationKeynodes::concept_registry_status_active, AllocationKeynodes::nrel_entry_status);
  ScAddr const policyAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, policyAddr, AllocationKeynodes::nrel_entry_policy);
  LinkByRelation(ctx, policyAddr, systemAddr, AllocationKeynodes::nrel_permits);
  LinkByRelation(ctx, systemAddr, ctx.GenerateNode(ScType::ConstNode), AllocationKeynodes::nrel_has_capability_profile);

  ScAddr const viewAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, viewAddr, contextAddr, AllocationKeynodes::nrel_context_view_of);
  LinkByRelation(ctx, viewAddr, systemAddr, AllocationKeynodes::nrel_context_view_for_executor);
  ScAddr const contractAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_semantic_contract, contractAddr);
  LinkByRelation(ctx, contractAddr, subtaskAddr, AllocationKeynodes::nrel_contract_for_subtask);
  LinkByRelation(ctx, contractAddr, systemAddr, AllocationKeynodes::nrel_contract_for_executor);
  LinkByRelation(ctx, contractAddr, viewAddr, AllocationKeynodes::nrel_contract_context_view);
  LinkByRelation(ctx, contractAddr, policyAddr, AllocationKeynodes::nrel_contract_access_policy);

  ScAddr const assessmentAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_match_assessment, assessmentAddr);
  LinkByRole(ctx, assessmentAddr, subtaskAddr, AllocationKeynodes::rrel_subtask);
  LinkByRole(ctx, assessmentAddr, systemAddr, AllocationKeynodes::rrel_assignee);
  LinkByRole(ctx, assessmentAddr, contextAddr, AllocationKeynodes::rrel_context);
  LinkByRelation(ctx, assessmentAddr, MakeLink(ctx, match), AllocationKeynodes::nrel_match_value);
  return systemAddr;
}

ScAddr MakeRequestInState(ScAgentContext & ctx, ScAddr const & stateClassAddr, float bRem)
{
  ScAddr const requestAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const stateAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, stateClassAddr, stateAddr);
  if (stateClassAddr != LifecycleKeynodes::concept_state_refusal)
    LinkByRelation(ctx, LifecycleKeynodes::concept_working_state, stateClassAddr, CoalitionKeynodes::nrel_subdividing);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, std::to_string(bRem)), LifecycleKeynodes::nrel_remaining_reassignment_budget);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "2"), LifecycleKeynodes::nrel_remaining_replanning_depth);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "1"), LifecycleKeynodes::nrel_remaining_clarification_rounds);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "10"), LifecycleKeynodes::nrel_remaining_phase_transitions);
  LinkByRelation(ctx, requestAddr, stateAddr, LifecycleKeynodes::nrel_has_state);
  return requestAddr;
}

ScAddr RunReassignment(
    ScAgentContext & ctx,
    ScAddr const & requestAddr,
    ScAddr const & subtaskAddr,
    ScAddr const & failedSystemAddr,
    ScAddr const & contextAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(CoalitionKeynodes::action_reassign_subtask);
  action.SetArguments(
      requestAddr, subtaskAddr, failedSystemAddr, contextAddr, MakeLink(ctx, "0.70"),
      MakeLink(ctx, "2026-12-14T10:00:00Z"), resultLevelAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  return resultLevelAddr;
}
}  // namespace

TEST_F(AgentReassignSubtaskTest, SelectsBestReserveExcludingFailedSystem)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  ScAddr const bestReserveAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.86");
  MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.74");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoalitionKeynodes::concept_subtask_status_failed, CoalitionKeynodes::nrel_subtask_status);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 2.0f);

  ScAddr const resultLevelAddr = RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  auto const assignees = AssigneesOf(*m_ctx, subtaskAddr);
  ASSERT_EQ(assignees.size(), 1u);
  EXPECT_EQ(assignees.front(), bestReserveAddr);
  EXPECT_EQ(
      TargetOf(*m_ctx, subtaskAddr, CoalitionKeynodes::nrel_subtask_status),
      CoalitionKeynodes::concept_subtask_status_reassigned);
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, BlockedWhenBudgetExhausted)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.86");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 0.0f);

  ScAddr const resultLevelAddr = RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(AssigneesOf(*m_ctx, subtaskAddr).size(), 1u);
  ScIterator3Ptr const eventsIt = m_ctx->CreateIterator3(
      CoalitionKeynodes::concept_reassignment_event, ScType::ConstPermPosArc, ScType::Unknown);
  EXPECT_FALSE(eventsIt->Next());
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, BlockedWhenRequestNotInWorkingState)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.86");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_refusal, 2.0f);

  ScAddr const resultLevelAddr = RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(AssigneesOf(*m_ctx, subtaskAddr).size(), 1u);
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, ReportsNoReserveWithoutChangingStatus)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.40");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoalitionKeynodes::concept_subtask_status_failed, CoalitionKeynodes::nrel_subtask_status);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 1.0f);

  ScAddr const resultLevelAddr = RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 0.0f, 0.0001f);
  EXPECT_EQ(AssigneesOf(*m_ctx, subtaskAddr).size(), 1u);
  EXPECT_EQ(
      TargetOf(*m_ctx, subtaskAddr, CoalitionKeynodes::nrel_subtask_status),
      CoalitionKeynodes::concept_subtask_status_failed);
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, EndToEndWithRecordStateTransitionConsumesBudgetOnce)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  m_ctx->SubscribeAgent<AgentRecordStateTransition>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  ScAddr const reserveAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.86");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 2.0f);
  LinkByRelation(
      *m_ctx, LifecycleKeynodes::concept_state_execution, LifecycleKeynodes::concept_state_assignment,
      LifecycleKeynodes::nrel_transitions_to);

  ScAddr const resultLevelAddr = RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);

  ScAddr const planVersionAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const eventAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction transitionAction = m_ctx->GenerateAction(LifecycleKeynodes::action_record_state_transition);
  ScAddr const transitionLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  transitionAction.SetArguments(
      requestAddr, LifecycleKeynodes::concept_state_assignment, eventAddr, planVersionAddr, contextAddr,
      AllocationKeynodes::agent_task_allocator);
  EXPECT_TRUE(transitionAction.InitiateAndWait(2000));
  EXPECT_TRUE(transitionAction.IsFinishedSuccessfully());

  ScAddr const newStateAddr = TargetOf(*m_ctx, requestAddr, LifecycleKeynodes::nrel_has_state);
  ScAddr const budgetLinkAddr = TargetOf(*m_ctx, newStateAddr, LifecycleKeynodes::nrel_remaining_reassignment_budget);
  ASSERT_TRUE(m_ctx->IsElement(budgetLinkAddr));
  std::string budget;
  EXPECT_TRUE(m_ctx->GetLinkContent(budgetLinkAddr, budget));
  EXPECT_FLOAT_EQ(std::stof(budget), 1.0f);
  EXPECT_TRUE(HasRelation(*m_ctx, subtaskAddr, reserveAddr, CoalitionKeynodes::nrel_assigned_to));
  EXPECT_EQ(
      TargetOf(*m_ctx, subtaskAddr, CoalitionKeynodes::nrel_subtask_status),
      CoalitionKeynodes::concept_subtask_status_reassigned);
  EXPECT_FALSE(HasRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to));
  m_ctx->UnsubscribeAgent<AgentRecordStateTransition>();
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, ReassignedSubtaskIsDispatchedAndCompletedByReserveOnly)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  m_ctx->SubscribeAgent<AgentDispatchReadySubtask>();
  m_ctx->SubscribeAgent<AgentRegisterPartialResult>();

  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  ScAddr const reserveAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.86");
  LinkByRelation(*m_ctx, subtaskAddr, failedAddr, CoalitionKeynodes::nrel_assigned_to);
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 1.0f);

  RunReassignment(*m_ctx, requestAddr, subtaskAddr, failedAddr, contextAddr);

  ScAddr const dispatchLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction dispatchAction = m_ctx->GenerateAction(TaskKeynodes::action_dispatch_ready_subtask);
  dispatchAction.SetArguments(subtaskAddr, dispatchLevelAddr);
  ASSERT_TRUE(dispatchAction.InitiateAndWait(2000));
  ASSERT_TRUE(dispatchAction.IsFinishedSuccessfully());
  EXPECT_NEAR(ReadIndicator(*m_ctx, dispatchLevelAddr), 1.0f, 0.0001f);

  ScAddr const failedResultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction lateFailedAction = m_ctx->GenerateAction(TaskKeynodes::action_register_partial_result);
  lateFailedAction.SetArguments(failedAddr, failedResultAddr, subtaskAddr, contextAddr);
  ASSERT_TRUE(lateFailedAction.InitiateAndWait(2000));
  EXPECT_TRUE(lateFailedAction.IsFinishedWithError());

  ScAddr const reserveResultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction reserveAction = m_ctx->GenerateAction(TaskKeynodes::action_register_partial_result);
  reserveAction.SetArguments(reserveAddr, reserveResultAddr, subtaskAddr, contextAddr);
  ASSERT_TRUE(reserveAction.InitiateAndWait(2000));
  ASSERT_TRUE(reserveAction.IsFinishedSuccessfully());

  EXPECT_EQ(
      TargetOf(*m_ctx, subtaskAddr, TaskKeynodes::nrel_subtask_status),
      TaskKeynodes::concept_subtask_status_completed);
  m_ctx->UnsubscribeAgent<AgentRegisterPartialResult>();
  m_ctx->UnsubscribeAgent<AgentDispatchReadySubtask>();
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, FailsWhenFailedSystemIsNotAssigned)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAddr const contextAddr = MakeContext(*m_ctx);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const failedAddr = MakeCandidate(*m_ctx, subtaskAddr, contextAddr, "0.95");
  ScAddr const requestAddr = MakeRequestInState(*m_ctx, LifecycleKeynodes::concept_state_execution, 1.0f);

  ScAction action = m_ctx->GenerateAction(CoalitionKeynodes::action_reassign_subtask);
  action.SetArguments(
      requestAddr, subtaskAddr, failedAddr, contextAddr, MakeLink(*m_ctx, "0.70"),
      MakeLink(*m_ctx, "2026-12-14T10:00:00Z"), m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}

TEST_F(AgentReassignSubtaskTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  ScAction action = m_ctx->GenerateAction(CoalitionKeynodes::action_reassign_subtask);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentReassignSubtask>();
}
