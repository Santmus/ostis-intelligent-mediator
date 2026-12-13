#pragma once

#include <sc-memory/sc_agent.hpp>

// Реализует вычислимую часть rule_aggregate_results
// (rules/rules_integration.scs): создает concept_integrated_result(ir)
// и для каждого члена группы частичных результатов связывает
// integrated_in(r_i, ir), aggregates(ir, r_i), derived_from(ir, r_i);
// фиксирует nrel_generated_in_context и провенансный след
// (nrel_recorded_by_sc_agent = agent_result_integrator).
//
// Аргументы action_aggregate_results:
//   1) partial_results -- группа (sc-структура) частичных результатов;
//   2) strategy -- выбранная вызывающей стороной стратегия агрегации
//      (должна быть классифицирована concept_decision_aggregation_strategy);
//   3) context -- контекст интеграции;
//   4) result_level -- узел для булева индикатора.
//
// Выбор стратегии формулой не задан и принимается установленным
// вызывающей стороной (паттерн §5.9/§5.10/§5.17 AGENTS_AUDIT.md);
// конфликтность входов не проверяется -- контур rule_detect_conflict /
// rule_resolve_by_*. Пустая группа частичных результатов -- ошибка
// аргументов: интегрировать нечего.
class AgentAggregateResults : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
