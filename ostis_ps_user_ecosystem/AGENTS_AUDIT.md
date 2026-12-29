# Аудит SC-агентов интеллектуального посредника

Дата первого аудита: 28 августа 2026 г.  
Дата переструктурирования: 01 сентября 2026 г. — документ реорганизован по
статусу (сделано / сделано частично / осталось сделать), а не по
хронологии находок, чтобы не смешивать констатацию проблемы с её решением
в одном потоке текста.  
Дата предыдущей редакции: 01 сентября 2026 г. — добавлен `AgentBuildExplanation`
(§5.6) и `AgentValidateIntegration` (§5.7), второй и третий агенты из
таблицы §7.5 «Отсутствующие агенты», перенесённые в реализованные
(частично); `AgentValidateIntegration` закрывает часть заявленной области
`AgentVerifyResult` (explanation + conflicts), опираясь на данные, которые
теперь реально создаёт `AgentBuildExplanation`. Добавлен также
`AgentValidateProvenanceChain` (§5.8) — закрывает `rule_verify_transitive_closure`/
`rule_validate_provenance_chain` (транзитивная достижимость запроса по
`nrel_derived_from`), седьмое из семи правил `rules_integrity_validation.scs`
(файл теперь покрыт полностью). Добавлены также `AgentExcludeFromCoalition`
(§5.9) и `AgentReassignOnResourceExhaustion` (§5.10) — механическая часть
`rule_on_system_failure`/`rule_on_resource_exhaustion`
(`rules_coalition_reconfiguration.scs`), первые агенты семейства
`agent_coalition_reconfigurator`.  
Дата предыдущей редакции: 02 сентября 2026 г. — добавлен `AgentCheckAcyclicity`
(§5.11) — закрывает `rule_check_acyclicity` (`rules_decomposition.scs`),
первый агент семейства `agent_task_decomposer`: DFS-проверка ацикличности
над `nrel_subtask_depends_on`, ограниченная T(q) = decomposed_into(q, ·).
Добавлен также `AgentValidateRightToExplanation` (§5.12) — закрывает
`rule_right_to_explanation` (`rules_security_privacy.scs`), второй агент
файла F_rule_sec наряду с `AgentDetectAnomalousRequestRate`: условный
гейт delivered_to ∧ request_type ⇒ explained_by, переиспользующий уже
существующий класс `concept_property_right_to_explanation` для узла
нарушения вместо объявления нового подкласса. Добавлен также
`AgentEvaluateProgressiveDisclosure` (§5.13) — закрывает
`rule_progressive_disclosure` (`rules_user_adaptation.scs`), первый
агент файла F_rule_adapt: двухпороговое решение по глубине
provenance-цепочки (`nrel_derived_from`) и количеству частичных
результатов. При этом обнаружено, что соседнее правило
`rule_choose_modality`, ранее помеченное READY в
`agents_vault/Implementation Backlog.md`, таковым не является — ни одно
из двух условий ветвления не имеет типизированного представления в
онтологии; оценка готовности в Implementation Backlog.md исправлена.
Затем правило доведено до конца: добавлен `AgentChooseModality` (§5.14) —
закрывает `rule_choose_modality`, второй агент F_rule_adapt наряду с
`AgentEvaluateProgressiveDisclosure`. Потребовалось точечное расширение
онтологии двумя узкими подклассами (`concept_visual_perception_constraint`,
`concept_preference_visual_modality`), формализующими ровно то, что уже
называла проза правила, без изобретения новой семантики.
`rules_user_adaptation.scs` теперь 2 из 6 правил. Добавлены также
`AgentRecordProvEntity` (§5.15) и `AgentRecordProvActivity` (§5.16) —
закрывают `rule_auto_record_prov_entity`/`rule_auto_record_prov_activity`
(`rules_provenance_completion.scs`): заполнение PROV-O триады
(`concept_prov_entity`/`_activity`/`_agent`, `concepts/provenance.scs`),
полностью типизированной, но не заполнявшейся ни одним агентом. В
отличие от `rule_choose_modality`, оба правила действительно были READY
— вся нужная типизация уже существовала. Тем самым снят частный блокер
`rule_link_explanation_to_provenance` (нужен был типизированный
`concept_prov_activity`/`concept_prov_agent` — теперь есть чем их
создавать), само правило по-прежнему не реализовано.
`rules_provenance_completion.scs` теперь 4 из 6 правил. Добавлен также
`AgentHandleNoAdmissibleAssignment` (§5.17) — закрывает
`rule_handle_no_admissible_assignment` (`rules_allocation.scs`), первый
агент семейства `agent_task_allocator` и, по итогам этого обзора,
последнее оставшееся действительно READY и нереализованное правило во
всём `agents_vault/Implementation Backlog.md` — всё, что осталось,
теперь PARTIAL (упирается в неопределённую формулу/таблицу) либо NO
(LLM-задача).  
Далее проведён отдельный проход — онтологическое проектирование
PARTIAL-правил: среди правил, блокированных не открытой формулой, а
узким, называемым пробелом типизации (тот же класс, что у
`rule_choose_modality`), найдено одно подходящее —
`rule_context_aware_layout`. Добавлен `AgentEvaluateContextAwareLayout`
(§5.18) — закрывает гейт (условие «night-shift» ИЛИ «low-light»,
формализовано двумя новыми подклассами `concept_user_situation_context`);
консеквент правила частично остаётся неквантифицированным («снизить
количество элементов» — тот же класс блокировки, что у `cognitive_load(u)`),
поэтому закрыта только механическая часть детектирования, а не весь
консеквент. `rules_user_adaptation.scs` теперь 3 из 6 правил.  
Дата этой редакции: 03 сентября 2026 г. — добавлен
`AgentLinkExplanationToProvenance` (§5.19) — закрывает
`rule_link_explanation_to_provenance` (`rules_provenance_completion.scs`),
последний блокер которого (нетипизированные PROV-O узлы для акта
объяснения) сняли `AgentRecordProvEntity`/`AgentRecordProvActivity`
(§5.15/§5.16) днём ранее. В отличие от всех правил, закрытых в этом
проходе ранее, новой онтологии не потребовалось вовсе — только монтаж
уже существующих отношений (`nrel_prov_was_derived_from`/
`nrel_prov_used`/`nrel_prov_was_attributed_to`) на уже существующие
роли (`rrel_uses_results`/`rrel_applies_rules` с
`explanation_construction_act`, §5.6). `rules_provenance_completion.scs`
теперь 5 из 6 правил — остался только `rule_fill_missing_provenance`
(эвристика без алгоритма в тексте).  
Дата этой редакции (продолжение): 03 сентября 2026 г. — закрыт §7.7,
пункт 1: `tests/test_load_real_kb.cpp` грузит реальную KB
(изолированную build-копию, не продакшен `repo/`) и проверяет, что ни
один keynode проекта не был молча досоздан вместо резолва — см. §7.7 для
разбора, почему прямая проверка `IsElement(...)` для этого не подходит
(`ScKeynode` резолвит по схеме find-OR-CREATE) и как это обойдено
сравнением общего счётчика элементов KB против отдельно собираемого
`tools/kb_baseline_counter.cpp`. Единственный из десяти пунктов §7.7, не
зависящий от отсутствующего агента-оркестратора жизненного цикла (§7.1).  
Дата этой редакции (продолжение): 03 сентября 2026 г. — по итогам
сравнительного изучения `ostis-web-platform`/`ims.ostis.kb` добавлен §4.4:
все 26 агентов формально объявлены по каноническому паттерну OSTIS
(`abstract_sc_agent`/`platform_dependent_abstract_sc_agent`,
`concepts/sc_agent_realizations.scs`) — до этого ни один из них не был
виден платформенным механизмам поиска агентов по онтологии, только через
C++-подписку `ScActionInitiatedAgent`.  
Дата этой редакции (продолжение): 03 сентября 2026 г. — сквозная
механическая проверка онтологии (все `nrel_*`/`rrel_*` объявлены как
отношения; все 94 секции `main.scs` имеют содержимое; все
`concept_*`/`rule_*`/`affirmation_*`/`definition_*`/`axiom_*` объявлены
хотя бы одной из двух форм — subject-старт или target лейбловой дуги)
нашла 4 реальные проблемы: два висячих класса
(`concept_aggregation_rule` в `scenario_explanation_construction.scs`,
не объявлен нигде — заменён на `concept_sc_rule`, базовый класс всех
остальных правил; `concept_trust_for_task` в `example_trust.scs`,
избыточное и ошибочное дополнительное типирование `trust_level_energy`,
который уже корректно типизирован `concept_trust_level` — удалено) и
два неподключённых «осиротевших» блока-черновика
(`section_assignment_example` в `scenario_medical_diagnostics.scs` —
дублировал назначение `subtask_image_segmentation`, но другому
исполнителю (`intelligent_system_image_analyzer`), который даже не
входит в `community_medical_diagnostic`, то есть прямо противоречил
основному сценарию; `section_explanation_example` в
`scenario_explanation_construction.scs` — дублировал
«реифицированный акт построения объяснения» под другими именами
(`explanation_77` вместо `explanation_act_001`)). Оба блока не были
нигде подключены (ни в декомпозиции `main.scs`, ни как
`rrel_key_sc_element` чего-либо), все их идентификаторы больше нигде в
KB не встречались — удалены целиком.  
Дата этой редакции (продолжение): 03 сентября 2026 г. — по итогам
обсуждения дальнейшего плана работы (синтез архитектуры в формате
«заседания комиссии»: оркестрация жизненного цикла, мост к внешним ИС,
сервис онтологического перевода) выбрана и реализована Фаза 1 §7.1:
добавлен `AgentRecordStateTransition` (§5.20) — механический учёт
перехода состояния запроса для уже покрытого агентами участка
конвейера (`x_exec`/`x_aggregate`/`x_verify`, ребро переназначения
`x_exec → x_assign`), проверяющий граф допустимости
`nrel_transitions_to` и ресурсное ограничение `b_rem`
(`constraint_separate_resource_decrease`) и строящий полный пакет
провенанса перехода (`constraint_transition_provenance`). Впервые в
проекте действие операционализирует не `rule_*`-текст, а напрямую
`constraint_*`/`affirmation_*` из `axioms/axioms_constraints.scs` и
`concepts/mediation_lifecycle.scs` — новый
`rules/rules_mediation_orchestration.scs`. §7.1 остаётся открытым в
основном (выбор перехода, оставшиеся 9 состояний, цикл
перепланирования — Фаза 2, не начата), см. §5.20/§7.1.  
Проверено: `ctest` — 106 из 106 тестов пройдены (было 99 — добавлены
6 юнит-тестов `AgentRecordStateTransition` и один новый сквозной
`TEST_F` в `test_integration_request_pipeline.cpp`), сборка KB через
`sc-builder` — чисто, 34741 элемент (было 34579 до Фазы 1); продакшен
`repo/` не тронут — контрольная сумма директории идентична до и после.

Дата этой редакции: 13 декабря 2026 г. — синхронизация KB с принятой
статьёй OSTIS-2026 и декабрьской редакцией главы 2 диссертации
(`part2.tex` от 10.12.2026, выровненной 13.12.2026). В текстовых
sc-ссылках KB выровнены обозначения `match` (`w_I`, `w_O`, `sim_I`,
`sim_O`, `qos_score`, `trust(s, τ_σ | C_h(s))`), целевая функция
коалиции приведена к средней оценке `(1/k(σ))·Σ match`, как в статье
(`eq:opt`; при фиксированном `k(σ)` жадный выбор top-`k` остаётся
точным), в определении меры Ву—Палмера зафиксировано `depth(root)=1`,
в мере покрытия — `max(|B|,1)`. В `concepts/users.scs` перенесена
наследуемая схема параметров `M_UC` из статьи (12 параметров `M_U`,
5 классов действий `M_UA`, 6 параметров среды `M_E`, 3 параметра
устройства `M_D`) без дублирования уже существующего класса
`concept_user_interaction_event`; в `concepts/mediation_lifecycle.scs`
добавлено соответствие состояний `x_*` и 12 имён состояний статьи.
В коммите `09effa7` (06.12.2026) `AgentRecordStateTransition` расширен
до шести аргументов (`request`, `to_state_class`, `transition_event`,
`plan_version`, `context`, `actor`) и раздельного учёта `b_rem`,
`d_rem`, `n_clar_rem`, `N_ph`; разделы §5.20 и §7.1 описывают состояние
на 14.09.2026 и ждут полной ревизии под Фазу 2. Исправлено ложное
утверждение о полноте актуализации `assign(σ,s)` в §8 (Этап 1).
Фактическое число C++-агентов модуля — 28, тестов `ctest` — 140 (добавлен
страж расхождений формул `scripts/check_kb_formula_drift.py` в двух
регистрациях CTest: проверка всех текстовых sc-ссылок KB против канонических
формул и `part2.tex`, а также `--self-test` на регрессионных паттернах).

Дата этой редакции: 15 декабря 2026 г. — повторная сверка всех 34
C++-агентов на корректность, правдоподобность и правильность
(комиссия `agents_vault/Reaudit Commission 15.12.2026.md`, §5.28).
Механически исправлены: нестрогий разбор чисел в `ReadFloatLinkContent`
(NaN/Inf и мусорный хвост), валидация границ в
`AgentValidateCardinalityConstraint`, воскрешение терминальных подзадач
в `AgentReassignOnResourceExhaustion`, зависание публикации из-за
неснятой дуги `nrel_has_unresolved_conflict` после разрешения конфликта,
отклонение пользователей-подклассов (`concept_domain_expert` и др.) в
`AgentPublishResult`. По ратификации автора: введены классы
`concept_factual_conflict` / `concept_preference_conflict` и гейт типа
конфликта в `AgentResolveByTrustWeighted`; переназначенная подзадача
снимает активное назначение отказавшего и выдаётся из статуса
`reassigned`; `N_ph` после ресурсного перехода сбрасывается к исходному
лимиту цикла. Тестов CTest — 196/196.

## 1. Цель и границы аудита

Проверен проект `ostis_ps_user_ecosystem` на соответствие актуальной концептуальной модели интеллектуального посредника и актуализируемой онтологии `ostis_kb_user_ecosystem`.

Оценивались:

- состав и назначение реализованных SC-агентов;
- соответствие их входов и выходов онтологическим сущностям;
- покрытие жизненного цикла обработки запроса;
- обработка конфликтов, доверия, провенанса, целостности и безопасности;
- качество модульных и интеграционных тестов;
- готовность проекта к непрерывной проверке через CTest.

## 2. Текущее техническое состояние

| Проверка | Результат |
|---|---|
| Сборка `cmake --build build` | Успешно |
| `ctest --test-dir build --output-on-failure` | 196 из 196 тестов пройдены (15.12.2026, включая `AgentComputeSimType`, страж расхождений, сквозной тест 4-уровневой таксономии на реальной KB и регрессионные тесты повторной сверки) |
| Сборка KB (`sc-builder --clear`) | Успешно, без ошибок |

## 3. Состав агентов — сводка

| Агент | Назначение | Статус |
|---|---|---|
| `AgentUpdateTrustReliability` | EMA-обновление `t_rel` | Сделано частично — диапазон `[0,1]` валидируется |
| `AgentUpdateTrustAccuracy` | EMA-обновление `t_acc` | Сделано частично — диапазон `[0,1]` валидируется |
| `AgentUpdateTrustSecurity` | EMA-обновление `t_sec` | Сделано частично — диапазон `[0,1]` валидируется |
| `AgentUpdateTrustTransparency` | EMA-обновление `t_tr` | Сделано частично — диапазон `[0,1]` валидируется |
| `AgentAggregateTrust` | Взвешенная агрегация доверия | Осталось сделать (§7.4) |
| `AgentComputePiMetric` | Расчёт полноты провенанса | Сделано частично (§5.3) |
| `AgentDetectAnomalousRequestRate` | Детектирование аномальной частоты запросов | Сделано частично (§5.5) |
| `AgentResolveByTrustWeighted` | Выбор результата с максимальным доверием | Сделано частично (§5.2) |
| `AgentDispatchReadySubtask` | Перевод готовой подзадачи к исполнению | Осталось сделать (§7.3, блокировка снята §5.21) |
| `AgentRegisterPartialResult` | Регистрация частичного результата | Сделано частично (§5.1) |
| `AgentPropagateToDependent` | Передача результата зависимой подзадаче | Сделано (§4.3) |
| `AgentValidateCardinalityConstraint` | Кардинальная проверка SC-графа | Сделано частично (§5.4) |
| `AgentBuildExplanation` | Реификация акта построения объяснения | Сделано частично (§5.6) |
| `AgentValidateIntegration` | Валидация интегрированного результата (explanation + conflicts) | Сделано частично (§5.7) |
| `AgentValidateProvenanceChain` | Достижимость запроса по цепочке `nrel_derived_from` | Сделано частично (§5.8) |
| `AgentExcludeFromCoalition` | Исключение отказавшей системы из коалиции | Сделано частично (§5.9) |
| `AgentReassignOnResourceExhaustion` | Массовое переназначение подзадач при истощении ресурса | Сделано частично (§5.10) |
| `AgentCheckAcyclicity` | Проверка ацикличности графа зависимостей подзадач | Сделано частично (§5.11) |
| `AgentValidateRightToExplanation` | Гейт-проверка права пользователя на объяснение | Сделано частично (§5.12) |
| `AgentEvaluateProgressiveDisclosure` | Решение о необходимости прогрессивного раскрытия | Сделано частично (§5.13) |
| `AgentChooseModality` | Выбор модальности взаимодействия | Сделано частично (§5.14) |
| `AgentRecordProvEntity` | Регистрация PROV Entity | Сделано частично (§5.15) |
| `AgentRecordProvActivity` | Регистрация PROV Activity | Сделано частично (§5.16) |
| `AgentHandleNoAdmissibleAssignment` | Обработка отсутствия допустимого назначения | Сделано частично (§5.17) |
| `AgentEvaluateContextAwareLayout` | Детектирование условия контекстно-зависимой компоновки | Сделано частично (§5.18) |
| `AgentLinkExplanationToProvenance` | Связывание акта построения объяснения с провенансом | Сделано (§5.19) |
| `AgentRecordStateTransition` | Механический учёт перехода состояния запроса | Сделано частично (§5.20) |
| `AgentAllocateSubtasks` | Допустимость назначения и выбор k(σ) исполнителей | Сделано частично (§5.21) |
| `AgentComputeSimType` | Нормированная мера Ву—Палмера `sim_T` по таксономии | Сделано (§5.22) |

