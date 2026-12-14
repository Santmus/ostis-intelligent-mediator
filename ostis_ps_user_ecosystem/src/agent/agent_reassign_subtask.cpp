#include "agent_reassign_subtask.hpp"

#include <algorithm>
#include <cmath>

#include <sc-memory/sc_memory_headers.hpp>

#include "allocation_predicates.hpp"
#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/allocation_keynodes.hpp"
#include "keynodes/coalition_keynodes.hpp"
#include "keynodes/lifecycle_keynodes.hpp"

using trust_utils::CollectAdmissible;
using trust_utils::CreateAllocationAct;
using trust_utils::HasCompleteContext;
using trust_utils::HasRelation;
using trust_utils::IsUnitInterval;
using trust_utils::LinkByRelation;
using trust_utils::ReadFloatLinkContent;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
bool ReadBudget(ScAgentContext & context, ScAddr const & stateAddr, float & outValue)
{
  ScAddr const linkAddr = TargetOf(context, stateAddr, LifecycleKeynodes::nrel_remaining_reassignment_budget);
  return context.IsElement(linkAddr) && ReadFloatLinkContent(context, linkAddr, outValue)
         && std::isfinite(outValue) && outValue >= 0.0f && std::floor(outValue) == outValue;
}

bool IsWorkingState(ScAgentContext & context, ScAddr const & stateAddr)
{
  if (context.CheckConnector(LifecycleKeynodes::concept_working_state, stateAddr, ScType::ConstPermPosArc))
    return true;

  // В реальной KB x_* -- подкласс concept_working_state через
  // nrel_subdividing, а экземпляр классифицирован только конкретным x_*.
  ScIterator3Ptr const classesIt =
      context.CreateIterator3(ScType::NodeConstClass, ScType::ConstPermPosArc, stateAddr);
  while (classesIt->Next())
  {
    ScIterator5Ptr const subIt = context.CreateIterator5(
        LifecycleKeynodes::concept_working_state, ScType::ConstCommonArc, classesIt->Get(0),
        ScType::ConstPermPosArc, CoalitionKeynodes::nrel_subdividing);
    if (subIt->Next())
      return true;
  }
  return false;
}
}  // namespace

ScAddr AgentReassignSubtask::GetActionClass() const
{
  return CoalitionKeynodes::action_reassign_subtask;
}

ScResult AgentReassignSubtask::DoProgram(ScAction & action)
{
  auto const & [requestAddr, subtaskAddr, failedSystemAddr, contextAddr, thresholdLinkAddr, assignmentTimeAddr,
                resultLevelAddr] = action.GetArguments<7>();
  if (!m_context.IsElement(requestAddr) || !m_context.IsElement(subtaskAddr)
      || !m_context.IsElement(failedSystemAddr) || !m_context.IsElement(contextAddr)
      || !m_context.IsElement(thresholdLinkAddr) || !m_context.IsElement(assignmentTimeAddr)
      || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentReassignSubtask: action does not have all seven arguments.");
    return action.FinishWithError();
  }

  if (!HasRelation(m_context, subtaskAddr, failedSystemAddr, CoalitionKeynodes::nrel_assigned_to))
  {
    m_logger.Error("AgentReassignSubtask: failed system is not an assigned executor of the subtask.");
    return action.FinishWithError();
  }

  float threshold = 0.0f;
  if (!ReadFloatLinkContent(m_context, thresholdLinkAddr, threshold) || !IsUnitInterval(threshold))
  {
    m_logger.Error("AgentReassignSubtask: threshold is not a number within [0, 1].");
    return action.FinishWithError();
  }

  bool reassigned = false;
  ScAddr const stateAddr = TargetOf(m_context, requestAddr, LifecycleKeynodes::nrel_has_state);
  float bRem = 0.0f;
  bool const inWorkingState = m_context.IsElement(stateAddr) && IsWorkingState(m_context, stateAddr);
  bool const budgetPositive = inWorkingState && ReadBudget(m_context, stateAddr, bRem) && bRem > 0.0f;

  if (!budgetPositive)
  {
    m_logger.Debug("AgentReassignSubtask: blocked (not a working state or b_rem <= 0).");
  }
  else if (!HasCompleteContext(m_context, contextAddr))
  {
    m_logger.Error("AgentReassignSubtask: interaction context is incomplete.");
    return action.FinishWithError();
  }
  else
  {
    std::vector<trust_utils::Candidate> reserves =
        CollectAdmissible(m_context, subtaskAddr, contextAddr, threshold, failedSystemAddr);
    if (!reserves.empty())
    {
      auto const bestIt = std::max_element(
          reserves.begin(),
          reserves.end(),
          [](trust_utils::Candidate const & left, trust_utils::Candidate const & right)
          {
            return left.match < right.match;
          });
      trust_utils::Candidate const & reserve = *bestIt;

      ScAddr const reassignmentEventAddr = m_context.GenerateNode(ScType::ConstNode);
      m_context.GenerateConnector(
          ScType::ConstPermPosArc, CoalitionKeynodes::concept_reassignment_event, reassignmentEventAddr);
      LinkByRelation(m_context, reassignmentEventAddr, subtaskAddr, CoalitionKeynodes::nrel_reassigns);
      m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, reassignmentEventAddr);

      CreateAllocationAct(
          m_context, subtaskAddr, reserve.system, reserve.contract, contextAddr, assignmentTimeAddr,
          thresholdLinkAddr, resultLevelAddr);
      SetFunctionalRelationTarget(
          m_context, subtaskAddr, CoalitionKeynodes::nrel_subtask_status,
          CoalitionKeynodes::concept_subtask_status_reassigned);
      reassigned = true;
    }
    else
    {
      m_logger.Debug("AgentReassignSubtask: no reserve executor in S_(sigma, C).");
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
  WriteFloatLinkContent(m_context, valueLinkAddr, reassigned ? 1.0f : 0.0f);

  action.FormResult(subtaskAddr, valueLinkAddr);
  m_logger.Debug("AgentReassignSubtask: reassigned = ", reassigned);
  return action.FinishSuccessfully();
}
