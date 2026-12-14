#pragma once

#include <sc-memory/sc_agent.hpp>

// Оценивает сторожа восстановления (rule_monitor_request_resources,
// rules/rules_coalition_reconfiguration.scs) и порождает событие
// перехода, которое потребляет AgentRecordStateTransition:
//   1) now > deadline -- concept_event_timeout (rule_refuse_on_timeout:
//      независимо от Φ и остатков b_q/d_max);
//   2) иначе, в WorkingState, b_rem = 0 и d_rem = 0 --
//      concept_event_depth_exhausted (такт 5 scenario_lifecycle_recovery);
//   3) иначе b_rem = 0 и d_rem > 0 -- concept_event_budget_exhausted;
//   4) иначе событие не порождается (индикатор 0.0).
//
// Аргументы action_monitor_request_resources:
//   1) request -- запрос с текущим состоянием и остатками b_rem/d_rem;
//   2) deadline -- внешний временной ресурс;
//   3) now -- текущее время (источника часов в проекте нет);
//   4) result_level -- узел для индикатора и созданного события.
//
// Временные метки -- либо обе числовые sc-ссылки (эпоха), либо обе
// текстовые метки ISO-8601 UTC одного формата (YYYY-MM-DDTHH:MM:SSZ);
// сравнение меток разного вида/формата завершает действие с ошибкой.
// Переходы состояния и структурированный отказ агент не выполняет.
class AgentExecutionMonitor : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
