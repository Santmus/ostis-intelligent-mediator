#include <string>
#include <vector>

#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_action.hpp>
#include <sc-memory/sc_agent.hpp>

#include "agent/agent_aggregate_results.hpp"
#include "agent/agent_aggregate_trust.hpp"
#include "agent/agent_allocate_subtasks.hpp"
#include "agent/agent_check_acyclicity.hpp"
#include "agent/agent_dispatch_ready_subtask.hpp"
#include "agent/agent_execution_monitor.hpp"
#include "agent/agent_handle_no_admissible_assignment.hpp"
#include "agent/agent_mediation_lifecycle_coordinator.hpp"
#include "agent/agent_publish_result.hpp"
#include "agent/agent_reassign_subtask.hpp"
#include "agent/agent_record_state_transition.hpp"
#include "agent/agent_register_partial_result.hpp"
#include "agent/agent_resolve_by_trust_weighted.hpp"
#include "agent/agent_update_trust_reliability.hpp"
#include "agent/agent_validate_integration.hpp"
#include "keynodes/allocation_keynodes.hpp"
#include "keynodes/coalition_keynodes.hpp"
#include "keynodes/coordinator_keynodes.hpp"
#include "keynodes/integration_keynodes.hpp"
#include "keynodes/lifecycle_keynodes.hpp"
#include "keynodes/task_keynodes.hpp"
#include "keynodes/trust_keynodes.hpp"

class AgentMediationLifecycleCoordinatorTest : public ScMemoryTest
{
protected:
  void SetUp() override;
  void SetupCoordinator();
};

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
  return it5->Next() ? it5->Get(2) : ScAddr::Empty;
}

float ReadIndicator(ScAgentContext & ctx, ScAddr const & nodeAddr)
{
  ScIterator3Ptr const it3 = ctx.CreateIterator3(nodeAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  EXPECT_TRUE(it3->Next());
  std::string content;
  EXPECT_TRUE(ctx.GetLinkContent(it3->Get(2), content));
  return std::stof(content);
}

void DeclareRealization(ScAgentContext & ctx, ScAddr const & realization, ScAddr const & actionClass)
{
  LinkByRelation(ctx, realization, actionClass, CoordinatorKeynodes::nrel_sc_agent_action_class);
}

void DeclareRule(ScAgentContext & ctx, ScAddr const & fromClass, ScAddr const & toClass, ScAddr const & eventClass)
{
  ScAddr const ruleAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_sc_rule, ruleAddr);
  LinkByRole(ctx, ruleAddr, fromClass, CoordinatorKeynodes::rrel_from_state);
  LinkByRole(ctx, ruleAddr, toClass, CoordinatorKeynodes::rrel_to_state);
  LinkByRole(ctx, ruleAddr, eventClass, CoordinatorKeynodes::rrel_transition_event);
}

void DeclareTransition(ScAgentContext & ctx, ScAddr const & fromClass, ScAddr const & toClass)
{
  LinkByRelation(ctx, fromClass, toClass, LifecycleKeynodes::nrel_transitions_to);
  DeclareRule(ctx, fromClass, toClass, ctx.GenerateNode(ScType::ConstNode));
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
  for (ScAddr const & role : roles)
    LinkByRole(ctx, contextAddr, ctx.GenerateNode(ScType::ConstNode), role);
  return contextAddr;
}

void MakeRegisteredSystem(ScAgentContext & ctx, ScAddr const & systemAddr)
{
  ScAddr const entryAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, systemAddr, AllocationKeynodes::nrel_entry_participant);
  LinkByRelation(
      ctx, entryAddr, AllocationKeynodes::concept_registry_status_active, AllocationKeynodes::nrel_entry_status);
  ScAddr const policyAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, policyAddr, AllocationKeynodes::nrel_entry_policy);
  LinkByRelation(ctx, policyAddr, systemAddr, AllocationKeynodes::nrel_permits);
  LinkByRelation(ctx, systemAddr, ctx.GenerateNode(ScType::ConstNode), AllocationKeynodes::nrel_has_capability_profile);
}

