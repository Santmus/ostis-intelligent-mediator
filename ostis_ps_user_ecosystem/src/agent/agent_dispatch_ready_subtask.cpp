#include "agent_dispatch_ready_subtask.hpp"

#include <vector>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/task_keynodes.hpp"

using trust_utils::LinkByRole;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
bool AllDependenciesCompleted(ScAgentContext & context, ScAddr const & subtaskAddr)
{
  ScIterator5Ptr const depsIt = context.CreateIterator5(
      subtaskAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      TaskKeynodes::nrel_subtask_depends_on);
  while (depsIt->Next())
  {
    ScAddr const dependencyAddr = depsIt->Get(2);
    ScAddr const statusAddr = TargetOf(context, dependencyAddr, TaskKeynodes::nrel_subtask_status);
    if (statusAddr != TaskKeynodes::concept_subtask_status_completed)
      return false;
  }
  return true;
}
}  // namespace

ScAddr AgentDispatchReadySubtask::GetActionClass() const
{
  return TaskKeynodes::action_dispatch_ready_subtask;
}

ScResult AgentDispatchReadySubtask::DoProgram(ScAction & action)
{
  auto const & [subtaskAddr, resultLevelAddr] = action.GetArguments<2>();
  if (!m_context.IsElement(subtaskAddr) || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentDispatchReadySubtask: action does not have both arguments.");
    return action.FinishWithError();
  }

  ScAddr const statusAddr = TargetOf(m_context, subtaskAddr, TaskKeynodes::nrel_subtask_status);
  bool ready = (statusAddr == TaskKeynodes::concept_subtask_status_proposed
                || statusAddr == TaskKeynodes::concept_subtask_status_reassigned)
               && AllDependenciesCompleted(m_context, subtaskAddr);

  std::vector<ScAddr> assignees;
  if (ready)
  {
    ScIterator5Ptr const assigneesIt = m_context.CreateIterator5(
        subtaskAddr,
        ScType::ConstCommonArc,
        ScType::Unknown,
        ScType::ConstPermPosArc,
        TaskKeynodes::nrel_assigned_to);
    while (assigneesIt->Next())
      assignees.push_back(assigneesIt->Get(2));
    ready = !assignees.empty();
  }

  if (ready)
  {
    SetFunctionalRelationTarget(
        m_context, subtaskAddr, TaskKeynodes::nrel_subtask_status, TaskKeynodes::concept_subtask_status_in_progress);

    for (ScAddr const & assigneeAddr : assignees)
    {
      ScAddr const actAddr = m_context.GenerateNode(ScType::ConstNode);
      m_context.GenerateConnector(ScType::ConstPermPosArc, TaskKeynodes::concept_knowledge_exchange_act, actAddr);
      LinkByRole(m_context, actAddr, TaskKeynodes::agent_cooperative_executor, TaskKeynodes::rrel_sender);
      LinkByRole(m_context, actAddr, assigneeAddr, TaskKeynodes::rrel_receiver);
      LinkByRole(m_context, actAddr, TaskKeynodes::concept_act_request, TaskKeynodes::rrel_act_type);
      LinkByRole(m_context, actAddr, subtaskAddr, TaskKeynodes::rrel_payload);
    }
  }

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
  WriteFloatLinkContent(m_context, valueLinkAddr, ready ? 1.0f : 0.0f);

  action.FormResult(subtaskAddr, valueLinkAddr);
  m_logger.Debug("AgentDispatchReadySubtask: subtask dispatched = ", ready);

  return action.FinishSuccessfully();
}
