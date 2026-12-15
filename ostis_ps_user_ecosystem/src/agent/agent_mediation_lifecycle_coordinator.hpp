#pragma once

#include <sc-memory/sc_agent.hpp>

// Неблокирующий пошаговый координатор жизненного цикла запроса
// (комиссия 15.12.2026, agents_vault/Lifecycle Orchestrator Commission,
// шаг 3). Выполняет один детерминированный шаг по текущему состоянию
// запроса: вызывает профильный sc-агент через мост KB
// (sc_agent_of_* => nrel_sc_agent_action_class) и фиксирует не более
// одного перехода через AgentRecordStateTransition (единственный писатель
// ресурсов b_rem/d_rem/N_ph). Параметры распределения, дедлайна и
// стратегии агрегации читаются из графа; при отсутствии входа внешнего
// шва возвращает WaitingSeam, не подставляя дефолты.
//
// Аргументы action_advance_lifecycle:
//   1) request      -- запрос с текущим nrel_has_state;
//   2) context      -- контекст взаимодействия C;
//   3) actor        -- инициатор перехода (concept_intelligent_mediator);
//   4) plan_version -- действовавшая (или новая для x_replan) версия плана;
//   5) now          -- текущее время (число или ISO-8601 UTC);
//   6) result_level -- узел отчёта: числовой индикатор (1.0 -- переход
//                      или терминал, 0.0 -- ожидание) и nrel_step_outcome.
class AgentMediationLifecycleCoordinator : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
