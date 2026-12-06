#include "agent_register_partial_result.hpp"

#include <sc-memory/sc_memory_headers.hpp>

#include "common/relation_io.hpp"
#include "keynodes/task_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;

namespace
{
bool HasRelation(
    ScAgentContext & context,
    ScAddr const & sourceAddr,
    ScAddr const & targetAddr,
    ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstCommonArc, targetAddr, ScType::ConstPermPosArc, relationAddr);
  return it5->Next();
}

bool HasResultFrom(ScAgentContext & context, ScAddr const & subtaskAddr, ScAddr const & systemAddr)
{
  ScIterator5Ptr const resultsIt = context.CreateIterator5(
      ScType::Unknown,
      ScType::ConstCommonArc,
      systemAddr,
      ScType::ConstPermPosArc,
      TaskKeynodes::nrel_produced_by);
  while (resultsIt->Next())
  {
    if (HasRelation(context, resultsIt->Get(0), subtaskAddr, TaskKeynodes::nrel_caused_by_subtask))
      return true;
  }
  return false;
}

bool AllAssigneesReported(ScAgentContext & context, ScAddr const & subtaskAddr)
{
  ScIterator5Ptr const assigneesIt = context.CreateIterator5(
      subtaskAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      TaskKeynodes::nrel_assigned_to);
  while (assigneesIt->Next())
  {
    if (!HasResultFrom(context, subtaskAddr, assigneesIt->Get(2)))
      return false;
  }
  return true;
}
}  // namespace

ScAddr AgentRegisterPartialResult::GetActionClass() const
{
  return TaskKeynodes::action_register_partial_result;
}

ScResult AgentRegisterPartialResult::DoProgram(ScAction & action)
{
  auto const & [systemAddr, resultAddr, subtaskAddr, contextAddr] = action.GetArguments<4>();
  if (!m_context.IsElement(systemAddr) || !m_context.IsElement(resultAddr) || !m_context.IsElement(subtaskAddr)
      || !m_context.IsElement(contextAddr))
  {
    m_logger.Error("AgentRegisterPartialResult: action does not have all four arguments.");
    return action.FinishWithError();
  }

  if (!HasRelation(m_context, subtaskAddr, systemAddr, TaskKeynodes::nrel_assigned_to))
  {
    m_logger.Error("AgentRegisterPartialResult: system is not an assigned executor of the subtask.");
    return action.FinishWithError();
  }

  ScAddr const statusAddr = TargetOf(m_context, subtaskAddr, TaskKeynodes::nrel_subtask_status);
  if (statusAddr != TaskKeynodes::concept_subtask_status_in_progress)
  {
    m_logger.Error("AgentRegisterPartialResult: subtask is not in_progress.");
    return action.FinishWithError();
  }

  m_context.GenerateConnector(ScType::ConstPermPosArc, TaskKeynodes::concept_partial_result, resultAddr);
  m_context.GenerateConnector(ScType::ConstPermPosArc, TaskKeynodes::concept_processing_result, resultAddr);

  LinkByRelation(m_context, systemAddr, resultAddr, TaskKeynodes::nrel_produces);
  LinkByRelation(m_context, resultAddr, systemAddr, TaskKeynodes::nrel_produced_by);
  LinkByRelation(m_context, resultAddr, systemAddr, TaskKeynodes::nrel_obtained_from);
  LinkByRelation(m_context, resultAddr, subtaskAddr, TaskKeynodes::nrel_caused_by_subtask);
  LinkByRelation(m_context, resultAddr, contextAddr, TaskKeynodes::nrel_generated_in_context);

  ScIterator5Ptr const requestsIt = m_context.CreateIterator5(
      ScType::Unknown,
      ScType::ConstCommonArc,
      subtaskAddr,
      ScType::ConstPermPosArc,
      TaskKeynodes::nrel_decomposed_into);
  while (requestsIt->Next())
  {
    ScAddr const requestAddr = requestsIt->Get(0);
    if (m_context.CheckConnector(TaskKeynodes::concept_user_request, requestAddr, ScType::ConstPermPosArc))
      LinkByRelation(m_context, resultAddr, requestAddr, TaskKeynodes::nrel_derived_from);
  }

  ScAddr const executionActAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, TaskKeynodes::concept_execution_act, executionActAddr);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, TaskKeynodes::concept_execution_act_successful, executionActAddr);
  LinkByRelation(m_context, executionActAddr, subtaskAddr, TaskKeynodes::nrel_executes);

  ScAddr const auditRecordAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, TaskKeynodes::concept_audit_record, auditRecordAddr);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, TaskKeynodes::concept_audit_record_execution, auditRecordAddr);
  LinkByRelation(m_context, executionActAddr, auditRecordAddr, TaskKeynodes::nrel_recorded_in);
  LinkByRelation(m_context, resultAddr, executionActAddr, TaskKeynodes::nrel_generated_by);

  ScAddr const resultProvenanceAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, TaskKeynodes::concept_provenance_record, resultProvenanceAddr);
  LinkByRelation(m_context, resultAddr, resultProvenanceAddr, TaskKeynodes::nrel_has_provenance);
  LinkByRelation(
      m_context, resultProvenanceAddr, TaskKeynodes::agent_cooperative_executor,
      TaskKeynodes::nrel_recorded_by_sc_agent);

  ScAddr const auditProvenanceAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, TaskKeynodes::concept_provenance_record, auditProvenanceAddr);
  LinkByRelation(m_context, auditRecordAddr, auditProvenanceAddr, TaskKeynodes::nrel_has_provenance);
  LinkByRelation(
      m_context, auditProvenanceAddr, TaskKeynodes::agent_cooperative_executor,
      TaskKeynodes::nrel_recorded_by_sc_agent);

  if (AllAssigneesReported(m_context, subtaskAddr))
  {
    SetFunctionalRelationTarget(
        m_context, subtaskAddr, TaskKeynodes::nrel_subtask_status, TaskKeynodes::concept_subtask_status_completed);
  }

  action.FormResult(resultAddr, subtaskAddr, executionActAddr, auditRecordAddr);
  m_logger.Debug("AgentRegisterPartialResult: registered partial result.");
  return action.FinishSuccessfully();
}
