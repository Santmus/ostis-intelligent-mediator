---
type: agent
status: implemented
commission: "[[Integration Tail Commission 13.12.2026]]"
---

# AgentAggregateResults

Реализует вычислимую часть `rule_aggregate_results`
(`rules/rules_integration.scs`): строит кандидат итогового результата —
`concept_integrated_result` — из группы частичных результатов.

**Действие:** `action_aggregate_results` (декларировано в
`rules/rules_integration.scs`, `sc_agent_of_aggregate_results` в
`concepts/sc_agent_realizations.scs`).

**Аргументы:** 1) группа частичных результатов; 2) стратегия агрегации
S (гейт: классификация `concept_decision_aggregation_strategy`);
3) контекст; 4) result_level для булева индикатора.

**Создаёт:** `concept_integrated_result(ir)`; для каждого члена группы —
`integrated_in(r_i, ir)`, `aggregates(ir, r_i)`, `derived_from(ir, r_i)`;
`generated_in_context(ir, C)`; провенансный след
(`has_provenance` + `recorded_by_sc_agent = agent_result_integrator`).

**Не делает (по решению комиссии):** не выбирает стратегию — выбор
«с учётом trust(s, τ_σ | C_h(s)) и контекста» формулой не задан и
принимается установленным вызывающей стороной (паттерн §5.9/§5.10/§5.17);
семантику стратегий не исполняет (для trust_weighted — §5.2);
конфликтность входов не проверяет (контур `rule_detect_conflict` /
`rule_resolve_by_*`).

**Тесты:** `tests/test_agent_aggregate_results.cpp` (4 теста).
Аудит: AGENTS_AUDIT.md §5.23.
