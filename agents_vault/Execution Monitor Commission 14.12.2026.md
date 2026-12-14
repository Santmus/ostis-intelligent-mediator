# Комиссия: AgentExecutionMonitor — оценка сторожей восстановления

**Дата:** 14.12.2026
**Повод:** продолжение §7.5 AGENTS_AUDIT.md. Последний из новых агентов
списка, у которого есть вычислимая часть без библиотеки шаблонов.
Сверка со статьёй: Table tab:agents — LifecycleMonitoring /
agent_lifecycle_monitor / mapping monitoring / outputs control signals;
Statement termination — «an external timeout independently produces a
terminal outcome»; failure codes — «Timeout».

## 0. Регламент

Пять позиций с правом вето. Числа статьи и гл. 2 не меняются, новых
онтологических классов не вводится.

## 1. Материалы

- События переходов (concepts/mediation_lifecycle.scs):
  `concept_event_budget_exhausted` («событие: исчерпан бюджет
  переназначений»), `concept_event_depth_exhausted` («исчерпана
  глубина перепланирования»), `concept_event_timeout` («истечение
  времени») — подклассы `concept_transition_event`.
- Правила (rules/rules_coalition_reconfiguration.scs):
  `rule_replan_on_budget_exhaustion` (при b_rem = 0, d_rem > 0, есть
  незавершённая подзадача — перепланирование);
  `rule_refuse_on_resource_exhaustion` (при b_rem = 0, d_rem = 0 —
  отказ); `rule_refuse_on_timeout` («истёк внешний временной ресурс…
  переход в x_refuse с кодом Timeout независимо от значения Φ(x) и
  остатков b_q и d_max»).
- Сценарий `scenarios/scenario_lifecycle_recovery.scs` (такты 4–5):
  `budget_exhausted_rec <- concept_event_budget_exhausted;;`
  («Событие: b_rem = 0, переназначение недопустимо»);
  `depth_exhausted_rec <- concept_event_depth_exhausted;;`
  («Событие: d_rem = 0, перепланирование недопустимо») — использовано
  на переходе в `x_refuse` при исчерпании обоих ресурсов.
- Домен `nrel_caused_by_event`: concept_state_transition →
  concept_transition_event. Монитор НЕ связывает событие с состоянием
  этим отношением — переход и связь создаёт только
  `AgentRecordStateTransition`.

## 2. Позиции и решения

- **Формализатор:** вычислимая часть мониторинга — оценка сторожей
  ресурсов и внешнего тайм-аута по аргументам действия. Приоритет
  тайм-аута — буквально из rule_refuse_on_timeout. Далее, если запрос
  в рабочем состоянии (WorkingState): b_rem = 0 ∧ d_rem = 0 →
  `concept_event_depth_exhausted` (следуя такту 5 сценария);
  b_rem = 0 ∧ d_rem > 0 → `concept_event_budget_exhausted`. Иначе
  ресурсного события нет (b_rem > 0 — переназначение возможно и
  выполняется AgentReassignSubtask по событию отказа; у монитора нет
  события отказа исполнителя как аргумента — не изобретаем опрос
  статусов). В терминальном состоянии события не порождаются.
- **Онтолог:** новых классов и отношений нет; созданный экземпляр
  `concept_transition_event` возвращается вызывающей стороне и
  прикрепляется к result_level — отношений с чужим доменом не
  создаётся. Коллизий `action_monitor_request_resources` нет (grep).
- **Архитектор:** аргументы ⟨request, deadline_link, now_link,
  result_level⟩. Источника часов в проекте нет (§7 ловушек), поэтому
  deadline и текущее время передаются снаружи: числовые sc-ссылки
  (эпоха) или текстовые ISO-8601 UTC одного формата (лексикографическое
  сравнение `YYYY-MM-DDTHH:MM:SSZ` точно для UTC; разный формат двух
  меток — ошибка аргументов, а не молчаливое сравнение).
  Условие ∃σ. ¬terminal_status(σ) из правил отказа НЕ проверяется
  отдельно: если все подзадачи завершены, запрос уже в
  агрегации/верификации/публикации, но правило допускает внешний
  тайм-аут из любого рабочего состояния независимо от Φ; фильтрация
  по незавершённым подзадачам без класса terminal_status в KB была бы
  выдуманной классификацией (см. tasks.scs — 7 статусов без группы
  terminal). Проверка рабочего состояния через `nrel_subdividing`
  (как в §5.25) исключает события для терминальных состояний.
- **Верификатор:** тесты: приоритет тайм-аута над b_rem = 0;
  budget_exhausted при b_rem = 0, d_rem > 0; depth_exhausted при
  обоих нулях; отсутствие события при b_rem > 0; отсутствие события в
  терминальном состоянии; сравнение ISO-времени и ошибка при разном
  формате меток; сквозные тесты Monitor → RecordStateTransition
  (x_exec → x_replan по budget_exhausted с расходом d_rem; x_exec →
  x_refuse по timeout).
- **Методолог:** агент не выполняет переходы и не формирует ⊥ с кодом
  (А8) — он производит типизированный сигнал для оркестратора.

## 3. Разногласия

Явных нет. Зафиксировано предостережение формализатора: не выводить
событие исчерпания в терминальном состоянии и не сравнивать метки
разных форматов.

## 4. Объём

1. KB: `action_monitor_request_resources` +
   `rule_monitor_request_resources` (формализация сторожей по текстам
   правил отказа/перепланирования и сценария) в
   `rules/rules_coalition_reconfiguration.scs`;
   `sc_agent_of_monitor_request_resources`.
2. C++: `agent_execution_monitor.{hpp,cpp}`, ключевые узлы жизненного
   цикла, регистрация в модуле.
3. Тесты `tests/test_agent_execution_monitor.cpp` (8 тестов).
4. Документация: карточка, Agent Index, AGENTS_AUDIT.md (§5.27, §7.5,
   §7.7), HANDOFF.md.

## 5. Открытые вопросы автору

Нет.
