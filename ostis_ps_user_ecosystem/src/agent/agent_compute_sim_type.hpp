#pragma once

#include <sc-memory/sc_agent.hpp>

// Реализует eq:sim_type (concepts/capabilities.scs, definition_task_type_similarity):
//   sim_T(τ_σ, T_s) = max_{τ_s ∈ T_s}
//       2·depth(lcs(τ_σ, τ_s)) / (depth(τ_σ) + depth(τ_s)),
// где depth(concept_task_type) = 1 (локальный корень таксономии, В-1).
//
// Аргументы action_compute_sim_type (арность 3):
//   1) taskOrSubtask -- класс типа задачи τ_σ либо экземпляр подзадачи σ;
//   2) systemOrProfile -- участник s (профиль через nrel_has_capability_profile)
//      либо сам профиль Cap(s); T_s читается по nrel_applies_to;
//   3) resultLevel -- узел, к которому прикрепляется float-ссылка с sim_T ∈ [0, 1].
//
// Вычисляет только sim_T: полная match(σ, s | C) не вычисляется и
// concept_match_assessment не создаётся. Пустое T_s или тип вне таксономии
// concept_task_type завершают действие ошибкой (FinishWithError).
class AgentComputeSimType : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
