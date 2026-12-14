#include "agent_escalate_to_human.hpp"

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/integration_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::LinkByRole;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::WriteFloatLinkContent;

namespace
{
bool IsUserOrExpert(ScAgentContext & context, ScAddr const & responderAddr)
{
  if (context.CheckConnector(IntegrationKeynodes::concept_user, responderAddr, ScType::ConstPermPosArc))
    return true;

  // concept_domain_expert <= nrel_inclusion: concept_user;; (concepts/users.scs).
  ScIterator3Ptr const classesIt =
      context.CreateIterator3(ScType::NodeConstClass, ScType::ConstPermPosArc, responderAddr);
  while (classesIt->Next())
  {
    ScIterator5Ptr const inclIt = context.CreateIterator5(
        IntegrationKeynodes::concept_user, ScType::ConstCommonArc, classesIt->Get(0),
        ScType::ConstPermPosArc, IntegrationKeynodes::nrel_inclusion);
    if (inclIt->Next())
      return true;
  }
  return false;
}
}  // namespace

ScAddr AgentEscalateToHuman::GetActionClass() const
{
  return IntegrationKeynodes::action_escalate_to_human;
}

ScResult AgentEscalateToHuman::DoProgram(ScAction & action)
{
  auto const & [conflictAddr, responderAddr, explanationAddr, timestampAddr, resultLevelAddr] =
      action.GetArguments<5>();
  if (!m_context.IsElement(conflictAddr) || !m_context.IsElement(responderAddr)
      || !m_context.IsElement(explanationAddr) || !m_context.IsElement(timestampAddr)
      || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentEscalateToHuman: action does not have all five arguments.");
    return action.FinishWithError();
  }

  if (!m_context.CheckConnector(
          IntegrationKeynodes::concept_result_conflict, conflictAddr, ScType::ConstPermPosArc))
  {
    m_logger.Error("AgentEscalateToHuman: first argument is not a result conflict.");
    return action.FinishWithError();
  }
  if (!IsUserOrExpert(m_context, responderAddr))
  {
    m_logger.Error("AgentEscalateToHuman: responder argument is not a user or domain expert.");
    return action.FinishWithError();
  }

  ScAddr const actAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_conflict_resolution_act, actAddr);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_resolution_by_escalation, actAddr);
  m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, actAddr);

  LinkByRelation(m_context, conflictAddr, actAddr, IntegrationKeynodes::nrel_resolved_by);
  LinkByRole(m_context, actAddr, responderAddr, IntegrationKeynodes::rrel_responder);
  LinkByRole(m_context, actAddr, explanationAddr, IntegrationKeynodes::rrel_payload);
  LinkByRole(m_context, actAddr, timestampAddr, IntegrationKeynodes::rrel_timestamp);

  // Эскалация передаёт решение человеку, но не закрывает конфликт:
  // до ответа человека статус остаётся unresolved (статья, eq:integrated).
  SetFunctionalRelationTarget(
      m_context, conflictAddr, IntegrationKeynodes::nrel_conflict_status,
      IntegrationKeynodes::concept_conflict_status_unresolved);

  ScAddr const auditRecordAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_audit_record, auditRecordAddr);
  LinkByRelation(m_context, actAddr, auditRecordAddr, IntegrationKeynodes::nrel_recorded_in);

  ScAddr const provenanceAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_provenance_record, provenanceAddr);
  LinkByRelation(m_context, actAddr, provenanceAddr, IntegrationKeynodes::nrel_has_provenance);
  LinkByRelation(
      m_context,
      provenanceAddr,
      IntegrationKeynodes::agent_result_integrator,
      IntegrationKeynodes::nrel_recorded_by_sc_agent);

  ScAddr valueLinkAddr;
  ScIterator3Ptr const it3 =
      m_context.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  if (it3->Next())
    valueLinkAddr = it3->Get(2);
  else
  {
    valueLinkAddr = m_context.GenerateLink(ScType::ConstNodeLink);
    m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, valueLinkAddr);
  }
  WriteFloatLinkContent(m_context, valueLinkAddr, 1.0f);

  action.FormResult(actAddr, valueLinkAddr);
  m_logger.Debug("AgentEscalateToHuman: conflict escalated, status remains unresolved.");
  return action.FinishSuccessfully();
}
