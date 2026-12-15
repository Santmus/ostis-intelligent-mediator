# Комиссия: проектирование оркестратора жизненного цикла (§7.1 AGENTS_AUDIT)

**Дата:** 15.12.2026
**Повод:** запрос автора «давай сначала спроектируем оркестратор жизненного
цикла путем согласованием комиссией» и проведения открытых дебатов по
выбору архитектурной формы.
**Регламент:** формализатор, онтолог, архитектор агентного слоя,
верификатор, методолог. Первоисточники: статья OSTIS-2026
(`kazachenka_OntolMoUIwCoISiIE.tex`, §3.4–3.9, §4, Table `tab:agents`,
Statement 1), гл. 2 (`part2.tex`), KB (`ostis_kb_user_ecosystem`),
исходный код sc-machine 0.10.5 (`ostis-web-platform/sc-machine`).

## 1. Итоговый вердикт дебатов (принят единогласно)

**Оркестратор — неблокирующий пошаговый sc-агент
`AgentMediationLifecycleCoordinator`** с действием
`action_advance_lifecycle`, работающий в связке с чистой C++-функцией
выбора шага (гибрид 1+3а) и чтением топологии автомата из KB. Внешние
системы в `x_exec` обмениваются результатами через sc-память (blackboard);
продолжение цикла после внешнего события или таймера запускается новым
вызовом `action_advance_lifecycle`. Синхронный цикл до терминала в одном
`DoProgram` и свободный рой агентов, подписанных на `nrel_has_state`,
отклонены.

### 1.1. Факты из кода sc-machine 0.10.5 (проверено архитектором)

- События дуг (`sc_event_after_generate_outgoing_arc` и др.) исполняются
  **асинхронно** в общем `GThreadPool` (`sc_event_queue.c:191-210`,
  `:64-113`), ограниченном числом физических ядер
  (`sc_memory_params.h:14-15`). На каждое событие создаётся новый
  экземпляр C++-класса агента (`sc_agent_manager.tpp:437`), поэтому
  состояние цикла нельзя хранить в полях агента — только в sc-памяти.
- Вложенный `GenerateAction(...).InitiateAndWait(...)` внутри `DoProgram`
  (`sc_action.cpp:159-182`, `sc_event_wait.cpp:19-38`) при свободных
  потоках пула работает без дедлока и без рекурсии стека. Однако при
  заполненном пуле (например, несколько параллельных координаторов)
  родитель просыпается по таймауту (`false`), освобождает поток, а
  вложенное действие исполняется **позже как «зомби»**, мутируя БЗ уже
  после зафиксированного отказа/таймаута.
- Транзакций и CAS в sc-machine нет (`sc_agent_manager.tpp:371`):
  `AgentRecordStateTransition` без сериализации по `requestAddr` допускает
  гонку двух параллельных шагов с двойным списанием `b_rem`/`d_rem`.
- Предметный отказ агента (`AgentReassignSubtask`, `AgentPublishResult`)
  кодируется индикатором `0.0f` при `FinishSuccessfully()`, поэтому
  проверки только `IsFinishedSuccessfully()` недостаточно.
- Известный баг платформы (`RUNNING_AGENTS.md:98-110`): удаление узла
  завершённого действия после `InitiateAndWait` роняет `sc-server` —
  узлы действий не стирать.

### 1.2. Атака на варианты и компромисс

- **Вариант 1 (пошаговый sc-агент):** прямо реализует «finite fixed phase
  controller» из Statement 1, не занимает поток в ожидании в `x_exec`,
  детерминированно тестируется через `InitiateAndWait`. Риски:
  голодание пула при глубокой вложенности `InitiateAndWait`, гонка
  параллельных вызовов и вырождение в захардкоженный `switch` по KB.
- **Вариант 2 (автономный агент / рой на подписках):** асинхронная
  каскадная обработка событий одного запроса разными потоками пула ведёт
  к гонкам, двойному вызову агентов, штормам задач и петлям на
  непотребляемых фактах без расхода `b_rem`/`d_rem`/`N_ph`. Автономный
  цикл до терминала блокируется на `x_exec`, ожидая внешние системы.
