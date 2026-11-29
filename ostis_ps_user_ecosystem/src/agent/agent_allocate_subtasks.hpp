#pragma once

#include <sc-memory/sc_agent.hpp>

// Реализует rule_assignment_admissibility и шаг 2.3 распределения:
//   assignable(σ,s,C) = 1 ⟺ match(σ,s|C) ≥ θ ∧ valid(C,L_s) = 1
//     ∧ permit(view(C,s),s,C) = 1 ∧ available(s,C) = 1.
// Из допустимых уникальных участников выбираются k(σ) с наибольшим match.
//
// Контракт проверки:
//  - C содержит все пять обязательных rrel_*_context;
//  - concept_match_assessment связан с σ, s и тем же C через rrel_context;
//  - s имеет профиль возможностей, а каждое его ресурсное ограничение
//    связано с C через nrel_satisfied_in_context;
//  - concept_semantic_contract связывает σ, s и view(C,s); его политика
//    разрешает s и принадлежит активной записи реестра;
//  - k(σ) -- конечное целое число не меньше 1.
// Неизвестные или некорректные условия не считаются выполненными.
//
// Аргументы action_allocate_subtasks:
//   1) subtask; 2) thresholdLink; 3) multiplicityLink; 4) context;
//   5) assignmentTime; 6) resultLevel.
//
// Индикатор равен 1.0 только если допустимых участников достаточно.
// Для каждого выбранного участника создаются nrel_assigned_to, акт
// concept_process_allocation со всеми доступными ролями, связь
// nrel_assignment_uses_contract и отдельная concept_provenance_record.
// Само значение match не вычисляется; повторная декомпозиция,
// переназначение и связывающие ограничения остаются вне этого действия.
class AgentAllocateSubtasks : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