void MakeAdmissible(ScAgentContext & ctx, ScAddr const & subtaskAddr, ScAddr const & systemAddr, ScAddr const & contextAddr)
{
  MakeRegisteredSystem(ctx, systemAddr);
  ScIterator5Ptr const entryIt = ctx.CreateIterator5(
      ScType::Unknown, ScType::ConstCommonArc, systemAddr, ScType::ConstPermPosArc,
      AllocationKeynodes::nrel_entry_participant);
  ASSERT_TRUE(entryIt->Next());
  ScAddr const policyAddr = TargetOf(ctx, entryIt->Get(0), AllocationKeynodes::nrel_entry_policy);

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
  LinkByRelation(ctx, assessmentAddr, MakeLink(ctx, "0.9"), AllocationKeynodes::nrel_match_value);
}

struct CoordinatorFixture
{
  ScAddr request;
  ScAddr user;
  ScAddr mediator;
  ScAddr context;
  ScAddr planVersion;
  ScAddr now;
  ScAddr resultLevel;
};

CoordinatorFixture MakeCoordinatorFixture(ScAgentContext & ctx, ScAddr const & initialClass, float nPh = 4.0f)
{
  CoordinatorFixture f;
  f.request = ctx.GenerateNode(ScType::ConstNode);
  f.user = ctx.GenerateNode(ScType::ConstNode);
  f.mediator = ctx.GenerateNode(ScType::ConstNode);
  f.context = MakeContext(ctx);
  f.planVersion = ctx.GenerateNode(ScType::ConstNode);
  f.now = MakeLink(ctx, "100");
  f.resultLevel = ctx.GenerateNode(ScType::ConstNode);

  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_valid_user_request, f.request);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_user, f.user);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_intelligent_mediator, f.mediator);
  LinkByRelation(ctx, f.user, f.request, CoordinatorKeynodes::nrel_formulates);

  ScAddr const stateAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, initialClass, stateAddr);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "2"), CoordinatorKeynodes::nrel_remaining_reassignment_budget);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "1"), CoordinatorKeynodes::nrel_remaining_replanning_depth);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, "2"), CoordinatorKeynodes::nrel_remaining_clarification_rounds);
  LinkByRelation(ctx, stateAddr, MakeLink(ctx, std::to_string(nPh)), CoordinatorKeynodes::nrel_remaining_phase_transitions);
  LinkByRelation(ctx, f.request, stateAddr, CoordinatorKeynodes::nrel_has_state);
  return f;
}

ScAddr CurrentState(ScAgentContext & ctx, ScAddr const & requestAddr)
{
  return TargetOf(ctx, requestAddr, CoordinatorKeynodes::nrel_has_state);
}

bool IsInClass(ScAgentContext & ctx, ScAddr const & stateAddr, ScAddr const & classAddr)
{
  return ctx.CheckConnector(classAddr, stateAddr, ScType::ConstPermPosArc);
}

}  // namespace