- **Вариант 3 (внешний C++-контроллер):** невидим для механизмов
  самоописания OSTIS (`sc_agent_realizations.scs`), не порождает
  sc-действий в графе и противоречит event-driven модели §4 статьи.
  При этом чистая C++-функция выбора шага **внутри** sc-агента полезна
  для изоляции и тестирования логики.
- **Условия безопасности выбранного варианта:** сериализация шагов по
  `requestAddr` (блокировка на запрос в модуле); проверка
  `InitiateAndWait` + `IsFinishedSuccessfully` + предметного индикатора;
  запрет рекурсивного самовызова `action_advance_lifecycle` изнутри
  `DoProgram`; отсутствие ретраев без смены состояния или убывания Φ.

## 2. Выровненная карта конвейера (по `nrel_activates_process` в KB)

Замечание онтолога-девил-адвоката принято: черновая таблица §1 первой
редакции была смещена на одно состояние относительно
`concepts/mediation_lifecycle.scs:512-519` и ссылалась на несуществующее
ребро `x_plan → x_replan`. Ниже — каноническое соответствие:
процесс выполняется **внутри** активирующего его состояния.

Обозначения: **О** — вызывает существующего агента; **Ш** — внешний шов
(нет вычислимой формулы, артефакт/факт предоставляется вызывающей
стороной).

| Состояние (активируемый процесс) | Логика шага оркестратора | Переходы |
|---|---|---|
| `x_0` (приём; процессов нет) | Проверка допуска (статья, Def. `qvalid`): автор `formulates`, валидность. **Ш:** NLP-интерпретация не выполняется оркестратором; если запрос уже разрешён (`ResolvedUserRequest` + `Intent` + `Goal`), интерпретация будет подтверждена в `x_int`; неоднозначный валидный запрос сразу уходит в `x_clar` (ребро добавлено), невалидный — в `x_refuse` (`Ambiguous`/`Access_Denied`). | `x_0 → x_int`; `x_0 → x_clar`; `x_0 → x_refuse`; `x_0 → x_cancel` |
| `x_int` (`concept_process_interpretation`) | **Ш:** результат `AgentInterpretRequest` (намерение, цель, неоднозначность). **О:** проверка `constraint_resolved_request_intent` для `ResolvedUserRequest`. При неоднозначности — `x_clar`. | `x_int → x_plan`; `x_int → x_clar`; `x_int → x_refuse`; `x_int → x_cancel` |
| `x_plan` (`concept_process_decomposition`) | **Ш:** `AgentBuildPlan` предоставляет `ProcessingPlan` + `PlanVersion` + `T(q)`. **О:** `AgentCheckAcyclicity` по `nrel_subtask_depends_on`. При отсутствии плана — `WaitingSeam` (не тратя ресурсы). | `x_plan → x_assign`; `x_plan → x_clar`; `x_plan → x_refuse` (`Constraint_Violation` при цикле) |
| `x_assign` (`concept_process_allocation`) | **О:** `AgentAllocateSubtasks(threshold, k(σ), C, time)` для активных подзадач. При `S_(σ,C) = ∅` — `AgentHandleNoAdmissibleAssignment`: составная подзадача → `x_replan` (ребро существует); атомарная → `x_refuse` (`No_Competence`/`Access_Denied`/`Constraint_Violation`). При успехе распределения — выдача `AgentDispatchReadySubtask`. | `x_assign → x_exec`; `x_assign → x_replan`; `x_assign → x_clar`; `x_assign → x_refuse` |
| `x_exec` (`concept_process_cooperative_processing`) | Внешние системы регистрируют результаты через `AgentRegisterPartialResult` + `AgentPropagateToDependent` (blackboard). На такте: если все подзадачи `completed` — интеграция. Иначе **О:** `AgentExecutionMonitor(deadline, now)`: `timeout` → `x_refuse(Timeout)`; отказ исполнителя при `b_rem > 0` → `AgentReassignSubtask` (при индикаторе `0.0` сразу к перепланированию/отказу, без ретраев) + `x_exec → x_assign` (`b_rem -= 1`); `b_rem = 0, d_rem > 0` → `event_budget_exhausted` → `x_replan`; оба 0 → `x_refuse`. Пока подзадачи в `in_progress` и дедлайн не истёк — `WaitingExternal` (ноль переходов, `N_ph` не тратится). | `x_exec → x_aggregate`; `x_exec → x_assign`; `x_exec → x_replan`; `x_exec → x_refuse`; `x_exec → x_clar`/`x_cancel` |
| `x_replan` (`concept_process_coalition_reconfiguration`) | Переход `→ x_replan` расходует `d_rem`. **Ш:** новая `PlanVersion pv'` (`replans(pv', pv)`) с изменённой структурой `T(q)`. Если перестроение невозможно/не предоставлено — `x_refuse(Temporarily_Unavailable)` без пустой копии плана. Правило сброса `b_rem` после перепланирования отдельно не выдумывается. | `x_replan → x_plan`; `x_replan → x_refuse`; `x_replan → x_clar` |
| `x_aggregate` (`concept_process_integration`) | **О:** `AgentAggregateResults(partial_results, strategy, C)` (**Ш:** стратегия агрегации). При конфликте: **О:** `AgentResolveByTrustWeighted` для конфликта предпочтений; для фактического — `AgentEscalateToHuman` (конфликт остаётся `unresolved`, публикация заблокирована), затем `x_clar` (если `n_clar_rem > 0` и допускает политика) или `x_refuse(Unresolved_Conflict)`. | `x_aggregate → x_verify`; `x_aggregate → x_partial`; `x_aggregate → x_refuse` |
| `x_verify` (`concept_process_explanation`, `concept_process_trust_assessment`) | **О:** `AgentBuildExplanation` + `AgentLinkExplanationToProvenance` (**Ш:** содержательное наполнение), `AgentValidateIntegration`. Успех → **О:** `AgentPublishResult(ir, user)` (при индикаторе `1.0`) + переход в `x_present`. Провал → разрешение конфликта / `x_replan` / `x_refuse`. | `x_verify → x_present`; `x_verify → x_replan`; `x_verify → x_partial`; `x_verify → x_refuse` |
| Терминал | Постобработка вне Φ (статья, шаг 10): обновление доверия `AgentUpdateTrust*` + `AgentAggregateTrust` по наблюдаемым исходам. Продолжение после `x_clar` — только новый запрос с `nrel_continues_request` и `n_clar_rem' = n_clar_rem − 1` (`constraint_clarification_round_decrease`). | Из терминала переходов нет |

