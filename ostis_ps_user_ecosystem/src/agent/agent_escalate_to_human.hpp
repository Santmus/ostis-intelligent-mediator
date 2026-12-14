#pragma once

#include <sc-memory/sc_agent.hpp>

// Оформляет стратегию эскалации из definition_conflict_resolution_act
// (concepts/interactions.scs), definition_route_escalation
// (concepts/tasks.scs) и affirmation_conflict_type_resolution:
// создаёт concept_conflict_resolution_act с классификацией
// concept_resolution_by_escalation, связью resolved_by(γ, act),
// ролями rrel_responder, rrel_payload (объяснение причины эскалации) и
// rrel_timestamp, а также запись аудита и провенансную запись акта.
//
// Аргументы action_escalate_to_human:
//   1) conflict -- экземпляр concept_result_conflict;
//   2) responder -- пользователь или эксперт (concept_user, включая
//      подклассы через nrel_inclusion, например concept_domain_expert);
//   3) explanation -- объяснение причины эскалации (обязательный аргумент:
//      передача решения человеку без основания недопустима);
//   4) timestamp -- метка времени акта (источника времени в проекте нет);
//   5) result_level -- узел для булева индикатора.
//
// Эскалация НЕ переводит конфликт в resolved до ответа человека:
// nrel_conflict_status устанавливается в concept_conflict_status_unresolved,
// поэтому публикация результата остаётся заблокированной (статья,
// eq:integrated). Переход в x_clar и отказ Unresolved_Conflict при
// неразрешимости выполняет оркестратор (§7.1).
class AgentEscalateToHuman : public ScActionInitiatedAgent
{
public:
  ScAddr GetActionClass() const override;

  ScResult DoProgram(ScAction & action) override;
};