void AgentMediationLifecycleCoordinatorTest::SetupCoordinator()
{
  ScAgentContext & ctx = *m_ctx;
  m_ctx->SubscribeAgent<AgentMediationLifecycleCoordinator>();
  m_ctx->SubscribeAgent<AgentRecordStateTransition>();
  m_ctx->SubscribeAgent<AgentCheckAcyclicity>();
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  m_ctx->SubscribeAgent<AgentDispatchReadySubtask>();
  m_ctx->SubscribeAgent<AgentHandleNoAdmissibleAssignment>();
  m_ctx->SubscribeAgent<AgentExecutionMonitor>();
  m_ctx->SubscribeAgent<AgentReassignSubtask>();
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  m_ctx->SubscribeAgent<AgentResolveByTrustWeighted>();
  m_ctx->SubscribeAgent<AgentValidateIntegration>();
  m_ctx->SubscribeAgent<AgentPublishResult>();
  m_ctx->SubscribeAgent<AgentUpdateTrustReliability>();
  m_ctx->SubscribeAgent<AgentAggregateTrust>();
  m_ctx->SubscribeAgent<AgentRegisterPartialResult>();

  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_record_state_transition, LifecycleKeynodes::action_record_state_transition);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_check_acyclicity, TaskKeynodes::action_check_acyclicity);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_allocate_subtasks, AllocationKeynodes::action_allocate_subtasks);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_dispatch_ready_subtask, TaskKeynodes::action_dispatch_ready_subtask);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_handle_no_admissible_assignment,
      AllocationKeynodes::action_handle_no_admissible_assignment);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_execution_monitor, LifecycleKeynodes::action_monitor_request_resources);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_reassign_subtask, CoalitionKeynodes::action_reassign_subtask);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_aggregate_results, IntegrationKeynodes::action_aggregate_results);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_resolve_by_trust_weighted, IntegrationKeynodes::action_resolve_by_trust_weighted);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_validate_integration, IntegrationKeynodes::action_validate_integration);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_publish_result, IntegrationKeynodes::action_publish_result);
  DeclareRealization(
      ctx, CoordinatorKeynodes::sc_agent_of_update_trust_reliability, TrustKeynodes::action_update_trust_reliability);
  DeclareRealization(ctx, CoordinatorKeynodes::sc_agent_of_aggregate_trust, TrustKeynodes::action_aggregate_trust);
  ctx.GenerateConnector(
      ScType::ConstPermPosArc, CoordinatorKeynodes::concept_decision_aggregation_strategy,
      CoordinatorKeynodes::concept_strategy_trust_weighted);

  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_interpretation);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_clarification);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_interpretation, CoordinatorKeynodes::concept_state_planning);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_planning, CoordinatorKeynodes::concept_state_assignment);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_planning, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_state_execution);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_state_replanning);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_aggregation);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_assignment);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_replanning);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_replanning, CoordinatorKeynodes::concept_state_planning);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_replanning, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_verification);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_clarification);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_refusal);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_presentation);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_replanning);
  DeclareTransition(ctx, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_refusal);

  for (ScAddr const & workingClass :
       {CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_interpretation,
        CoordinatorKeynodes::concept_state_planning, CoordinatorKeynodes::concept_state_assignment,
        CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_aggregation,
        CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_replanning})
    LinkByRelation(ctx, LifecycleKeynodes::concept_working_state, workingClass, LifecycleKeynodes::nrel_subdividing);

  for (ScAddr const & terminalClass :
       {CoordinatorKeynodes::concept_state_presentation, CoordinatorKeynodes::concept_state_partial,
        CoordinatorKeynodes::concept_state_clarification, CoordinatorKeynodes::concept_state_refusal,
        CoordinatorKeynodes::concept_state_cancelled})
    ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_terminal_state, terminalClass);
}

namespace
{
bool Advance(ScAgentContext & ctx, CoordinatorFixture const & f, float & outIndicator)
{
  ScAction action = ctx.GenerateAction(CoordinatorKeynodes::action_advance_lifecycle);
  action.SetArguments(f.request, f.context, f.mediator, f.planVersion, f.now, f.resultLevel);
  if (!action.InitiateAndWait(10000) || !action.IsFinishedSuccessfully())
    return false;
  outIndicator = ReadIndicator(ctx, f.resultLevel);
  return true;
}
}  // namespace

void AgentMediationLifecycleCoordinatorTest::SetUp()
{
  ScMemoryTest::SetUp();
  SetupCoordinator();
}

TEST_F(AgentMediationLifecycleCoordinatorTest, FinishesWithErrorOnMissingArguments)
{
  ScAction action = m_ctx->GenerateAction(CoordinatorKeynodes::action_advance_lifecycle);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
}

