# Комиссия: сверка агентов и KB с принятой статьёй OSTIS-2026

**Дата:** 13.12.2026
**Повод:** запрос автора — сплошная проверка всех 29 агентов и KB на
соответствие принятой статье
`Научные публикации/OSTIS-2026/kazachenka_OntolMoUIwCoISiIE/kazachenka_OntolMoUIwCoISiIE.tex`
(снимок 05.12.2026) с разбором расхождений комиссией.
**Эталон:** статья (опубликованный текст); глава 2 (`part2.tex`) — как
согласованный со статьёй первоисточник формул.

## 0. Регламент

Пять позиций с правом вето: формализатор (соответствие статье/гл. 2),
онтолог (состояние KB, коллизии), архитектор агентного слоя (соглашения
модуля), верификатор (оракул, страж расхождений, проверка §5.3),
методолог (защитимость, запрет изобретения формул). Разногласия
разрешаются явно и записываются. Вопросы, меняющие числа статьи/гл. 2
или онтологическое ядро, выносятся автору на ратификацию; ни один из
пунктов ниже таких изменений не требует — новых онтологических классов
нет, числа статьи не затрагиваются.

## 1. Материалы

- Полный прочитанный текст статьи (1288 строк .tex): формулы
  eq:Mint, eq:F, eq:R, eq:C, eq:user_model, eq:cap, eq:ctx_compat,
  eq:match, eq:simt, eq:assign, eq:opt, eq:conflict,
  eq:quality_score, eq:result_admissibility,
  eq:processing_result_tuple, eq:failure_structure,
  eq:termination_potential, stmt:termination, eq:pi, eq:trust,
  eq:trust_rel–eq:trust_tr, Table tab:agents.
- Все 29 реализаций агентов (`src/agent/*.cpp`, 2738 строк) прочитаны
  целиком; математика `common/taxonomy_utils.hpp` (мера Ву—Палмера)
  проверена поэтапно.
- Сплошной прогон якорей статьи по KB (методология п. 10):
  `grep -rn` по всем `*.scs` на каждое семейство формул.

## 2. Что проверено и со статьёй СОВПАДАЕТ (действий не требуется)

| Якорь статьи | Где подтверждено |
|---|---|
| assignable (4 конъюнкта) | `concepts/capabilities.scs` affirmation_assign_admissibility; `AgentAllocateSubtasks` проверяет все четыре: match ≥ θ из реифицированной оценки, valid(C, L_s) через `nrel_resource_constraint` + `nrel_satisfied_in_context`, permit через контракт + политику `nrel_permits`, available через активную запись реестра |
| eq:opt со средним (1/k(σ))·Σ match | capabilities.scs affirmation_coalition_optimization; жадный выбор top-k в агенте — шаг 2.3 |
| Условия точности жадного; (1 − 1/e) корректно ОГОВОРЁН (перенос на задачу запрещён при неразделимых ограничениях) | affirmation_greedy_allocation_conditions, Опр.(гарантия 1 − 1/e) |
| eq:conflict (3 дизъюнкта) | interactions.scs affirmation_conflict_condition; rules_integration.scs rule_detect_conflict |
| ⊥ = ⟨c, ϱ, a⟩ и 7 кодов C_fail | interactions.scs definition_processing_failure, concept_failure_cause |
| Типы конфликтов: фактический → эскалация/отказ; предпочтений → автоправило | interactions.scs affirmation_conflict_type_resolution |
| eq:pi (тройка, пример 0,875) | concepts/quality.scs; tests_trust_and_explanation.scs TE2 |
| eq:trust (вектор из 4), eq:trust_rel–tr (EMA, η), скаляр Σλ_k t_k | concepts/trust.scs; rules/rules_trust_update.scs; четыре EMA-агента (`ms_eta = 0.10`, статья: η ∈ (0,1), типичное значение — параметр эксперимента); `AgentAggregateTrust` λ = 1/4 |
| eq:simt Ву—Палмер, depth(root)=1, лучший τ_s ∈ T_s | capabilities.scs; `taxonomy_utils.hpp` (min-глубина LCS в DAG, sim ≤ 1); `AgentComputeSimType` (best over pairs) |
| Состояния ЖЦ (12 имён статьи → x_* KB) | mediation_lifecycle.scs, шапка с явной таблицей соответствия |
| eq:C (5), eq:cap (8), eq:user_model (7), eq:F (4 подмножества) | concepts/contexts.scs, capabilities.scs, users.scs (cf для достоверности), meta_model.scs |
| Монотонность sim_k и недопустимость Жаккара | definitions/definitions_context.scs; тест TC5 tests_context_evolution.scs |
| eq:provenance для каждого частичного результата | `AgentRegisterPartialResult` (ExecutionAct + AuditRecord + ProvenanceRecord) |