## 3. Протокол дебатов: ключевые находки по основанию

1. **Арифметика `N_ph` (верификатор):** при начальном `N_ph = 4` в сценариях
   KB линейный маршрут `x_0 → x_int → x_plan → x_assign → x_exec`
   исчерпывает 4 служебных перехода, и `x_exec → x_aggregate` падает в
   `AgentRecordStateTransition` (`phaseRem = 0`). После перепланирования
   серия `x_replan → x_plan → x_assign → x_exec → x_aggregate → x_verify`
   обрывается на `x_aggregate → x_verify`. По статье (§3.8) ограничивается
   серия **подряд идущих** переходов, оставляющих Φ неизменным. Завершение
   подзадач в `x_exec` строго уменьшает `n_pend` и тем самым Φ — значит,
   сброс `N_ph` при строгом убывании Φ (включая убывание `n_pend`), а не
   только при расходе `b_rem`/`d_rem`, восстанавливает корректность без
   подбора произвольной константы.
2. **Разрыв цепочки `состояние → процесс → действие` (онтолог):**
   `nrel_activates_process` связывает состояние с `concept_lifecycle_process`,
   а `sc_agent_realizations.scs` связывает реализации с классами `action_*`,
   но звено от конкретной реализации (`sc_agent_of_allocate_subtasks`) к
   `concept_process_allocation` / `agent_task_allocator`
   (`nrel_implements_process`) отсутствует. Без этого моста выбор действия
   пришлось бы захардкодить в C++.
3. **Петля через `AgentReassignOnResourceExhaustion` (верификатор):**
   массовый агент ставит `reassigned`, не снимая `assigned_to` и не проверяя
   `b_rem`. В контуре восстановления оркестратор использует только
   `AgentReassignSubtask`, а `AgentReassignOnResourceExhaustion` остаётся
   вспомогательным сигналом для вызывающей стороны.

