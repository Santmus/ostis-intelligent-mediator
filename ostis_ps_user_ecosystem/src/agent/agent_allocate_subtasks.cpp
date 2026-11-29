#include "agent_allocate_subtasks.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/allocation_keynodes.hpp"

using trust_utils::IsUnitInterval;
using trust_utils::LinkByRelation;
using trust_utils::LinkByRole;
using trust_utils::ReadFloatLinkContent;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
struct Candidate
{
  ScAddr system;
  ScAddr contract;
  float match;
};

ScAddr RoleTargetOf(ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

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

bool HasCompleteContext(ScAgentContext & context, ScAddr const & contextAddr)
{
  ScAddr const roles[] = {
      AllocationKeynodes::rrel_goal_context,
      AllocationKeynodes::rrel_history_context,
      AllocationKeynodes::rrel_system_context,
      AllocationKeynodes::rrel_domain_context,
      AllocationKeynodes::rrel_user_situation_context,
  };
  for (ScAddr const & roleAddr : roles)
  {
    if (!context.IsElement(RoleTargetOf(context, contextAddr, roleAddr)))
      return false;
  }
  return true;
}

bool HasValidResources(ScAgentContext & context, ScAddr const & systemAddr, ScAddr const & contextAddr)
{
  ScAddr const profileAddr = TargetOf(context, systemAddr, AllocationKeynodes::nrel_has_capability_profile);
  if (!context.IsElement(profileAddr))
    return false;

  ScIterator5Ptr const constraintsIt = context.CreateIterator5(
      profileAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      AllocationKeynodes::nrel_resource_constraint);
  while (constraintsIt->Next())
  {
    if (!HasRelation(
            context,
            constraintsIt->Get(2),
            contextAddr,
            AllocationKeynodes::nrel_satisfied_in_context))
      return false;
  }
  return true;
}

bool HasActiveRegistryEntryWithPolicy(
    ScAgentContext & context,
    ScAddr const & systemAddr,
    ScAddr const & policyAddr)
{
  ScIterator5Ptr const entriesIt = context.CreateIterator5(
      ScType::Unknown,
      ScType::ConstCommonArc,
      systemAddr,
      ScType::ConstPermPosArc,
      AllocationKeynodes::nrel_entry_participant);
  while (entriesIt->Next())
  {
    ScAddr const entryAddr = entriesIt->Get(0);
    if (TargetOf(context, entryAddr, AllocationKeynodes::nrel_entry_status)
            == AllocationKeynodes::concept_registry_status_active
        && HasRelation(context, entryAddr, policyAddr, AllocationKeynodes::nrel_entry_policy))
      return true;
  }
  return false;
}

ScAddr FindAdmissibleContract(
    ScAgentContext & context,
    ScAddr const & subtaskAddr,
    ScAddr const & systemAddr,
    ScAddr const & contextAddr)
{
  ScIterator3Ptr const contractsIt = context.CreateIterator3(
      AllocationKeynodes::concept_semantic_contract, ScType::ConstPermPosArc, ScType::Unknown);
  while (contractsIt->Next())
  {
    ScAddr const contractAddr = contractsIt->Get(2);
    if (TargetOf(context, contractAddr, AllocationKeynodes::nrel_contract_for_subtask) != subtaskAddr
        || TargetOf(context, contractAddr, AllocationKeynodes::nrel_contract_for_executor) != systemAddr)
      continue;

    ScAddr const viewAddr = TargetOf(context, contractAddr, AllocationKeynodes::nrel_contract_context_view);
    if (!context.IsElement(viewAddr)
        || TargetOf(context, viewAddr, AllocationKeynodes::nrel_context_view_of) != contextAddr
        || TargetOf(context, viewAddr, AllocationKeynodes::nrel_context_view_for_executor) != systemAddr)
      continue;

    ScAddr const policyAddr = TargetOf(context, contractAddr, AllocationKeynodes::nrel_contract_access_policy);
    if (!context.IsElement(policyAddr)
        || !HasRelation(context, policyAddr, systemAddr, AllocationKeynodes::nrel_permits))
      continue;

    if (HasActiveRegistryEntryWithPolicy(context, systemAddr, policyAddr))
      return contractAddr;
  }
  return ScAddr::Empty;
}

std::vector<Candidate> CollectAdmissible(
    ScAgentContext & context,
    ScAddr const & subtaskAddr,
    ScAddr const & contextAddr,
    float threshold)
{
  std::vector<Candidate> candidates;
  ScIterator3Ptr const assessmentsIt = context.CreateIterator3(
      AllocationKeynodes::concept_match_assessment, ScType::ConstPermPosArc, ScType::Unknown);
  while (assessmentsIt->Next())
  {
    ScAddr const assessmentAddr = assessmentsIt->Get(2);
    if (RoleTargetOf(context, assessmentAddr, AllocationKeynodes::rrel_subtask) != subtaskAddr
        || RoleTargetOf(context, assessmentAddr, AllocationKeynodes::rrel_context) != contextAddr)
      continue;

    ScAddr const systemAddr = RoleTargetOf(context, assessmentAddr, AllocationKeynodes::rrel_assignee);
    if (!context.IsElement(systemAddr))
      continue;

    float matchValue = 0.0f;
    ScAddr const valueLinkAddr = TargetOf(context, assessmentAddr, AllocationKeynodes::nrel_match_value);
    if (!context.IsElement(valueLinkAddr) || !ReadFloatLinkContent(context, valueLinkAddr, matchValue)
        || !IsUnitInterval(matchValue) || matchValue < threshold)
      continue;

    auto const existing = std::find_if(
        candidates.begin(), candidates.end(), [&](Candidate const & candidate) {
          return candidate.system == systemAddr;
        });
    if (existing != candidates.end())
    {
      if (matchValue > existing->match)
        existing->match = matchValue;
      continue;
    }

    if (!HasValidResources(context, systemAddr, contextAddr))
      continue;

    ScAddr const contractAddr = FindAdmissibleContract(context, subtaskAddr, systemAddr, contextAddr);
    if (context.IsElement(contractAddr))
      candidates.push_back({systemAddr, contractAddr, matchValue});
  }
  return candidates;
}
}  // namespace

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

  std::vector<Candidate> admissible = CollectAdmissible(m_context, subtaskAddr, contextAddr, threshold);
  std::stable_sort(
      admissible.begin(),
      admissible.end(),
      [](Candidate const & left, Candidate const & right)
      {
        return left.match > right.match;
      });

  bool const allocated = admissible.size() >= multiplicity;
  if (allocated)
  {
    ScAddr const priorityAddr = TargetOf(m_context, subtaskAddr, AllocationKeynodes::nrel_subtask_priority);
    for (size_t i = 0; i < multiplicity; ++i)
    {
      Candidate const & candidate = admissible[i];
      LinkByRelation(m_context, subtaskAddr, candidate.system, AllocationKeynodes::nrel_assigned_to);

      ScAddr const actAddr = m_context.GenerateNode(ScType::ConstNode);
      m_context.GenerateConnector(
          ScType::ConstPermPosArc, AllocationKeynodes::concept_process_allocation, actAddr);
      m_context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, actAddr);

      LinkByRole(m_context, actAddr, subtaskAddr, AllocationKeynodes::rrel_subtask);
      LinkByRole(m_context, actAddr, candidate.system, AllocationKeynodes::rrel_assignee);
      LinkByRole(m_context, actAddr, contextAddr, AllocationKeynodes::rrel_context);
      LinkByRole(m_context, actAddr, assignmentTimeAddr, AllocationKeynodes::rrel_assignment_time);
      LinkByRole(m_context, actAddr, thresholdLinkAddr, AllocationKeynodes::rrel_required_confidence);
      LinkByRole(m_context, actAddr, AllocationKeynodes::agent_task_allocator, AllocationKeynodes::rrel_initiator);
      LinkByRelation(m_context, actAddr, candidate.contract, AllocationKeynodes::nrel_assignment_uses_contract);

      ScAddr const provenanceAddr = m_context.GenerateNode(ScType::ConstNode);
      m_context.GenerateConnector(
          ScType::ConstPermPosArc, AllocationKeynodes::concept_provenance_record, provenanceAddr);
      LinkByRelation(m_context, actAddr, provenanceAddr, AllocationKeynodes::nrel_has_provenance);
      LinkByRelation(
          m_context,
          provenanceAddr,
          AllocationKeynodes::agent_task_allocator,
          AllocationKeynodes::nrel_recorded_by_sc_agent);

      if (m_context.IsElement(priorityAddr))
        LinkByRole(m_context, actAddr, priorityAddr, AllocationKeynodes::rrel_priority);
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
  WriteFloatLinkContent(m_context, valueLinkAddr, allocated ? 1.0f : 0.0f);

  action.FormResult(subtaskAddr, valueLinkAddr);
  m_logger.Debug(
      "AgentAllocateSubtasks: admissible = ", admissible.size(), ", k = ", multiplicity, ", allocated = ", allocated);
  return action.FinishSuccessfully();
}
