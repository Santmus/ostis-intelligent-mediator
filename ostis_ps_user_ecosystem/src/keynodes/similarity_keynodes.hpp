#pragma once

#include <sc-memory/sc_keynodes.hpp>

// Ключевые sc-элементы AgentComputeSimType (eq:sim_type, concepts/capabilities.scs).
// Все элементы уже существуют в онтологии -- ScKeynode резолвит их,
// а не создаёт дубликаты (проверяется LoadRealKbTest).
class SimilarityKeynodes : public ScKeynodes
{
public:
  // Локальный корень таксономии типов задач (depth = 1, ратификация В-1).
  static inline ScKeynode const concept_task_type{"concept_task_type", ScType::NodeConstClass};
  static inline ScKeynode const concept_capability_profile{"concept_capability_profile", ScType::NodeConstClass};

  static inline ScKeynode const nrel_inclusion{"nrel_inclusion", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_applies_to{"nrel_applies_to", ScType::ConstNodeNonRole};
  static inline ScKeynode const nrel_has_capability_profile{"nrel_has_capability_profile", ScType::ConstNodeNonRole};

  static inline ScKeynode const action_compute_sim_type{"action_compute_sim_type", ScType::NodeConstClass};
};