Модуль `TrustModule` для всех агентов один — реорганизация не начата (§7.6).

## 4. Сделано

Пункты, у которых в исходном тексте аудита не осталось ни одного
именованного открытого хвоста.

### 4.1. Диапазон `[0,1]` для метрик доверия (было: п.6.5)

**Проблема была:** все четыре EMA-агента принимали `quality`/`outcome` без
проверки интервала — `1.5` или отрицательное значение нарушало формальное
условие `t_rel,t_acc,t_sec,t_tr ∈ [0,1]`.

**Сделано:** все четыре агента (`AgentUpdateTrustReliability/Accuracy/
Security/Transparency`) отклоняют значение вне `[0,1]` через
`FinishWithError` (`trust_utils::IsUnitInterval`, `common/float_link_io.hpp`)
— выбрано отклонение, а не нормировка, как и рекомендовал аудит (нормировка
маскировала бы ошибку источника данных).

### 4.2. Регистрация тестов в CTest (было: п.9.3)

**Проблема была:** тестовый бинарник `ostis-ps-trust-tests` собирался и
проходил при прямом запуске (38/38), но не был зарегистрирован через
`add_test(...)`/`gtest_discover_tests(...)` — `ctest` не находил ни одного
теста, то есть типовой прогон в CI не проверял ничего.

**Сделано:** в `CMakeLists.txt` добавлены `include(GoogleTest)` и
`gtest_discover_tests(ostis-ps-trust-tests)`. `ctest --test-dir build
--output-on-failure` находит и проходит 41 из 41 теста.

### 4.3. `AgentPropagateToDependent` — семантика передачи результата (было: п.6.10)

**Проблема была:** агент использовал зависимую подзадачу σ' в роли
`rrel_receiver` коммуникативного акта, хотя подзадача не является
участником коммуникации.

**Сделано:** для каждой найденной σ' безусловно устанавливается
`result -[nrel_is_input_for]-> σ'` (`relations/relations_execution.scs`);
коммуникативный акт (`concept_knowledge_exchange_act`, тип
`concept_act_inform`) создаётся дополнительно и только когда у σ' уже есть
`nrel_assigned_to` — его получателем становится назначенный исполнитель, а
не сама σ'. Если исполнитель ещё не назначен, `is_input_for` остаётся
единственной и достаточной связью, как и требовал аудит. Отдельный класс
`DataTransferAct` из предпочтительной схемы аудита не введён — его роль
закрыта уже существующим `concept_knowledge_exchange_act`.

Файлы: `src/agent/agent_propagate_to_dependent.{hpp,cpp}`,
`tests/test_agent_propagate_to_dependent.cpp` (4 теста),
`agents_vault/AgentPropagateToDependent.md`.

### 4.4. Формальное объявление агентов по паттерну OSTIS (было: не упомянуто в исходном аудите — найдено сравнительным изучением `ostis-web-platform`/`ims.ostis.kb` 03.09.2026)

**Проблема была:** ни один из 26 агентов проекта не был объявлен
принятым в OSTIS каноническим способом — узлом `<- abstract_sc_agent`
со связями `nrel_primary_initiation_condition` (условие первичной
активации по событию), `nrel_initiation_condition_and_result`
(шаблоны условия/результата) и `nrel_sc_agent_key_sc_elements`
(ключевые sc-элементы действия), реализация которого помечена
`<- platform_dependent_abstract_sc_agent`. Проверено по 90+ реальным
образцам в `ims.ostis.kb` (в т.ч.
`.../lib_c_agents/{erase_elements,search_of_all_input_arcs}/*.scs` —
готовые C++-реализации, структурно идентичные нашим). Без этого агенты
работали только через C++-подписку `ScActionInitiatedAgent` на
`action_initiated`, минуя онтологический уровень: ни один платформенный
механизм или scp-агент, ищущий `abstract_sc_agent`, не находил ни
одного из наших 26.

**Сделано:** добавлен `concepts/sc_agent_realizations.scs` — для
каждого из 26 агентов узел `sc_agent_of_<name>` с полным набором
обязательных связей (`nrel_sc_agent_key_sc_elements`,
`nrel_primary_initiation_condition`, `nrel_initiation_condition_and_result`,
`nrel_inclusion` → реализация `<- platform_dependent_abstract_sc_agent`
с `nrel_sc_agent_program`, указывающим на реальные `src/agent/*.{hpp,cpp}`).
Аргументы в шаблонах условия/результата привязаны позиционно через
`rrel_1..rrel_N` — ровно так, как `ScAction::SetArgument(size_t idx, ...)`
в реальности резолвит `idx` в `ScKeynodes::GetRrelIndex(idx)` (арность
`N` для каждого агента взята из его `GetArguments<N>()` в исходном коде,
не придумана). `nrel_sc_agent_action_class` сознательно не использована —
проверено по `section_subjdomain_of_sc_agents_content.scs`: в список
`rrel_explored_relation` (канонический/обязательный набор) она не входит,
а во всех реальных `lib_c_agents`-образцах класс действия просто
перечислен в `nrel_sc_agent_key_sc_elements` — этому и следует новый файл.

Это не правка ни одного из 26 агентов и не новая доменная семантика —
только формализация уже существующего поведения на онтологическом
уровне; выбор коллизий с существующими идентификаторами исключён
(проверено `grep` по всей KB перед добавлением). Дополняет, а не
заменяет `concepts/sc_agents.scs`: тот файл описывает 10-12 семейств
агентов на уровне процессов жизненного цикла
(`nrel_implements_process`), этот — 26 конкретных реализаций на уровне
платформенной регистрации.

Проверено: сборка KB через `sc-builder --clear` — чисто (34820
элементов, было 31841); `ctest` — 99 из 99, включая
`LoadRealKbTest.EveryProjectKeynodeResolvesAgainstExistingKbElements`
(§7.7, п.1) — подтверждает отсутствие коллизий с существующими
project keynodes.

Файлы: `ostis_kb_user_ecosystem/concepts/sc_agent_realizations.scs`.

### 4.5. Сквозная проверка ссылочной целостности онтологии (было: не упомянуто в исходном аудите — найдено 03.09.2026)

**Проблема была:** ни разу за время ведения `ostis_kb_user_ecosystem` не
проводилась механическая проверка того, что каждый идентификатор,
используемый как класс/тип, где-то реально объявлен. Без такой
проверки `sc-builder` тихо резолвит отсутствующий идентификатор по
схеме find-OR-CREATE — не выдавая ошибки, просто создавая
нетипизированный узел (тот же класс проблемы, что решает
`LoadRealKbTest` для C++ keynodes, только внутри самой онтологии).

**Сделано:** прогнан скрипт-аудит по всем 96 файлам `.scs` в трёх
разрезах — (1) каждый `nrel_*`/`rrel_*`, используемый где-либо, имеет
объявление `<- sc_node_(non_)role_relation`; (2) каждая из 94 секций в
дереве декомпозиции `main.scs` содержательно объявлена; (3) каждый
`concept_*`/`agent_*`/`action_*`/`rule_*`/`affirmation_*`/`definition_*`/
`axiom_*`/`scenario_*`/`example_*` объявлен хотя бы одной из двух форм
(subject-старт `X\n<- ...;` или target лейбловой дуги `-> X: (*...*);;`,
второй формой в KB типизируется большинство `definition_*`/`axiom_*`/
`affirmation_*`/`rule_*`). Найдено и исправлено:

- `concept_aggregation_rule` (`scenarios/scenario_explanation_construction.scs`) —
  нигде не объявленный класс; заменён на `concept_sc_rule`, базовый
  класс, которым типизируются все остальные правила проекта.
- `concept_trust_for_task` (`examples/example_trust.scs`) — нигде не
  объявленный класс, избыточно и ошибочно дополнительно типизировал
  `trust_level_energy`, уже корректно типизированный `concept_trust_level`
  двумя строками выше; строка удалена.
- `section_assignment_example` (`scenarios/scenario_medical_diagnostics.scs`,
  52 строки) — неподключённый нигде черновой фрагмент, дублирующий
  назначение `subtask_image_segmentation`, но другому исполнителю
  (`intelligent_system_image_analyzer`), не входящему в
  `community_medical_diagnostic` — прямо противоречил основному
  сценарию файла. Удалён целиком.
- `section_explanation_example` (`scenarios/scenario_explanation_construction.scs`,
  55 строк) — неподключённый нигде черновой дубликат «реифицированного
  акта построения объяснения» под другими именами. Удалён целиком.

Оба удалённых блока проверены на изоляцию: ни один из их
идентификаторов (`assignment_42`, `high_priority`,
`intelligent_system_image_analyzer`, `interaction_context_med_diagnostics`,
`explanation_77`, `integrated_result_19` и др.) нигде больше в KB не
встречается — удаление ничего не сломало.

Проверено: сборка KB через `sc-builder --clear` — чисто, 34579
элементов (34820 после §4.4, минус удалённые блоки); `ctest` — 99 из
99; повторный прогон всех трёх проверок — новых находок нет; продакшен
`repo/` не тронут (контрольная сумма идентична до и после).

Файлы: `ostis_kb_user_ecosystem/scenarios/scenario_explanation_construction.scs`,
`ostis_kb_user_ecosystem/scenarios/scenario_medical_diagnostics.scs`,
`ostis_kb_user_ecosystem/examples/example_trust.scs`.

## 5. Сделано частично

Пункты, где основная претензия исходного текста закрыта, но явно
названные в том же пункте хвосты остаются открытыми.

### 5.1. `AgentRegisterPartialResult` — акт исполнения, аудит, провенанс (было: п.6.2)

**Проблема была:** агент классифицировал результат и безусловно
устанавливал статус `completed`, не проверяя допуск и не создавая
`ExecutionAct`/`AuditRecord`/`ProvenanceRecord`.

**Сделано:** два гейта допуска (`system == nrel_assigned_to(subtask)`,
`nrel_subtask_status(subtask) == in_progress` — иначе `FinishWithError`);
минимальный набор из формулы аудита:
`ExecutionAct` (+ `nrel_executes`), `AuditRecord` (+ `nrel_recorded_in`),
по отдельной `ProvenanceRecord` для результата и для записи аудита
(`nrel_has_provenance` + `nrel_recorded_by_sc_agent`).

**Осталось:** версия плана, реальное время исполнения, проверка
целостности передачи результата — сам аудит выносил их за рамки
минимального набора ("как минимум").

Файлы: `src/agent/agent_register_partial_result.{hpp,cpp}`,
`tests/test_agent_register_partial_result.cpp` (4 теста),
`agents_vault/AgentRegisterPartialResult.md`.

### 5.2. `AgentResolveByTrustWeighted` — акт разрешения конфликта (было: п.6.4)

**Проблема была:** агент выбирал результат с максимальным доверием и сразу
помечал конфликт разрешённым через `IntegratedResult -[resolves_conflict]->
conflict`, без овеществлённого акта разрешения.

**Сделано:** создаётся `ConflictResolutionAct` (специализированный как
`concept_resolution_by_trust_weighting`), конфликт связывается с ним через
`nrel_resolved_by`, `nrel_conflict_status` переводится в `resolved`;
`resolves_conflict` теперь относится не к `IntegratedResult`, а к отдельно
порождаемому `Explanation` (`explanation -[nrel_resolves_conflict]->
conflict`, `IntegratedResult -[nrel_explained_by]-> explanation`) — снято
расхождение, ранее отмеченное в `relations/relations_trust.scs`.

**Осталось:** верификация кандидатов; учёт качества, контекста, ограничений
и требуемого порога помимо доверия; обработка равенства оценок и
недостаточного доверия; эскалация либо отказ при неразрешимости;
содержательный текст объяснения (узел `Explanation` создаётся пустым).
Выбор по доверию остаётся единственной реализованной стратегией разрешения
конфликта, а не одной из нескольких.

Файлы: `src/agent/agent_resolve_by_trust_weighted.{hpp,cpp}`,
`tests/test_agent_resolve_by_trust_weighted.cpp` (3 теста),
`agents_vault/AgentResolveByTrustWeighted.md`.

### 5.3. `AgentComputePiMetric` — реакция на `π < 1` (было: п.6.7)

**Проблема была:** агент корректно вычислял `π`, но не реализовывал
поведение правила при `π < 1`: не создавал нарушение, не запускал
восполнение провенанса.

**Сделано:** при `π < 1` на непустой группе создаётся
`concept_existence_constraint_violation` (`concepts/integrity.scs`) —
`transparency_gap` в KB нет как формального класса, только как
неструктурированный текст правила, поэтому переиспользован ближайший
существующий подкласс; нарушение связано с проверяемой `elements_group`
через `nrel_concerns` (тот же приём, что и в §5.4).

**Осталось:** восстановление пропущенного провенанса
(`rule_fill_missing_provenance`) и разделение ответственности на
`AgentProvenanceCompletenessValidator`/`AgentProvenanceRegistrar`/
`AgentProvenanceRecovery` — не реализовано, это новые агенты (§7.2).

Файлы: `src/agent/agent_compute_pi_metric.{hpp,cpp}`,
`tests/test_agent_compute_pi_metric.cpp` (4 теста),
`agents_vault/AgentComputePiMetric.md`.

### 5.4. `AgentValidateCardinalityConstraint` — типизированная связь нарушения (было: п.6.8)

**Проблема была:** агент проверяет только кардинальные ограничения и при
создании нарушения не связывает его формальным отношением с проверяемой
сущностью.

**Сделано:** добавлена `nrel_concerns` (`IntegrityViolation → sc_node`,
`concepts/integrity.scs`) — домен второй позиции общий (`sc_node`), так как
своего надкласса "любая сущность" в онтологии не формализовано; нарушение
теперь связано с `target` через `nrel_concerns`.

**Осталось:** `violatesConstraint` и `detectedIn` из предпочтительной схемы
аудита — нужны новые аргументы действия, которых сейчас нет ни у агента, ни
у вызовов в `rules_integrity_validation.scs`. Более широкая претензия
пункта (агент покрывает только кардинальность, а не типы/диапазоны
отношений, ацикличность, допустимость назначения, полноту контекста/
провенанса/аудита/объяснения, конфликт, безопасность, переходы жизненного
цикла) не снята вовсе — расширение охвата требует инфраструктуры §7.1/§7.2.

Файлы: `src/agent/agent_validate_cardinality_constraint.{hpp,cpp}`,
`tests/test_agent_validate_cardinality_constraint.cpp` (3 теста),
`agents_vault/AgentValidateCardinalityConstraint.md`.

### 5.5. `AgentDetectAnomalousRequestRate` — классификация инцидента (было: п.6.9)

**Проблема была:** агент создавал общий `concept_security_incident` без
выбора конкретного STRIDE-подкласса и без последующей управляемой реакции.

**Сделано:** инцидент дополнительно классифицируется как
`concept_incident_denial_of_service` — сигнал агента чисто объёмный
(`rate`/`baseline`), содержимого запросов он не видит, значит обосновать
может только DoS, не Tampering; тем самым для этого конкретного агента
дизъюнкция "DoS либо Tampering" из правила разрешается однозначно.

