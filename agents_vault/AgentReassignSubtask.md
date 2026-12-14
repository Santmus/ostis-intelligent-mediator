---
type: agent
status: implemented
commission: "[[Reassign Subtask Commission 14.12.2026]]"
---

# AgentReassignSubtask

Реализует вычислимую часть `rule_reassign_on_executor_failure`
(`rules/rules_coalition_reconfiguration.scs`, шаг 2.5 жадной процедуры
гл. 2): резервное переназначение подзадачи при отказе исполнителя без
изменения структуры плана.

**Действие:** `action_reassign_subtask`
(`rules/rules_coalition_reconfiguration.scs`), платформенное объявление
`sc_agent_of_reassign_subtask` (`concepts/sc_agent_realizations.scs`).

**Аргументы:** 1) request; 2) subtask; 3) failed_system; 4) context;
5) threshold θ; 6) assignment_time; 7) result_level.

**Гейты правила:** текущее состояние запроса ∈ WorkingState (проверяется
и прямая принадлежность, и принадлежность класса через
`nrel_subdividing` из `concept_working_state`), b_rem > 0; failed_system
назначен на подзадачу; контекст полон.

**Создаёт:** `concept_reassignment_event` с `reassigns(ev, σ)`; новое
`assigned_to(σ, s')` для s' ∈ S_(σ,C) ∖ {s} с максимальным match
(все четыре конъюнкта assignable — общие предикаты в
`src/agent/allocation_predicates.hpp`); акт `concept_process_allocation`
с провенансом; статус `subtask_status(σ, reassigned)`.
Прежняя дуга назначения на отказавшего остаётся как история отказа.

**Не делает (по решению комиссии):** не списывает b_rem и не создаёт
переход x_exec → x_assign — это выполняет `AgentRecordStateTransition`
(§5.20), единственный писатель бюджета; событие FailureEvent
принимается установленным вызывающей стороной.

**Тесты:** `tests/test_agent_reassign_subtask.cpp` (7 тестов, включая
сквозную композицию с `AgentRecordStateTransition`: b_rem 2 → 1).
Аудит: AGENTS_AUDIT.md §5.25.