TEST_F(AgentMediationLifecycleCoordinatorTest, ReturnsWaitingSeamInPlanningWhenNoSubtasks)
{
  CoordinatorFixture const f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_planning);
  ScAddr const before = CurrentState(*m_ctx, f.request);

  float indicator = -1.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 0.0f, 0.0001f);
  EXPECT_EQ(CurrentState(*m_ctx, f.request), before);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, RefusesInvalidRequestWithStructuredFailure)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_accepted);
  ScIterator3Ptr const validIt = m_ctx->CreateIterator3(
      CoordinatorKeynodes::concept_valid_user_request, ScType::ConstPermPosArc, f.request);
  ASSERT_TRUE(validIt->Next());
  m_ctx->EraseElement(validIt->Get(1));

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_refusal));

  ScAddr const failureAddr = TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_resulted_in_failure);
  ASSERT_TRUE(m_ctx->IsElement(failureAddr));
  EXPECT_TRUE(IsInClass(*m_ctx, failureAddr, CoordinatorKeynodes::concept_processing_failure));
  EXPECT_EQ(
      TargetOf(*m_ctx, failureAddr, CoordinatorKeynodes::nrel_failure_cause),
      CoordinatorKeynodes::concept_cause_constraint_violation);
  EXPECT_TRUE(m_ctx->IsElement(TargetOf(*m_ctx, failureAddr, CoordinatorKeynodes::nrel_recovery_recommendation)));
  ScAddr const auditAddr = TargetOf(*m_ctx, failureAddr, CoordinatorKeynodes::nrel_failure_audit_record);
  EXPECT_TRUE(m_ctx->IsElement(auditAddr));
  EXPECT_TRUE(m_ctx->IsElement(TargetOf(*m_ctx, auditAddr, LifecycleKeynodes::nrel_has_provenance)));
}

