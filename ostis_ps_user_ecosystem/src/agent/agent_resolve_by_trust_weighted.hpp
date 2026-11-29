#pragma once

#include <sc-memory/sc_agent.hpp>

// Реализует rule_resolve_by_trust_weighted: выбирает кандидата с наибольшим
// trust по цепочке produced_by -> has_trust_level -> value_link.
//
// Аргументы action_resolve_by_trust_weighted:
//   1) candidates_group -- группа concept_processing_result;
//   2) conflict -- разрешаемый concept_result_conflict;
//   3) context -- контекст порождения интегрированного результата.
//
// Создаются concept_integrated_result, integrated_in/aggregates,
// derived_from к победившему результату, generated_in_context и provenance.
// Конфликт получает concept_conflict_resolution_act, статус resolved и
// provenance акта. Порождённое объяснение связывается с результатом через
// explained_by и с конфликтом через resolves_conflict.
//
// Пустая группа -- ошибка. Кандидат без доверительной цепочки получает
// нулевой вес. Содержательный текст объяснения и другие стратегии разрешения
// остаются вне данной реализации.
class AgentResolveByTrustWeighted : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
