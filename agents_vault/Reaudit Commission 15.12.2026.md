# Комиссия: повторная сверка 34 sc-агентов (корректность, правдоподобность, правильность)

**Дата:** 15.12.2026
**Повод:** запрос автора «перепроверь агенты еще раз на корректность,
правдоподобность и правильность» после реализации хвоста интеграции,
переназначения, эскалации и мониторинга.
**Регламент:** пять позиций с правом вето (формализатор, онтолог,
архитектор агентного слоя, верификатор, методолог). Эталон —
статья OSTIS-2026 (`kazachenka_OntolMoUIwCoISiIE.tex`), гл. 2
(`part2.tex`) и KB (`ostis_kb_user_ecosystem`). Базовый прогон до
правок: 186/186 тестов CTest, страж дрейфа формул OK (2893 sc-ссылки).

## 1. Охват

Прочитаны все 34 C++ sc-агента (`src/agent/*.cpp`), общие заголовки
`allocation_predicates.hpp`, `common/relation_io.hpp`,
`common/float_link_io.hpp`, `common/taxonomy_utils.hpp`, а также
связанные правила KB (`rules_integration.scs`,
`rules_coalition_reconfiguration.scs`, `rules_cooperation.scs`,
`rules_decomposition.scs`, `rules_allocation.scs`) и автомат состояний
(`concepts/mediation_lifecycle.scs`, `concepts/tasks.scs`,
`concepts/interactions.scs`, `concepts/users.scs`).

Подтверждено без замечаний: формулы Ву—Палмера (`AgentComputeSimType`),
EMA с общим η ∈ (0,1) и веса 1/4 (`AgentAggregateTrust`),
лексикографические ресурсы и единственный писатель `b_rem`/`d_rem`
(`AgentRecordStateTransition`), приоритет тайм-аута
(`AgentExecutionMonitor`), сохранение `unresolved` при эскалации
(`AgentEscalateToHuman`), структурная реификация объяснений, PROV-O,
кардинальностей и нарушений целостности.

## 2. Подтверждённые дефекты (механические исправления комиссии)

### Д1. Нестрогий разбор числовых sc-ссылок (`common/float_link_io.hpp`)
`ReadFloatLinkContent` вызывает `std::stof(content)` без проверки
полного потребления строки и `std::isfinite`. Последствия:
- строка `"2026-12-14..."` парсится как число `2026.0` (та же ловушка,
  которую уже закрыли локально в `AgentExecutionMonitor`);
- `"nan"` проходит проверку в EMA-агентах (`currentT` становится NaN,
  NaN отравляет все последующие обновления) и в `AgentAggregateTrust`;
- мусор вида `"0.5abc"` молча принимается за `0.5`.
**Решение:** требовать полного потребления строки (кроме хвостовых
пробельных символов) и конечности значения (`std::isfinite`).
Для валидных чисел, включая `std::to_string`, поведение не меняется.

### Д2. Валидация границ в `AgentValidateCardinalityConstraint`
`minCountValue` округляется через `std::lround` без проверки
конечности, целочисленности и неотрицательности (NaN/Inf → UB).
Если `maxCountAddr` содержит нечисловой мусор, `hasMax` молча
становится `false` и верхняя граница отключается.
**Решение:** `min` — конечное целое ≥ 0; `max` — либо пустая ссылка
(без содержимого → верхней границы нет, как в существующих тестах),
либо конечное целое ≥ `min`; нечисловое содержимое `max` — ошибка
действия (`FinishWithError`).

### Д3. `AgentReassignOnResourceExhaustion` воскрешает завершённые подзадачи
Агент переводит в `reassigned` все подзадачи с дугой `assigned_to(σ, s)`,
включая уже `completed`, `failed`, `cancelled`. По статье (§3.8)
`n_pend(x)` считает подзадачи НЕ в терминальном статусе; перевод
`completed → reassigned` увеличивает `n_pend` без расхода `d_max`,
нарушая правдоподобие и монотонность третьего компонента Φ(x).
**Решение:** пропускать подзадачи в терминальных статусах
(`completed`, `failed`, `cancelled`); переназначать только активные.

### Д4. `AgentResolveByTrustWeighted` не снимает `nrel_has_unresolved_conflict`
После перевода конфликта в `concept_conflict_status_resolved` дуга
`ir -[nrel_has_unresolved_conflict]-> c` остаётся в графе и навсегда
блокирует `AgentValidateIntegration` и `AgentPublishResult`, хотя
статья (§3.4, eq:integrated) прямо допускает публикацию при наличии
разрешённого конфликта (он сохраняется в провенансе через `conflicts_with`,
`resolved_by` и акт разрешения).
**Решение:** при разрешении конфликта удалять устаревшие дуги
`nrel_has_unresolved_conflict` на этот конфликт. Сам конфликт и акт
разрешения в графе сохраняются.

