---
type: agent
tags: [agent, sc-agent, similarity, wu-palmer, taxonomy, allocation]
action_class: action_compute_sim_type
version: (current commit of ostis_ps_user_ecosystem)
status: implemented, covered by tests
---

# AgentComputeSimType

← [[Agent Index]] · реализует `eq:sim_type` (нормированная мера Ву—Палмера) ·
спроектирован комиссией из пяти позиций, протокол и ратификация В-1/В-2 —
[[AgentComputeSimType Commission]] (13.12.2026)

> [!note] Только `sim_T` — не полная `match`
> Агент вычисляет одно слагаемое `match(σ,s|C)`, формализованное дословно.
> Полная взвешенная сумма не вычисляется, и `concept_match_assessment`
> не создаётся: четыре других слагаемых (`sim_I`, `sim_O`, `ctx_compat`,
> `qos_score`) остаются свободными функциями модели.

## Identification

| Field | Value |
|---|---|
| Action class (sc-IRI) | `action_compute_sim_type` |
| SC-node class type | `ScType::NodeConstClass` (`sc_node_class`) |
| C++ class | `AgentComputeSimType : public ScActionInitiatedAgent` |
| Files | `src/agent/agent_compute_sim_type.{hpp,cpp}`, `src/common/taxonomy_utils.hpp`, `src/keynodes/similarity_keynodes.hpp` |
| Role | Operationalizes `definition_task_type_similarity` (`concepts/capabilities.scs`), `eq:sim_type` главы 2 и `eq:simt` статьи OSTIS-2026 |
| KB declaration | `concepts/capabilities.scs`; OSTIS `abstract_sc_agent` declaration in `concepts/sc_agent_realizations.scs` (29th agent) |
| Module | `TrustModule` |

## Purpose

**Problem.** Мера Ву—Палмера была полностью формализована в главе 2 и
принятой статье, но в KB и C++ отсутствовала — `AgentAllocateSubtasks`
принимал `match` как данность от вызывающей стороны, а `sim_T` нельзя было
воспроизвести вычислением по графу.

**Goal.** По типу подзадачи (или самой подзадаче) и профилю участника
вычислить `sim_T(τ_σ, T_s) = max_{τ_s ∈ T_s} 2·depth(lcs(τ_σ, τ_s)) / (depth(τ_σ) + depth(τ_s))`
по транзитивному замыканию `nrel_inclusion`, с локальным корнем
`concept_task_type` (`depth = 1`, ратификация В-1).

## Arguments (arity 3)

| # | Argument | Why it is an argument |
|---|---|---|
| 1 | `taskOrSubtask` — `τ_σ` или `σ` | `sim_T` нужна и при распределении подзадач, и при выборе шаблона декомпозиции (`rule_apply_decomposition_pattern`); для экземпляра подзадачи типы ищутся среди её классов внутри `concept_task_type` |
| 2 | `systemOrProfile` — `s` или `Cap(s)` | профиль участника (`nrel_has_capability_profile`) либо сам профиль; множество `T_s` читается по `nrel_applies_to` |
| 3 | `resultLevel` | узел, к которому прикрепляется float-ссылка с результатом |

## Output

Float-ссылка внутри `resultLevel`, значение в `[0, 1]`, а также
`action.FormResult(taskOrSubtask, systemOrProfile, valueLink)`.

## Behavior

1. Проверяет существование трёх аргументов.
2. Разрешает типы `τ_σ` через `ResolveTaskTypes`: если аргумент сам лежит в
   таксономии `concept_task_type`, используется он; иначе перебираются
   классы экземпляра подзадачи, достижимые из `concept_task_type` по
   `nrel_inclusion`.
3. Находит профиль участника и собирает `T_s` по `nrel_applies_to`.
4. Для каждой пары `(τ_σ, τ_s)` выполняет `CollectTaxonomyDepths` (BFS
   вверх по `nrel_inclusion` с защитой от циклов; глубина узла равна
   `dist(τ, root) − dist(τ, node) + 1`, то есть кратчайший путь до корня).
   Общий предок выбирается по максимуму `min(depth_σ, depth_s)` — на дереве
   это стандартный `lcs`, а на DAG гарантирует `sim_T ≤ 1`.
5. Берёт максимум по всем парам `T_s` и записывает float-ссылку.

## Limitations

- Не вычисляет `match` и не изменяет `AgentAllocateSubtasks`.
- Не изменяет таксономию `concept_task_type`: предложение иерархии для
  11 листовых типов готовится отдельно (В-2).
- При пустом `T_s`, отсутствии профиля или типе вне таксономии завершает
  действие `FinishWithError`, не подменяя неизвестность числом `0.0`.

## Tests

`tests/test_agent_compute_sim_type.cpp` — 11 тестов: тождественный тип
(`1.0`), экземпляр подзадачи, разные листья (`0.5`), родитель–потомок
(`0.8`), максимум по нескольким компетенциям, прямой профиль, ромбовидное
наследование, цикл в `nrel_inclusion`, пустой `T_s`, нетипизированная
подзадача, неверная арность. Дополнительно проходят `LoadRealKbTest` и
`KbFormulaDriftGuard`.
