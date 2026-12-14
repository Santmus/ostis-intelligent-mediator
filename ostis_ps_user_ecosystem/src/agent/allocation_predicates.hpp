#pragma once

#include <algorithm>
#include <vector>

#include <sc-memory/sc_agent_context.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/allocation_keynodes.hpp"

namespace trust_utils
{
struct Candidate
{
  ScAddr system;
  ScAddr contract;
  float match;
};

inline ScAddr RoleTargetOf(ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

inline bool HasRelation(
    ScAgentContext & context,
    ScAddr const & sourceAddr,
    ScAddr const & targetAddr,
    ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstCommonArc, targetAddr, ScType::ConstPermPosArc, relationAddr);
  return it5->Next();
}

inline bool HasCompleteContext(ScAgentContext & context, ScAddr const & contextAddr)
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

inline bool HasValidResources(ScAgentContext & context, ScAddr const & systemAddr, ScAddr const & contextAddr)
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

inline bool HasActiveRegistryEntryWithPolicy(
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

inline ScAddr FindAdmissibleContract(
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

// Формирует S_(σ,C) по четырём конъюнктам assignable(σ, s, C) (гл. 2,
// шаг 2.1 / eq:assign). excludedSystem не входит в S_(σ,C) (шаг 2.5 —
// резерв после отказа исполнителя).
inline std::vector<Candidate> CollectAdmissible(
    ScAgentContext & context,
    ScAddr const & subtaskAddr,
    ScAddr const & contextAddr,
    float threshold,
    ScAddr const & excludedSystem = ScAddr::Empty)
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
    if (!context.IsElement(systemAddr) || systemAddr == excludedSystem)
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

// Реификация назначения: nrel_assigned_to + акт concept_process_allocation
// с шестью ролями и провенансным следом (rrel_priority -- если задана у σ).
inline void CreateAllocationAct(
    ScAgentContext & context,
    ScAddr const & subtaskAddr,
    ScAddr const & systemAddr,
    ScAddr const & contractAddr,
    ScAddr const & contextAddr,
    ScAddr const & assignmentTimeAddr,
    ScAddr const & thresholdLinkAddr,
    ScAddr const & resultLevelAddr)
{
  ScAddr const priorityAddr = TargetOf(context, subtaskAddr, AllocationKeynodes::nrel_subtask_priority);
  LinkByRelation(context, subtaskAddr, systemAddr, AllocationKeynodes::nrel_assigned_to);

  ScAddr const actAddr = context.GenerateNode(ScType::ConstNode);
  context.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_process_allocation, actAddr);
  context.GenerateConnector(ScType::ConstPermPosArc, resultLevelAddr, actAddr);

  LinkByRole(context, actAddr, subtaskAddr, AllocationKeynodes::rrel_subtask);
  LinkByRole(context, actAddr, systemAddr, AllocationKeynodes::rrel_assignee);
  LinkByRole(context, actAddr, contextAddr, AllocationKeynodes::rrel_context);
  LinkByRole(context, actAddr, assignmentTimeAddr, AllocationKeynodes::rrel_assignment_time);
  LinkByRole(context, actAddr, thresholdLinkAddr, AllocationKeynodes::rrel_required_confidence);
  LinkByRole(context, actAddr, AllocationKeynodes::agent_task_allocator, AllocationKeynodes::rrel_initiator);
  LinkByRelation(context, actAddr, contractAddr, AllocationKeynodes::nrel_assignment_uses_contract);

  ScAddr const provenanceAddr = context.GenerateNode(ScType::ConstNode);
  context.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_provenance_record, provenanceAddr);
  LinkByRelation(context, actAddr, provenanceAddr, AllocationKeynodes::nrel_has_provenance);
  LinkByRelation(
      context,
      provenanceAddr,
      AllocationKeynodes::agent_task_allocator,
      AllocationKeynodes::nrel_recorded_by_sc_agent);

  if (context.IsElement(priorityAddr))
    LinkByRole(context, actAddr, priorityAddr, AllocationKeynodes::rrel_priority);
}
}  // namespace trust_utils
