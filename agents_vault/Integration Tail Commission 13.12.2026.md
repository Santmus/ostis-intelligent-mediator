# Комиссия: хвост интеграции — AgentAggregateResults и AgentPublishResult

**Дата:** 13.12.2026
**Повод:** продолжение работ по §7.5 AGENTS_AUDIT.md («давай дальше делать
проект»). Выбрана связка, закрывающая хвост конвейера «агрегация →
верификация (есть) → публикация»: без публикации предикат
`AgentValidateIntegration` вычисляется в никуда, а `AgentBuildPlan`
заблокирован библиотекой шаблонов декомпозиции (§5.17).

## 0. Регламент

Пять позиций с правом вето (формализатор, онтолог, архитектор,
верификатор, методолог). Ратификация автора не требуется: числа статьи
и гл. 2 не затрагиваются, новых онтологических классов не вводится
(только новые классы действий `action_*` по установленному паттерну).

## 1. Материалы (первоисточники)

- `rule_aggregate_results` (rules/rules_integration.scs): «выбрать
  стратегию агрегации S ∈ concept_decision_aggregation_strategy с
  учётом trust(s, τ_σ | C_h(s)) и контекста C; применить S и создать
  concept_integrated_result(ir), integrated_in(r_i, ir),
  aggregates(ir, r_i) и derived_from(ir, r_i) для каждого использованного
  частичного результата».
- `constraint_integrated_result` (axioms/axioms_constraints.scs):
  «final(r) → verified(r) ∧ (∃e. explained_by(r, e)) ∧
  ¬has_unresolved_conflict(r)» — условие допустимости публикации;
  запрещает НЕ конфликт, а НЕРАЗРЕШЁННЫЙ.
- `nrel_delivered_to` (relations/relations_execution.scs): функциональное
  отношение, first domain concept_integrated_result, second
  concept_user — носитель факта доставки; тот же факт читает гейт
  `AgentValidateRightToExplanation` (HasDeliveredTo).
- Статья: deliveredTo(IntegratedResult, User) — завершающее отношение
  цикла обработки; eq:integrated — «prohibits the delivery of a final
  solution without an explanation or in the presence of an unresolved
  conflict».
- Домен `nrel_has_provenance` включает concept_result — провенансный
  след интегрированного результата доменно корректен.

## 2. Позиции и решения

### AgentAggregateResults

- **Формализатор:** вычислимая часть rule_aggregate_results — создание
  ir и трёх отношений на каждый частичный результат плюс контекст.
  Выбор стратегии «с учётом trust и контекста» формулой не задан —
  остаётся за вызывающей стороной (паттерн §5.9/§5.10/§5.17:
  посылка принимается установленной). В отличие от контекстных
  посылок, принадлежность S классу
  concept_decision_aggregation_strategy проверяемая — материализуем
  её как входной гейт (это буквальная часть правила «S ∈ …»).
  Семантика самих стратегий (голосование, аргументация, …) — вне
  агента; для trust_weighted она уже реализована отдельным агентом
  (§5.2). Конфликтность входов не проверяется — обнаружение и
  разрешение конфликтов — контуры rule_detect_conflict /
  rule_resolve_by_* (явная декомпозиция, дублирование запрещено).
  Провенанс: nrel_has_provenance + nrel_recorded_by_sc_agent =
  agent_result_integrator (тот же носитель, что у §5.2/§5.7 —
  интеграционный контур).
- **Онтолог:** новых классов нет; action_aggregate_results —
  класс действия по паттерну соседей; коллизий нет (grep).
- **Архитектор:** аргументы ⟨group, strategy, context, result_level⟩;
  индикатор 1.0; FormResult(ir, result_level).
- **Верификатор:** тесты: полный граф связей, гейт стратегии,
  отказ при пустой группе, ошибка при нестратегии.
- **Методолог:** ничего не изобретаем — все создаваемые конструкции
  названы правилом дословно.

### AgentPublishResult

- **Формализатор:** агент — операционализация constraint_integrated_result
  плюс фиксация delivered_to. Условие допуска читаем из памяти:
  nrel_verified == concept_verification_passed (пишет
  AgentValidateIntegration, §5.7) ∧ explained_by ∃ ∧
  ¬has_unresolved_conflict. Повторная проверка подписей вместо
  доверия верификатору невозможна без дублирования — доверяем
  записанному предикату (единственный писатель nrel_verified →
  concept_verification_passed — AgentValidateIntegration:
  nrel_assigned_to порождается только распределителем по той же логике,
  §7.3). Публикация из недопустимого состояния НЕ выполняется,
  индикатор 0.0, нарушение целостности не создаётся (блокировка
  публикации — штатный исход, см. T7 tests_formal_correctness);
  возврат управления — оркестратору (эскалация/отказ) по §7.1.
- **Онтолог:** nrel_delivered_to функционально — фиксация через
  SetFunctionalRelationTarget (второй вызов не плодит дуги). Акта
  доставки в онтологии нет и не вводим: публикация в статье —
  отношение deliveredTo, а не реифицированный акт; отдельная
  провенансная запись на доставку не создаётся — проверяемые входы
  (verified, explained_by, конфликтный статус) сами несут
  провенансные следы. Пробел зафиксирован в протоколе, не в бэклоге:
  осознанное минимальное решение, а не недоделка.
- **Архитектор:** аргументы ⟨integrated_result, user, result_level⟩;
  гейт типов: ir ∈ concept_integrated_result, user ∈ concept_user.
- **Верификатор:** тесты: допуск после ValidateIntegration (сквозной
  тест двух агентов — первый в проекте композиции без оркестратора,
  по образцу tests/test_integration_request_pipeline.cpp), отказ без
  verified, отказ при unresolved conflict, функциональность
  delivered_to при повторном вызове, гейт типов, ошибка аргументов.
- **Методолог:** агент закрывает пункт §9 «публикация возможна только
  после верификации…» — критерий готовности агентного слоя.

## 3. Разногласия

Явных нет. Зафиксировано предостережение онтолога по второму вызову
функционального nrel_delivered_to — разрешено SetFunctionalRelationTarget.

## 4. Объём

1. rules/rules_integration.scs: action_aggregate_results,
   action_publish_result + rule_publish_result (операционализация
   constraint_integrated_result), ключевые элементы раздела.
2. concepts/sc_agent_realizations.scs: sc_agent_of_aggregate_results (4
   параметра), sc_agent_of_publish_result (3 параметра).
3. src/keynodes/integration_keynodes.hpp: +5 ключевых узлов.
4. src/agent/agent_aggregate_results.{hpp,cpp},
   src/agent/agent_publish_result.{hpp,cpp}; регистрация в
   src/module/trust_module.cpp.
5. tests/test_agent_aggregate_results.cpp,
   tests/test_agent_publish_result.cpp (glob подхватывает).
6. agents_vault: карточки двух агентов, Agent Index; AGENTS_AUDIT.md
   §5.23/§5.24, §7.5, §9; HANDOFF.md.

## 5. Открытые вопросы автору

Нет. Решения не выходят за пределы первоисточников и установленных
паттернов проекта.