TEST_F(AgentMediationLifecycleCoordinatorTest, ReturnsWaitingExternalWhileSubtaskInProgress)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_execution);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoordinatorKeynodes::concept_subtask_status_in_progress,
      CoordinatorKeynodes::nrel_subtask_status);
  LinkByRelation(*m_ctx, f.request, MakeLink(*m_ctx, "200"), CoordinatorKeynodes::nrel_deadline);
  ScAddr const before = CurrentState(*m_ctx, f.request);

  float indicator = -1.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 0.0f, 0.0001f);
  EXPECT_EQ(CurrentState(*m_ctx, f.request), before);
  ScAddr const phaseLink = TargetOf(*m_ctx, before, CoordinatorKeynodes::nrel_remaining_phase_transitions);
  ASSERT_TRUE(m_ctx->IsElement(phaseLink));
  std::string phaseContent;
  ASSERT_TRUE(m_ctx->GetLinkContent(phaseLink, phaseContent));
  EXPECT_NEAR(std::stof(phaseContent), 4.0f, 0.0001f);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, RefusesOnTimeoutWithTimeoutCause)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_execution);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoordinatorKeynodes::concept_subtask_status_in_progress,
      CoordinatorKeynodes::nrel_subtask_status);
  LinkByRelation(*m_ctx, f.request, MakeLink(*m_ctx, "50"), CoordinatorKeynodes::nrel_deadline);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_refusal));
  ScAddr const failureAddr = TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_resulted_in_failure);
  ASSERT_TRUE(m_ctx->IsElement(failureAddr));
  EXPECT_EQ(TargetOf(*m_ctx, failureAddr, CoordinatorKeynodes::nrel_failure_cause), CoordinatorKeynodes::concept_cause_timeout);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, ReassignsFailedSubtaskAndConsumesBudget)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_execution);
  ScAddr const failedSystem = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const reserveSystem = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoordinatorKeynodes::concept_subtask_status_failed, CoordinatorKeynodes::nrel_subtask_status);
  LinkByRelation(*m_ctx, subtaskAddr, failedSystem, CoordinatorKeynodes::nrel_assigned_to);
  LinkByRelation(*m_ctx, subtaskAddr, MakeLink(*m_ctx, "0.5"), CoordinatorKeynodes::nrel_assignment_threshold);
  LinkByRelation(*m_ctx, subtaskAddr, MakeLink(*m_ctx, "1"), CoordinatorKeynodes::nrel_coalition_multiplicity);
  MakeAdmissible(*m_ctx, subtaskAddr, failedSystem, f.context);
  MakeAdmissible(*m_ctx, subtaskAddr, reserveSystem, f.context);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  ScAddr const newState = CurrentState(*m_ctx, f.request);
  ASSERT_TRUE(IsInClass(*m_ctx, newState, CoordinatorKeynodes::concept_state_assignment));
  ScAddr const budgetLink = TargetOf(*m_ctx, newState, CoordinatorKeynodes::nrel_remaining_reassignment_budget);
  ASSERT_TRUE(m_ctx->IsElement(budgetLink));
  std::string budgetContent;
  ASSERT_TRUE(m_ctx->GetLinkContent(budgetLink, budgetContent));
  EXPECT_NEAR(std::stof(budgetContent), 1.0f, 0.0001f);
  EXPECT_EQ(TargetOf(*m_ctx, subtaskAddr, CoordinatorKeynodes::nrel_assigned_to), reserveSystem);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, ReplanUnavailableRefusesTemporarilyUnavailable)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_replanning);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoordinatorKeynodes::concept_subtask_status_failed, CoordinatorKeynodes::nrel_subtask_status);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_refusal));
  ScAddr const failureAddr = TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_resulted_in_failure);
  ASSERT_TRUE(m_ctx->IsElement(failureAddr));
  EXPECT_EQ(
      TargetOf(*m_ctx, failureAddr, CoordinatorKeynodes::nrel_failure_cause),
      CoordinatorKeynodes::concept_cause_temporarily_unavailable);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, DrivesFullPipelineFromAcceptedToPresentation)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_accepted, 4.0f);
  m_ctx->GenerateConnector(
      ScType::ConstPermPosArc, CoordinatorKeynodes::concept_resolved_user_request, f.request);
  ScAddr const intentAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, intentAddr, CoordinatorKeynodes::nrel_interprets);
  LinkByRelation(*m_ctx, intentAddr, m_ctx->GenerateNode(ScType::ConstNode), CoordinatorKeynodes::nrel_intent_goal);

  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  LinkByRelation(
      *m_ctx, subtaskAddr, CoordinatorKeynodes::concept_subtask_status_proposed,
      CoordinatorKeynodes::nrel_subtask_status);
  LinkByRelation(*m_ctx, subtaskAddr, MakeLink(*m_ctx, "0.5"), CoordinatorKeynodes::nrel_assignment_threshold);
  LinkByRelation(*m_ctx, subtaskAddr, MakeLink(*m_ctx, "1"), CoordinatorKeynodes::nrel_coalition_multiplicity);
  ScAddr const systemAddr = m_ctx->GenerateNode(ScType::ConstNode);
  MakeAdmissible(*m_ctx, subtaskAddr, systemAddr, f.context);
  LinkByRelation(*m_ctx, f.request, TargetOf(*m_ctx, subtaskAddr, CoordinatorKeynodes::nrel_assignment_threshold), CoordinatorKeynodes::nrel_assignment_threshold);
  LinkByRelation(*m_ctx, f.request, TargetOf(*m_ctx, subtaskAddr, CoordinatorKeynodes::nrel_coalition_multiplicity), CoordinatorKeynodes::nrel_coalition_multiplicity);
  LinkByRelation(
      *m_ctx, f.request, CoordinatorKeynodes::concept_strategy_trust_weighted, CoordinatorKeynodes::nrel_aggregation_strategy);

  float indicator = 0.0f;
  // x_0 -> x_int -> x_plan -> x_assign -> x_exec (N_ph: 4 -> 0).
  for (int i = 0; i < 4; ++i)
  {
    ASSERT_TRUE(Advance(*m_ctx, f, indicator)) << "step " << i;
    EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  }
  ASSERT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_execution));

  // Внешняя система регистрирует результат в x_exec -> n_pend: 1 -> 0.
  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAction regAction = m_ctx->GenerateAction(TaskKeynodes::action_register_partial_result);
  regAction.SetArguments(systemAddr, resultAddr, subtaskAddr, f.context);
  ASSERT_TRUE(regAction.InitiateAndWait(5000));
  ASSERT_TRUE(regAction.IsFinishedSuccessfully());

  // x_exec -> x_aggregate (сброс N_ph), x_aggregate -> x_verify.
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  ASSERT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_verification));

  // Внешний шов x_verify: объяснение интегрированному результату.
  ScAddr const irAddr = TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_has_integrated_result);
  ASSERT_TRUE(m_ctx->IsElement(irAddr));
  LinkByRelation(
      *m_ctx, irAddr, m_ctx->GenerateNode(ScType::ConstNode), IntegrationKeynodes::nrel_explained_by);

  // x_verify -> x_present + публикация + посттерминальное доверие.
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_presentation));
  EXPECT_EQ(TargetOf(*m_ctx, irAddr, IntegrationKeynodes::nrel_delivered_to), f.user);

  ScAddr const trustLevel = TargetOf(*m_ctx, systemAddr, CoordinatorKeynodes::nrel_has_trust_level);
  ASSERT_TRUE(m_ctx->IsElement(trustLevel));
  EXPECT_NEAR(ReadIndicator(*m_ctx, trustLevel), 0.10f, 0.0001f);
}