## 4. Ратификация автора

- **Вопрос 2 (граф переходов) — ратифицировано 15.12.2026:** в
  `mediation_lifecycle.scs` добавлены рёбра `x_0 → x_clar` и
  `x_replan → x_clar`.
- **Вопрос 3 (коды отказа и сценарий) — ратифицировано 15.12.2026:** в
  `interactions.scs` добавлен 7-й код `concept_cause_temporarily_unavailable`
  (статья §3.7); в `scenario_lifecycle_recovery.scs` устранена самопетля
  `x_assign → x_assign` (такты 3–4 приведены к `x_exec → x_assign` и
  `x_exec → x_replan`).
- **Вопрос 1 (форма оркестратора) — делегирован дебатам комиссии:**
  единогласно выбран неблокирующий пошаговый
  `AgentMediationLifecycleCoordinator` (см. §1).

## 5. Ратификация оставшихся решений (15.12.2026)

- **Вопрос 4 (`N_ph`) — ратифицирован сброс при строгом убывании Φ:**
  `N_ph` восстанавливается до начального лимита цикла не только на
  ресурсных рёбрах (`b_rem`/`d_rem`), но и при строгом уменьшении `n_pend`
  (числа подзадач текущего плана не в терминальном статусе). Это точно
  следует Statement 1 («серия подряд идущих фазовых переходов») и
  устраняет обрыв линейного маршрута при `N_ph = 4` без подбора констант.
- **Вопрос 5 (привязка агентов) — ратифицирован онтологический мост в KB:**
  реализации связываются с процессами жизненного цикла и классами
  действий в `sc_agent_realizations.scs`; переходы читаются из
  `nrel_transitions_to`, а правила/сторожа — из KB. C++-ядро координатора
  отвечает только за безопасное исполнение шага и инварианты завершаемости.

## 6. План реализации

1. **KB-мост — ВЫПОЛНЕН 15.12.2026:**
   - В `concepts/sc_agents.scs` добавлены семейство `agent_lifecycle_monitor`
     (реализует `concept_process_lifecycle_monitoring`, по Table `tab:agents`
     статьи) и отношение `nrel_agent_realization` (`concept_sc_agent` →
     `abstract_sc_agent`), связывающее концептуальные семейства с
     платформенными спецификациями без смешения мета- и доменного уровней.
   - В `concepts/sc_agent_realizations.scs` все 34 реализации связаны с
     профильными семействами `agent_*` через `nrel_agent_realization` и
     получили прямую платформенную связь `=> nrel_sc_agent_action_class:
     action_*` — именно её читает `ScAgentBuilder::ResolveActionClass`
     (`sc_agent_builder.tpp:446-457`), а не множество
     `nrel_sc_agent_key_sc_elements`.
   - В `rules/rules_mediation_orchestration.scs` введены типизированные
     сторожа `concept_lifecycle_guard` (21 значение), отношения
     `nrel_transition_guard` и `nrel_consumes_resource` и 21 декларативное
     правило `rule_lifecycle_*` (исходное состояние, сторож, событие,
     целевое состояние, расходуемый ресурс).
   - **Найден и исправлен латентный дефект `IsClassMember`:** запись
     `A <= nrel_subdividing: (... -> X ...);;` в SCs хранится кортежем
     разбиения (`tuple → A` через `nrel_subdividing`, `tuple → X`
     членством), а не прямой дугой `A → X`. Общий обход вынесен в
     `trust_utils::CollectSubclasses` (`src/common/relation_io.hpp`) с
     поддержкой кортежей разбиений; на нём построен `IsClassMember`.
   - Добавлен сквозной тест `LoadRealKbTest.
     LifecycleBridgeConnectsStatesToActionsAndValidRules` на реальной KB:
     проверяет мост для всех рабочих состояний (кроме явного NLP-шва
     `x_int`) и соответствие всех 21 правила графу `nrel_transitions_to`.
   - Проверки: **197/197 ctest**, `sc-builder --clear` чист, страж OK
     (2911 sc-ссылок), self-test 8/8, `repo/` не изменён.
