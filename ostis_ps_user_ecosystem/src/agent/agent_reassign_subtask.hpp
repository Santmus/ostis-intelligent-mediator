#pragma once

#include <sc-memory/sc_agent.hpp>

// Реализует вычислимую часть rule_reassign_on_executor_failure
// (rules/rules_coalition_reconfiguration.scs, шаг 2.5 жадной процедуры
// гл. 2): при отказе исполнителя s выбирает резервного s' ∈ S_(σ,C) ∖ {s}
// по всем четырём конъюнктам assignable с максимальным match, создаёт
// concept_reassignment_event с reassigns(ev_r, σ), реифицирует новое
// назначение актом concept_process_allocation и устанавливает
// subtask_status(σ, reassigned).
//
// Аргументы action_reassign_subtask:
//   1) request -- запрос, в состоянии которого учитывается b_rem;
//   2) subtask -- переназначаемая подзадача (назначенная на s);
//   3) failed_system -- отказавший исполнитель (исключается из S_(σ,C));
//   4) context -- контекст распределения;
//   5) threshold -- семантический порог θ;
//   6) assignment_time -- время нового назначения;
//   7) result_level -- узел для булева индикатора.
//
// Предусловия правила-гейты: текущее состояние запроса ∈ WorkingState
// и b_rem > 0. Само событие FailureEvent принимается установленным
// вызывающей стороной. Расход b_rem, переход x_exec → x_assign и аудит
// перехода выполняет AgentRecordStateTransition (§5.20) -- единственный
// писатель бюджета (см. Reassign Subtask Commission, 14.12.2026).
// Пустое резервное множество или исчерпанный бюджет -- индикатор 0.0,
// без создания события и без смены статуса.
class AgentReassignSubtask : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
