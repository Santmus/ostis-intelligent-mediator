#pragma once

#include <sc-memory/sc_keynodes.hpp>

// Ключевые sc-элементы для AgentMediationLifecycleCoordinator
// (action_advance_lifecycle, комиссия 15.12.2026, шаг 3). Все элементы
// уже объявлены в KB (ostis_kb_user_ecosystem); классы действий суб-агентов
// координатор не дублирует, а резолвит через мост
// sc_agent_of_* => nrel_sc_agent_action_class: action_*.
class CoordinatorKeynodes : public ScKeynodes
{
public:
  static inline ScKeynode const action_advance_lifecycle{"action_advance_lifecycle", ScType::NodeConstClass};

  static inline ScKeynode const nrel_step_outcome{"nrel_step_outcome", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_step_transitioned{"concept_step_transitioned", ScType::NodeConstClass};
  static inline ScKeynode const concept_step_waiting_external{
      "concept_step_waiting_external", ScType::NodeConstClass};
  static inline ScKeynode const concept_step_waiting_seam{"concept_step_waiting_seam", ScType::NodeConstClass};
  static inline ScKeynode const concept_step_terminal{"concept_step_terminal", ScType::NodeConstClass};
  static inline ScKeynode const concept_step_refused{"concept_step_refused", ScType::NodeConstClass};

  static inline ScKeynode const nrel_assignment_threshold{"nrel_assignment_threshold", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_coalition_multiplicity{
      "nrel_coalition_multiplicity", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_deadline{"nrel_deadline", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_aggregation_strategy{"nrel_aggregation_strategy", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_integrated_result{
      "nrel_has_integrated_result", ScType::ConstNodeNonRole};

  static inline ScKeynode const nrel_has_state{"nrel_has_state", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_reassignment_budget{
      "nrel_remaining_reassignment_budget", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_replanning_depth{
      "nrel_remaining_replanning_depth", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_clarification_rounds{
      "nrel_remaining_clarification_rounds", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_phase_transitions{
      "nrel_remaining_phase_transitions", ScType::ConstNodeNonRole};
  static inline ScKeynode const rrel_from_state{"rrel_from_state", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_to_state{"rrel_to_state", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_transition_event{"rrel_transition_event", ScType::ConstNodeRole};
  static inline ScKeynode const nrel_transition_recorded_in{
      "nrel_transition_recorded_in", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_agent_realization{"nrel_agent_realization", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_sc_agent_action_class{
      "nrel_sc_agent_action_class", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_sc_rule{"concept_sc_rule", ScType::NodeConstClass};

  static inline ScKeynode const concept_user_request{"concept_user_request", ScType::NodeConstClass};
  static inline ScKeynode const concept_valid_user_request{"concept_valid_user_request", ScType::NodeConstClass};
  static inline ScKeynode const concept_resolved_user_request{
      "concept_resolved_user_request", ScType::NodeConstClass};
  static inline ScKeynode const nrel_interprets{"nrel_interprets", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_intent_goal{"nrel_intent_goal", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_formulates{"nrel_formulates", ScType::ConstNodeNonRole};

  static inline ScKeynode const nrel_decomposed_into{"nrel_decomposed_into", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_subtask_status{"nrel_subtask_status", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_assigned_to{"nrel_assigned_to", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_subtask_status_proposed{
      "concept_subtask_status_proposed", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_in_progress{
      "concept_subtask_status_in_progress", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_reassigned{
      "concept_subtask_status_reassigned", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_completed{
      "concept_subtask_status_completed", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_failed{
      "concept_subtask_status_failed", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_cancelled{
      "concept_subtask_status_cancelled", ScType::NodeConstClass};

  static inline ScKeynode const concept_partial_result{"concept_partial_result", ScType::NodeConstClass};
  static inline ScKeynode const nrel_caused_by_subtask{"nrel_caused_by_subtask", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_produced_by{"nrel_produced_by", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_integrated_in{"nrel_integrated_in", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_execution_act_failed{
      "concept_execution_act_failed", ScType::NodeConstClass};
  static inline ScKeynode const nrel_executes{"nrel_executes", ScType::ConstNodeNonRole};

  static inline ScKeynode const concept_result_conflict{"concept_result_conflict", ScType::NodeConstClass};
  static inline ScKeynode const concept_preference_conflict{"concept_preference_conflict", ScType::NodeConstClass};
  static inline ScKeynode const concept_factual_conflict{"concept_factual_conflict", ScType::NodeConstClass};
  static inline ScKeynode const nrel_conflict_status{"nrel_conflict_status", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_conflict_status_resolved{
      "concept_conflict_status_resolved", ScType::NodeConstClass};
  static inline ScKeynode const nrel_has_unresolved_conflict{
      "nrel_has_unresolved_conflict", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_conflicts_with{"nrel_conflicts_with", ScType::ConstNodeNonRole};

  static inline ScKeynode const concept_terminal_state{"concept_terminal_state", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_accepted{"concept_state_accepted", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_interpretation{
      "concept_state_interpretation", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_planning{"concept_state_planning", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_assignment{"concept_state_assignment", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_execution{"concept_state_execution", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_aggregation{"concept_state_aggregation", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_verification{"concept_state_verification", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_replanning{"concept_state_replanning", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_presentation{"concept_state_presentation", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_partial{"concept_state_partial", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_clarification{"concept_state_clarification", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_refusal{"concept_state_refusal", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_cancelled{"concept_state_cancelled", ScType::NodeConstClass};

  static inline ScKeynode const concept_processing_failure{"concept_processing_failure", ScType::NodeConstClass};
  static inline ScKeynode const nrel_resulted_in_failure{"nrel_resulted_in_failure", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_failure_cause{"nrel_failure_cause", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_recovery_recommendation{
      "nrel_recovery_recommendation", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_failure_audit_record{"nrel_failure_audit_record", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_cause_ambiguous{"concept_cause_ambiguous", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_no_competence{"concept_cause_no_competence", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_constraint_violation{
      "concept_cause_constraint_violation", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_unresolved_conflict{
      "concept_cause_unresolved_conflict", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_temporarily_unavailable{
      "concept_cause_temporarily_unavailable", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_timeout{"concept_cause_timeout", ScType::NodeConstClass};
  static inline ScKeynode const concept_cause_access_denied{"concept_cause_access_denied", ScType::NodeConstClass};
  static inline ScKeynode const concept_event_timeout{"concept_event_timeout", ScType::NodeConstClass};
  static inline ScKeynode const concept_trust_component_accuracy{
      "concept_trust_component_accuracy", ScType::NodeConstClass};
  static inline ScKeynode const concept_trust_component_security{
      "concept_trust_component_security", ScType::NodeConstClass};
  static inline ScKeynode const concept_trust_component_transparency{
      "concept_trust_component_transparency", ScType::NodeConstClass};
  static inline ScKeynode const concept_recovery_clarification_request{
      "concept_recovery_clarification_request", ScType::NodeConstClass};
  static inline ScKeynode const concept_recovery_restorative_action{
      "concept_recovery_restorative_action", ScType::NodeConstClass};

  static inline ScKeynode const concept_trust_level{"concept_trust_level", ScType::NodeConstClass};
  static inline ScKeynode const concept_trust_component_reliability{
      "concept_trust_component_reliability", ScType::NodeConstClass};
  static inline ScKeynode const nrel_has_trust_level{"nrel_has_trust_level", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_intelligent_mediator{"concept_intelligent_mediator", ScType::NodeConstClass};
  static inline ScKeynode const concept_integrated_result{"concept_integrated_result", ScType::NodeConstClass};
  static inline ScKeynode const concept_decision_aggregation_strategy{
      "concept_decision_aggregation_strategy", ScType::NodeConstClass};
  static inline ScKeynode const concept_strategy_trust_weighted{
      "concept_strategy_trust_weighted", ScType::NodeConstClass};
  static inline ScKeynode const concept_user{"concept_user", ScType::NodeConstClass};

  // Платформенные спецификации суб-агентов для резолва классов действий.
  static inline ScKeynode const sc_agent_of_check_acyclicity{"sc_agent_of_check_acyclicity", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_allocate_subtasks{"sc_agent_of_allocate_subtasks", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_dispatch_ready_subtask{
      "sc_agent_of_dispatch_ready_subtask", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_handle_no_admissible_assignment{
      "sc_agent_of_handle_no_admissible_assignment", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_execution_monitor{"sc_agent_of_execution_monitor", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_reassign_subtask{"sc_agent_of_reassign_subtask", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_aggregate_results{"sc_agent_of_aggregate_results", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_resolve_by_trust_weighted{
      "sc_agent_of_resolve_by_trust_weighted", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_validate_integration{
      "sc_agent_of_validate_integration", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_publish_result{"sc_agent_of_publish_result", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_record_state_transition{
      "sc_agent_of_record_state_transition", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_update_trust_reliability{
      "sc_agent_of_update_trust_reliability", ScType::NodeConstClass};
  static inline ScKeynode const sc_agent_of_aggregate_trust{"sc_agent_of_aggregate_trust", ScType::NodeConstClass};
};
