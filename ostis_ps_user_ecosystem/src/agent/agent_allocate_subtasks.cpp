#include "agent_allocate_subtasks.hpp"

#include <cmath>
#include <limits>

#include <sc-memory/sc_memory_headers.hpp>

#include "allocation_predicates.hpp"
#include "common/float_link_io.hpp"
#include "keynodes/allocation_keynodes.hpp"

using trust_utils::CollectAdmissible;
using trust_utils::CreateAllocationAct;
using trust_utils::HasCompleteContext;
using trust_utils::IsUnitInterval;
using trust_utils::ReadFloatLinkContent;
using trust_utils::WriteFloatLinkContent;

ScAddr AgentAllocateSubtasks::GetActionClass() const
{
  return AllocationKeynodes::action_allocate_subtasks;
}

ScResult AgentAllocateSubtasks::DoProgram(ScAction & action)
{
  auto const & [subtaskAddr, thresholdLinkAddr, multiplicityLinkAddr, contextAddr, assignmentTimeAddr, resultLevelAddr] =
      action.GetArguments<6>();
  if (!m_context.IsElement(subtaskAddr) || !m_context.IsElement(thresholdLinkAddr)
      || !m_context.IsElement(multiplicityLinkAddr) || !m_context.IsElement(contextAddr)
      || !m_context.IsElement(assignmentTimeAddr) || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentAllocateSubtasks: action does not have all six arguments.");
    return action.FinishWithError();
  }

  float threshold = 0.0f;
  if (!ReadFloatLinkContent(m_context, thresholdLinkAddr, threshold) || !IsUnitInterval(threshold))
  {
    m_logger.Error("AgentAllocateSubtasks: threshold is not a number within [0, 1].");
    return action.FinishWithError();
  }

  float multiplicityValue = 0.0f;
  if (!ReadFloatLinkContent(m_context, multiplicityLinkAddr, multiplicityValue)
      || !std::isfinite(multiplicityValue) || multiplicityValue < 1.0f
      || std::floor(multiplicityValue) != multiplicityValue
      || static_cast<long double>(multiplicityValue)
          > static_cast<long double>(std::numeric_limits<size_t>::max()))
  {
    m_logger.Error("AgentAllocateSubtasks: multiplicity k is not a finite integer not less than 1.");
    return action.FinishWithError();
  }
  auto const multiplicity = static_cast<size_t>(multiplicityValue);

  if (!HasCompleteContext(m_context, contextAddr))
  {
    m_logger.Error("AgentAllocateSubtasks: interaction context is incomplete.");
    return action.FinishWithError();
  }

  std::vector<trust_utils::Candidate> admissible =
      CollectAdmissible(m_context, subtaskAddr, contextAddr, threshold);
  std::stable_sort(
      admissible.begin(),
      admissible.end(),
      [](trust_utils::Candidate const & left, trust_utils::Candidate const & right)
      {
        return left.match > right.match;
      });

  bool const allocated = admissible.size() >= multiplicity;
  if (allocated)
  {
    for (size_t i = 0; i < multiplicity; ++i)
      CreateAllocationAct(
          m_context, subtaskAddr, admissible[i].system, admissible[i].contract, contextAddr, assignmentTimeAddr,
          thresholdLinkAddr, resultLevelAddr);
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
  WriteFloatLinkContent(m_context, valueLinkAddr, allocated ? 1.0f : 0.0f);

  action.FormResult(subtaskAddr, valueLinkAddr);
  m_logger.Debug(
      "AgentAllocateSubtasks: admissible = ", admissible.size(), ", k = ", multiplicity, ", allocated = ", allocated);
  return action.FinishSuccessfully();
}