**Осталось:** связь инцидента с субъектом/системой/запросом/периодом
наблюдения, запись аудита, снижение `t_sec`, приостановка маршрута, запуск
проверки доступа/переназначения/эскалации. Проверено по гл. 2 диссертации:
детектирование аномалий/STRIDE там не формализовано вовсе — есть только
`ν_sec ∈ {0,1}` ("отсутствие инцидента безопасности") как вход EMA-
обновления `t_sec`, а эта формула целиком принадлежит
`AgentUpdateTrustSecurity`; понижать `t_sec` из детектора значило бы
дублировать чужую формулу. Для остальных пунктов ни правило, ни аудит, ни
диссертация не называют конкретных отношений (в отличие, например, от
`isInputFor` в §4.3) — закрыть их значит придумывать новую онтологию, а не
читать существующую.

Файлы: `src/agent/agent_detect_anomalous_request_rate.{hpp,cpp}`,
`tests/test_agent_detect_anomalous_request_rate.cpp` (3 теста),
`agents_vault/AgentDetectAnomalousRequestRate.md`.

### 5.6. `AgentBuildExplanation` — структурная реификация объяснения (было: строка `AgentBuildExplanation` в §7.5 — новый агент, а не правка существующего)

**Проблема была:** ни один агент не заполнял
`concept_explanation_construction_act` по шаблону `prov_template_explanation`
(`axioms/axioms_provenance.scs`) — `AgentResolveByTrustWeighted` создавал
лишь голый узел `concept_explanation` как структурную заглушку, явно
помечая содержательное наполнение как нереализованное.

**Сделано:** один агент на все четыре правила `rule_build_local_explanation`/
`_global`/`_contrastive`/`_counterfactual` (`rules/rules_explanation.scs`),
тем же приёмом, что `AgentComputePiMetric` для π_proc/π_dec/π_data —
конкретный класс объяснения выбирает вызывающая сторона аргументом. Агент
создаёт узел объяснения нужного класса, связывает его с explanandum через
`nrel_supported_by_explanation` (и дополнительно `nrel_explained_by`, если
explanandum уже классифицирован `concept_integrated_result` — воспроизводит
`scenario_explanation_construction.scs`), и порождает овеществлённый
`concept_explanation_construction_act` со всеми пятью ролями шаблона
(`rrel_explanandum`, `rrel_explanation_type`, `rrel_uses_results`,
`rrel_applies_rules`, `rrel_based_on`, `rrel_construction_time`) —
последние четыре только если вызывающая сторона передала соответствующий
аргумент.

**Осталось:** содержательный текст объяснения (`nrel_main_idtf` с описанием);
специфичный для типа контент — агрегация локальных объяснений в глобальное,
поиск различий для контрастивного, минимальное изменение входа для
контрфактического — ни для одного из них в тексте правил нет алгоритма,
агент лишь реифицирует то, что уже подготовил вызывающий код; связывание
использованных правил/источников через `nrel_prov_used`
(`concepts/provenance.scs`) — его домен `concept_prov_activity` →
`concept_prov_entity` не установлен ни для узла объяснения, ни для узлов
правил/источников, типизировать их так здесь означало бы вводить новую
онтологию, а не переиспользовать существующую (тот же класс решения, что
заблокировал §7.4); проверка "объяснение уже существует" из предусловия
правила (`¬supported_by_explanation(r,_)`) — агент не проверяет и создаст
второе объяснение при повторном вызове; сам агент пока не вызывается ни из
`AgentResolveByTrustWeighted`, ни откуда-либо ещё.

Файлы: `src/agent/agent_build_explanation.{hpp,cpp}`,
`src/keynodes/explanation_keynodes.hpp`,
`tests/test_agent_build_explanation.cpp` (4 теста),
`agents_vault/AgentBuildExplanation.md`.

### 5.7. `AgentValidateIntegration` — валидация перед публикацией (было: строка `AgentVerifyResult` в §7.5 — новый агент, покрывающий часть заявленной области)

**Проблема была:** `rule_validate_integration` (`rules/rules_integration.scs`)
требует перед фиксацией `ir` проверить `∃e. explained_by(ir,e) ∧
¬∃c. conflicts_with(ir,c)`, но до §5.6 `nrel_explained_by` не создавался
ни одним универсальным агентом (только заглушкой внутри
`AgentResolveByTrustWeighted`) — проверка первого условия была бы
проверкой того, что никто не производит.

**Сделано:** агент проверяет оба условия правила и пишет булев индикатор
(`1.0`/`0.0`) в `value_link` — тот же приём, что у
`AgentDispatchReadySubtask`/`AgentDetectAnomalousRequestRate`. Условие
конфликта проверяется в обоих направлениях дуги
(`nrel_conflicts_with` объявлено симметричным, но в сценариях KB
материализовано непоследовательно — `scenario_collective_decision.scs`
дублирует дугу в обе стороны, `scenario_smart_city_traffic.scs` — нет;
проверка только исходящего направления пропустила бы второй случай).

