#pragma once

#include <sc-memory/sc_keynodes.hpp>

class LifecycleKeynodes : public ScKeynodes
{
public:
  static inline ScKeynode const nrel_has_state{"nrel_has_state", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_transitions_to{"nrel_transitions_to", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_caused_by_event{"nrel_caused_by_event", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_uses_plan_version{"nrel_uses_plan_version", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_transition_recorded_in{
      "nrel_transition_recorded_in", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_reassignment_budget{
      "nrel_remaining_reassignment_budget", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_replanning_depth{
      "nrel_remaining_replanning_depth", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_clarification_rounds{
      "nrel_remaining_clarification_rounds", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_phase_transitions{
      "nrel_remaining_phase_transitions", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_remaining_pending_subtasks{
      "nrel_remaining_pending_subtasks", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_decomposed_into{"nrel_decomposed_into", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_subtask_status{"nrel_subtask_status", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_provenance{"nrel_has_provenance", ScType::ConstNodeNonRole};

  static inline ScKeynode const rrel_from_state{"rrel_from_state", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_to_state{"rrel_to_state", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_transition_event{"rrel_transition_event", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_transition_actor{"rrel_transition_actor", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_context{"rrel_context", ScType::ConstNodeRole};

  static inline ScKeynode const concept_user_request{"concept_user_request", ScType::NodeConstClass};
  static inline ScKeynode const concept_mediation_state{"concept_mediation_state", ScType::NodeConstClass};
  static inline ScKeynode const concept_working_state{"concept_working_state", ScType::NodeConstClass};
  static inline ScKeynode const concept_terminal_state{"concept_terminal_state", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_transition{"concept_state_transition", ScType::NodeConstClass};
  static inline ScKeynode const concept_plan_version{"concept_plan_version", ScType::NodeConstClass};
  static inline ScKeynode const concept_audit_record{"concept_audit_record", ScType::NodeConstClass};
  static inline ScKeynode const concept_audit_record_transition{
      "concept_audit_record_transition", ScType::NodeConstClass};
  static inline ScKeynode const concept_provenance_record{"concept_provenance_record", ScType::NodeConstClass};

  static inline ScKeynode const concept_state_accepted{"concept_state_accepted", ScType::NodeConstClass};
  static inline ScKeynode const concept_state_interpretation{"concept_state_interpretation", ScType::NodeConstClass};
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

  static inline ScKeynode const concept_subtask_status_completed{
      "concept_subtask_status_completed", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_failed{
      "concept_subtask_status_failed", ScType::NodeConstClass};
  static inline ScKeynode const concept_subtask_status_cancelled{
      "concept_subtask_status_cancelled", ScType::NodeConstClass};

  static inline ScKeynode const action_record_state_transition{
      "action_record_state_transition", ScType::NodeConstClass};

  static inline ScKeynode const action_monitor_request_resources{
      "action_monitor_request_resources", ScType::NodeConstClass};
  static inline ScKeynode const concept_transition_event{
      "concept_transition_event", ScType::NodeConstClass};
  static inline ScKeynode const concept_event_budget_exhausted{
      "concept_event_budget_exhausted", ScType::NodeConstClass};
  static inline ScKeynode const concept_event_depth_exhausted{
      "concept_event_depth_exhausted", ScType::NodeConstClass};
  static inline ScKeynode const concept_event_timeout{
      "concept_event_timeout", ScType::NodeConstClass};
  static inline ScKeynode const nrel_subdividing{"nrel_subdividing", ScType::ConstNodeNonRole};
};