## 3. Позиции по расхождениям и решения

### А1. EMA-коэффициент назван α (TR2) и γ (TR3) в tests_trust_and_explanation.scs

- **Формализатор:** вето на статус-кво. Статья (eq:trust_rel–tr) называет
  коэффициент η; α в статье зарезервировано для коэффициентов γ-формулы
  (eq:quality_score), γ — имя самой оценки. Текст теста коллидирует с
  обоими. Канон в KB: rules_trust_update.scs («η — единый коэффициент
  сглаживания»), сценарии, TM-тесты — везде η.
- **Верификатор:** страж не ловит; добавить запретные паттерны.
- **Решение:** заменить α→η (TR2), γ→η (TR3).

### А2. Отображение «α : T × S → 0;1 на основе match(σ, s | C)»

- **Формализатор:** вето на статус-кво. Функции α в статье нет;
  Table tab:agents задаёт отображение процесса TaskAllocation —
  match(σ, s | C), выход распределителя — assignable / χ. Текст в
  lifecycle_processes.scs (concept_process_allocation) и sc_agents.scs
  (agent_task_allocator) — наследие доредакционных обозначений, тот же
  символьный конфликт, что в А1.
- **Онтолог:** новых идентификаторов не вводится, коллизий нет (grep).
- **Решение:** заменить на «match(σ, s | C) → assignable(σ, s, C) = 1».

### А3. Запись trust(s, τ, h) в трёх правилах

- **Формализатор:** вето на статус-кво. Канон статьи и KB:
  trust(s, τ_σ | C_h(s)) (capabilities.scs, trust.scs). Запись
  «(s, τ, h)» — сокращение от старой редакции «история h».
- **Решение:** rules_integration.scs (2 вхождения, одно — с s_i и
  C_h(s_i)), rules_coalition_reconfiguration.scs (1) — привести к канону.

### А4. Устаревшие веса λ = 0,4/0,25/0,15/0,2 в TR3

- **Формализатор:** вето на статус-кво. Этих чисел нет в текущей
  редакции part2.tex (grep) и в статье; они противоречат канону KB
  (rules_trust_update.scs: «По умолчанию λ_k = 1/4») и реализации
  (`AgentAggregateTrust`: 0,25 каждый). Статья оставляет λ_k свободными
  («отражают требования класса задачи»), но тестовый пример не может
  расходиться с реализацией по умолчанию.
- **Верификатор:** пересчёт: до инцидента 0,25·(0,838+0,796+0,955+
  0,730) = 0,830; после 0,25·3,224 = 0,806. Арифметика теста при
  старых весах внутренне согласована (0,823 → 0,809) — меняются только
  веса и итоговые числа.
- **Решение:** веса → 1/4; answer_tr3 → «снижение относительно 0,830»,
  trust ≈ 0,806.

### А5. eq:quality_score (γ) отсутствует в KB

- **Формализатор:** статья содержит формулу целиком — фиксация в KB
  является копией из первоисточника (методология п. 1 разрешает).
- **Онтолог:** коллизий идентификаторов нет (grep affirmation_quality*,
  quality_score, integral_score). Ключевой элемент — существующий
  concept_quality_indicator; новых классов не вводится.
- **Архитектор:** sc-агент не добавляем: статья позиционирует γ как
  критерий ранжирования сравнимых результатов, вычисление входит в
  контур agent_result_integrator — будущая работа (§7.5).
- **Решение:** добавить affirmation_quality_integral_score в
  concepts/quality.scs с формулой из статьи; зарегистрировать агента
  как открытый пункт в Implementation Backlog.

### А6. rule_validate_integration без конъюнкта consistent(Z, F_constr)

- **Формализатор:** вето на статус-кво в части текста правила.
  eq:result_admissibility: admissible(Z) ⟺ prov_complete(Z)=1 ∧
  consistent(Z, F_constr)=1 ∧ ¬unresolved_conflict(Z). Текст правила в
  KB покрывает provenance/explanation/context и ¬unresolved, но не
  называет consistent(Z, F_constr).
