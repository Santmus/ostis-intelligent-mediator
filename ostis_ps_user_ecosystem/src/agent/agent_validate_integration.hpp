#pragma once

#include <sc-memory/sc_agent.hpp>

// Проверяет shape_integrated_result_complete перед публикацией результата:
// тип concept_integrated_result, наличие explanation, provenance и context,
// отсутствие nrel_has_unresolved_conflict. Разрешённые конфликты могут
// оставаться в графе и не влияют на исход.
//
// Аргументы action_validate_integration:
//   1) integrated_result;
//   2) result_level -- узел для булева индикатора;
//   3) mediator -- экземпляр concept_intelligent_mediator.
//
// При любом корректном вызове записывается nrel_verified со значением
// concept_verification_passed/failed. После успеха дополнительно создаются
// nrel_validated_by(ir, mediator) и nrel_verifies(mediator, ir).
// Переход к повторному разрешению конфликта выполняет внешний оркестратор.
class AgentValidateIntegration : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