2. **`AgentRecordStateTransition` — ВЫПОЛНЕН 15.12.2026:**
   - В `concepts/processing_plan.scs` добавлено функциональное отношение
     `nrel_remaining_pending_subtasks` (домен `concept_mediation_state`),
     ратифицированное автором: статусы подзадач мутируются на месте, поэтому
     снимок `n_pend(x)` сохраняется на состоянии наряду с `b_rem`/`d_rem`/
     `n_clar_rem`/`N_ph`. Формулы статьи не изменены.
   - Агент вычисляет `n_pend` по `nrel_decomposed_into(request, σ)`,
     считая незавершёнными все подзадачи не в терминальных статусах
     `completed`/`failed`/`cancelled`, записывает снимок в новое состояние
     и сбрасывает `N_ph` к начальному лимиту цикла при строгом убывании
     `n_pend` (наравне с расходом `b_rem`/`d_rem`). Если у исходного
     состояния снимка ещё нет (старые фикстуры/сценарии), переход работает
     по прежним правилам; некорректный снимок — отказ.
   - Добавлены 4 теста: линейный маршрут `x_0 → … → x_present` при
     `N_ph = 4` после завершения подзадач; сброс серии после перепланирования;
     отказ при `N_ph = 0` и неизменном `n_pend`; подсчёт только нетерминальных
     подзадач. Проверки: **201/201 ctest**, `sc-builder --clear` чист,
     страж OK (2913 sc-ссылок), self-test 8/8, `repo/` не изменён.
3. **`AgentMediationLifecycleCoordinator` — ВЫПОЛНЕН 15.12.2026:**
   - В KB ратифицированы отношения параметров `nrel_assignment_threshold`,
     `nrel_coalition_multiplicity` (`relations_task.scs`), `nrel_deadline`,
     `nrel_aggregation_strategy`, `nrel_has_integrated_result`
     (`relations_execution.scs`); объявлены `action_advance_lifecycle`,
     исходы шага `concept_lifecycle_step_outcome` и платформенная
     спецификация `sc_agent_of_mediation_lifecycle_coordinator`.
   - Сериализация шагов по `requestAddr` (мьютекс на запрос в модуле);
     один детерминированный шаг по таблице §2 без ретраев и рекурсивного
     самовызова. Классы действий суб-агентов резолвятся через мост
     `sc_agent_of_* => nrel_sc_agent_action_class`, события переходов — из
     `rule_lifecycle_*`; единственный писатель переходов и ресурсов —
     `AgentRecordStateTransition`.
   - Явные исходы шага: `concept_step_transitioned`, `WaitingExternal`,
     `WaitingSeam` (при отсутствии параметров/входа шва дефолты не
     подставляются), `concept_step_terminal`, `concept_step_refused`.
   - При отказе в `x_refuse` строится `concept_processing_failure`
     (`nrel_resulted_in_failure`, `nrel_failure_cause` включая
     `Temporarily_Unavailable` и `Timeout`, `nrel_recovery_recommendation`,
     `nrel_failure_audit_record` — закрыт пункт А8). После входа в терминал
     выполняется обновление `t_rel` и агрегированного доверия исполнителей
     по наблюдаемым исходам.
   - Попутно исправлены два латентных дефекта, вскрытых сквозными тестами:
     `AgentExecutionMonitor` вызывал `FormResult(ScAddr::Empty, …)` при
     отсутствии события (исключение `InvalidParams`), а
     `AgentAggregateResults` требовал прямую дугу стратегии вместо
     `IsClassMember` по кортежу `nrel_subdividing` (как в Д5 ревизии).
   - Проверки: **211/211 ctest** (8 юнит-тестов координатора + сквозной
     маршрут `LoadRealKbTest.CoordinatorUsesRealKbBridgeToAdvanceLifecycle`
     на реальной KB), `sc-builder --clear` чист, страж OK (2930 sc-ссылок),
     self-test 8/8, `repo/` не изменён.
4. **Сквозные тесты §7.7 п. 2–10** на изолированной сборке реальной KB с
   явно размеченными швами NLP/декомпозера.
