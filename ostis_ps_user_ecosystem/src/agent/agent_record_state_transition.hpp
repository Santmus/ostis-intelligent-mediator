#pragma once

#include <sc-memory/sc_agent.hpp>

// Механически фиксирует допустимый переход между любыми состояниями
// concepts/mediation_lifecycle.scs. Вызывающая сторона выбирает целевой
// класс и отвечает за содержательное предусловие перехода; агент проверяет
// ребро nrel_transitions_to и ресурсные ограничения.
//
// Аргументы action_record_state_transition:
//   1) request           -- запрос с текущим nrel_has_state;
//   2) to_state_class    -- целевой concept_state_*;
//   3) transition_event  -- событие-основание;
//   4) plan_version      -- действовавшая версия плана;
//   5) context           -- контекст перехода;
//   6) actor             -- инициатор перехода.
//
// Из состояния требуются целые неотрицательные b_rem, d_rem, n_clar_rem
// и остаток N_ph. Переназначение уменьшает b_rem, вход в перепланирование
// уменьшает d_rem. Нетерминальный переход без расхода этих ресурсов
// уменьшает остаток серии N_ph, если n_pend (число подзадач запроса не в
// статусах completed/failed/cancelled) не уменьшился относительно снимка
// nrel_remaining_pending_subtasks предыдущего состояния; при строгом
// убывании n_pend серия N_ph также восстанавливается до начального лимита
// цикла (статья, §3.8, Statement 1). Сам снимок n_pend записывается в новое
// состояние. n_clar_rem переносится без изменений: оно уменьшается при
// открытии нового связанного запроса после x_clar, а не при входе в
// терминальное состояние текущего цикла.
//
// Переход сохраняет from/to-состояния, событие, версию плана, контекст,
// актора, запись аудита и провенанс. Другие sc-агенты не вызываются.
class AgentRecordStateTransition : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
