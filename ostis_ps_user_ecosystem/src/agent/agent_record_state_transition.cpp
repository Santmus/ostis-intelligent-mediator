#include "agent_record_state_transition.hpp"

#include <cmath>
#include <unordered_set>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/lifecycle_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::LinkByRole;
using trust_utils::ReadFloatLinkContent;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
ScAddr ClassOfState(ScAgentContext & context, ScAddr const & stateAddr)
{
  ScAddr const candidates[] = {
      LifecycleKeynodes::concept_state_accepted,
      LifecycleKeynodes::concept_state_interpretation,
      LifecycleKeynodes::concept_state_planning,
      LifecycleKeynodes::concept_state_assignment,
      LifecycleKeynodes::concept_state_execution,
      LifecycleKeynodes::concept_state_aggregation,
      LifecycleKeynodes::concept_state_verification,
      LifecycleKeynodes::concept_state_replanning,
      LifecycleKeynodes::concept_state_presentation,
      LifecycleKeynodes::concept_state_partial,
      LifecycleKeynodes::concept_state_clarification,
      LifecycleKeynodes::concept_state_refusal,
      LifecycleKeynodes::concept_state_cancelled,
  };
  for (ScAddr const & classAddr : candidates)
  {
    if (context.CheckConnector(classAddr, stateAddr, ScType::ConstPermPosArc))
      return classAddr;
  }
  return ScAddr::Empty;
}

bool IsTransitionAdmissible(ScAgentContext & context, ScAddr const & fromClassAddr, ScAddr const & toClassAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      fromClassAddr, ScType::ConstCommonArc, toClassAddr, ScType::ConstPermPosArc,
      LifecycleKeynodes::nrel_transitions_to);
  return it5->Next();
}

bool ReadResource(ScAgentContext & context, ScAddr const & stateAddr, ScAddr const & relationAddr, float & outValue)
{
  ScAddr const linkAddr = TargetOf(context, stateAddr, relationAddr);
  return context.IsElement(linkAddr) && ReadFloatLinkContent(context, linkAddr, outValue)
         && std::isfinite(outValue) && outValue >= 0.0f && std::floor(outValue) == outValue;
}

void WriteResource(ScAgentContext & context, ScAddr const & stateAddr, ScAddr const & relationAddr, float value)
{
  ScAddr const linkAddr = context.GenerateLink(ScType::ConstNodeLink);
  WriteFloatLinkContent(context, linkAddr, value);
  LinkByRelation(context, stateAddr, linkAddr, relationAddr);
}

// Поднимается по цепочке concept_state_transition (rrel_to_state →
// rrel_from_state) к начальному состоянию текущего цикла запроса и
// возвращает его исходный лимит N_ph.
bool ReadInitialPhaseBudget(ScAgentContext & context, ScAddr const & currentStateAddr, float & outValue)
{
  std::unordered_set<ScAddr, ScAddrHashFunc> visited;
  ScAddr cursor = currentStateAddr;
  visited.insert(cursor);

  while (true)
  {
    ScIterator5Ptr const incomingIt = context.CreateIterator5(
        ScType::Unknown, ScType::ConstPermPosArc, cursor, ScType::ConstPermPosArc,
        LifecycleKeynodes::rrel_to_state);
    if (!incomingIt->Next())
      return ReadResource(context, cursor, LifecycleKeynodes::nrel_remaining_phase_transitions, outValue);

    ScAddr const transitionAddr = incomingIt->Get(0);
    ScIterator5Ptr const fromIt = context.CreateIterator5(
        transitionAddr, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc,
        LifecycleKeynodes::rrel_from_state);
    if (!fromIt->Next() || !visited.insert(fromIt->Get(2)).second)
      return false;
    cursor = fromIt->Get(2);
  }
}