**Осталось:** "иначе вернуть управление `rule_resolve_by_*`" — агент не
инициирует ничего при невалидности, передача управления остаётся задачей
внешнего оркестратора, которого нет; остальная заявленная область
`AgentVerifyResult` ("проверяет ограничения, объяснение, провенанс и
конфликты") шире этого агента — ограничения покрывает
`AgentValidateCardinalityConstraint` (§5.4), провенанс —
`AgentComputePiMetric` (§5.3), оба независимо; агент не проверяет, что
`integrated_result` действительно классифицирован
`concept_integrated_result`; устаревшая (но не стёртая) дуга
`nrel_conflicts_with` от уже разрешённого конфликта по-прежнему
трактуется как активный конфликт — стирание таких дуг никем не
реализовано.

Файлы: `src/agent/agent_validate_integration.{hpp,cpp}`,
`src/keynodes/integration_keynodes.hpp` (расширен: `nrel_conflicts_with`,
`action_validate_integration`), `tests/test_agent_validate_integration.cpp`
(4 теста), `agents_vault/AgentValidateIntegration.md`.

### 5.8. `AgentValidateProvenanceChain` — достижимость запроса по цепочке провенанса (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_integrity_validation.scs`, 7-е из 7 правил, ранее помеченное "не реализовано — a fundamentally different task")

**Проблема была:** `rule_verify_transitive_closure`
(`rules/rules_provenance_completion.scs`) и дублирующее его
`rule_validate_provenance_chain` (`rules/rules_integrity_validation.scs`)
требуют транзитивной достижимости `concept_user_request` по
`nrel_derived_from` от `ir` — единственная в проекте задача обхода графа,
а не подсчёта/проверки одной дуги; `Implementation Backlog.md` прямо
называл её "a fundamentally different task."

**Сделано:** один агент на оба правила (тот же приём, что у
`AgentValidateIntegration` для их собственной пары дублирующихся правил).
Обход в ширину по `nrel_derived_from` с множеством посещённых узлов —
защита от зацикливания, поскольку отношение объявлено транзитивным, но не
антирефлексивным. Результат — булев индикатор; при недостижимости —
`concept_existence_constraint_violation`, связанное с `ir` через
`nrel_concerns` (тот же приём, что у `AgentComputePiMetric`/
`AgentValidateCardinalityConstraint`). Тестами подтверждена корректная
терминация на графе с циклом. Закрывает 7-е из 7 правил
`rules_integrity_validation.scs` — файл теперь покрыт полностью.

**Осталось:** снижение π_proc/π_data и запуск `rule_fill_missing_provenance`
— вне области агента (нет входного metric_level, эвристика без
алгоритма); эскалация `agent_provenance_registrar` не реализована (нет
получателя); **сама проверяемая связь `nrel_derived_from` пока не
создаётся ни одним агентом проекта** — используется только в прозе
`axioms/axioms_provenance.scs`, ни в одном сценарии; наблюдение по
онтологии, не исправление — `nrel_derived_from` объявлено доменом
`concept_processing_result → concept_processing_result`
(`relations/relations_provenance.scs`), а `concept_user_request` не
является `concept_processing_result` (`concepts/interactions.scs`) —
дуга, которую требует правило, формально выходит за объявленный домен
отношения; агент только читает существующие дуги и не создаёт новых,
поэтому это оставлено как открытое наблюдение, а не решено здесь.

Файлы: `src/agent/agent_validate_provenance_chain.{hpp,cpp}`,
`src/keynodes/provenance_keynodes.hpp` (расширен: `nrel_derived_from`,
`concept_user_request`, `action_validate_provenance_chain`),
`tests/test_agent_validate_provenance_chain.cpp` (5 тестов),
`agents_vault/AgentValidateProvenanceChain.md`.

### 5.9. `AgentExcludeFromCoalition` — исключение отказавшей системы (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_coalition_reconfiguration.scs`, ранее "not implemented")

**Проблема была:** ни один агент не реагировал на отказ подзадачи —
исполнитель оставался числиться членом коалиции, даже когда назначенная
ему подзадача перешла в статус `failed`.

**Сделано:** механическая часть `rule_on_system_failure`. Все три условия
правила проверяются буквально (`subtask_status = failed`, наличие
`assigned_to`, конкретная связь `member_of(s, K)` с ПЕРЕДАННОЙ вызывающей
стороной коалицией K, а не любой коалицией исполнителя) — при выполнении
всех трёх дуга `nrel_member_of` стирается, индикатор = 1.0; иначе — без
изменений, индикатор = 0.0 (невыполненное условие, не ошибка).

**Осталось:** запуск `rule_coalition_optimization` для подзадач, ранее
назначенных исключённой системе — комбинаторная задача распределения без
алгоритма в тексте правил (`rules_allocation.scs`, тот же класс блокировки,
что у §7.3/§7.4); сама переданная `community` не выводится агентом
самостоятельно — вызывающая сторона обязана знать, из какой именно
коалиции исключать.

Файлы: `src/agent/agent_exclude_from_coalition.{hpp,cpp}`,
`src/keynodes/coalition_keynodes.hpp` (новый),
`tests/test_agent_exclude_from_coalition.cpp` (4 теста),
`agents_vault/AgentExcludeFromCoalition.md`.

### 5.10. `AgentReassignOnResourceExhaustion` — массовое переназначение при истощении ресурса (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_coalition_reconfiguration.scs`, ранее "not implemented")

**Проблема была:** истощение ресурса `L_s` системы не вело ни к какому
изменению статусов подзадач, которые эта система всё ещё числилась
исполняющей.

**Сделано:** механическая часть `rule_on_resource_exhaustion`. Агент сам
находит все подзадачи, назначенные переданной системе (обратный поиск по
`nrel_assigned_to`, без группы-аргумента от вызывающей стороны), и
переводит статус каждой в `concept_subtask_status_reassigned`
(функциональное отношение — старая дуга стирается). Количество
переназначенных подзадач записывается числом в индикатор; ноль подзадач —
`0.0`, не ошибка.

**Осталось:** сам факт `resource_exhausted` не проверяется и не
вычисляется агентом — принимается как заданный вход; запуск
`rule_coalition_optimization` не реализован (та же причина, что у §5.9);
переназначенные подзадачи не получают нового исполнителя —
`agent_task_allocator` не реализован.

Файлы: `src/agent/agent_reassign_on_resource_exhaustion.{hpp,cpp}`,
`src/keynodes/coalition_keynodes.hpp` (общий с §5.9),
`tests/test_agent_reassign_on_resource_exhaustion.cpp` (4 теста),
`agents_vault/AgentReassignOnResourceExhaustion.md`.

### 5.11. `AgentCheckAcyclicity` — проверка ацикличности графа зависимостей подзадач (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_decomposition.scs`, ранее "not implemented")

**Проблема была:** `definition_dependency_graph` (`concepts/tasks.scs`)
формально требует, чтобы граф `nrel_subtask_depends_on` над множеством
подзадач декомпозиции T(q) был ацикличным, но ни один агент это не
проверял — цикл в данных мог образоваться (например, из-за ошибки
шаблона декомпозиции) и остаться незамеченным.

**Сделано:** механическая часть `rule_check_acyclicity`. Агент собирает
T(q) через прямой обход `nrel_decomposed_into(request, ·)`, затем
выполняет DFS по `nrel_subtask_depends_on` с раздельными множествами
`onStack` (текущий путь обхода) и `visited` (все посещённые узлы) —
цикл фиксируется только при переходе в узел из `onStack`, а не при любом
повторном посещении, что отличает настоящий цикл от сходящихся
(ромбовидных) путей корректного DAG. При обнаружении цикла создаётся
новый класс `concept_acyclicity_constraint_violation`
(`concepts/integrity.scs`, подкласс `concept_integrity_violation`,
формализован по тому же образцу, что и
`concept_cardinality_constraint_violation`/`concept_existence_constraint_violation`
у §5.4), связанный с `request` через `nrel_concerns`; индикатор — `1.0`/`0.0`
в `value_link`, тем же приёмом, что у §5.8.

**Осталось:** «инициировать пересмотр шаблона декомпозиции» не
реализовано — `agent_task_decomposer` сам не реализован
(`rule_apply_decomposition_pattern`/`rule_recursive_decomposition` —
PARTIAL, требуют `sim_T` и библиотеку шаблонов, не определённых в
тексте, тот же класс блокировки, что у §7.3/§7.4/§5.9/§5.10); обход
проверяет ацикличность подграфа, ДОСТИЖИМОГО из T(request), а не только
рёбер строго между элементами T(request) — по всем сценариям проекта
разницы на практике нет, но формально это наблюдение, а не
исправленный дефект.

Файлы: `src/agent/agent_check_acyclicity.{hpp,cpp}`,
`src/keynodes/task_keynodes.hpp` (`nrel_decomposed_into`, `action_check_acyclicity` —
новые), `src/keynodes/integrity_keynodes.hpp`
(`concept_acyclicity_constraint_violation` — новый),
`concepts/integrity.scs`, `rules/rules_decomposition.scs`,
`tests/test_agent_check_acyclicity.cpp` (5 тестов),
`agents_vault/AgentCheckAcyclicity.md`.

### 5.12. `AgentValidateRightToExplanation` — гейт-проверка права на объяснение (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_security_privacy.scs`, ранее "READY", не реализовано)

**Проблема была:** `concept_property_right_to_explanation`
(`concepts/security_privacy.scs`) и `axiom_decision_requires_explanation`
(`axioms/axioms_security.scs`) формализуют право пользователя на
объяснение автоматизированного решения, но ни один агент это не
проверял — интегрированный результат мог быть выдан пользователю без
единой связанной объяснительной записи, причём именно для тех типов
запроса (поддержка решения, рекомендация), где это критично.

**Сделано:** условная гейт-проверка `rule_right_to_explanation`. Гейт
срабатывает при выполнении ОБОИХ условий: наличие хотя бы одной дуги
`ir -[delivered_to]-> ·` (конкретный получатель не проверяется — в
консеквенте правила он не упоминается) И классификация `request`
классом `concept_request_decision_support` либо
`concept_request_recommendation`. Если гейт сработал — валидность
определяется наличием `ir -[explained_by]-> ·` (то же отношение, что
проверяет `AgentValidateIntegration` и создаёт `AgentBuildExplanation`);
если не сработал — проверка вырожденно проходит независимо от
`explained_by`. При невалидном исходе узел нарушения классифицируется
СРАЗУ двумя классами — `concept_integrity_violation` и уже существующим
`concept_property_right_to_explanation` — по буквальному образцу
соседнего правила того же файла, `rule_enforce_consent_check`
("создать concept_integrity_violation типа
concept_property_consent_compliance"); новый подкласс онтологии не
потребовался.

**Осталось:** "agent_explanation_builder обязан построить" не
реализовано — агент не вызывает `AgentBuildExplanation` при обнаруженном
нарушении, только сигнализирует его отсутствие; "ir не может быть выдан
пользователю" не имеет точки принудительного применения — `AgentPublishResult`
не реализован (§7.5); связь `request -> integrated_result` не выводится
агентом самостоятельно — вызывающая сторона обязана знать, какой именно
запрос породил проверяемый результат (формального однохопового пути в
онтологии нет), тот же класс ограничения, что у `community` в §5.9.
Отдельное терминологическое наблюдение (не исправляется здесь): текст
ЭТОГО правила требует `explained_by` (`nrel_explained_by`), тогда как
соседняя аксиома `axiom_decision_requires_explanation` для похожего по
смыслу требования использует другое отношение — `supported_by_explanation`
(`nrel_supported_by_explanation`); реализовано буквально по тексту
правила.

Файлы: `src/agent/agent_validate_right_to_explanation.{hpp,cpp}`,
`src/keynodes/security_keynodes.hpp` (`nrel_delivered_to`,
`concept_request_decision_support`, `concept_request_recommendation`,
`concept_integrity_violation`, `concept_property_right_to_explanation`,
`action_validate_right_to_explanation` — новые), `rules/rules_security_privacy.scs`,
`tests/test_agent_validate_right_to_explanation.cpp` (5 тестов),
`agents_vault/AgentValidateRightToExplanation.md`.

### 5.13. `AgentEvaluateProgressiveDisclosure` — решение о прогрессивном раскрытии (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_user_adaptation.scs`, ранее "READY", не реализовано)

**Проблема была:** `concept_strategy_progressive_disclosure`
(`concepts/adaptive_interface.scs`) именует стратегию, но двухпороговое
условие её срабатывания ("глубина provenance-цепочки > 4 шагов ИЛИ
количество частичных результатов > 5") нигде не вычислялось.

**Сделано:** вычислимая часть `rule_progressive_disclosure`. Глубина —
длина самой длинной цепочки исходящих дуг `nrel_derived_from` от
переданного узла, вычисляется мемоизированным DFS с защитой от цикла
(`onStack`, тот же приём, что у §5.11); количество — число прямых детей
(`ConstPermPosArc`) переданной группы `partial_results_group`, тот же
приём `elements_group`, что у `AgentComputePiMetric` (§5.3). Индикатор
записывает САМО РЕШЕНИЕ правила (1.0 = раскрытие требуется), а не
«валидно/невалидно» — единственный агент модуля с такой полярностью,
явно задокументированной, чтобы не создавать ложной аналогии с
семейством `AgentValidate*`.

**Побочная находка:** соседнее правило `rule_choose_modality` того же
файла, ранее помеченное READY в
`agents_vault/Implementation Backlog.md` ("inputs are Boolean/class
flags already existing as sc-facts"), при ближайшем рассмотрении
таковым не оказалось: ни «ограничение визуального восприятия»
(`rrel_user_situation_context`), ни «preference_visual»
(`concept_user_preference`) не имеют типизированного представления —
`concept_user_preference` (`concepts/users.scs`) — плоский класс без
подразделения, единственный релевантный сценарий
(`scenario_intelligent_tutoring.scs`, `preference_ivan_visual`) несёт
эту информацию только в свободнотекстовом `nrel_main_idtf`. Реализация
потребовала бы объявления новой типизации онтологии, а не
операционализации существующей — оценка готовности исправлена в
Implementation Backlog.md, правило НЕ реализовано в рамках этой работы.

**Осталось:** «адаптивный интерфейс представляет верхний уровень» не
материализуется — ни один агент проекта не создаёт экземпляр
`concept_adaptive_interface`, `nrel_applies_strategy` не пишется; тот же
класс ограничения, что у §5.9/§5.10/§5.12 (нет получателя/потребителя
ниже по потоку). `rule_choose_modality` остаётся нереализованным (см.
выше).

Файлы: `src/agent/agent_evaluate_progressive_disclosure.{hpp,cpp}`,
`src/keynodes/adaptive_interface_keynodes.hpp` (новый файл, первый агент
домена), `rules/rules_user_adaptation.scs`,
`tests/test_agent_evaluate_progressive_disclosure.cpp` (5 тестов),
`agents_vault/AgentEvaluateProgressiveDisclosure.md`.

### 5.14. `AgentChooseModality` — выбор модальности взаимодействия (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_user_adaptation.scs`, ранее "READY", оценка исправлена на PARTIAL в §5.13, доведено до реализации)

**Проблема была:** `concept_interface_modality` и все шесть её
подклассов (`concepts/adaptive_interface.scs`) были полностью
типизированы, но правило, выбирающее между ними, не имело
типизированных входов: ни «ограничение визуального восприятия»
(`rrel_user_situation_context`), ни «preference_visual»
(`concept_user_preference`) не существовали иначе как в прозе правила
(находка при работе над §5.13).

**Сделано:** точечное расширение онтологии двумя узкими подклассами,
называющими ровно то, что уже называла проза правила, а не новую
семантику: `concept_visual_perception_constraint` (`<= nrel_inclusion:
concept_user_situation_context`, `concepts/contexts.scs`) и
`concept_preference_visual_modality` (`<= nrel_inclusion:
concept_user_preference`, `concepts/users.scs`). Существующий сценарный
фикстур `scenario_intelligent_tutoring.scs` (`preference_ivan_visual`,
прежде описанный только свободным текстом) дополнен типизированной
классификацией. Агент реализует трёхветочный выбор в порядке,
буквально заданном правилом (If/Elif/Default): ограничение восприятия
→ `concept_modality_voice`; иначе предпочтение → `concept_modality_visual`;
иначе → `concept_modality_text`; результат — сама выбранная
разделяемая модальность-класс, а не числовой индикатор (тот же приём
нечислового результата, что у `AgentBuildExplanation`, §5.6).

**Осталось:** `nrel_uses_modality(interface, modality)` не пишется —
ни один агент проекта не создаёт экземпляр `concept_adaptive_interface`
(тот же класс ограничения, что у §5.13); прочие ситуационные
индикаторы, упомянутые в прозе соседних правил того же файла
(mobile/on-the-go — `rule_choose_presentation_template`; night-shift/
low-light — `rule_context_aware_layout`), и прочие виды пользовательских
предпочтений остаются неформализованными — намеренно вне рамок этой
правки.

Файлы: `src/agent/agent_choose_modality.{hpp,cpp}`,
`src/keynodes/adaptive_interface_keynodes.hpp` (расширен),
`concepts/contexts.scs`, `concepts/users.scs`, `rules/rules_user_adaptation.scs`,
`scenarios/scenario_intelligent_tutoring.scs` (типизация существующего
фикстура), `tests/test_agent_choose_modality.cpp` (5 тестов),
`agents_vault/AgentChooseModality.md`.

### 5.15. `AgentRecordProvEntity` — регистрация PROV Entity (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_provenance_completion.scs`, ранее "READY", не реализовано)

**Проблема была:** `concepts/provenance.scs` полностью формализует
PROV-O триаду (`concept_prov_entity`/`_activity`/`_agent` и их
отношения, согласовано с W3C PROV-O), но ни один агент её не заполнял —
вся типизация существовала невостребованной.

**Сделано:** для результата обработки `result` создаётся
`concept_prov_entity`, связывается с производящей деятельностью через
`nrel_prov_was_generated_by`, с производящим агентом — через
`nrel_prov_was_attributed_to`, и устанавливается как цель
функционального `nrel_has_provenance` на `result`
(`SetFunctionalRelationTarget`, а не `LinkByRelation`, чтобы корректно
заменить существующую цель, если таковая есть).

**Побочная находка:** `AgentRegisterPartialResult`
(`rules/rules_cooperation.scs`) уже создаёт для каждого частичного
результата собственную провенансную запись — обобщённый узел,
классифицированный `concept_provenance_record` БЕЗ PROV-O
специализации, тоже через `nrel_has_provenance`. Поскольку отношение
функционально, вызов `AgentRecordProvEntity` ПОСЛЕ
`AgentRegisterPartialResult` заменит обобщённую запись типизированной
PROV-сущностью. Текст модели не определяет, какой из двух механизмов
канонический — зафиксировано как открытый вопрос, не решается в рамках
этой правки.

**Осталось:** «When: new concept_processing_result(r) появляется в
sc-памяти» не реализовано как автоматический триггер по событию — ни
один агент проекта не подписан на такие события; вызывающая сторона
инициирует регистрацию явно, как и везде в модуле. `activity`/`agent`
должны существовать заранее (обычно `activity` — через
`AgentRecordProvActivity`, §5.16), сам агент их не создаёт.

Файлы: `src/agent/agent_record_prov_entity.{hpp,cpp}`,
`src/keynodes/provenance_keynodes.hpp` (расширен полной лексикой
PROV-O), `rules/rules_provenance_completion.scs`,
`tests/test_agent_record_prov_entity.cpp` (3 теста),
`agents_vault/AgentRecordProvEntity.md`.

### 5.16. `AgentRecordProvActivity` — регистрация PROV Activity (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_provenance_completion.scs`, ранее "READY", не реализовано)

**Проблема была:** та же, что у §5.15, для `concept_prov_activity` и
её отношений (`nrel_prov_used`, `nrel_prov_was_associated_with`).

**Сделано:** создаётся `concept_prov_activity` с ролями `rrel_actor`
(цель `actor`) и `rrel_input` (цель `input`), связывается с `input`
через `nrel_prov_used` и с `prov_agent` через
`nrel_prov_was_associated_with`; необязательный `timestamp` (последний
аргумент, тот же приём, что `rrel_construction_time` у
`AgentBuildExplanation`, §5.6) привязывается ролью `rrel_timestamp`,
если передан.

**Осталось:** функция `agent_of(s_a)` (отображение исполняющего
sc-агента на его PROV-агента) нигде не формализована формулой в тексте
— `actor` и `prov_agent` передаются раздельными аргументами вместо
вычисления одного из другого. `rrel_actor` формально объявлен как
`concept_interaction_act -> concept_actor`
(`relations/role_relations.scs`), тогда как овеществлённая деятельность
здесь — `concept_prov_activity`, не обязательно `concept_interaction_act`
— наблюдение того же класса, что и у `nrel_derived_from` в §5.8, не
исправляется здесь. Автоматический триггер по событию исполнения
процесса не реализован — та же причина, что у §5.15.

Файлы: `src/agent/agent_record_prov_activity.{hpp,cpp}`,
`src/keynodes/provenance_keynodes.hpp` (общий с §5.15),
`tests/test_agent_record_prov_activity.cpp` (3 теста),
`agents_vault/AgentRecordProvActivity.md`.

### 5.17. `AgentHandleNoAdmissibleAssignment` — обработка отсутствия допустимого назначения (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_allocation.scs`, ранее "READY", не реализовано)

**Проблема была:** когда ни одна ИС не является допустимым исполнителем
подзадачи, правило предлагает два пути (рекурсивная декомпозиция либо
нарушение целостности), но ничто не решало, какой путь применим, и не
создавало само нарушение.

**Сделано:** механическая часть правила. Посылка ("нет допустимого
исполнителя") принимается уже установленной вызывающей стороной — сама
`match(σ,s)` определена лишь частично (только `trust(s,τ,h)` из шести
слагаемых вычислим, см. §7.4/Implementation Backlog.md), тот же приём,
что у §5.9/§5.10 в отношении `failed`/`resource_exhausted`. Ветвление
консеквента разрешается через `affirmation_subtask_executability`
(`concepts/tasks.scs`: всякая подзадача либо исполнима, либо
декомпозируема) — если σ классифицирована `concept_subtask_composite`,
путь декомпозиции применим (индикатор 1.0, нарушение не создаётся);
иначе — создаётся `concept_integrity_violation`, связанный с σ через
`nrel_concerns` (индикатор 0.0).

**Осталось:** сама рекурсивная декомпозиция
(`rule_apply_decomposition_pattern`) не выполняется — она сама не
реализована (требует `sim_T` и библиотеку шаблонов, не определённых в
тексте); «вернуть управление `agent_task_decomposer`» не реализовано —
нет оркестратора жизненного цикла (§7.1); только `IsElement` на
аргументах. **Добавлено 13.12.2026 (сверка со статьёй OSTIS-2026,
комиссия `Article Compliance Commission 13.12.2026.md`, п. А8):**
консеквент правила обещает «структурированный отказ с кодом,
соответствующим блокирующему условию» (статья: No_Competence /
Access_Denied / Constraint_Violation по проваленному конъюнкту
eq:assign) — агент не создаёт `concept_processing_failure` и не
диагностирует код: диагностика требует пула кандидатов и маршрута
отказа оркестратора (§7.1), эвристика при неполных данных запрещена
методологией п. 1/п. 9. Зарегистрировано в Implementation Backlog,
«Article Compliance Gaps».

По итогам этого обзора `rule_handle_no_admissible_assignment` было
последним действительно READY и нереализованным правилом во всём
`agents_vault/Implementation Backlog.md` — всё оставшееся там теперь
PARTIAL (упирается в неопределённую формулу/таблицу, например
`cognitive_load(u)`, недостающие пять слагаемых `match()`, таблицу
терминологии) либо NO (интерпретация запроса, выбор шаблона
декомпозиции — LLM-задачи, а не формулы).

Файлы: `src/agent/agent_handle_no_admissible_assignment.{hpp,cpp}`,
`src/keynodes/allocation_keynodes.hpp` (новый файл, первый агент
домена), `rules/rules_allocation.scs`,
`tests/test_agent_handle_no_admissible_assignment.cpp` (3 теста),
`agents_vault/AgentHandleNoAdmissibleAssignment.md`.

### 5.18. `AgentEvaluateContextAwareLayout` — детектирование условия контекстно-зависимой компоновки (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_user_adaptation.scs`, ранее PARTIAL, гейт закрыт по образцу §5.14)

**Проблема была:** `concept_strategy_context_aware_layout`
(`concepts/adaptive_interface.scs`) называла стратегию с самого начала
этого прохода реализации, но ни одно из двух условий её срабатывания
(«night-shift», «low-light») не имело типизированного представления —
тот же класс пробела, что нашёлся и закрылся для `rule_choose_modality`
(§5.14).

**Сделано:** добавлены два узких подкласса-флага
`concept_night_shift_context` и `concept_low_light_context`
(`<= nrel_inclusion: concept_user_situation_context`,
`concepts/contexts.scs`) — два отдельных, а не один общий, поскольку
правило называет их как два самостоятельных условия. Агент проверяет
классификацию `situation` любым из двух флагов (ИЛИ); при срабатывании
присоединяет уже существующий `concept_strategy_context_aware_layout`
как дочерний узел `result_level` — единый маркер на весь пакет
последствий, поскольку ни у «тёмной темы», ни у «сокращения элементов»
нет своего типизированного представления, а для «шрифт ×1.10» нет
представления текущего размера шрифта, которое можно было бы умножить.
Индикатор — decision-полярность (1.0 = сработало), тот же приём, что у
§5.13.

**Осталось:** «снизить количество одновременно показываемых элементов»
не квантифицировано нигде в тексте — тот же класс блокировки, что у
`cognitive_load(u)` в `rule_choose_presentation_template`; формула
шрифта (×1.10) сама по себе не содержит неопределённости, но применять
её не к чему без представления текущего размера шрифта в KB;
`nrel_applies_strategy` не пишется — нет экземпляра
`concept_adaptive_interface`, та же причина, что у §5.13/§5.14.

Рассмотрены и отклонены как недостаточно узкие: `rule_enforce_consent_check`
(нужны сразу новое отношение «покрывает согласием» И механизм
валидности/истечения — не одна типизация); `rule_on_constraint_violation`
(«понизить доверие» без формулы величины понижения — придумывание
величины было бы содержательным решением модели, а не исправлением
типизации, вне рамок); `rule_audit_log_integrity` (инвариант для
принудительного соблюдения, а не вычисляемое значение — не укладывается
в реактивную модель агента вообще).

Файлы: `src/agent/agent_evaluate_context_aware_layout.{hpp,cpp}`,
`src/keynodes/adaptive_interface_keynodes.hpp` (расширен),
`concepts/contexts.scs`, `rules/rules_user_adaptation.scs`,
`tests/test_agent_evaluate_context_aware_layout.cpp` (4 теста),
`agents_vault/AgentEvaluateContextAwareLayout.md`.

### 5.19. `AgentLinkExplanationToProvenance` — связывание акта построения объяснения с провенансом (было: не упомянуто в §6/§7 этого документа — найдено через `agents_vault/Implementation Backlog.md`, `rules_provenance_completion.scs`, ранее "READY на бумаге, PARTIAL на практике", блокер снят §5.15/§5.16)

**Проблема была:** `rule_link_explanation_to_provenance` требует трёх
PROV-O фактов для каждого `explanation_construction_act`:
`wasDerivedFrom(e, r_i)` для каждого использованного результата,
`PROV:used(activity_of_e, rule_i)` для каждого применённого правила,
`wasAttributedTo(e, agent_explanation_builder)` — один раз. Все три
отношения (`nrel_prov_was_derived_from`/`nrel_prov_used`/
`nrel_prov_was_attributed_to`, `concepts/provenance.scs`) и обе роли
(`rrel_uses_results`/`rrel_applies_rules`, `concepts/explanations.scs`)
существовали с самого начала — правило было заблокировано только тем,
что ни один агент не создавал сами PROV-O узлы (entity/activity/agent)
для явления `e`. Этот блокер снят §5.15/§5.16 (`AgentRecordProvEntity`/
`AgentRecordProvActivity`) днём ранее.

**Сделано:** добавлен `AgentLinkExplanationToProvenance` — читает
`rrel_uses_results`/`rrel_applies_rules` с уже овеществлённого
`construction_act` (порождается §5.6 `AgentBuildExplanation`) и
связывает их напрямую (без промежуточной типизации как
`concept_prov_entity`) с переданными вызывающей стороной
`explanation_entity`/`explanation_activity`/`builder_prov_agent` —
готовые PROV-O узлы аргументами, тот же приём, что и `agent_of()` в
§5.16. Единственное новое в C++: `ForEachRoleTarget`
(`common/relation_io.hpp`) — обход *всех* целей роли из одного
источника, читающий-симметричный аналог существовавшего `LinkByRole`.
В отличие от §5.14/§5.18, никакой новой онтологии не потребовалось —
чистое монтирование уже существующих отношений.

**Осталось:** `r_i`/`rule_i` не типизируются этим агентом как
`concept_prov_entity` (формальный домен обеих связей) — текст правила
называет целью именно их, не производную PROV-сущность, поэтому
решено связать их как есть, той же логикой "доверять вызывающей
стороне в вопросах типизации", что и весь остальной модуль, а не
изобретать дополнительный уровень обёрток; `agent_of(agent_explanation_builder)`
не вычисляется — готовый `concept_prov_agent` передаётся аргументом.
`rules_provenance_completion.scs` теперь 5 из 6 правил — остался
только `rule_fill_missing_provenance` (эвристика без алгоритма в
тексте).

Файлы: `src/agent/agent_link_explanation_to_provenance.{hpp,cpp}`,
`src/common/relation_io.hpp` (расширен — `ForEachRoleTarget`),
`src/keynodes/provenance_keynodes.hpp` (расширен —
`nrel_prov_was_derived_from`, `action_link_explanation_to_provenance`),
`rules/rules_provenance_completion.scs`,
`tests/test_agent_link_explanation_to_provenance.cpp` (3 теста),
`agents_vault/AgentLinkExplanationToProvenance.md`.

### 5.20. `AgentRecordStateTransition` — механический учёт перехода состояния запроса (было: §7.1, найдено 03.09.2026 после итогового обсуждения дальнейшего плана работы)

**Проблема была:** §7.1 описывает полное отсутствие агента, который
хранит и изменяет состояние обработки запроса — вся онтологическая
база (`concepts/mediation_lifecycle.scs`: состояния, граф допустимости
`nrel_transitions_to`, реифицированный `concept_state_transition`;
`concepts/processing_plan.scs`: `b_q`/`d_max`) существовала, но ни один
из 26 агентов её не читал и не писал.

**Сделано:** добавлен `AgentRecordStateTransition` — механический
«исполнитель перехода», не решающий оркестратор: вызывающая сторона
передаёт целевой класс состояния (`to_state_class`), агент проверяет
допустимость ребра (`nrel_transitions_to` между классами), ресурсное
ограничение (`b_rem` уменьшается на 1 только на ребре
`x_exec → x_assign`, дословно по `constraint_separate_resource_decrease`,
`axioms/axioms_constraints.scs`) и строит полный пакет перехода —
новый неизменяемый экземпляр состояния, узел
`concept_state_transition` с ролями `rrel_from_state`/`rrel_to_state`/
`rrel_transition_event` и отношениями `nrel_caused_by_event`/
`nrel_uses_plan_version`/`nrel_transition_recorded_in`
(`constraint_transition_provenance`), запись аудита
(`concept_audit_record_transition`) с провенансной записью (по
прецеденту §5.1 `AgentRegisterPartialResult`). Покрывает только
уже покрытый агентами участок конвейера — `x_exec`/`x_aggregate`/
`x_verify` плюс ребро переназначения `x_exec → x_assign`; выбор ЧЕГО и
КОГДА переходить по-прежнему остаётся за вызывающей стороной, тот же
принцип «нет агента, вызывающего другого агента», что и во всём
остальном модуле (подтверждено новым `TEST_F` в
`test_integration_request_pipeline.cpp`, где переход `x_exec →
x_aggregate → x_verify` окружает вызов `AgentValidateIntegration` без
единого оркестратора). Впервые формализовано в KB не как `rule_*`-текст,
а напрямую как `action_record_state_transition` в новом
`rules/rules_mediation_orchestration.scs`, операционализирующем
ограничения `axioms_constraints.scs` без промежуточного `rule_*`.

**Осталось:** §7.1 остаётся открытым в основном — этот агент не решает,
КОГДА и НА КАКОЕ состояние переходить (нет содержательной проверки,
что T(q) действительно завершено для `x_exec → x_aggregate`, например),
не различает переназначение от перепланирования дальше уже покрытого
ребра, не охватывает 9 состояний вне `x_exec`/`x_assign`/`x_aggregate`/
`x_verify` и не запускает цикл перепланирования (`d_max`) — это Фаза 2,
требующая агентов §7.5, которых пока нет. `rrel_transition_actor`/
`rrel_context` на узле перехода сознательно не заполняются (не входят
в минимальный обязательный пакет `constraint_transition_provenance`).

Файлы: `src/agent/agent_record_state_transition.{hpp,cpp}`,
`src/keynodes/lifecycle_keynodes.hpp` (новый),
`rules/rules_mediation_orchestration.scs` (новый),
`tests/test_agent_record_state_transition.cpp` (6 тестов),
`tests/test_integration_request_pipeline.cpp` (расширен — новый
`TEST_F`), `agents_vault/AgentRecordStateTransition.md`.

### 5.21. `AgentAllocateSubtasks` — допустимость назначения и выбор исполнителей (было: §7.5, строка «блокирует §7.3, §7.4»)

**Проблема была:** `agent_task_allocator` — единственный агент каталога,
собственные правила которого не были реализованы ни одним агентом:
из четырёх правил `rules_allocation.scs` закрыта была только ветка
отказа (`AgentHandleNoAdmissibleAssignment`, §5.17). Допустимость
назначения не устанавливалась нигде; `nrel_assigned_to` существовало
только как статическая фикстура сценариев.

**Спроектировано комиссией.** По требованию пользователя агент
проектировался не единоличным решением, а согласованием пяти позиций
(формализатор, онтолог, архитектор агентного слоя, верификатор,
методолог), каждая с правом вето в своей области. Протокол, разногласия,
их разрешение и обоснование каждого проектного решения со ссылкой на
источник — `agents_vault/AgentAllocateSubtasks Commission.md`. Пять
вопросов, которые комиссия не вправе решить сама, ратифицированы
автором 13.09.2026.

**Найдено комиссией (существенно за пределами самого агента):**

1. **Оценка «из шести слагаемых `match` вычислимо только `trust`»
   устарела.** Текущая редакция гл. 2 формализует `sim_T` дословно —
   нормированная мера Ву—Палмера по таксономии онтологии
   (`eq:sim_type`), и текст прямо отмечает, что это «устраняет одну
   свободную функцию». В KB этой меры нет вовсе. Исправлено в
   `Implementation Backlog.md`; реализация вынесена отдельной задачей
   `AgentComputeSimType` (ратифицировано).
2. **Предикат `assign(σ,s)` был записан в KB в пяти несовпадающих
   редакциях** (при первом проходе комиссия нашла три; ещё две
   обнаружены вторым, сплошным проходом по всем вхождениям `assign(`
   — см. ниже). Актуальную четырёхконъюнктную форму нёс только
   `concepts/capabilities.scs` (правка §7.3). Устаревшими были:
   `constraint_assignment_admissibility` (`axioms/`) и
   `rule_assignment_admissibility` (`rules/`) — двухконъюнктные;
   `concepts/tasks.scs` — с предикатом `allow(q,P_k)`, не определённым
   нигде; `affirmation_capability_match`
   (`definitions/definitions_model.scs`) — двухконъюнктная **и** вдобавок
   включавшая требование максимума в само условие назначения, смешивая
   допустимость пары с выбором из множества кандидатов (в гл. 2 это
   разные вещи: `eq:assignment_admissibility` против шага 2.3 листинга);
   посылка `rule_handle_no_admissible_assignment` — тоже
   двухконъюнктная. Все пять приведены в соответствие.
3. **Числовые тесты KB противоречили главе.** `tests_capability_match.scs`
   (TM1) использовал `θ = 0,6` и веса `(0,30; 0,10; 0,10; 0,20; 0,15;
   0,15)`; гл. 2 задаёт `θ = 0,70`, `w_R = 0,25`, остальные пять по
   `0,15`. При `θ = 0,6` собственный числовой пример главы переставал
   быть верным: участник со значением `0,608` проходил бы порог, тогда
   как текст указывает, что он отсекается. TM1 пересчитан точно
   (`0,928`); TM2–TM4 не содержат покомпонентной разбивки и потому
   помечены как непересчитываемые, а не дописаны выдуманными
   компонентами.

**Сделано.** Агент проверяет три конъюнкта допустимости из четырёх:
`available(s,C)` (активная запись реестра — основание
`affirmation_registry_required_for_assignment`), `permit(view(C,s),s,C)`
(политика записи разрешает участника через `nrel_permits`) и
`match(σ,s|C) ≥ θ` над значением, прочитанным из реифицированной оценки
`concept_match_assessment`. Из полученного `S_{σ,C}` выбираются `k(σ)`
кандидатов с наибольшим `match` — это шаг 2.3 жадной процедуры гл. 2, и
по утверждению об оптимальности при сепарабельных ограничениях он даёт
точное, а не приближённое решение. Каждое назначение фиксируется
отношением `nrel_assigned_to` и полностью реифицированным актом
`concept_process_allocation` с ролями `rrel_subtask`, `rrel_assignee`,
`rrel_context`, `rrel_assignment_time`, `rrel_required_confidence` (= θ),
`rrel_initiator` (= `agent_task_allocator`) и `rrel_priority`,
перенесённым с подзадачи, а не придуманным.

**Осталось (названо явно, а не подразумевается):**
- **значение `match` не вычисляется** — четыре из шести слагаемых в
  тексте не определены; взвешенная сумма с ними была бы изобретением
  формулы, а полученное число попало бы в акт назначения как факт.
  Применён тот же приём «посылка от вызывающей стороны», что у §5.9,
  §5.10 и §5.17;
- **`valid(C,L_s)` не проверяется** — предиката сравнения контекста с
  ресурсными ограничениями не задают ни гл. 2, ни KB (экземпляры `L_s` —
  естественно-языковые ссылки). Конъюнкт **не** считается выполненным по
  умолчанию: отсутствие факта не превращается в истину молча;
- `k(σ)` передаётся аргументом: классы `concept_route_*` в базе не
  привязаны ни к одному запросу и носителя кратности нет;
- шаги 2.2а (повторная декомпозиция) и 2.5 (бюджет `b_q`) —
  соответственно нереализованный `rule_apply_decomposition_pattern` и
  область `AgentReassignSubtask`;
- связывающее ограничение `consistent(C,χ)` — при непустом множестве
  таких условий задача перестаёт быть сепарабельной и гарантий у жадной
  процедуры нет; агент работает над одной подзадачей.

**Найдено вторым проходом (сплошная сверка, а не выборочная).** После
вопроса пользователя «точно ли всё сходится» проведён сплошной прогон по
всем вхождениям `assign(`, `χ`, `θ` и `match(` в KB. Сверх пяти редакций
`assign` найдено второе семейство расхождений — **функциональная форма
отображения назначения `χ : T(q) → S` в четырёх местах**
(`axioms_constraints.scs` `constraint_coalition_coverage`,
`capabilities.scs` `affirmation_coalition_optimization`,
`rules_allocation.scs` `rule_coalition_optimization`,
`sc_agents.scs` `agent_task_allocator`). Гл. 2 (`eq:assignment_map`)
задаёт `χ : T(q) → P(S) ∖ {∅}` с `|χ(σ)| = k(σ)` и отдельным абзацем
объясняет, что запись `χ : T(q) → S` «исключала бы как параллельный
маршрут… так и формирование коалиции», и что именно поэтому
`assignedTo` не объявляется функциональным. Это расхождение
**противоречило и самому `AgentAllocateSubtasks`**, который выбирает
top-`k`. Все четыре места исправлены. Там же исправлено ослабленное
условие переназначения в `rule_on_system_failure`
(`rules_coalition_reconfiguration.scs`): резервный исполнитель
выбирался «по `match ≥ θ`», тогда как шаг 2.5 гл. 2 требует выбора из
множества допустимых `S_(σ,C)` по всем четырём конъюнктам.

**Остаётся несделанным (содержание гл. 2, отсутствующее в KB целиком —
это дополнение, а не исправление, и требует отдельного решения):**
`eq:sim_type` (мера Ву—Палмера, ратифицировано как `AgentComputeSimType`);
`stmt:greedy_optimal` (утверждение об оптимальности жадного назначения);
сам жадный листинг `lst:greedy` как процедура; `eq:coalition_coverage`
(субмодулярное покрытие компетенций и гарантия Немхаузера—Уолси—Фишера
`1 − 1/e`) — ноль совпадений в KB по каждому; отображение типа маршрута
в кратность `k(σ)` присутствует теперь только в тексте ограничения, но
не структурой; TM2–TM4 не пересчитаны (покомпонентной разбивки нет).

**Расхождение внутри самой гл. 2 (не правится в KB — вопрос автору):**
критерий проверки `Req_5` (`part2.tex:83`, воспроизведён дословно в
`concepts/requirements.scs:212`) перечисляет три условия —
`match ≥ θ`, `permit = 1`, `available = 1` — тогда как
`eq:assignment_admissibility` содержит четыре: пропущен `valid(C,L_s)`.
KB здесь верен тексту; расходится сам текст.

**Онтологически добавлено:** `concept_match_assessment`,
`nrel_match_value`, `action_allocate_subtasks` (grep на коллизии по §5.2
— ноль совпадений по каждому), декларация 28-го агента по паттерну
OSTIS `abstract_sc_agent` в `concepts/sc_agent_realizations.scs`.
Отдельная запись `concept_provenance_record` к акту назначения **не**
навешивается: домен `nrel_has_provenance` — `concept_processing_result ∪
concept_audit_record`, а по `prov_template_assignment` провенансом акта
назначения служит сама его реификация (тот же довод, по которому §7.4
отказался трогать этот домен).

**Проверено:** `ctest` 116/116 (10 новых тестов, включая
`ReproducesChapterTwoWorkedExample` — воспроизведение числового примера
гл. 2 с отсечением `s_4` при `θ = 0,70`), `sc-builder --clear` чисто
(34975 элементов), продакшен `repo/` не тронут.

Файлы: `src/agent/agent_allocate_subtasks.{hpp,cpp}`,
`src/keynodes/allocation_keynodes.hpp` (расширен),
`tests/test_agent_allocate_subtasks.cpp`,
`ostis_kb_user_ecosystem/{rules/rules_allocation.scs,
concepts/capabilities.scs, concepts/tasks.scs,
concepts/sc_agent_realizations.scs, axioms/axioms_constraints.scs,
relations/relations_execution.scs, tests/tests_capability_match.scs}`.

### 5.22. `AgentComputeSimType` — нормированная мера Ву—Палмера `sim_T` (было: открытый пункт §5.21, ратифицировано 13.09.2026)

**Проблема была:** `sim_T` — единственное слагаемое `match(σ,s|C)`,
формализованное дословно (`eq:sim_type`, `depth(root)=1`), — отсутствовало
в C++: агент распределения принимал готовое `match` от вызывающей стороны,
а воспроизвести таксономическое сходство по графу KB было нельзя.

**Спроектировано комиссией** 13.12.2026 (протокол
`agents_vault/AgentComputeSimType Commission.md`). Автор ратифицировал
локальный корень таксономии `concept_task_type` (`depth = 1`, В-1) и
поручил отдельно подготовить предложение содержательной иерархии для 11
плоских типов задач (В-2). Комиссия наложила вето на вычисление полной
`match` и на использование иллюстративных чисел `tbl:example_match` как
эталона Ву—Палмера.

**Сделано:** `AgentComputeSimType` (`action_compute_sim_type`, арность 3:
`taskOrSubtask`, `systemOrProfile`, `resultLevel`). Принимает как класс
типа задачи, так и экземпляр подзадачи (типы ищутся среди её классов внутри
`concept_task_type`), а также участника или профиль `Cap(s)` (`T_s` читается
по `nrel_applies_to`). Обход `nrel_inclusion` выполняется явным BFS с
защитой от циклов (`common/taxonomy_utils.hpp`), поскольку `sc-builder`
транзитивное замыкание не строит. Глубина узла — кратчайший путь до корня
(`dist(τ, root) − dist(τ, node) + 1`), общий предок выбирается по максимуму
`min(depth_σ, depth_s)`, что на дереве совпадает с `lcs` Ву—Палмера и на
DAG гарантирует `sim_T ≤ 1`. Результат — максимум по `T_s` в float-ссылке
внутри `resultLevel`. Пустой `T_s`, отсутствие профиля или тип вне
таксономии завершают действие `FinishWithError`. Полная `match` не
вычисляется и `concept_match_assessment` не создаётся. Агент объявлен по
паттерну OSTIS в `concepts/sc_agent_realizations.scs` (29-й агент).

**Проверено:** `ctest` — 151/151 (11 новых тестов, включая тождественный
тип, разные листья `0,5`, родителя–потомка `0,8`, ромб, цикл и ошибочные
входы; `LoadRealKbTest` и `KbFormulaDriftGuard` зелёные), `sc-builder
--clear` без ошибок, продакшен `repo/` не тронут.

Файлы: `src/agent/agent_compute_sim_type.{hpp,cpp}`,
`src/common/taxonomy_utils.hpp`, `src/keynodes/similarity_keynodes.hpp`,
`src/module/trust_module.cpp`, `tests/test_agent_compute_sim_type.cpp`,
`ostis_kb_user_ecosystem/concepts/{capabilities.scs,sc_agent_realizations.scs}`,
`agents_vault/AgentComputeSimType.md`.

**Дополнение 13.12.2026 (таксономия, `TaskTypeTaxonomy Commission`):**
в `capabilities.scs` построена 4-уровневая предметно-нейтральная таксономия
`concept_task_type` (Вариант А, ратификация В-1), а семь групп
`concept_entity_group_*` привязаны к `concept_interaction_entity` с добавлением
445 дуг `nrel_inclusion` по предметным классам KB (ратификация В-3). Максимальная
глубина таксономии KB выросла с 3 до 7 уровней. При сквозной проверке на
реальной KB выявлено, что дуга `X <= nrel_inclusion: Y;;` хранится в памяти
как `Y → X` (от родителя к потомку) — обход в `taxonomy_utils.hpp` приведён
к этому формату, а в `test_load_real_kb.cpp` добавлен тест чисел `sim_T`
на реальной таксономии (всего 152/152 теста).

**Дополнение 13.12.2026 (завершение контура распределения в KB):**
в `concepts/capabilities.scs` перенесены отсутствовавшие блоки главы 2 и
приложения Г — `affirmation_greedy_allocation_optimal` (`stmt:greedy_optimal`),
`algorithm_greedy_subtask_allocation` (`lst:greedy`, шаги 1–3 и оценка
сложности), `affirmation_coalition_competency_coverage` (`eq:coalition_coverage`)
и `theorem_nemhauser_wolsey_fisher_coverage` (гарантия `1 − 1/e` с явным
запретом её переноса на аддитивную задачу назначения). В
`tests/tests_capability_match.scs` пересчитаны TM2–TM4: агрегаты `match`
приняты как заданные входы, а производные величины (запасы над `θ = 0,70`,
вклады доверия из `example_trust.scs`, пересчёт EMA-дрейфа из
`scenario_trust_assessment.scs` и средняя оценка коалиции `1,7065` для
примера приложения Г) вычислены точно, без выдумывания свободных слагаемых.
Страж расхождений дополнен проверкой наличия этих блоков (`ctest` — 152/152).

### 5.23. `AgentAggregateResults` — кандидат итогового результата (было: строка `AgentAggregateResults` в §7.5)

**Проблема была:** `rule_aggregate_results` (`rules_integration.scs`)
фиксировало целевые конструкции (`concept_integrated_result`,
`integrated_in`/`aggregates`/`derived_from`), но никто их не создавал:
кандидат итогового результата появлялся только как побочный продукт
разрешения конфликта (§5.2), то есть маршрут «без конфликта — без
интеграции» заканчивался ничем.

**Сделано:** вычислимая часть правила. Агент создаёт
`concept_integrated_result` и для каждого члена группы частичных
результатов связывает `integrated_in(r_i, ir)`, `aggregates(ir, r_i)`,
`derived_from(ir, r_i)`; фиксирует контекст и провенансный след
(`recorded_by_sc_agent = agent_result_integrator`, тот же носитель, что
у §5.2/§5.7). Принадлежность стратегии S классу
`concept_decision_aggregation_strategy` — входной гейт (буквальная
часть «S ∈ …» правила). Стратегия принимается установленной
вызывающей стороной — выбор «с учётом trust и контекста» формулой не
задан (паттерн §5.9/§5.10/§5.17); конфликтность входов не проверяется
(контур `rule_detect_conflict`/`rule_resolve_by_*`); пустая группа —
ошибка аргументов.

**Осталось:** выбор стратегии и семантика самих стратегий (для
trust_weighted — §5.2) — за внешним контуром; эскалация при
неприменимости любой стратегии — оркестратор (§7.1).

Файлы: `src/agent/agent_aggregate_results.{hpp,cpp}`,
`src/keynodes/integration_keynodes.hpp` (+5 ключевых узлов),
`rules/rules_integration.scs` (`action_aggregate_results`),
`concepts/sc_agent_realizations.scs` (`sc_agent_of_aggregate_results`),
`tests/test_agent_aggregate_results.cpp` (4 теста). Карточка:
`agents_vault/AgentAggregateResults.md`. Комиссия:
`agents_vault/Integration Tail Commission 13.12.2026.md`.

### 5.24. `AgentPublishResult` — допуск представления результата (было: строка `AgentPublishResult` в §7.5)

**Проблема была:** предикат допустимости публикации вычислялся
(`AgentValidateIntegration`, §5.7), но никто его не потреблял:
итоговый результат не представлялся пользователю никогда, а гейт
`AgentValidateRightToExplanation` (§5.12) читал `nrel_delivered_to`,
который не создавался ни одним агентом.

**Сделано:** операционализация `constraint_integrated_result`
(`axioms/axioms_constraints.scs`) с фиксацией доставки. Агент читает
записанный предикат — `nrel_verified = concept_verification_passed`
(единственный писатель — валидатор §5.7; повторная проверка подписей
означала бы дублирование) ∧ `explained_by` ∃ ∧
¬`has_unresolved_conflict` — и при допуске фиксирует функциональное
`delivered_to(ir, user)` через `SetFunctionalRelationTarget` (повторная
публикация сменит цель, а не породит вторую дугу). Блокировка —
штатный исход (индикатор 0.0, ничего не создаётся, нарушение
целостности не порождается; отрицательный сценарий T7
`tests_formal_correctness.scs`); возврат управления — оркестратору
(§7.1). Добавлено новое правило `rule_publish_result`
(операционализация constraint_integrated_result). Сквозной тест с
`AgentValidateIntegration` — первая двухагентная композиция без
оркестратора по образцу `test_integration_request_pipeline.cpp`.

**Осталось:** эскалация/структурированный отказ при блокировке —
оркестратор (§7.1); отдельная провенансная запись на акт доставки не
создаётся (проверяемые входы сами несут следы) — осознанное решение
комиссии, при появлении реифицированного акта доставки дополнить.

Файлы: `src/agent/agent_publish_result.{hpp,cpp}`,
`rules/rules_integration.scs` (`action_publish_result`,
`rule_publish_result`), `concepts/sc_agent_realizations.scs`
(`sc_agent_of_publish_result`), `tests/test_agent_publish_result.cpp`
(8 тестов). Карточка: `agents_vault/AgentPublishResult.md`. Комиссия:
`agents_vault/Integration Tail Commission 13.12.2026.md`.

### 5.25. `AgentReassignSubtask` — переназначение резервному исполнителю (было: строка `AgentReassignSubtask` в §7.5)

**Проблема была:** `rule_reassign_on_executor_failure` предписывала
выбрать резерва из `S_(σ,C) ∖ {s}` по всем четырём конъюнктам
`assignable` (шаг 2.5 жадной процедуры гл. 2), но при отказе
исполнителя никто не создавал ни события переназначения, ни нового
назначения: `AgentReassignOnResourceExhaustion` (§5.10) лишь помечал
подзадачи статусом `reassigned` без выбора замены.

**Сделано:** вычислимая часть правила. Гейты — запрос в рабочем
состоянии (`WorkingState`, включая проверку подклассов через
`nrel_subdividing` — в реальной KB экземпляр состояния классифицирован
только конкретным `x_*`), `b_rem > 0` и принадлежность отказавшего
множеству назначенных. Агент создаёт `concept_reassignment_event` с
`reassigns(ev, σ)`, выбирает резерва с максимальным `match` по тем же
четырём конъюнктам, что и распределитель, реифицирует новое назначение
актом `concept_process_allocation` с провенансом и устанавливает
`subtask_status(σ, reassigned)`. Прежняя дуга назначения на отказавшего
остаётся как история отказа. Для исключения расхождения двух
реализаций предикаты допустимости и построение акта вынесены из
`agent_allocate_subtasks.cpp` в общий заголовок
`src/agent/allocation_predicates.hpp` (регрессия распределителя —
зелёная). Сквозной тест с `AgentRecordStateTransition` проверяет, что
переход `x_exec → x_assign` списывает `b_rem` ровно один раз (2 → 1).

**Осталось:** расход `b_rem`, переход `x_exec → x_assign` и аудит
перехода сознательно не дублируются — выполняются
`AgentRecordStateTransition` (§5.20); автоматический запуск по
FailureEvent и маршрут при исчерпании `b_rem`/`d_max` — оркестратор
(§7.1).

Файлы: `src/agent/agent_reassign_subtask.{hpp,cpp}`,
`src/agent/allocation_predicates.hpp`,
`src/keynodes/coalition_keynodes.hpp`,
`rules/rules_coalition_reconfiguration.scs` (`action_reassign_subtask`),
`concepts/sc_agent_realizations.scs` (`sc_agent_of_reassign_subtask`),
`tests/test_agent_reassign_subtask.cpp` (7 тестов). Карточка:
`agents_vault/AgentReassignSubtask.md`. Комиссия:
`agents_vault/Reassign Subtask Commission 14.12.2026.md`.

### 5.26. `AgentEscalateToHuman` — эскалация конфликта человеку (было: строка `AgentEscalateToHuman` в §7.5)

**Проблема была:** ни для фактического конфликта (статья: «Factual
conflicts require escalation to the user or a controlled failure»), ни
для маршрута эскалации (`definition_route_escalation`) никто не создавал
акта разрешения: эскалация оставалась только текстом аксиом.

**Сделано:** вычислимая часть стратегии эскалации из
`definition_conflict_resolution_act` и `rule_escalate_to_human`. Агент
создаёт `concept_conflict_resolution_act` с классификацией
`concept_resolution_by_escalation`, связывает конфликт через
`resolved_by`, фиксирует адресата (`rrel_responder`: пользователь или
`concept_domain_expert` через `nrel_inclusion`), обязательное
основание (`rrel_payload` — объяснение причины эскалации) и метку
времени, а также `concept_audit_record` и провенансную запись акта
(домен `nrel_has_provenance` прямо включает
`concept_conflict_resolution_act`). **Ключевое решение комиссии:**
агент НЕ переводит конфликт в `resolved`, а устанавливает
`concept_conflict_status_unresolved` — иначе после передачи человеку
публикация результата открывалась бы до ответа человека (нарушение
eq:integrated и §9). Сквозной тест с `AgentPublishResult`
подтверждает блокировку доставки после эскалации.

**Осталось:** переход в `x_clar`, ожидание ответа человека и переход
в `x_refuse` с кодом `Unresolved_Conflict` при неразрешимости —
оркестратор (§7.1).

Файлы: `src/agent/agent_escalate_to_human.{hpp,cpp}`,
`src/keynodes/integration_keynodes.hpp`,
`rules/rules_integration.scs` (`action_escalate_to_human`,
`rule_escalate_to_human`), `concepts/sc_agent_realizations.scs`
(`sc_agent_of_escalate_to_human`), `tests/test_agent_escalate_to_human.cpp`
(6 тестов). Карточка: `agents_vault/AgentEscalateToHuman.md`.
Комиссия: `agents_vault/Replan and Escalation Commission 14.12.2026.md`.

### 5.27. `AgentExecutionMonitor` — контроль ресурсов и тайм-аута (было: строка `AgentExecutionMonitor` в §7.5)

**Проблема была:** события `concept_event_budget_exhausted`,
`concept_event_depth_exhausted` и `concept_event_timeout` существовали
в онтологии и сценарии восстановления, но их никто не порождал:
мониторинг оставался декларацией.

**Сделано:** вычислимая часть LifecycleMonitoring (статья, Table
tab:agents: events → control signals). Агент оценивает сторожа по
аргументам действия: тайм-аут `now > deadline` имеет приоритет и
порождает `concept_event_timeout` независимо от остатков (по
`rule_refuse_on_timeout`); иначе в рабочем состоянии при исчерпании
обоих ресурсов — `concept_event_depth_exhausted` (такт 5
`scenario_lifecycle_recovery`), при `b_rem = 0` и `d_rem > 0` —
`concept_event_budget_exhausted`. Метки времени принимаются только
парой одного формата (число-эпоха или ISO-8601 UTC); числовой разбор
строгий по всей строке — обычный `std::stof` без проверки позиции
парсил ISO-дату как год, что вскрылось тестами. Событие возвращается
вызывающей стороне и прикрепляется к result_level; связь
`nrel_caused_by_event` агент не создаёт — её домен допускает только
переход состояния, который строит `AgentRecordStateTransition`.
Сквозной тест Monitor → RecordStateTransition проверяет расход `d_rem`.

**Осталось:** периодический опрос и запуск переходов/отказа — за
оркестратором (§7.1); структурированный отказ с кодом `Timeout` —
пункт А8.

Файлы: `src/agent/agent_execution_monitor.{hpp,cpp}`,
`src/keynodes/lifecycle_keynodes.hpp`,
`rules/rules_coalition_reconfiguration.scs`
(`action_monitor_request_resources`, `rule_monitor_request_resources`),
`concepts/sc_agent_realizations.scs` (`sc_agent_of_execution_monitor`),
`tests/test_agent_execution_monitor.cpp` (8 тестов). Карточка:
`agents_vault/AgentExecutionMonitor.md`. Комиссия:
`agents_vault/Execution Monitor Commission 14.12.2026.md`.

### 5.28. Повторная сверка агентного слоя (15.12.2026, комиссия + ратификация автора)

Протокол: `agents_vault/Reaudit Commission 15.12.2026.md`.

- **Строгий разбор чисел (`common/float_link_io.hpp`):**
  `ReadFloatLinkContent` требует полного потребления строки и конечности
  значения. Ранее `std::stof` без проверки хвоста принимал `"0.5abc"` и
  ISO-даты как числа, а `"nan"` отравлял EMA-обновления доверия.
- **Кардинальности (`AgentValidateCardinalityConstraint`):** `min` и
  `max` проверяются как неотрицательные целые (`max >= min`); мусор в
  непустой ссылке `max` теперь ошибка, а не молчаливое отключение границы.
- **Массовое переназначение (`AgentReassignOnResourceExhaustion`):**
  подзадачи в терминальных статусах (`completed`, `failed`, `cancelled`)
  пропускаются — `n_pend` не увеличивается без расхода `d_max`.
- **Снятие блокировки после разрешения конфликта
  (`AgentResolveByTrustWeighted`):** при переводе конфликта в `resolved`
  удаляются дуги `nrel_has_unresolved_conflict` именно на этот конфликт;
  сам конфликт и акт разрешения сохраняются в провенансе (статья,
  eq:integrated).
- **Подклассы пользователей (`AgentPublishResult`):** принадлежность
  `concept_user` проверяется общим хелпером `trust_utils::IsClassMember`
  (`common/relation_io.hpp`) по `nrel_inclusion` и `nrel_subdividing`,
  поэтому эксперты и конечные пользователи из реальных сценариев KB
  допускаются к публикации.
- **Ратифицировано автором (В1):** в `concepts/interactions.scs`
  введены `concept_factual_conflict` (semantic_inconsistency,
  logical_contradiction, constraint_violation_conflict,
  provenance_conflict) и `concept_preference_conflict` (value_conflict,
  interpretive_divergence). `AgentResolveByTrustWeighted` принимает
  только конфликт предпочтений; фактический или неклассифицированный
  конфликт завершается ошибкой (статья, §3.7).
- **Ратифицировано автором (В2):** `AgentReassignSubtask` при успешном
  выборе резерва снимает активную дугу `assigned_to` отказавшего
  (история хранится в прежнем акте распределения и `reassignment_event`),
  а `AgentDispatchReadySubtask` принимает статусы `proposed` и
  `reassigned`. Сквозной тест подтверждает полный цикл «отказ → резерв →
  выдача → результат резерва», при этом результат отказавшего отклоняется.
- **Ратифицировано автором (В3):** `AgentRecordStateTransition` при
  расходе `b_rem` или `d_rem` восстанавливает `N_ph` из начального
  состояния текущего цикла запроса (подъём по цепочке
  `concept_state_transition`), а не переносит исчерпанный остаток серии.
- **Техническая находка по sc-machine 0.10.5:** входящий итератор
  `CreateIterator5(NodeConstClass/Unknown, ConstCommonArc, classNode,
  ...)` теряет дуги таксономии на классовых узлах; исходящий итератор
  от корневого класса работает корректно — на нём и построен
  `IsClassMember`.

Проверки: **196/196 ctest**, `sc-builder --clear` чист (97 файлов),
страж формул OK (2899 sc-ссылок), self-test 8/8, продакшен `repo/` не изменён.

### 5.29. `AgentMediationLifecycleCoordinator` — пошаговый оркестратор жизненного цикла (15.12.2026, шаг 3 §7.1)

Реализован 35-й агент (протокол `agents_vault/Lifecycle Orchestrator
Commission 15.12.2026.md`, шаг 3): действие `action_advance_lifecycle`
выполняет один неблокирующий шаг конвейера по таблице §2 протокола,
сериализуя вызовы по запросу и читая топологию/события/классы действий из
KB-моста. Добавлены отношения параметров `nrel_assignment_threshold`,
`nrel_coalition_multiplicity`, `nrel_deadline`, `nrel_aggregation_strategy`,
`nrel_has_integrated_result`, исходы шага `concept_lifecycle_step_outcome`
и структурированный отказ `concept_processing_failure` (закрыт А8).
Сквозные тесты на реальной KB вскрыли и устранили два латентных дефекта:
- **`AgentExecutionMonitor`:** при отсутствии события вызывал
  `action.FormResult(ScAddr::Empty, valueLink)`, что бросает
  `InvalidParams` в `ScSet::Append` sc-machine 0.10.5; прежний тест
  проверял только запись индикатора, не `IsFinishedSuccessfully()`.
  Теперь без события возвращается только индикаторная ссылка, а
  `RunMonitor` в тесте проверяет успешное завершение.
- **`AgentAggregateResults`:** проверял принадлежность стратегии прямой
  дугой `concept_decision_aggregation_strategy -> strategy`, тогда как в
  KB все 10 стратегий входят через кортеж `nrel_subdividing`
  (`concepts/decisions.scs`). Переведён на `trust_utils::IsClassMember`
  (тот же класс дефекта, что Д5 в §5.28), добавлен тест
  `AcceptsStrategyFromKbSubdivisionTuple`.

Проверки: **211/211 ctest**, `sc-builder --clear` чист, страж формул OK
(2930 sc-ссылок), self-test 8/8, продакшен `repo/` не изменён.
Карточка: `agents_vault/AgentMediationLifecycleCoordinator.md`.

### 5.30. Сплошная повторная сверка всего слоя (29.12.2026)

Повод: запрос автора «перепроверь все наши агенты на ошибку,
корректность, доступность и правильность выполнения работы» с
эталонами — глава 2 (`part2.tex`) и опубликованная статья
OSTIS-2026. Прочитаны полностью все 35 C++-агентов (включая
координатор, 785 строк) и общее ядро (`allocation_predicates.hpp`),
проверена регистрация всех 35 агентов в `trust_module.cpp`.

Базовая линия до сверки: **211/211 ctest**, страж дрейфа формул OK
(2930 sc-ссылок сверено с part2.tex), `sc-builder --clear` чист,
базовая численность KB не изменилась.

Подтверждено согласованным с эталонами (без правок):
- карта событий `AgentExecutionMonitor` (timeout / (b=0 ∧ d=0) →
  depth_exhausted / (b=0 ∧ d>0) → budget_exhausted) — один в один с
  правилом `rule_monitor_request_resources` в KB и приоритетом
  `rule_refuse_on_timeout` независимо от Φ;
- EMA-обновления доверия: единый η ∈ (0,1), умолчание 0.10
  (KB: «типично 0.10»), выбираемый аргументом, строгий разбор чисел;
- свёртка доверия `AgentAggregateTrust` с весами 1/4 (ратификация
  13.12, TR3);
- четыре конъюнкта `assignable` в `CollectAdmissible`
  (match ≥ θ, ресурсы, семантический контракт с проекцией и
  политикой, активная запись реестра с политикой) — eq:assign гл. 2;
- `AgentRecordStateTransition`: расход b_rem/d_rem только здесь,
  восстановление N_ph от начала цикла (Statement 1, §3.8 статьи),
  терминальные статусы подзадач в n_pend;
- причины отказа координатора ⊆ C_fail гл. 2 (Ambiguous,
  No_Competence, Constraint_Violation, Unresolved_Conflict,
  Access_Denied, Timeout, Temporarily_Unavailable); рекомендация ρ
  покрывается двумя классами KB (clarification_request,
  restorative_action) — расширение ⊥ не требуется;
- посттерминальное обновление t_rel только по наблюдаемым исходам
  (§3.9, шаг 10): частичный результат завершённой подзадачи
  (ν_rel = 1) либо акт отказа (ν_rel = 0), без результата —
  пропуск;
- AgentResolveByTrustWeighted: гейт только
  concept_preference_conflict, снятие has_unresolved_conflict именно
  с разрешённого конфликта, сохранение акта разрешения и объяснения
  в провенансе (eq:integrated статьи);
- AgentPublishResult: допуск по constraint_integrated_result
  (verified ∧ explained_by ∧ ¬unresolved), функциональный
  delivered_to, подклассы concept_user через nrel_inclusion/
  nrel_subdividing;
- DFS ацикличности (onStack/visited), BFS провенанс-цепочки к
  запросу, мера Ву—Палмера с локальным корнем таксономии
  (depth = 1) — без замечаний.

Зарегистрировано (код не менялся):
- **К1 (на ратификацию):** ветвь разрешения конфликта предпочтений
  недостижима в жизненном цикле — `StepAggregation` идёт напрямую в
  x_clar/отказ, не вызывая `AgentResolveByTrustWeighted`;
  протокол `agents_vault/Conflict Resolution Routing Commission
  29.12.2026.md`. Порождающего источника конфликтов в контуре нет
  (экземпляры входят из сценариев/внешних источников) — известный
  семантический шов, не дефект агента.
- **К2 (наблюдение, не дефект):** `AgentAggregateTrust` не клампит
  компоненты в [0,1] — инвариант гарантируется единственными
  писателями (EMA-агенты со старта из 0); `StepAssignment` не
  проверяет индикатор redispatch после вызова dispatch-агента
  (безошибочное завершение с 0 уже корректно обрабатывается циклом).

Проверки после сверки: **211/211 ctest**, страж формул OK (2930
sc-ссылок), `sc-builder --clear` чист, продакшен `repo/` не изменён.

### 5.31. Ветвь разрешения конфликтов предпочтений в координаторе (29.12.2026, К1 ратифицировано)

Протокол `agents_vault/Conflict Resolution Routing Commission
29.12.2026.md` ратифицирован автором; реализована недостижимая ветвь
§3.7 статьи в `AgentMediationLifecycleCoordinator`:
- `StepAggregation` при интегрированном результате с
  `nrel_has_unresolved_conflict` классифицирует конфликты: все —
  `concept_preference_conflict` (и не `concept_factual_conflict`) и
  стратегия запроса `concept_strategy_trust_weighted` → вызов
  `AgentResolveByTrustWeighted` (группа частичных результатов, конфликт,
  контекст); при полном успехе запрос переключается на интегрированный
  результат резолвера (с объяснением `resolves_conflict`) и шаг идёт в
  `x_verify`. Фактический конфликт, несовместимая стратегия или неудача
  разрешения — прежний путь `x_clar`/отказ `Unresolved_Conflict`.
- Существующий чистый IR запроса больше не агрегируется повторно:
  шаг сразу переходит в `x_verify`.
- Техническая поправка: sc-machine `FormResult` добавляет элементы
  без ролей, поэтому IR читается по классу `concept_integrated_result`
  из структуры результата суб-действия, а не через `rrel_1`; убран
  неоднозначный поиск `FindIntegratedResult` по группе (у частичных
  результатов может оставаться `integrated_in` от IR предыдущей
  попытки).
- Детектирование конфликтов остаётся внешним шовом платформы: агент
  агрегации конфликты не создаёт; ветвь срабатывает на конфликтах,
  овеществлённых на IR (scp-правилами или внешним анализом).

Новые тесты (4): разрешение предпочтения по доверию → `x_verify`;
фактический конфликт → `x_clar` без вызова резолвера; предпочтение при
нерелевантной стратегии → `x_clar`; чистый IR без повторной агрегации →
`x_verify`. Регрессия полного пайплайна и моста реальной KB зелёные.

Проверки: **215/215 ctest**, страж формул OK (2930 sc-ссылок),
`sc-builder --clear` чист, продакшен `repo/` не изменён.

## 6. Сильные стороны реализации

Раздел не менялся — актуален для всех агентов независимо от статуса выше.

### 6.1. Проверяемые атомарные действия

Каждый агент является `ScActionInitiatedAgent`, проверяет наличие
аргументов и завершает действие с ошибкой при некорректном вызове. Это
делает контракты агентов явными и упрощает тестирование.

### 6.2. Актуальный вектор доверия

Четыре агента обновляют компоненты `T(s,τ)=⟨t_rel,t_acc,t_sec,t_tr⟩`, а
`AgentAggregateTrust` строит агрегированную оценку. Состав компонент
соответствует актуальной модели доверия в диссертации.

### 6.3. Базовый контур кооперативного исполнения

Связка из трёх агентов демонстрирует полезную цепочку: готовая подзадача →
диспетчеризация → получение частичного результата → завершение подзадачи →
передача результата зависимой подзадаче. Эту связку следует сохранить как
часть будущего состояния `x_exec`.

### 6.4. Наличие интеграционных тестов

`tests/test_integration_request_pipeline.cpp` проверяет последовательную
работу нескольких агентов (2 сценария). Хорошая основа, которую нужно
расширить до сценариев актуальной модели с загрузкой реальной KB (§7.7).

## 7. Осталось сделать

Пункты, где сам агент (или отсутствующая подсистема) не менялся вовсе, или
менялась только смежная онтология без изменения агента.

### 7.1. Нет агента-оркестратора жизненного цикла (было: п.6.1)

В актуальной модели запрос проходит состояния:

```text
x_int → x_plan → x_assign → x_exec → x_aggregate → x_verify → x_present
  │                                      │             ├→ x_partial
  └──────────────────────────────→ x_clar └─────────────└→ x_refuse
```

и имеет два различных восстановительных цикла:

```text
x_exec   ──переназначение, b_q──> x_assign
x_assign ──перепланирование, d_max──> x_plan
```

Нет агента, который хранит и изменяет состояние обработки, проверяет
допустимость перехода, выбирает следующий агентный шаг, отличает
переназначение от перепланирования и обеспечивает достижение терминального
исхода.

**Требуется:** `AgentMediationLifecycleCoordinator` или совокупность строго
согласованных агентов переходов состояний. Крупнейший оставшийся разрыв —
от него зависят и §7.3, и §7.5 ниже.

**Онтологическая база уже готова:** `R_ctrl`
(`relations/relations_control.scs`), `ExecutionAct`/`AuditRecord`
(`concepts/execution_acts.scs`), `ProcessingPlan`/`PlanVersion`/`b_q`/
`d_max` (`concepts/processing_plan.scs`), состояния жизненного цикла
(`concepts/mediation_lifecycle.scs`) — всё это существует в KB, но ни один
агент это не читает и не проверяет.

**Частично закрыто §5.20** (03.09.2026): `AgentRecordStateTransition`
механически фиксирует уже принятое решение о переходе (проверяет
`nrel_transitions_to` и `b_rem`, строит пакет провенанса перехода) для
участка `x_exec`/`x_assign`/`x_aggregate`/`x_verify` — но не решает,
какой переход выбрать и когда, и не покрывает остальные 9 состояний
и цикл перепланирования.

**Спроектировано комиссией 15.12.2026** (протокол
`agents_vault/Lifecycle Orchestrator Commission 15.12.2026.md`): после
открытых дебатов единогласно выбран неблокирующий пошаговый sc-агент
`AgentMediationLifecycleCoordinator` (`action_advance_lifecycle`) с
сериализацией по запросу и чтением маршрута из KB. Автором ратифицированы:
рёбра `x_0 → x_clar` и `x_replan → x_clar`, 7-й код отказа
`concept_cause_temporarily_unavailable`, канонический маршрут тактов 3–4
в `scenario_lifecycle_recovery.scs`, сброс `N_ph` при строгом убывании Φ
(включая убывание `n_pend`) и онтологический мост «процесс → агент →
действие». **Шаг 1 выполнен 15.12.2026:** онтологический мост «состояние → процесс
(`nrel_activates_process`) → семейство `agent_*` (`nrel_implements_process`)
→ реализация `sc_agent_of_*` (`nrel_agent_realization`) → действие
`action_*` (`nrel_sc_agent_action_class`) и 21 декларативное правило
переходов со сторожами `concept_lifecycle_guard` добавлены в KB
(`concepts/sc_agents.scs`, `concepts/sc_agent_realizations.scs`,
`rules/rules_mediation_orchestration.scs`). Заодно исправлен обход
кортежей разбиений `nrel_subdividing` в `trust_utils::CollectSubclasses`
и добавлен тест `LoadRealKbTest.LifecycleBridgeConnectsStatesToActionsAndValidRules`
(197/197 ctest). **Шаг 2 выполнен 15.12.2026:** в
`concepts/processing_plan.scs` ратифицировано отношение
`nrel_remaining_pending_subtasks` (снимок `n_pend(x)` на состоянии);
`AgentRecordStateTransition` считает незавершённые подзадачи запроса
(`nrel_decomposed_into` без терминальных `completed`/`failed`/`cancelled`),
записывает снимок в новое состояние и сбрасывает `N_ph` к исходному лимиту
цикла при строгом убывании `n_pend` наряду с расходом `b_rem`/`d_rem`
(201/201 ctest). **Шаг 3 выполнен 15.12.2026:** добавлен
`AgentMediationLifecycleCoordinator` (§5.29) с сериализацией по запросу,
резолвом суб-агентов и событий через KB-мост, явными исходами
`Transitioned`/`WaitingExternal`/`WaitingSeam`/`Terminal`/`Refused`,
структурированным отказом `⟨c, ϱ, a⟩` (А8) и посттерминальным обновлением
доверия. Попутно исправлены латентные дефекты `AgentExecutionMonitor` и
`AgentAggregateResults` (§5.29). Сквозной маршрут до `x_present`
подтверждён на реальной KB (211/211 ctest). Далее — шаг 4: расширение
сквозных тестов §7.7 п. 2–10.

### 7.2. Провенансный агент не разделён на подсистему (было: часть п.6.7)

Правило `rule_compute_pi_metrics` требует не только создания нарушения при
`π<1` (сделано, §5.3), но и разделения ответственности:

```text
AgentComputePiMetric              → вычисляет метрику (есть);
AgentProvenanceCompletenessValidator → создаёт нарушение полноты (есть, слито с вычислением);
AgentProvenanceRegistrar          → создаёт стандартные записи происхождения (нет);
AgentProvenanceRecovery           → восстанавливает пропущенный след либо маркирует unverifiable (нет).
```

Третья строка теперь частично закрыта: `AgentRecordProvEntity`/
`AgentRecordProvActivity` (§5.15, §5.16) создают именно «стандартные
записи происхождения» — PROV-O триаду `concept_prov_entity`/
`_activity`/`_agent` для результата и производящей его деятельности.
Не хватает по-прежнему автоматического триггера (оба агента вызываются
явно, а не по событию появления результата/исполнения процесса) и
самой `AgentProvenanceRecovery` (`rule_fill_missing_provenance` —
эвристика без алгоритма, остаётся PARTIAL). Единого агента с именем
`AgentProvenanceRegistrar` в проекте нет — есть отдельные `AgentRecordProvEntity`/
`AgentRecordProvActivity`, тот же паттерн, что и у `AgentVerifyResult`
(§7.5): заявленная область разделена между несколькими существующими
агентами.

### 7.3. `AgentDispatchReadySubtask` не подтверждает допустимость исполнения (было: п.6.3)

Агент считает подзадачу готовой, если назначен исполнитель, статус равен
`proposed`, а все зависимости завершены — и корректно реализует именно это:
у `rule_dispatch_ready_subtask` в KB нет условия допустимости вообще, кроме
этих трёх. Он не проверяет: контекстную совместимость; профиль
возможностей; доступность исполнителя; разрешение передачи данных;
действительность версии плана; наличие бюджета и политики исполнения.
Также генерируемый `KnowledgeExchangeAct` не содержит `rrel_context` и
`rrel_timestamp` — источник для них не определён.

**Обновлено 13.09.2026:** блокировка снята — `AgentAllocateSubtasks`
(§5.21) реализован и устанавливает допустимость назначения (три
конъюнкта из четырёх) до выдачи подзадачи. Сам `AgentDispatchReadySubtask`
не менялся: пересчитывать `assign(σ,s)` при выдаче по-прежнему означало
бы дублировать распределителя, а недостающее — доверие к тому, что
назначение построено допустимым образом — теперь обеспечивается тем, что
`nrel_assigned_to` порождается только распределителем. Открытым остаётся
связывание выдачи с актом `concept_process_allocation` (проверка, что
назначение сделано именно распределителем, а не фикстурой) и
`rrel_context`/`rrel_timestamp` у `KnowledgeExchangeAct` — источник
времени в проекте по-прежнему не определён.

**Проверено по гл. 2 диссертации (part2.tex, формула допустимости
назначения):**
`assign(σ,s)=1 ⟺ match(σ,s|C)≥θ ∧ valid(C,L_s)=1 ∧ permit(view(C,s),s,C)=1
∧ available(s,C)=1`. Полная проверка допустимости — работа
`agent_task_allocator`/`AgentAllocateSubtasks` (§7.5, не реализован):
пересчитывать `assign(σ,s)` заново при выдаче означало бы дублировать
распределителя, которого в проекте нет — у агента нет ни контекста `C`, ни
сигнала `available(s,C)`.

**Сделана только смежная онтологическая правка:** сама формула
`assign(σ,s)` в KB (`concepts/capabilities.scs`,
`affirmation_assign_admissibility`) была устаревшей (содержала только
`match ≥ θ ∧ valid(C,L_s)`, без `permit`/`available`) — актуализирована
под текущую редакцию гл. 2. Агент при этом не менялся.

### 7.4. Агрегация доверия не имеет контекста, версии и провенанса (было: п.6.6)

`AgentAggregateTrust` получает пять узлов и записывает число в первый
найденный или новый link. Значение не связано явно с участником сообщества,
типом задачи, версией контекста, временной меткой, основанием вычисления,
версией весовой политики.

**Исследовано, архитектурно заблокировано.** По гл. 2 `T(s,τ)` отнесён к
управляющим отношениям `R_ctrl`, а не к провенансным `R_prov` — навешивать
сюда `ProvenanceRecord` значило бы нарушать уже зафиксированный домен
`nrel_has_provenance` (`concept_processing_result ∪ concept_audit_record`,
`relations/relations_provenance.scs`). "Версия весовой политики" по гл. 2 —
фиксированный экспериментальный параметр раздела верификации диссертации,
а не факт, записываемый в KB при каждом вызове. Связь с участником/типом
задачи технически уже доступна через существующие `nrel_has_trust_level` и
`nrel_trust_for_task` (`relations/relations_trust.scs`), но делать их
обязательными в этом агенте сломало бы текущее использование `trust_level`
в тестах и сценариях (создаётся заранее непривязанным), а сама формула
`rule_aggregate_trust` такого условия не ставит. Требует архитектурного
решения (например, версионирование `trust_level` по `τ`), а не точечной
правки агента.

### 7.5. Отсутствующие агенты (было: §7)

| Агент / действие | Назначение |
|---|---|
| `AgentInterpretRequest` | Формирует намерение, выявляет неоднозначность и инициирует уточнение. |
| `AgentBuildPlan` | Строит DAG подзадач и создаёт исходную версию плана. |
| `AgentValidatePlan` | Проверяет ацикличность, полноту и допустимость плана. |
| ~~`AgentAllocateSubtasks`~~ | Выбирает исполнителей по `match`, политикам доступа и доступности — **реализован 13.09.2026, перенесён в §5.21**; блокировка §7.3 снята, §7.4 остаётся архитектурной. |
| `AgentExecutionMonitor` | Отслеживает завершение, тайм-аут, недоступность и нарушения — **реализована оценка сторожей 14.12.2026, перенесён в §5.27** (порождает события timeout/budget_exhausted/depth_exhausted; переходы и отказ — оркестратор). |
| `AgentReassignSubtask` | Использует бюджет `b_q`, меняет исполнителя, не меняя структуру плана — **вычислимая часть реализована 14.12.2026, перенесён в §5.25** (гейт `b_rem > 0`; списание `b_rem` — у `AgentRecordStateTransition`). |
| `AgentReplanRequest` | Использует `d_max`, создаёт новую версию плана — **ЗАБЛОКИРОВАН 14.12.2026** (`Replan and Escalation Commission`): (1) перестроение структуры T(q) требует библиотеки шаблонов декомпозиции (§5.17), без неё версия pv' была бы пустой копией неизменной структуры с впустую расходуемым `d_rem`; (2) правило сброса `b_rem` после перепланирования в тексте не задано. См. Implementation Backlog, «Article Compliance Gaps» п. 3. |
| `AgentRegisterExecutionAudit` | Создаёт `ExecutionAct`, `AuditRecord`, `ProvenanceRecord` — частично закрыто `AgentRegisterPartialResult` (§5.1). |
| `AgentAggregateResults` | Создаёт кандидат итогового результата из частичных результатов — **реализован 13.12.2026, перенесён в §5.23**. |
| `AgentVerifyResult` | Проверяет ограничения, объяснение, провенанс и конфликты. |
| `AgentResolveConflict` | Создаёт `ConflictResolutionAct`, выбирает стратегию и фиксирует основания — частично закрыто `AgentResolveByTrustWeighted` (§5.2, только стратегия доверия). |
| `AgentPublishResult` | Допускает представление результата пользователю только из допустимого состояния — **реализован 13.12.2026, перенесён в §5.24**. |
| `AgentEscalateToHuman` | Передаёт спорный либо критичный случай человеку или эксперту — **реализован 14.12.2026, перенесён в §5.26** (конфликт остаётся `unresolved` до ответа человека). |

`AgentBuildExplanation` из этого списка перенесён в §5.6 — реализована
структурная реификация, семантическое наполнение (агрегация/различия/
минимальное изменение) осталось открытым. Часть заявленной области
`AgentVerifyResult` — explanation + conflicts (`rule_validate_integration`) —
закрыта отдельным агентом `AgentValidateIntegration` (§5.7); ограничения
и провенанс из той же строки покрываются независимо
`AgentValidateCardinalityConstraint` (§5.4) и `AgentComputePiMetric`
(§5.3). Единого агента с именем `AgentVerifyResult` в проекте нет —
его заявленная область разделена между тремя существующими агентами,
каждый из которых закрывает её лишь частично. Аналогично, часть заявленной
области `AgentValidatePlan` — «проверяет ацикличность» — закрыта
`AgentCheckAcyclicity` (§5.11, `rule_check_acyclicity`); «полнота» и
«допустимость плана» (`rule_assignment_admissibility`,
`rules_allocation.scs`) остаются нереализованными — тот же класс
блокировки, что у §7.3/§7.4.

### 7.6. Архитектурная реорганизация модуля (было: §8)

Текущее имя `TrustModule` и библиотека `ostis-ps-trust` не отражают
фактический состав агентов: в модуле уже находятся доверие, безопасность,
целостность, провенанс, интеграция и кооперативное исполнение.

**Рекомендация аудита:** после появления жизненного цикла перейти к одному
модулю `MediatorModule` (trust/lifecycle/execution/provenance/integrity/
integration/security) — не меняет архитектурный замысел, но устраняет
ложное впечатление, что реализован только доверительный модуль. Не
реализовано.

### 7.7. Сквозные тесты на реальной KB (было: п.9.2)

Текущие тесты проверяют корректность C++-алгоритмов на программно
сгенерированных sc-элементах — это не доказывает согласованность с
реальной KB `ostis_kb_user_ecosystem` (§6.4 — интеграционные тесты есть, но
без загрузки KB). Не хватало:

1. ~~Теста загрузки реальной KB и поиска всех keynodes.~~ — ✅ **сделано**
   2026-09-03, `tests/test_load_real_kb.cpp`. Единственный из десяти пунктов,
   не зависящий от отсутствующего оркестратора жизненного цикла (§7.1) —
   остальные девять требуют сквозного маршрута запроса, которого без него
   нет. Технически нетривиален: `ScKeynode::Initialize`
   (sc-memory/sc_keynodes.cpp) резолвит идентификаторы по схеме
   find-OR-CREATE, а не find-or-fail, и делает это безусловно внутри
   `ScMemory::Initialize()` для вообще всех статически сконструированных
   в процессе `ScKeynode` — значит, проверка `IsElement(...)` после
   инициализации не может отличить «уже существовало» от «только что
   молча создано». Решение — сравнение общего количества элементов KB:
   `tools/kb_baseline_counter.cpp`, отдельный исполняемый файл,
   собираемый ТОЛЬКО с `sc-machine::sc-memory` (ни один из
   `src/keynodes/*.hpp` проекта в него не слинкован), даёт «базовую»
   численность — KB плюс встроенные keynodes sc-machine, но без единого
   keynode этого проекта. Основной тест грузит ту же самую сборку KB, но
   уже со всем `TrustModule` (значит, со всеми keynodes проекта), и
   сравнивает счётчик с базовым — расхождение означало бы, что какой-то
   `*_keynodes.hpp`-идентификатор разошёлся с реальной KB (опечатка,
   переименованная связь) и был молча досоздан вместо резолва.
   Копия KB для теста собирается `sc-builder`ом в
   `${CMAKE_BINARY_DIR}/kb_test_repo` — внутри build-дерева, отдельно от
   продакшен-каталога `ostis_ps_user_ecosystem/repo/`, который реально
   раздаёт sc-server; загружается с `clear=SC_FALSE` и выгружается с
   `saveState=SC_FALSE`, то есть никогда не мутирует и не стирает ничего
   за пределами своей одноразовой копии — проверено явно: контрольная
   сумма `repo/` до и после сборки идентична.
2. ~~Успешного сквозного маршрута от запроса до `x_present`.~~ — ✅ на
   реальной KB: `CoordinatorUsesRealKbBridgeToAdvanceLifecycle`
   (x_plan → x_assign → x_exec → x_aggregate → x_verify → x_present
   с публикацией delivered_to).
3. ~~Неоднозначного запроса и перехода в `x_clar`.~~ — ✅ там же
   (ветвь rule_lifecycle_accept_ambiguous из KB).
4. Тайм-аута исполнителя и переназначения с уменьшением `b_q` — ветвь
   переназначения с уменьшением `b_q` закрыта сквозным тестом
   `AgentReassignSubtask` + `AgentRecordStateTransition` (§5.25), событие
   `concept_event_timeout` порождается `AgentExecutionMonitor` (§5.27);
   переход в отказ по тайм-ауту с кодом `Timeout` — ✅ на реальной KB:
   `RefusesOnTimeoutWithStructuredCauseOnRealKb` (29.12.2026).
5. ~~Исчерпания `b_q` и перехода к перепланированию.~~ — ✅ на реальной
   KB: `ReplansWhenReassignmentBudgetExhaustedOnRealKb` (расход d_max
   1 → 0 на переходе execution → replanning).
6. ~~Исчерпания `d_max` и структурированного отказа `⟨c,varrho,a⟩`.~~ —
   ✅ на реальной KB: `StructuredRefusalWhenRecoveryResourcesExhaustedOnRealKb`
   (отказ No_Competence с рекомендацией ρ и аудитом).
7. ~~Неразрешённого конфликта и запрета публикации результата.~~ — ✅ на
   реальной KB: `UnresolvedConflictBlocksPublicationOnRealKb`
   (constraint_integrated_result; после снятия конфликта публикация
   проходит).
8. Разрешённого конфликта, сохранённого в провенансе — ✅ юнит-уровень:
   `ResolvesPreferenceConflictByTrustAndAdvancesToVerification` (§5.31,
   К1) плюс прямые тесты `AgentResolveByTrustWeighted`; на реальной KB
   порождающий детектор конфликтов остаётся внешним шовом платформы.
9. Запрета доступа — ✅ на реальной KB:
   `RefusesAccessDeniedWhenUserDoesNotFormulateRequestOnRealKb`
   (отказ Access_Denied в x_verify). Часть «отсутствия передачи
   персональных данных» покрыта проекциями view(C,s) и гейтами
   публикации на юнит-уровне; отдельный real-KB сценарий не выделен.
10. ~~Проверки, что каждый `ExecutionAct` имеет `AuditRecord` и
    `ProvenanceRecord`.~~ — ✅ на реальной KB:
    `ExecutionActCarriesAuditAndProvenanceOnRealKb`.

Пункты 2–7, 9 (часть), 10 закрыты сквозными тестами на реальной KB
29.12.2026 (6 новых тестов, класс `RealKbLifecycleHarness` в
`tests/test_load_real_kb.cpp`); п. 8 закрыт на юнит-уровне (§5.31).
Не закрываются точечно: порождающий детектор конфликтов (внешний шов
платформы) и сценарий непередачи персональных данных на real-KB —
тем же классом внешних швов, что и остальные семантические
источники.

### 7.8. Сквозные сценарии на реальной KB (29.12.2026)

Класс `RealKbLifecycleHarness` в `tests/test_load_real_kb.cpp`:
подписка всех 16 агентов конвейера и построение экземпляров запросов
по онтологии реальной KB (тестовая копия `kb_test_repo`, продакшен
`repo/` не трогается). Шесть новых сквозных тестов закрывают пп. 4–7,
9 (отказ в доступе) и 10 §7.7; пп. 2, 3 уже закрыты тестом моста
координатора (15.12.2026), п. 8 — юнит-тестами К1 (§5.31). Итог:
**221/221 ctest**, страж формул OK (2930 sc-ссылок), `sc-builder --clear`
чист.

## 8. Рекомендуемый порядок доработки

### Этап 1. Онтология — в основном готово

Все шесть исходных пунктов Этапа 1 (`R_ctrl`; разведение `AuditRecord`/
`ProvenanceRecord`; `ExecutionAct`/`ProcessingPlan`/`PlanVersion`;
состояния жизненного цикла; `b_q`/`d_max`; модель конфликта) уже
присутствуют в KB, а формула `assign(σ,s)` актуализирована под текущую
гл. 2 во всех пяти местах KB (коммит `3b77856`, §5.21; первичная правка
§7.3 затронула лишь одно место из пяти и была дополнена 13.09.2026).
Решающих агентов оркестрации жизненного цикла по-прежнему нет — этим
объясняется блокировка §7.1 и §7.5.

### Этап 2. Актуализация существующих агентов — сделана частично

Из шести исходных пунктов: диапазоны доверия (§4.1), разрешение конфликтов
отдельным актом (§5.2) и регистрация в CTest (§4.2) — сделаны; регистрация
результата под `ExecutionAct` — сделана (§5.1), диспетчеризация — нет
(§7.3); аудит/провенанс встроены в регистрацию результата и проверку
полноты провенанса, но не в диспетчеризацию, агрегацию доверия и
детектирование инцидента; детектирование инцидента получило
классификацию, но не связь с управляющей реакцией (§5.5).

### Этап 3. Контур жизненного цикла — начат

1. Координатор состояний (§7.1) — Фаза 1 сделана (§5.20), решающая
   часть нет.
2. Построение и валидация плана (§7.5) — не начато.
3. Назначение, мониторинг и восстановление (§7.5) — **назначение
   сделано** (§5.21, `AgentAllocateSubtasks`); мониторинг
   (`AgentExecutionMonitor`) и восстановление
   (`AgentReassignSubtask`/`AgentReplanRequest`) не начаты.
4. Верификация, объяснение и публикация (§7.5) — структурная реификация
   объяснения (§5.6) и проверка explanation+conflicts перед публикацией
   (§5.7) уже сделаны; проверка ограничений/провенанса встроена в §5.3/§5.4
   отдельно, а не в единый `AgentVerifyResult`; сама публикация — нет.
5. Интеграционные тесты на реальной KB (§7.7).

## 9. Минимальный критерий готовности агентного слоя

Не менялся — остаётся целевым чек-листом:

- каждый существенный этап обработки связан с состоянием жизненного цикла — механизм фиксации есть (`AgentRecordStateTransition`, §5.20), но только для уже покрытого участка `x_exec`/`x_assign`/`x_aggregate`/`x_verify`, и ничто пока не решает, когда его вызывать;
- назначение проверяет возможности, контекст, доступность и политику доступа;
- каждый факт исполнения фиксируется как `ExecutionAct`, `AuditRecord` и `ProvenanceRecord`;
- переназначение и перепланирование используют разные ресурсы `b_q` и `d_max`;
- конфликт не приводит к автоматической публикации результата;
- публикация возможна только после верификации, объяснения и отсутствия неразрешённого конфликта — предикат вычисляется (`AgentValidateIntegration`, §5.7) и потребляется публикацией (`AgentPublishResult`, §5.24), которая проверяет его перед фиксацией `delivered_to` — **выполнено**;
- отказ содержит код, `varrho` и запись аудита;
- значения доверия не выходят за `[0,1]` — **выполнено** (§4.1);
- все тесты запускаются через CTest — **выполнено** (§4.2);
- есть сквозные тесты с фактически загруженной онтологией — не выполнено (§7.7).

## 10. Итоговое решение

Существующие агенты — ценный и рабочий задел, переписывать их не нужно.
Из десяти пунктов раздела о критических разрывах (было §6.1–6.10): три
закрыты полностью (§4), пять — частично, с явно очерченным остатком (§5),
два (диспетчеризация и агрегация доверия) уперлись не в отсутствие
онтологии, а в отсутствие координатора/распределителя — их нельзя закрыть
точечной правкой агента без архитектурного решения по жизненному циклу.

Единственный оставшийся разрыв, который требует именно нового кода (а не
актуализации существующего), — координатор жизненного цикла (§7.1) и
связанные с ним отсутствующие агенты (§7.5), в первую очередь
`agent_task_allocator`, от которого зависят и диспетчеризация (§7.3), и
агрегация доверия (§7.4).

Первый срез этого разрыва закрыт (§5.20, 03.09.2026): механическая
фиксация перехода состояния для уже покрытого участка конвейера. Это
целенаправленно не решающий оркестратор — выбор, КОГДА и НА КАКОЕ
состояние переходить, по-прежнему нигде не реализован, и именно это,
а не механика фиксации, остаётся содержательным ядром §7.1.
