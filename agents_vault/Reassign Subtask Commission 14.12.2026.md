# Комиссия: AgentReassignSubtask — переназначение при отказе исполнителя

**Дата:** 14.12.2026
**Повод:** продолжение §7.5 AGENTS_AUDIT.md («давай дальше работать»).
Кандидат выбран разведкой: `rule_reassign_on_executor_failure`
(rules/rules_coalition_reconfiguration.scs) — единственное правило
контура восстановления, полностью формализованное первоисточником
(шаг 2.5 жадной процедуры гл. 2), и разблокирующее сквозной тест
§7.7 п. 4 (отказ исполнителя → переназначение с уменьшением b_q).

## 0. Регламент

Пять позиций с правом вето (формализатор, онтолог, архитектор,
верификатор, методолог). Ратификация автора не требуется: числа статьи
и гл. 2 не затрагиваются, новых онтологических классов не вводится.

## 1. Материалы (первоисточники)

- `rule_reassign_on_executor_failure`:
  If: has_processing_state(q, x) ∧ x ∈ WorkingState ∧
  caused_by_event(t, ev) ∧ ev ∈ FailureEvent ∧ assigned_to(σ, s) ∧
  remaining_reassignment_budget(x, b) ∧ b > 0,
  Then: создать concept_reassignment_event ev_r с reassigns(ev_r, σ);
  выбрать резервного s' ∈ S_(σ,C) ∖ {s} по ВСЕМ четырём конъюнктам
  assignable с максимальным match; выполнить переход x_exec → x_assign
  с uses_plan_version(t, pv) (структура T(q) не меняется);
  установить b := b − 1; subtask_status(σ, reassigned);
  создать запись аудита перехода и её провенанс.
- Уже существующие носители (проверено grep):
  `concept_reassignment_event` и функциональное-не-функциональное
  `nrel_reassigns` (domain: concept_reassignment_event →
  concept_subtask) в `concepts/processing_plan.scs`;
  `concept_working_state` (x_exec — его подкласс) в
  `concepts/mediation_lifecycle.scs`;
  `nrel_remaining_reassignment_budget` (b_rem), `nrel_has_state`,
  `rrel_*` акта распределения в `concepts/capabilities.scs` и
  `rules/rules_allocation.scs`.
- Граница с `AgentRecordStateTransition` (§5.20): он единственный
  писатель расхода b_rem на ребре x_exec → x_assign, строит
  concept_state_transition, AuditRecord и ProvenanceRecord перехода.

## 2. Позиции и решения

- **Формализатор:** вычислимая часть нового агента — шаги 1, 2 и 5
  правила: событие переназначения, выбор резерва s' ∈ S_(σ,C) ∖ {s}
  с максимальным match и статус reassigned. Шаги 3, 4, 6 (переход
  x_exec → x_assign, расход b := b − 1, аудит перехода) уже выполняет
  `AgentRecordStateTransition`. Дублировать их в новом агенте нельзя:
  расход b_rem в двух местах дал бы двойное списание или противоречие.
  Предусловие b > 0 агент ЧИТАЕТ из текущего состояния запроса как
  гейт: при b_rem = 0 переназначение не выполняется — маршрут
  исчерпания принадлежит `rule_replan_on_budget_exhaustion` (d_max).
  Проверка x ∈ WorkingState — тоже гейт правила. Премисса о
  наступлении FailureEvent принимается установленной вызывающей
  стороной (паттерн §5.9/§5.10/§5.17): у самого правила нет условия
  на статус подзадачи, поэтому статусный гейт сверх текста не вводим.
- **Онтолог:** новых классов нет. Все ключевые узлы существуют, кроме
  `action_reassign_subtask` — декларируется в rules_coalition_reconfiguration.scs
  по паттерну соседей; коллизий нет (grep). Провенанс события —
  concept_provenance_record (домен nrel_has_provenance = concept_result ∪
  concept_audit_record; concept_reassignment_event ∈ concept_entity_group_process
  вне этого домена → провенанс записывается через существующий акт
  `concept_process_allocation`, как у распределителя, а не навешивается
  на событие в нарушение домена). Отдельная дуга на резервного
  исполнителя в concept_reassignment_event не вводится: она выражена
  связью assigned_to(σ, s') и новым актом распределения.
- **Архитектор:** аргументы ⟨request, subtask, failed_system, context,
  threshold, assignment_time, result_level⟩ — зеркалят распределитель
  + request + failed_system. Четыре конъюнкта допустимости должны
  совпадать с распределителем дословно: вспомогательные предикаты
  (полнота контекста, valid(C,L_s), активная запись реестра, контракт
  + permit) выносятся из static-области agent_allocate_subtasks.cpp в
  общий заголовок `src/agent/allocation_predicates.hpp`, чтобы две
  реализации не разошлись. Создание нового assigned_to + акта
  concept_process_allocation + провенанса повторяет распределителя;
  прежняя дуга assigned_to(σ, s) остаётся в графе как история отказа
  (статья: повторное распределение не скрывает ранее выбранного
  исполнителя), но при композиции с AgentRecordStateTransition
  переход x_exec → x_assign и списание b_rem выполняются отдельно.
- **Верификатор:** тесты: резерв выбран по max match среди допустимых
  без отказавшего; при b_rem = 0 — блокировка (индикатор 0.0, ничего
  не создано); вне WorkingState — блокировка; при отсутствии резерва —
  индикатор 0.0, статус не меняется; ошибка, если s не назначен;
  гейты типов/аргументов; сквозной тест с AgentRecordStateTransition:
  b_rem уменьшился на 1, статус reassigned, аудит и провенанс перехода
  созданы.
- **Методолог:** ничего не изобретено; отказавший система-источник
  исключается явно, а не повторным выбором argmax.

## 3. Разногласия

Явных нет. Зафиксировано решение архитектора: статусный гейт сверх
премиссы FailureEvent не вводится (формализатор поддержал: иначе
агент сам придумал бы связь между FailureEvent и конкретными
кодировками статусов, чего правило не задаёт).

## 4. Объём

1. rules/rules_coalition_reconfiguration.scs: action_reassign_subtask +
   ключевой элемент раздела; concepts/sc_agent_realizations.scs:
   sc_agent_of_reassign_subtask (7 параметров).
2. src/agent/allocation_predicates.hpp (вынос общих предикатов из
   agent_allocate_subtasks.cpp); agent_reassign_subtask.{hpp,cpp};
   keynodes (lifecycle + coalition/allocation); регистрация в
   trust_module.cpp.
3. tests/test_agent_reassign_subtask.cpp (включая композицию с
   AgentRecordStateTransition).
4. Документация: карточка, Agent Index, AGENTS_AUDIT.md (§5.25, §7.5,
   §7.7), HANDOFF.md.

## 5. Открытые вопросы автору

Нет.
