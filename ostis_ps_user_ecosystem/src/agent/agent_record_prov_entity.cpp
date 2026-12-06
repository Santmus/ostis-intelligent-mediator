#include "agent_record_prov_entity.hpp"

#include <sc-memory/sc_memory_headers.hpp>

#include "common/relation_io.hpp"
#include "keynodes/provenance_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::TargetOf;

ScAddr AgentRecordProvEntity::GetActionClass() const
{
  return ProvenanceKeynodes::action_record_prov_entity;
}

ScResult AgentRecordProvEntity::DoProgram(ScAction & action)
{
  auto const & [resultAddr, activityAddr, agentAddr] = action.GetArguments<3>();
  if (!m_context.IsElement(resultAddr) || !m_context.IsElement(activityAddr) || !m_context.IsElement(agentAddr))
  {
    m_logger.Error("AgentRecordProvEntity: action does not have all three arguments.");
    return action.FinishWithError();
  }

  ScAddr entityAddr = TargetOf(m_context, resultAddr, ProvenanceKeynodes::nrel_has_provenance);
  if (!m_context.IsElement(entityAddr))
  {
    entityAddr = m_context.GenerateNode(ScType::ConstNode);
    LinkByRelation(m_context, resultAddr, entityAddr, ProvenanceKeynodes::nrel_has_provenance);
  }
  m_context.GenerateConnector(ScType::ConstPermPosArc, ProvenanceKeynodes::concept_provenance_record, entityAddr);
  m_context.GenerateConnector(ScType::ConstPermPosArc, ProvenanceKeynodes::concept_prov_entity, entityAddr);

  if (TargetOf(m_context, entityAddr, ProvenanceKeynodes::nrel_prov_was_generated_by) != activityAddr)
    LinkByRelation(m_context, entityAddr, activityAddr, ProvenanceKeynodes::nrel_prov_was_generated_by);
  if (TargetOf(m_context, entityAddr, ProvenanceKeynodes::nrel_prov_was_attributed_to) != agentAddr)
    LinkByRelation(m_context, entityAddr, agentAddr, ProvenanceKeynodes::nrel_prov_was_attributed_to);

  action.FormResult(resultAddr, entityAddr);
  m_logger.Debug("AgentRecordProvEntity: PROV entity recorded.");

  return action.FinishSuccessfully();
}
