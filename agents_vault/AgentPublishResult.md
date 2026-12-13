---
type: agent
status: implemented
commission: "[[Integration Tail Commission 13.12.2026]]"
---

# AgentPublishResult

Операционализирует `constraint_integrated_result`
(`axioms/axioms_constraints.scs`): допускает представление итогового
результата пользователю только из допустимого состояния и фиксирует
факт доставки.

**Действие:** `action_publish_result` + правило `rule_publish_result`
(оба — `rules/rules_integration.scs`), `sc_agent_of_publish_result` в
`concepts/sc_agent_realizations.scs`.

**Аргументы:** 1) integrated_result (гейт: `concept_integrated_result`);
2) user (гейт: `concept_user`); 3) result_level для булева индикатора.

**Условие допуска (constraint_integrated_result):**
`verified(ir) = passed` (пишет `AgentValidateIntegration`, §5.7) ∧
`explained_by` ∃ ∧ ¬`has_unresolved_conflict`. При допуске —
`delivered_to(ir, user)` через `SetFunctionalRelationTarget`
(отношение функционально, повторная публикация сменит цель).

**Не делает (по решению комиссии):** не перепроверяет подписи вместо
доверия записанному предикату nrel_verified (единственный писатель —
валидатор; повторная проверка = дублирование §5.7); при блокировке не
создаёт нарушение целостности (штатный исход T7) и не эскалирует —
возврат управления оркестратору (§7.1); отдельной провенансной записи
на доставку не создаёт — проверяемые входы сами несут следы.

**Тесты:** `tests/test_agent_publish_result.cpp` (8 тестов, включая
сквозную композицию с `AgentValidateIntegration`).
Аудит: AGENTS_AUDIT.md §5.24.