namespace
{
ScAddr MakePartialResultWithTrust(
    ScAgentContext & ctx,
    ScAddr const & subtaskAddr,
    ScAddr const & systemAddr,
    float trust)
{
  MakeRegisteredSystem(ctx, systemAddr);
  ScAddr const resultAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_partial_result, resultAddr);
  LinkByRelation(ctx, resultAddr, systemAddr, CoordinatorKeynodes::nrel_produced_by);
  LinkByRelation(ctx, resultAddr, subtaskAddr, CoordinatorKeynodes::nrel_caused_by_subtask);

  ScAddr const trustLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_trust_level, trustLevelAddr);
  ctx.GenerateConnector(ScType::ConstPermPosArc, trustLevelAddr, MakeLink(ctx, std::to_string(trust)));
  LinkByRelation(ctx, systemAddr, trustLevelAddr, CoordinatorKeynodes::nrel_has_trust_level);
  return resultAddr;
}

ScAddr MakeConflictOnIr(ScAgentContext & ctx, ScAddr const & irAddr, ScAddr const & conflictKindClass)
{
  ScAddr const conflictAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_result_conflict, conflictAddr);
  ctx.GenerateConnector(ScType::ConstPermPosArc, conflictKindClass, conflictAddr);
  LinkByRelation(ctx, irAddr, conflictAddr, CoordinatorKeynodes::nrel_has_unresolved_conflict);
  return conflictAddr;
}

// IR «предыдущей попытки», интегрированный из частичных результатов и
// привязанный к запросу — стартовая точка ветви К1.
ScAddr MakePreexistingIntegratedResult(
    ScAgentContext & ctx, ScAddr const & requestAddr, std::vector<ScAddr> const & partialResults)
{
  ScAddr const irAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, irAddr);
  for (ScAddr const & resultAddr : partialResults)
    LinkByRelation(ctx, resultAddr, irAddr, IntegrationKeynodes::nrel_integrated_in);
  LinkByRelation(ctx, requestAddr, irAddr, CoordinatorKeynodes::nrel_has_integrated_result);
  return irAddr;
}
}  // namespace