- **Архитектор:** вето на изменение кода агента. Статья отдельно
  определяет: «An integrity-checking sc-agent is designated to evaluate
  F_constr on request or periodically» — конъюнкт считает контур
  целостности (`AgentValidateCardinalityConstraint`,
  `AgentCheckAcyclicity`, …), а не валидатор интеграции.
- **Решение:** текст правила дополнить явным конъюнктом с отсылкой к
  агенту целостности; код агента не меняется.

### А7. rule_resolve_by_trust_weighted без предусловия типа конфликта

- **Формализатор:** статья и affirmation_conflict_type_resolution
  ( interactions.scs) ограничивают голосование по доверию конфликтами
  предпочтений; фактический конфликт — эскалация/отказ. Правило KB
  этого предусловия не называет; агент его не проверяет.
- **Онтолог:** вето на ввод concept_factual_conflict /
  concept_preference_conflict: вторая классификация concept_result_conflict
  дублировала бы существующее разбиение (semantic_inconsistency, …,
  provenance_conflict) и вносила бы двойную таксономию одного основания.
- **Архитектор:** установленный паттерн проекта (§5.9/§5.10/§5.17) —
  посылка «контекст применимости установлен вызывающей стороной»
  фиксируется в тексте правила, агент реализует вычислимую часть.
- **Решение:** в If-часть правила добавлено предусловие
  «конфликт классифицирован как конфликт предпочтений
  (affirmation_conflict_type_resolution)»; код агента не меняется.

### А8. AgentHandleNoAdmissibleAssignment не создаёт структурированный отказ с кодом

- **Формализатор:** rule_handle_no_admissible_assignment обещает
  «структурированный отказ с кодом, соответствующим блокирующему
  условию»; статья требует диагностики кода (No_Competence /
  Access_Denied / Constraint_Violation по проваленному конъюнкту).
  Агент создаёт лишь IntegrityViolation либо индикатор декомпозируемости.
- **Методолог:** вето на реализацию диагностики сейчас. Диагностика
  требует пула кандидатов и сведения о том, какой конъюнкт провален
  для каждого; выдумывание эвристики при неполных данных нарушило бы
  п. 1 (отсутствие факта — не истина) и п. 9 методологии. Маршрут
  отказа принадлежит оркестратору (§7.1).
- **Решение:** код не меняется; пробел регистрируется явно в §5.17
  («Осталось») и Implementation Backlog.

## 4. Разногласия

Явных непреодолённых разногласий нет. Зафиксировано несогласие
онтолога с вводом классов типов конфликта (А7) — разрешено в пользу
текстового предусловия без расширения таксономии.

## 5. Объём исправлений

1. tests/tests_trust_and_explanation.scs — А1, А4 (тексты TR2, TR3,
   answer_tr3).
2. concepts/lifecycle_processes.scs, concepts/sc_agents.scs — А2.
3. rules/rules_integration.scs (3 правки: А3 ×2, А6, А7), 
   rules/rules_coalition_reconfiguration.scs — А3.
4. concepts/quality.scs — А5 (affirmation_quality_integral_score).
5. scripts/check_kb_formula_drift.py — запретные паттерны А1 (EMA-α/γ),
   А2 (α : T × S), А3 (trust(s, τ, h)) + три self-test-кейса.
6. AGENTS_AUDIT.md §5.17 «Осталось» — А8; Implementation Backlog — А5
   (агент γ), А8.

## 6. Обоснование

Каждая правка — приведение текста KB и тестов к букве опубликованной
статьи либо к внутреннему канону KB, согласованному со статьёй
(13.12, коммит a06978b). Ни одна правка не вводит формул, отсутствующих
в первоисточнике (А5 — дословная фиксация формулы статьи). Числа
статьи и гл. 2 не затрагиваются → ратификация автора не требуется;
протокол выносится на ознакомление.

## 7. План проверки после исправлений

`cmake --build` + полный `ctest` (152 теста + новые self-test кейсы
стража), `sc-builder --clear` (сверка счётчика элементов),
`check_kb_formula_drift.py` в обычном режиме и `--self-test`,
контроль продакшен `repo/` (mtime).
