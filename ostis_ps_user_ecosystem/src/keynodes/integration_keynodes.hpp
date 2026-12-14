#pragma once

#include <sc-memory/sc_keynodes.hpp>

// Ключевые sc-элементы для агентов интеграции результатов
// (rules/rules_integration.scs): разрешение конфликта по взвешенному
// доверию (rule_resolve_by_trust_weighted) и валидация интегрированного
// результата (rule_validate_integration). Все перечисленные ниже -- уже
// существующие элементы онтологии (relations/relations_execution.scs,
// relations/relations_trust.scs, concepts/interactions.scs); системные
// идентификаторы совпадают, поэтому ScKeynode находит существующие
// узлы, а не создаёт дубликаты. action_resolve_by_trust_weighted и
// action_validate_integration также объявлены в SC-коде для документации
// и единообразия модели.
class IntegrationKeynodes : public ScKeynodes
{
public:
  static inline ScKeynode const nrel_produced_by{"nrel_produced_by", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_trust_level{"nrel_has_trust_level", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_integrated_in{"nrel_integrated_in", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_resolves_conflict{"nrel_resolves_conflict", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_resolved_by{"nrel_resolved_by", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_conflict_status{"nrel_conflict_status", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_explained_by{"nrel_explained_by", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_conflicts_with{"nrel_conflicts_with", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_unresolved_conflict{
      "nrel_has_unresolved_conflict", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_generated_in_context{"nrel_generated_in_context", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_provenance{"nrel_has_provenance", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_recorded_by_sc_agent{"nrel_recorded_by_sc_agent", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_derived_from{"nrel_derived_from", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_aggregates{"nrel_aggregates", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_validated_by{"nrel_validated_by", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_verifies{"nrel_verifies", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_verified{"nrel_verified", ScType::ConstNodeNonRole};

  static inline ScKeynode const concept_integrated_result{"concept_integrated_result", ScType::NodeConstClass};
  static inline ScKeynode const concept_provenance_record{"concept_provenance_record", ScType::NodeConstClass};
  static inline ScKeynode const concept_intelligent_mediator{"concept_intelligent_mediator", ScType::NodeConstClass};
  static inline ScKeynode const concept_verification_passed{"concept_verification_passed", ScType::NodeConstClass};
  static inline ScKeynode const concept_verification_failed{"concept_verification_failed", ScType::NodeConstClass};
  static inline ScKeynode const agent_result_integrator{"agent_result_integrator", ScType::NodeConstClass};
  static inline ScKeynode const concept_conflict_resolution_act{
      "concept_conflict_resolution_act", ScType::NodeConstClass};
  static inline ScKeynode const concept_resolution_by_trust_weighting{
      "concept_resolution_by_trust_weighting", ScType::NodeConstClass};
  static inline ScKeynode const concept_conflict_status_resolved{
      "concept_conflict_status_resolved", ScType::NodeConstClass};
  static inline ScKeynode const concept_explanation{"concept_explanation", ScType::NodeConstClass};

  static inline ScKeynode const action_resolve_by_trust_weighted{
      "action_resolve_by_trust_weighted", ScType::NodeConstClass};
  static inline ScKeynode const action_validate_integration{
      "action_validate_integration", ScType::NodeConstClass};
  static inline ScKeynode const action_aggregate_results{
      "action_aggregate_results", ScType::NodeConstClass};
  static inline ScKeynode const action_publish_result{
      "action_publish_result", ScType::NodeConstClass};

  static inline ScKeynode const nrel_delivered_to{"nrel_delivered_to", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_user{"concept_user", ScType::NodeConstClass};
  static inline ScKeynode const concept_decision_aggregation_strategy{
      "concept_decision_aggregation_strategy", ScType::NodeConstClass};

  static inline ScKeynode const action_escalate_to_human{
      "action_escalate_to_human", ScType::NodeConstClass};
  static inline ScKeynode const concept_result_conflict{"concept_result_conflict", ScType::NodeConstClass};
  static inline ScKeynode const concept_resolution_by_escalation{
      "concept_resolution_by_escalation", ScType::NodeConstClass};
  static inline ScKeynode const concept_conflict_status_unresolved{
      "concept_conflict_status_unresolved", ScType::NodeConstClass};
  static inline ScKeynode const concept_conflict_status_detected{
      "concept_conflict_status_detected", ScType::NodeConstClass};
  static inline ScKeynode const concept_domain_expert{"concept_domain_expert", ScType::NodeConstClass};
  static inline ScKeynode const concept_audit_record{"concept_audit_record", ScType::NodeConstClass};
  static inline ScKeynode const rrel_responder{"rrel_responder", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_payload{"rrel_payload", ScType::ConstNodeRole};
  static inline ScKeynode const rrel_timestamp{"rrel_timestamp", ScType::ConstNodeRole};
  static inline ScKeynode const nrel_recorded_in{"nrel_recorded_in", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_inclusion{"nrel_inclusion", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_subdividing{"nrel_subdividing", ScType::ConstNodeNonRole};
  static inline ScKeynode const concept_factual_conflict{"concept_factual_conflict", ScType::NodeConstClass};
  static inline ScKeynode const concept_preference_conflict{"concept_preference_conflict", ScType::NodeConstClass};
};