### Д5. `AgentPublishResult` отклоняет пользователей-подклассов из реальной KB
Проверка `CheckConnector(concept_user, user)` требует прямой классификации.
В реальных сценариях KB (`scenario_medical_diagnostics.scs`,
`scenario_financial_decision_support.scs`) пользователи типизированы
только как `concept_domain_expert`, который входит в `concept_user`
через `nrel_subdividing` / `nrel_inclusion` (`concepts/users.scs:56-79`).
Публикация эксперту или конечному пользователю без прямой дуги
`concept_user` отклонялась бы.
**Решение:** проверять принадлежность `concept_user` с учётом
подклассов (`nrel_subdividing` и `nrel_inclusion`), как это уже сделано
для `WorkingState` и `concept_domain_expert` в `AgentEscalateToHuman`.

## 3. Вопросы, вынесенные на ратификацию автора (меняют онтологию или семантику)

### В1. Тип конфликта в `AgentResolveByTrustWeighted`
Статья (§3.7) и `rule_resolve_by_trust_weighted` разрешают взвешенное
по доверию голосование только для конфликта предпочтений; фактический
конфликт требует верификации, уточнения, эскалации или отказа
`Unresolved_Conflict`. Сейчас агент голосует по любому узлу, включая
`concept_logical_contradiction`. В KB нет классов/отображения
factual vs preference на 6 существующих подклассов `concept_result_conflict`.

### В2. Жизненный цикл подзадачи после переназначения
`AgentReassignSubtask` ставит `subtask_status = reassigned`, но
`AgentDispatchReadySubtask` выдаёт только `proposed`, а
`AgentRegisterPartialResult` принимает результат только в `in_progress`.
Кроме того, прежняя дуга `assigned_to` на отказавшего сохраняется как
история, поэтому `AllAssigneesReported` ждёт результата и от отказавшего.

### В3. Сброс `N_ph` после ресурсного перехода
`AgentRecordStateTransition` уменьшает `N_ph` на фазовых переходах,
но не сбрасывает его после расхода `b_rem` или `d_rem`, хотя статья
ограничивает серию *подряд идущих* фазовых переходов.

## 4. Ратификация автора (15.12.2026)

Автор ратифицировал рекомендованные варианты по всем трём пунктам:
- **В1:** введены `concept_factual_conflict` (`concept_semantic_inconsistency`,
  `concept_logical_contradiction`, `concept_constraint_violation_conflict`,
  `concept_provenance_conflict`) и `concept_preference_conflict`
  (`concept_value_conflict`, `concept_interpretive_divergence`) в
  `concepts/interactions.scs`. `AgentResolveByTrustWeighted` принимает
  только `concept_preference_conflict`; фактический или
  неклассифицированный конфликт завершается ошибкой действия.
- **В2:** `AgentReassignSubtask` при выборе резерва удаляет активную дугу
  `nrel_assigned_to` на отказавшего исполнителя (история отказа остаётся
  в прежнем `concept_process_allocation` и `concept_reassignment_event`),
  а `AgentDispatchReadySubtask` выдаёт подзадачи в статусах `proposed`
  и `reassigned` (переводя в `in_progress`).
- **В3:** `AgentRecordStateTransition` после расхода `b_rem` или `d_rem`
  восстанавливает `N_ph` до исходного лимита начального состояния
  текущего цикла запроса (находится обратным обходом ролей
  `rrel_to_state` / `rrel_from_state` по `concept_state_transition`).

## 5. Реализация и верификация

Исправлены Д1–Д5 и реализованы В1–В3. Общий предикат
`trust_utils::IsClassMember` (`src/common/relation_io.hpp`) проверяет
принадлежность классу нисходящим обходом от корневого класса по
`nrel_inclusion`/`nrel_subdividing` — исходящий итератор в sc-machine
0.10.5 надёжен, тогда как входящий (`sc_iterator5_a_a_f_a_f`) на
классовых узлах теряет дуги таксономии. В `AgentResolveByTrustWeighted`
также удаляются устаревшие дуги `nrel_has_unresolved_conflict` на
разрешённый конфликт (Д4).

Проверки: 196/196 тестов CTest (включая `LoadRealKbTest` на изолированной
копии реальной KB), `sc-builder --clear` чист по всем 97 файлам KB,
страж дрейфа формул OK (2899 sc-ссылок), self-test 8/8, продакшен
`repo/` не изменён.
