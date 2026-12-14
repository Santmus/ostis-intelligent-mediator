---
type: agent
status: implemented
commission: "[[Replan and Escalation Commission 14.12.2026]]"
---

# AgentEscalateToHuman

Оформляет стратегию эскалации из `definition_conflict_resolution_act`
(`concepts/interactions.scs`), `definition_route_escalation`
(`concepts/tasks.scs`) и `affirmation_conflict_type_resolution`:
передаёт решение по конфликту человеку (пользователю или эксперту),
не объявляя конфликт разрешённым до ответа.

**Действие:** `action_escalate_to_human` и правило
`rule_escalate_to_human` (`rules/rules_integration.scs`), платформенное
объявление `sc_agent_of_escalate_to_human`
(`concepts/sc_agent_realizations.scs`).

**Аргументы:** 1) conflict (`concept_result_conflict`); 2) responder
(`concept_user`, включая подклассы через `nrel_inclusion`, например
`concept_domain_expert`); 3) explanation (обязательное основание
эскалации); 4) timestamp; 5) result_level.

**Создаёт:** `concept_conflict_resolution_act` +
`concept_resolution_by_escalation`; `resolved_by(conflict, act)`;
роли `rrel_responder`, `rrel_payload` (объяснение), `rrel_timestamp`;
`concept_audit_record` через `nrel_recorded_in`; провенансную запись
акта (домен `nrel_has_provenance` прямо включает
`concept_conflict_resolution_act`).

**Не делает (ключевое решение комиссии):** НЕ переводит конфликт в
`resolved` — устанавливает `conflict_status = unresolved`. Иначе после
передачи человеку открылась бы публикация результата с неразрешённым
фактическим противоречием, нарушая eq:integrated и инвариант §9.
Переход в `x_clar` и структурированный отказ `Unresolved_Conflict`
при неразрешимости выполняет оркестратор (§7.1).

**Тесты:** `tests/test_agent_escalate_to_human.cpp` (6 тестов,
включая сквозной сценарий с `AgentPublishResult`: после эскалации
публикация остаётся заблокированной). Аудит: AGENTS_AUDIT.md §5.26.