TEST_F(AgentMediationLifecycleCoordinatorTest, ResolvesPreferenceConflictByTrustAndAdvancesToVerification)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_aggregation);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  ScAddr const strongResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.95f);
  ScAddr const weakResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.40f);

  ScAddr const irAddr = MakePreexistingIntegratedResult(*m_ctx, f.request, {strongResult, weakResult});
  ScAddr const conflictAddr = MakeConflictOnIr(*m_ctx, irAddr, CoordinatorKeynodes::concept_preference_conflict);
  LinkByRelation(
      *m_ctx, f.request, CoordinatorKeynodes::concept_strategy_trust_weighted,
      CoordinatorKeynodes::nrel_aggregation_strategy);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_verification));

  // Конфликт разрешён по доверию и сохранён в провенансе.
  EXPECT_EQ(
      TargetOf(*m_ctx, conflictAddr, CoordinatorKeynodes::nrel_conflict_status),
      CoordinatorKeynodes::concept_conflict_status_resolved);

  // Запрос переключен на интегрированный результат резолвера — с
  // объяснением (resolves_conflict) и контекстом генерации.
  ScAddr const resolvedIr = TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_has_integrated_result);
  ASSERT_TRUE(m_ctx->IsElement(resolvedIr));
  EXPECT_NE(resolvedIr, irAddr);
  EXPECT_TRUE(m_ctx->IsElement(TargetOf(*m_ctx, resolvedIr, IntegrationKeynodes::nrel_explained_by)));
  EXPECT_EQ(TargetOf(*m_ctx, resolvedIr, IntegrationKeynodes::nrel_generated_in_context), f.context);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, FactualConflictEscalatesToClarificationWithoutResolver)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_aggregation);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  ScAddr const firstResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.95f);
  ScAddr const secondResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.90f);

  ScAddr const irAddr = MakePreexistingIntegratedResult(*m_ctx, f.request, {firstResult, secondResult});
  ScAddr const conflictAddr = MakeConflictOnIr(*m_ctx, irAddr, CoordinatorKeynodes::concept_factual_conflict);
  LinkByRelation(
      *m_ctx, f.request, CoordinatorKeynodes::concept_strategy_trust_weighted,
      CoordinatorKeynodes::nrel_aggregation_strategy);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_clarification));

  // Фактический конфликт резолвером не тронут: статус не resolved,
  // IR запроса остался прежним.
  EXPECT_NE(
      TargetOf(*m_ctx, conflictAddr, CoordinatorKeynodes::nrel_conflict_status),
      CoordinatorKeynodes::concept_conflict_status_resolved);
  EXPECT_EQ(TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_has_integrated_result), irAddr);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, PreferenceConflictWithNonTrustStrategyEscalatesToClarification)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_aggregation);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  ScAddr const firstResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.95f);
  ScAddr const secondResult =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.90f);

  ScAddr const irAddr = MakePreexistingIntegratedResult(*m_ctx, f.request, {firstResult, secondResult});
  MakeConflictOnIr(*m_ctx, irAddr, CoordinatorKeynodes::concept_preference_conflict);
  LinkByRelation(
      *m_ctx, f.request, m_ctx->GenerateNode(ScType::ConstNode), CoordinatorKeynodes::nrel_aggregation_strategy);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_clarification));
  EXPECT_EQ(TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_has_integrated_result), irAddr);
}

TEST_F(AgentMediationLifecycleCoordinatorTest, SkipsReaggregationWhenIntegratedResultAlreadyClean)
{
  CoordinatorFixture f = MakeCoordinatorFixture(*m_ctx, CoordinatorKeynodes::concept_state_aggregation);
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.request, subtaskAddr, CoordinatorKeynodes::nrel_decomposed_into);
  ScAddr const resultAddr =
      MakePartialResultWithTrust(*m_ctx, subtaskAddr, m_ctx->GenerateNode(ScType::ConstNode), 0.95f);

  ScAddr const irAddr = MakePreexistingIntegratedResult(*m_ctx, f.request, {resultAddr});
  LinkByRelation(
      *m_ctx, f.request, CoordinatorKeynodes::concept_strategy_trust_weighted,
      CoordinatorKeynodes::nrel_aggregation_strategy);

  float indicator = 0.0f;
  ASSERT_TRUE(Advance(*m_ctx, f, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(IsInClass(*m_ctx, CurrentState(*m_ctx, f.request), CoordinatorKeynodes::concept_state_verification));
  EXPECT_EQ(TargetOf(*m_ctx, f.request, CoordinatorKeynodes::nrel_has_integrated_result), irAddr);
}
