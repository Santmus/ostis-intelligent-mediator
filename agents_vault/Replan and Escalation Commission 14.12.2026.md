# Комиссия: блокировка AgentReplanRequest и проект AgentEscalateToHuman

**Дата:** 14.12.2026
**Повод:** продолжение §7.5 AGENTS_AUDIT.md. По плану следующим шёл
`AgentReplanRequest`, но сверка со статьёй и онтологией выявила
содержательный момент. Дополнительно проверена возможность реализации
`AgentEscalateToHuman`.

## 0. Регламент

Пять позиций с правом вето (формализатор, онтолог, архитектор,
верификатор, методолог). Числа статьи и гл. 2 не меняются; вопрос
изменения потенциала Φ/маршрута при отказе от реализации
`AgentReplanRequest` — не изменение модели, а отказ от кода,
противоречащего модели.

## 1. Материалы и сверка со статьёй

- Статья (tab:classes, Plan): «Fixed outcome of intent decomposition:
  an acyclic graph of subtasks with their dependencies; versioned on
  replanning».
- Статья (eq:R): «the structure of a task and its execution change
  independently and are bounded by different resources — the replanning
  depth d_max and the reassignment budget b_q respectively».
- Статья (потенциал Φ): «replanning decreases the second component…
  Replanning may increase the last component while decreasing a major
  one»; «temporary unavailability triggers bounded replanning, then
  Temporarily_Unavailable».
- KB `definition_plan_version` (processing_plan.scs): «неизменяемый
  снимок структуры плана обработки и назначения исполнителей… каждое
  изменение маршрута порождает новую версию плана».
- KB `definition_replanning_event`: «фиксирует перестроение фрагмента
  графа подзадач и порождает новую версию плана: replans(pv_new, pv_prev)».
- KB `rule_replan_on_budget_exhaustion`: при b_rem = 0, d_rem > 0 и
  незавершённой подзадаче создаёт concept_replanning_event, новую
  версию pv' с replans(pv', pv), переход x_* → x_replan → x_plan с
  uses_plan_version, d := d − 1; бюджет b не расходуется и может быть
  переустановлен для новой структуры T(q).
- §5.17 AGENTS_AUDIT.md: рекурсивная декомпозиция
  (`rule_apply_decomposition_pattern`) не реализована — библиотека
  шаблонов и правило выбора шаблона не определены.
- KB-носители эскалации: `definition_route_escalation` (tasks.scs:
  передача запроса пользователю, эксперту или более компетентной
  системе вследствие недостаточности автоматического решения);
  `definition_conflict_resolution_act` (interactions.scs: стратегии
  включают «эскалация пользователю либо уточнение»; обязательные связи
  — resolved_by(γ, act), объяснение, аудит и провенанс);
  `concept_resolution_by_escalation`; `concept_domain_expert`;
  ролевые отношения `rrel_responder`, `rrel_actor`, `rrel_timestamp`;
  `concept_audit_record_failure`; `affirmation_conflict_type_resolution`
  (фактический конфликт → эскалация; при неразрешимости ⊥ с кодом
  Unresolved_Conflict); статья eq:integrated (запрет публикации при
  неразрешённом конфликте).

## 2. Момент 1: `AgentReplanRequest` — реализовывать ли оболочку?

- **Формализатор:** вето на реализацию «пустой версии». Если создать
  pv' с replans(pv', pv), не перестроив T(q), получится версия плана,
  не отличающаяся структурой от предыдущей. Это противоречит
  определению перепланирования в статье и KB (перестроение структуры)
  и растрачивает d_rem впустую: при исчерпании d_rem после пустых
  версий запрос уйдёт в отказ, хотя структура задачи ни разу не
  менялась. Использовать «переоценку k(σ) или кандидатов» вместо
  перестроения графа — значит изобрести новый механизм, запрещённый
  методологией.
- **Онтолог:** вето на пустой pv'. Создание снимка без изменения
  снимка обесценивает ацикличную цепь версий и аудит маршрута.
- **Архитектор:** вторая независимая проблема — сброс b_rem.
  `AgentRecordStateTransition` при переходе в `concept_state_replanning`
  уменьшает d_rem, но копирует b_rem = 0 в новое состояние; фраза
  правила «бюджет b … может быть переустановлен» не задаёт ни
  значения сброса (b_q? 0?), ни владельца записи. До решения этих
  вопросов цикл перепланирования всё равно не запускается.
- **Верификатор:** тест на пустой версии проверял бы только счётчики,
  а не смысл восстановления — ложное закрытие пункта §7.5.