float CountPendingSubtasks(ScAgentContext & context, ScAddr const & requestAddr)
{
  float pending = 0.0f;
  ScIterator5Ptr const subtasksIt = context.CreateIterator5(
      requestAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
      LifecycleKeynodes::nrel_decomposed_into);
  while (subtasksIt->Next())
  {
    ScAddr const statusAddr = TargetOf(context, subtasksIt->Get(2), LifecycleKeynodes::nrel_subtask_status);
    // Терминальные статусы подзадач (статья, §3.8: executed/rejected/cancelled)
    // уже учтены в Reaudit Commission 15.12.2026 (Д3).
    if (statusAddr == LifecycleKeynodes::concept_subtask_status_completed
        || statusAddr == LifecycleKeynodes::concept_subtask_status_failed
        || statusAddr == LifecycleKeynodes::concept_subtask_status_cancelled)
      continue;
    pending += 1.0f;
  }
  return pending;
}
}  // namespace

ScAddr AgentRecordStateTransition::GetActionClass() const
{
  return LifecycleKeynodes::action_record_state_transition;
}

ScResult AgentRecordStateTransition::DoProgram(ScAction & action)
{
  auto const & [requestAddr, toClassAddr, transitionEventAddr, planVersionAddr, contextAddr, actorAddr] =
      action.GetArguments<6>();
  if (!m_context.IsElement(requestAddr) || !m_context.IsElement(toClassAddr)
      || !m_context.IsElement(transitionEventAddr) || !m_context.IsElement(planVersionAddr)
      || !m_context.IsElement(contextAddr) || !m_context.IsElement(actorAddr))
  {
    m_logger.Error("AgentRecordStateTransition: action does not have all six arguments.");
    return action.FinishWithError();
  }

  ScAddr const oldStateAddr = TargetOf(m_context, requestAddr, LifecycleKeynodes::nrel_has_state);
  if (!m_context.IsElement(oldStateAddr))
  {
    m_logger.Error("AgentRecordStateTransition: request has no current state.");
    return action.FinishWithError();
  }

  ScAddr const fromClassAddr = ClassOfState(m_context, oldStateAddr);
  if (!m_context.IsElement(fromClassAddr))
  {
    m_logger.Error("AgentRecordStateTransition: current state is not a recognized lifecycle class.");
    return action.FinishWithError();
  }

  if (!IsTransitionAdmissible(m_context, fromClassAddr, toClassAddr))
  {
    m_logger.Error("AgentRecordStateTransition: transition is not admissible (no nrel_transitions_to edge).");
    return action.FinishWithError();
  }

  float bRem = 0.0f;
  float dRem = 0.0f;
  float clarificationRem = 0.0f;
  float phaseRem = 0.0f;
  if (!ReadResource(m_context, oldStateAddr, LifecycleKeynodes::nrel_remaining_reassignment_budget, bRem)
      || !ReadResource(m_context, oldStateAddr, LifecycleKeynodes::nrel_remaining_replanning_depth, dRem)
      || !ReadResource(m_context, oldStateAddr, LifecycleKeynodes::nrel_remaining_clarification_rounds, clarificationRem)
      || !ReadResource(m_context, oldStateAddr, LifecycleKeynodes::nrel_remaining_phase_transitions, phaseRem))
  {
    m_logger.Error("AgentRecordStateTransition: current state has missing or invalid resource bookkeeping links.");
    return action.FinishWithError();
  }

  ScAddr const pendingLinkAddr = TargetOf(m_context, oldStateAddr, LifecycleKeynodes::nrel_remaining_pending_subtasks);
  float pendingPrev = 0.0f;
  bool const hasPendingSnapshot = m_context.IsElement(pendingLinkAddr);
  if (hasPendingSnapshot
      && (!ReadFloatLinkContent(m_context, pendingLinkAddr, pendingPrev) || !std::isfinite(pendingPrev)
          || pendingPrev < 0.0f || std::floor(pendingPrev) != pendingPrev))
  {
    m_logger.Error("AgentRecordStateTransition: current state has an invalid pending subtasks snapshot.");
    return action.FinishWithError();
  }

  float const pendingNow = CountPendingSubtasks(m_context, requestAddr);
  bool const pendingDecreased = hasPendingSnapshot && pendingNow < pendingPrev;

  bool const isReassignmentEdge = fromClassAddr == LifecycleKeynodes::concept_state_execution
                                  && toClassAddr == LifecycleKeynodes::concept_state_assignment;
  bool const isReplanningEdge = toClassAddr == LifecycleKeynodes::concept_state_replanning;
  bool const isTerminalEdge = m_context.CheckConnector(
      LifecycleKeynodes::concept_terminal_state, toClassAddr, ScType::ConstPermPosArc);

  if (isReassignmentEdge)
  {
    if (bRem <= 0.0f)
    {
      m_logger.Error("AgentRecordStateTransition: reassignment budget exhausted (b_rem = 0).");
      return action.FinishWithError();
    }
    bRem -= 1.0f;
  }
  if (isReplanningEdge)
  {
    if (dRem <= 0.0f)
    {
      m_logger.Error("AgentRecordStateTransition: replanning depth exhausted (d_rem = 0).");
      return action.FinishWithError();
    }
    dRem -= 1.0f;
  }
  if (isReassignmentEdge || isReplanningEdge || pendingDecreased)
  {
    // Ресурсный переход либо строгое убывание n_pend завершают текущую серию
    // фазовых переходов: N_ph восстанавливается к исходному лимиту начала
    // цикла (статья, §3.8, Statement 1 — ограничение числа ПОДРЯД идущих
    // переходов, оставляющих Φ неизменным).
    if (!ReadInitialPhaseBudget(m_context, oldStateAddr, phaseRem) || phaseRem <= 0.0f)
    {
      m_logger.Error("AgentRecordStateTransition: cannot determine initial phase budget of the cycle.");
      return action.FinishWithError();
    }
  }
  else if (!isTerminalEdge)
  {
    if (phaseRem <= 0.0f)
    {
      m_logger.Error("AgentRecordStateTransition: consecutive phase transition budget exhausted (N_ph = 0).");
      return action.FinishWithError();
    }
    phaseRem -= 1.0f;
  }

  ScAddr const newStateAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, toClassAddr, newStateAddr);
  WriteResource(m_context, newStateAddr, LifecycleKeynodes::nrel_remaining_reassignment_budget, bRem);
  WriteResource(m_context, newStateAddr, LifecycleKeynodes::nrel_remaining_replanning_depth, dRem);
  WriteResource(m_context, newStateAddr, LifecycleKeynodes::nrel_remaining_clarification_rounds, clarificationRem);
  WriteResource(m_context, newStateAddr, LifecycleKeynodes::nrel_remaining_phase_transitions, phaseRem);
  WriteResource(m_context, newStateAddr, LifecycleKeynodes::nrel_remaining_pending_subtasks, pendingNow);

  SetFunctionalRelationTarget(m_context, requestAddr, LifecycleKeynodes::nrel_has_state, newStateAddr);

  ScAddr const transitionAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, LifecycleKeynodes::concept_state_transition, transitionAddr);
  LinkByRole(m_context, transitionAddr, oldStateAddr, LifecycleKeynodes::rrel_from_state);
  LinkByRole(m_context, transitionAddr, newStateAddr, LifecycleKeynodes::rrel_to_state);
  LinkByRole(m_context, transitionAddr, transitionEventAddr, LifecycleKeynodes::rrel_transition_event);
  LinkByRole(m_context, transitionAddr, contextAddr, LifecycleKeynodes::rrel_context);
  LinkByRole(m_context, transitionAddr, actorAddr, LifecycleKeynodes::rrel_transition_actor);

  LinkByRelation(m_context, transitionAddr, transitionEventAddr, LifecycleKeynodes::nrel_caused_by_event);
  LinkByRelation(m_context, transitionAddr, planVersionAddr, LifecycleKeynodes::nrel_uses_plan_version);

  ScAddr const auditRecordAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, LifecycleKeynodes::concept_audit_record, auditRecordAddr);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, LifecycleKeynodes::concept_audit_record_transition, auditRecordAddr);
  LinkByRelation(m_context, transitionAddr, auditRecordAddr, LifecycleKeynodes::nrel_transition_recorded_in);

  ScAddr const provenanceAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(ScType::ConstPermPosArc, LifecycleKeynodes::concept_provenance_record, provenanceAddr);
  LinkByRelation(m_context, auditRecordAddr, provenanceAddr, LifecycleKeynodes::nrel_has_provenance);

  action.FormResult(newStateAddr, transitionAddr, auditRecordAddr);
  m_logger.Debug("AgentRecordStateTransition: transition recorded.");

  return action.FinishSuccessfully();
}
