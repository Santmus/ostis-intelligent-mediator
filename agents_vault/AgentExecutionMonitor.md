---
type: agent
status: implemented
commission: "[[Execution Monitor Commission 14.12.2026]]"
---

# AgentExecutionMonitor

Оценивает сторожа восстановления и порождает типизированное событие
перехода для `AgentRecordStateTransition` — реализует контур
LifecycleMonitoring (статья, Table tab:agents: events → control
signals).

**Действие:** `action_monitor_request_resources` и правило
`rule_monitor_request_resources` (`rules/rules_coalition_reconfiguration.scs`),
платформенное объявление `sc_agent_of_execution_monitor`
(`concepts/sc_agent_realizations.scs`).

**Аргументы:** 1) request; 2) deadline; 3) now; 4) result_level.
Временные метки — обе числовые (эпоха) или обе текстовые ISO-8601 UTC
(`YYYY-MM-DDTHH:MM:SSZ`); смешанный формат или невалидная метка —
ошибка действия (число проверяется по всей строке: `std::stof` без
проверки хвоста иначе парсил бы дату как год).

**Приоритет решений:**
1. `now > deadline` → `concept_event_timeout` (независимо от Φ и
   остатков b_q/d_max, rule_refuse_on_timeout);
2. иначе в WorkingState при `b_rem = 0 ∧ d_rem = 0` →
   `concept_event_depth_exhausted` (такт 5 `scenario_lifecycle_recovery`);
3. иначе в WorkingState при `b_rem = 0 ∧ d_rem > 0` →
   `concept_event_budget_exhausted`;
4. иначе событие не порождается (индикатор 0.0).

**Не делает:** не связывает событие через `nrel_caused_by_event` (его
домен — только `concept_state_transition → concept_transition_event`),
не выполняет переход состояния и не строит структурированный отказ —
это оркестратор через `AgentRecordStateTransition` (и пункт А8).

**Тесты:** `tests/test_agent_execution_monitor.cpp` (8 тестов,
включая сквозной сценарий Monitor → RecordStateTransition с расходом
`d_rem`). Аудит: AGENTS_AUDIT.md §5.27.