- **Методолог:** единственно честное решение — не реализовывать
  оболочку; зафиксировать `AgentReplanRequest` как заблокированный
  библиотекой шаблонов декомпозиции (как `AgentBuildPlan`) и
  отсутствием правила сброса b_rem.
- **Решение:** `AgentReplanRequest` НЕ реализуется в этой сессии.
  Зарегистрирован как заблокированный пункт (§7.5 + Backlog) с
  явными условиями разблокировки: (1) библиотека шаблонов / правило
  перестроения фрагмента T(q); (2) явное правило переустановки b_rem
  после перепланирования; (3) оркестратор для цепочки
  x_* → x_replan → x_plan. Снятие пункта из бэклога не требуется —
  он переводится из «отсутствующий агент» в «заблокированный».

## 3. Момент 2: `AgentEscalateToHuman` — границы реализации

- **Формализатор:** вето на автоматическую смену `conflict_status` на
  `resolved`! Эскалация передаёт решение человеку (пользователю или
  эксперту) до получения ответа; если сразу объявить конфликт
  разрешённым, откроется публикация результата с неразрешённым
  фактическим противоречием — прямое нарушение eq:integrated и
  safety-инварианта §9. Вычислимая часть — оформление акта эскалации
  как стратегии разрешения (`concept_conflict_resolution_act` +
  `concept_resolution_by_escalation`), указание адресата эскалации
  (rrel_responder: пользователь или concept_domain_expert), аудита и
  провенанса. Конфликт остаётся в графе со статусом unresolved (или
  без смены статуса, если дуги ещё нет — установка `resolved` не
  выполняется), а объяснение итогового результата не строится.
- **Онтолог:** домены `rrel_responder` в role_relations.scs проверить
  перед кодом; новых классов не вводим. Провенанс акта разрешения
  разрешён: `concept_conflict_resolution_act` ∈
  concept_entity_group_control... проверить домен nrel_has_provenance
  (concept_result ∪ concept_audit_record): у §5.2 провенанс акта
  разрешения УЖЕ создавался с has_provenance(act, ζ) — следуем тому
  же паттерну §5.2 (или проверяем домен).
- **Архитектор:** аргументы ⟨conflict, responder, explanation_of_escalation,
  timestamp, result_level⟩. Гейты: conflict ∈ concept_result_conflict;
  responder ∈ concept_user (включая подкласс concept_domain_expert);
  обязательное основание эскалации — поданное вызывающей стороной
  пояснение/основание (explanation_of_escalation, не пустой узел);
  аудит: concept_audit_record + concept_audit_record_failure? Нет —
  эскалация конфликта не отказ подзадачи: используем concept_audit_record
  (базовый класс) без навешивания чужого подтипа; провенанс акта —
  как в §5.2.
- **Верификатор:** тесты: акт создан и связан resolved_by(γ, act);
  статус unresolved сохранён (публикация заблокирована); responder —
  пользователь/эксперт; аудит и провенанс присутствуют; ошибки при
  чужом типе responder/конфликта и при отсутствии основания.
- **Методолог:** решение «конфликт не считается разрешённым до ответа
  человека» не меняет модель, а предотвращает ложное успешное
  разрешение — прямо следует статье.

## 4. Разногласия

Онтолог выразил сомнение по домену `nrel_has_provenance` на акте
разрешения (тот же вопрос, что у §5.2): если домен
(concept_result ∪ concept_audit_record) исключает ConflictResolutionAct,
то §5.2 уже писал эту дугу. Проверка relations_provenance.scs перед
кодом: если домен исключает акт разрешения — новый код НЕ повторяет
ошибку домена (провенанс вешается на audit_record, как у
RecordStateTransition), а существующее отклонение §5.2 выносится в
аудит. Если домен включает акт — повторяем §5.2.

## 5. Объём

1. AGENTS_AUDIT.md §7.5: `AgentReplanRequest` — заблокирован (две
   причины), `AgentEscalateToHuman` — реализован (§5.26).
2. KB: `action_escalate_to_human` + правило эскалации
   (`rules_integration.scs`, рядом с `rule_resolve_by_*`),
   `sc_agent_of_escalate_to_human`.
3. C++: `agent_escalate_to_human.{hpp,cpp}`, keynodes, регистрация,
   6–7 тестов (включая проверку, что `AgentPublishResult` блокирует
   публикацию после эскалации до ответа человека).
4. Backlog, карточка, Agent Index, HANDOFF.

## 6. Открытые вопросы автору

Нет: решения следуют из статьи и KB, а не расширяют их.
