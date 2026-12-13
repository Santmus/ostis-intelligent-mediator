#pragma once

#include <sc-memory/sc_agent.hpp>

// Операционализирует constraint_integrated_result
// (axioms/axioms_constraints.scs): допускает представление
// итогового результата пользователю только из допустимого состояния --
// verified(ir) = passed (пишет AgentValidateIntegration, §5.7), наличие
// explained_by и отсутствие nrel_has_unresolved_conflict -- и фиксирует
// факт доставки функциональным nrel_delivered_to(ir, user)
// (relations/relations_execution.scs; тот же факт читает гейт
// AgentValidateRightToExplanation).
//
// Аргументы action_publish_result:
//   1) integrated_result -- экземпляр concept_integrated_result;
//   2) user -- экземпляр concept_user;
//   3) result_level -- узел для булева индикатора.
//
// Блокировка публикации -- штатный исход (индикатор 0.0, ничего не
// создаётся), а не нарушение целостности: отрицательный сценарий T7
// tests_formal_correctness.scs. Возврат управления при блокировке --
// оркестратору (эскалация или структурированный отказ, §7.1).
// Отдельная провенансная запись на доставку не создаётся: проверяемые
// входы (verified, explained_by, конфликтный статус) сами несут
// провенансные следы (решение Integration Tail Commission, 13.12.2026).
class AgentPublishResult : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
