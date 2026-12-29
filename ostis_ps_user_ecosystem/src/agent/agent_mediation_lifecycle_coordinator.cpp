#include "agent_mediation_lifecycle_coordinator.hpp"

#include <cmath>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>
#include <algorithm>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/coordinator_keynodes.hpp"

using trust_utils::IsClassMember;
using trust_utils::LinkByRelation;
using trust_utils::LinkByRole;
using trust_utils::ReadFloatLinkContent;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

namespace
{
constexpr uint32_t kSubActionTimeoutMs = 5000;

// Сериализация шагов по запросу: sc-machine не имеет транзакций/CAS,
// поэтому параллельные вызовы координатора для одного requestAddr
// выстраиваются в очередь, а разные запросы не блокируют друг друга.
std::shared_ptr<std::mutex> LockForRequest(ScAddr const & requestAddr)
{
  static std::mutex locksMutex;
  static auto & requestLocks = *new std::unordered_map<ScAddr, std::shared_ptr<std::mutex>, ScAddrHashFunc>();

  std::lock_guard<std::mutex> const guard(locksMutex);
  std::shared_ptr<std::mutex> & slot = requestLocks[requestAddr];
  if (!slot)
    slot = std::make_shared<std::mutex>();
  return slot;
}

ScAddr ClassOfState(ScAgentContext & context, ScAddr const & stateAddr)
{
  ScAddr const candidates[] = {
      CoordinatorKeynodes::concept_state_accepted,
      CoordinatorKeynodes::concept_state_interpretation,
      CoordinatorKeynodes::concept_state_planning,
      CoordinatorKeynodes::concept_state_assignment,
      CoordinatorKeynodes::concept_state_execution,
      CoordinatorKeynodes::concept_state_aggregation,
      CoordinatorKeynodes::concept_state_verification,
      CoordinatorKeynodes::concept_state_replanning,
      CoordinatorKeynodes::concept_state_presentation,
      CoordinatorKeynodes::concept_state_partial,
      CoordinatorKeynodes::concept_state_clarification,
      CoordinatorKeynodes::concept_state_refusal,
      CoordinatorKeynodes::concept_state_cancelled,
  };
  for (ScAddr const & classAddr : candidates)
  {
    if (context.CheckConnector(classAddr, stateAddr, ScType::ConstPermPosArc))
      return classAddr;
  }
  return ScAddr::Empty;
}

bool IsTerminalClass(ScAgentContext & context, ScAddr const & classAddr)
{
  return context.CheckConnector(CoordinatorKeynodes::concept_terminal_state, classAddr, ScType::ConstPermPosArc);
}

bool IsTerminalStatus(ScAgentContext & context, ScAddr const & statusAddr)
{
  return statusAddr == CoordinatorKeynodes::concept_subtask_status_completed
         || statusAddr == CoordinatorKeynodes::concept_subtask_status_failed
         || statusAddr == CoordinatorKeynodes::concept_subtask_status_cancelled;
}

bool ReadResource(ScAgentContext & context, ScAddr const & stateAddr, ScAddr const & relationAddr, float & outValue)
{
  ScAddr const linkAddr = TargetOf(context, stateAddr, relationAddr);
  return context.IsElement(linkAddr) && ReadFloatLinkContent(context, linkAddr, outValue)
         && std::isfinite(outValue) && outValue >= 0.0f && std::floor(outValue) == outValue;
}

ScAddr RoleTarget(ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
  return it5->Next() ? it5->Get(2) : ScAddr::Empty;
}

ScAddr RoleSource(ScAgentContext & context, ScAddr const & targetAddr, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      ScType::Unknown, ScType::ConstPermPosArc, targetAddr, ScType::ConstPermPosArc, roleAddr);
  return it5->Next() ? it5->Get(0) : ScAddr::Empty;
}

bool HasRelation(ScAgentContext & context, ScAddr const & sourceAddr, ScAddr const & relationAddr)
{
  return context.CreateIterator5(sourceAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr)
      ->Next();
}

bool ReadIndicator(ScAgentContext & context, ScAddr const & resultNode, float & outValue)
{
  ScIterator3Ptr const it3 = context.CreateIterator3(resultNode, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  while (it3->Next())
  {
    if (ReadFloatLinkContent(context, it3->Get(2), outValue))
      return true;
  }
  return false;
}

ScAddr ResolveActionClass(ScAgentContext & context, ScAddr const & realizationAddr)
{
  return TargetOf(context, realizationAddr, CoordinatorKeynodes::nrel_sc_agent_action_class);
}

// Вызов суб-агента по спецификации из KB. При таймауте (например, при
// переполнении пула потоков) или ошибке действия не выполняет ретраев:
// возвращает false, а вызывающий код завершает шаг с ошибкой.
// При успехе outResultAddr (если задан) получает структуру результата
// суб-действия — единственный однозначный источник rrel_*-результатов.
bool InvokeAgent(
    ScAgentContext & context,
    ScAddr const & realizationAddr,
    std::initializer_list<ScAddr> const & args,
    ScAddr const & resultNode,
    float & outIndicator,
    ScAddr * outResultAddr = nullptr)
{
  ScAddr const actionClassAddr = ResolveActionClass(context, realizationAddr);
  if (!context.IsElement(actionClassAddr))
    return false;

  ScAction subAction = context.GenerateAction(actionClassAddr);
  size_t index = 1;
  for (ScAddr const & arg : args)
  {
    if (arg.IsValid())
      subAction.SetArgument(index, arg);
    ++index;
  }
  if (!subAction.InitiateAndWait(kSubActionTimeoutMs) || !subAction.IsFinishedSuccessfully())
    return false;
  if (outResultAddr)
    *outResultAddr = subAction.GetResult();
  return ReadIndicator(context, resultNode, outIndicator);
}

// Событие перехода читается из декларативного правила rule_lifecycle_*
// (rrel_from_state + rrel_to_state -> rrel_transition_event).
ScAddr FindTransitionEvent(ScAgentContext & context, ScAddr const & fromClass, ScAddr const & toClass)
{
  ScIterator3Ptr const rulesIt = context.CreateIterator3(
      CoordinatorKeynodes::concept_sc_rule, ScType::ConstPermPosArc, ScType::Unknown);
  while (rulesIt->Next())
  {
    ScAddr const ruleAddr = rulesIt->Get(2);
    if (RoleTarget(context, ruleAddr, CoordinatorKeynodes::rrel_from_state) != fromClass)
      continue;
    if (RoleTarget(context, ruleAddr, CoordinatorKeynodes::rrel_to_state) != toClass)
      continue;
    return RoleTarget(context, ruleAddr, CoordinatorKeynodes::rrel_transition_event);
  }
  return ScAddr::Empty;
}

class StepRunner
{
public:
  StepRunner(
      ScAgentContext & context,
      ScAddr const & requestAddr,
      ScAddr const & contextAddr,
      ScAddr const & actorAddr,
      ScAddr const & planVersionAddr,
      ScAddr const & nowLinkAddr,
      ScAddr const & resultLevelAddr)
    : m_context(context)
    , m_requestAddr(requestAddr)
    , m_contextAddr(contextAddr)
    , m_actorAddr(actorAddr)
    , m_planVersionAddr(planVersionAddr)
    , m_nowLinkAddr(nowLinkAddr)
    , m_resultLevelAddr(resultLevelAddr)
  {
  }

  ScResult Finish(ScAction & action, ScAddr const & outcomeClass, float indicator, ScAddr const & payload = ScAddr::Empty)
  {
    ScAddr const outcomeNode = m_context.GenerateNode(ScType::ConstNode);
    m_context.GenerateConnector(ScType::ConstPermPosArc, outcomeClass, outcomeNode);
    SetFunctionalRelationTarget(m_context, m_resultLevelAddr, CoordinatorKeynodes::nrel_step_outcome, outcomeNode);

    ScAddr const valueLinkAddr = m_context.GenerateLink(ScType::ConstNodeLink);
    WriteFloatLinkContent(m_context, valueLinkAddr, indicator);
    m_context.GenerateConnector(ScType::ConstPermPosArc, m_resultLevelAddr, valueLinkAddr);

    if (payload.IsValid())
      action.FormResult(m_requestAddr, outcomeNode, valueLinkAddr, payload);
    else
      action.FormResult(m_requestAddr, outcomeNode, valueLinkAddr);
    return action.FinishSuccessfully();
  }

  bool RecordTransition(ScAddr const & fromClass, ScAddr const & toClass)
  {
    ScAddr const eventAddr = FindTransitionEvent(m_context, fromClass, toClass);
    ScAddr const recordClass = ResolveActionClass(m_context, CoordinatorKeynodes::sc_agent_of_record_state_transition);
    if (!m_context.IsElement(eventAddr) || !m_context.IsElement(recordClass))
      return false;

    ScAction subAction = m_context.GenerateAction(recordClass);
    subAction.SetArguments(m_requestAddr, toClass, eventAddr, m_planVersionAddr, m_contextAddr, m_actorAddr);
    return subAction.InitiateAndWait(kSubActionTimeoutMs) && subAction.IsFinishedSuccessfully();
  }

  ScResult TransitionTo(ScAction & action, ScAddr const & fromClass, ScAddr const & toClass)
  {
    if (!RecordTransition(fromClass, toClass))
    {
      // Если ресурс восстановления уже исчерпан (d_rem = 0 для перехода
      // в x_replan), переход в терминальный отказ обязателен по Statement 1.
      if (toClass == CoordinatorKeynodes::concept_state_replanning)
        return Refuse(action, fromClass, CoordinatorKeynodes::concept_cause_no_competence);
      return action.FinishWithError();
    }

    if (IsTerminalClass(m_context, toClass))
    {
      UpdateTerminalTrust();
      return Finish(action, CoordinatorKeynodes::concept_step_terminal, 1.0f);
    }
    return Finish(action, CoordinatorKeynodes::concept_step_transitioned, 1.0f);
  }

  ScResult Refuse(
      ScAction & action,
      ScAddr const & fromClass,
      ScAddr const & causeClass,
      ScAddr const & recoveryClass = CoordinatorKeynodes::concept_recovery_restorative_action)
  {
    if (!RecordTransition(fromClass, CoordinatorKeynodes::concept_state_refusal))
      return action.FinishWithError();

    UpdateTerminalTrust();

    ScAddr const newStateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
    ScAddr const transitionAddr = RoleSource(m_context, newStateAddr, CoordinatorKeynodes::rrel_to_state);
    ScAddr const auditAddr = TargetOf(m_context, transitionAddr, CoordinatorKeynodes::nrel_transition_recorded_in);
    if (!m_context.IsElement(auditAddr))
      return action.FinishWithError();

    ScAddr const failureAddr = m_context.GenerateNode(ScType::ConstNode);
    m_context.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_processing_failure, failureAddr);
    LinkByRelation(m_context, m_requestAddr, failureAddr, CoordinatorKeynodes::nrel_resulted_in_failure);
    LinkByRelation(m_context, failureAddr, causeClass, CoordinatorKeynodes::nrel_failure_cause);

    ScAddr const recommendationAddr = m_context.GenerateNode(ScType::ConstNode);
    m_context.GenerateConnector(ScType::ConstPermPosArc, recoveryClass, recommendationAddr);
    LinkByRelation(m_context, failureAddr, recommendationAddr, CoordinatorKeynodes::nrel_recovery_recommendation);
    LinkByRelation(m_context, failureAddr, auditAddr, CoordinatorKeynodes::nrel_failure_audit_record);

    return Finish(action, CoordinatorKeynodes::concept_step_refused, 1.0f, failureAddr);
  }

  ScAddr ResolveParam(ScAddr const & subtaskAddr, ScKeynode const & relationAddr)
  {
    ScAddr const linkAddr = TargetOf(m_context, subtaskAddr, relationAddr);
    if (m_context.IsElement(linkAddr))
      return linkAddr;
    return TargetOf(m_context, m_requestAddr, relationAddr);
  }

  std::vector<ScAddr> SubtasksOfRequest()
  {
    std::vector<ScAddr> subtasks;
    ScIterator5Ptr const it5 = m_context.CreateIterator5(
        m_requestAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
        CoordinatorKeynodes::nrel_decomposed_into);
    while (it5->Next())
      subtasks.push_back(it5->Get(2));
    return subtasks;
  }

  ScResult StepAccepted(ScAction & action)
  {
    if (!IsClassMember(m_context, m_requestAddr, CoordinatorKeynodes::concept_valid_user_request))
      return Refuse(action, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_cause_constraint_violation);
    if (IsClassMember(m_context, m_requestAddr, CoordinatorKeynodes::concept_resolved_user_request))
      return TransitionTo(action, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_interpretation);

    ScAddr const stateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
    float clarRem = 0.0f;
    if (ReadResource(m_context, stateAddr, CoordinatorKeynodes::nrel_remaining_clarification_rounds, clarRem) && clarRem > 0.0f)
      return TransitionTo(action, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_state_clarification);
    return Refuse(action, CoordinatorKeynodes::concept_state_accepted, CoordinatorKeynodes::concept_cause_ambiguous);
  }

  ScResult StepInterpretation(ScAction & action)
  {
    ScAddr const intentAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_interprets);
    if (IsClassMember(m_context, m_requestAddr, CoordinatorKeynodes::concept_resolved_user_request)
        && m_context.IsElement(intentAddr)
        && m_context.IsElement(TargetOf(m_context, intentAddr, CoordinatorKeynodes::nrel_intent_goal)))
      return TransitionTo(action, CoordinatorKeynodes::concept_state_interpretation, CoordinatorKeynodes::concept_state_planning);

    // Внешний NLP-шов (AgentInterpretRequest): без разрешённого намерения
    // оркестратор не интерпретирует текст запроса сам.
    return Finish(action, CoordinatorKeynodes::concept_step_waiting_seam, 0.0f);
  }

  ScResult StepPlanning(ScAction & action)
  {
    if (SubtasksOfRequest().empty())
      return Finish(action, CoordinatorKeynodes::concept_step_waiting_seam, 0.0f);

    ScAddr const checkNode = m_context.GenerateNode(ScType::ConstNode);
    float valid = 0.0f;
    if (!InvokeAgent(
            m_context, CoordinatorKeynodes::sc_agent_of_check_acyclicity, {m_requestAddr, checkNode}, checkNode, valid))
      return action.FinishWithError();
    if (valid >= 1.0f)
      return TransitionTo(action, CoordinatorKeynodes::concept_state_planning, CoordinatorKeynodes::concept_state_assignment);
    return Refuse(action, CoordinatorKeynodes::concept_state_planning, CoordinatorKeynodes::concept_cause_constraint_violation);
  }

  ScResult StepAssignment(ScAction & action)
  {
    for (ScAddr const & subtaskAddr : SubtasksOfRequest())
    {
      ScAddr const statusAddr = TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_subtask_status);
      if (IsTerminalStatus(m_context, statusAddr) || statusAddr == CoordinatorKeynodes::concept_subtask_status_in_progress)
        continue;
      if (statusAddr == CoordinatorKeynodes::concept_subtask_status_reassigned
          && HasRelation(m_context, subtaskAddr, CoordinatorKeynodes::nrel_assigned_to))
      {
        ScAddr const redispatchNode = m_context.GenerateNode(ScType::ConstNode);
        float redispatched = 0.0f;
        if (!InvokeAgent(
                m_context,
                CoordinatorKeynodes::sc_agent_of_dispatch_ready_subtask,
                {subtaskAddr, redispatchNode},
                redispatchNode,
                redispatched))
          return action.FinishWithError();
        continue;
      }

      ScAddr const thresholdLink = ResolveParam(subtaskAddr, CoordinatorKeynodes::nrel_assignment_threshold);
      ScAddr const multiplicityLink = ResolveParam(subtaskAddr, CoordinatorKeynodes::nrel_coalition_multiplicity);
      if (!m_context.IsElement(thresholdLink) || !m_context.IsElement(multiplicityLink))
        return Finish(action, CoordinatorKeynodes::concept_step_waiting_seam, 0.0f);

      ScAddr const allocNode = m_context.GenerateNode(ScType::ConstNode);
      float allocated = 0.0f;
      if (!InvokeAgent(
              m_context,
              CoordinatorKeynodes::sc_agent_of_allocate_subtasks,
              {subtaskAddr, thresholdLink, multiplicityLink, m_contextAddr, m_nowLinkAddr, allocNode},
              allocNode,
              allocated))
        return action.FinishWithError();

      if (allocated < 1.0f)
      {
        ScAddr const handleNode = m_context.GenerateNode(ScType::ConstNode);
        float decomposable = 0.0f;
        if (!InvokeAgent(
                m_context,
                CoordinatorKeynodes::sc_agent_of_handle_no_admissible_assignment,
                {subtaskAddr, handleNode},
                handleNode,
                decomposable))
          return action.FinishWithError();
        if (decomposable >= 1.0f)
          return TransitionTo(action, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_state_replanning);
        return Refuse(action, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_cause_no_competence);
      }

      ScAddr const dispatchNode = m_context.GenerateNode(ScType::ConstNode);
      float dispatched = 0.0f;
      if (!InvokeAgent(
              m_context,
              CoordinatorKeynodes::sc_agent_of_dispatch_ready_subtask,
              {subtaskAddr, dispatchNode},
              dispatchNode,
              dispatched))
        return action.FinishWithError();
    }
    return TransitionTo(action, CoordinatorKeynodes::concept_state_assignment, CoordinatorKeynodes::concept_state_execution);
  }

  ScResult StepExecution(ScAction & action)
  {
    ScAddr const stateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
    float bRem = 0.0f;
    float dRem = 0.0f;
    if (!ReadResource(m_context, stateAddr, CoordinatorKeynodes::nrel_remaining_reassignment_budget, bRem)
        || !ReadResource(m_context, stateAddr, CoordinatorKeynodes::nrel_remaining_replanning_depth, dRem))
      return action.FinishWithError();

    ScAddr const deadlineLink = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_deadline);
    if (m_context.IsElement(deadlineLink))
    {
      ScAddr const monitorNode = m_context.GenerateNode(ScType::ConstNode);
      float triggered = 0.0f;
      if (!InvokeAgent(
              m_context,
              CoordinatorKeynodes::sc_agent_of_execution_monitor,
              {m_requestAddr, deadlineLink, m_nowLinkAddr, monitorNode},
              monitorNode,
              triggered))
        return action.FinishWithError();
      if (triggered >= 1.0f)
      {
        ScIterator3Ptr const childIt = m_context.CreateIterator3(monitorNode, ScType::ConstPermPosArc, ScType::ConstNode);
        ScAddr const eventAddr = childIt->Next() ? childIt->Get(2) : ScAddr::Empty;
        if (m_context.CheckConnector(CoordinatorKeynodes::concept_event_timeout, eventAddr, ScType::ConstPermPosArc))
          return Refuse(action, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_cause_timeout);
        // Событие исчерпания ресурса уже учтено в bRem/dRem ниже.
      }
    }

    std::vector<ScAddr> const subtasks = SubtasksOfRequest();
    for (ScAddr const & subtaskAddr : subtasks)
    {
      ScAddr const statusAddr = TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_subtask_status);
      bool failed = statusAddr == CoordinatorKeynodes::concept_subtask_status_failed;
      if (!failed)
      {
        ScIterator5Ptr const actsIt = m_context.CreateIterator5(
            ScType::Unknown, ScType::ConstCommonArc, subtaskAddr, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_executes);
        while (actsIt->Next())
        {
          if (m_context.CheckConnector(
                  CoordinatorKeynodes::concept_execution_act_failed, actsIt->Get(0), ScType::ConstPermPosArc))
          {
            failed = true;
            break;
          }
        }
      }
      if (!failed)
        continue;

      if (bRem > 0.0f)
      {
        ScAddr const failedSystem = TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_assigned_to);
        ScAddr const thresholdLink = ResolveParam(subtaskAddr, CoordinatorKeynodes::nrel_assignment_threshold);
        if (m_context.IsElement(failedSystem) && m_context.IsElement(thresholdLink))
        {
          ScAddr const reassignNode = m_context.GenerateNode(ScType::ConstNode);
          float reassigned = 0.0f;
          if (!InvokeAgent(
                  m_context,
                  CoordinatorKeynodes::sc_agent_of_reassign_subtask,
                  {m_requestAddr, subtaskAddr, failedSystem, m_contextAddr, thresholdLink, m_nowLinkAddr, reassignNode},
                  reassignNode,
                  reassigned))
            return action.FinishWithError();
          if (reassigned >= 1.0f)
            return TransitionTo(action, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_assignment);
        }
      }
      if (dRem > 0.0f)
        return TransitionTo(action, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_replanning);
      return Refuse(action, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_cause_no_competence);
    }

    if (!subtasks.empty())
    {
      bool allCompleted = true;
      for (ScAddr const & subtaskAddr : subtasks)
      {
        if (TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_subtask_status)
            != CoordinatorKeynodes::concept_subtask_status_completed)
        {
          allCompleted = false;
          break;
        }
      }
      if (allCompleted)
        return TransitionTo(action, CoordinatorKeynodes::concept_state_execution, CoordinatorKeynodes::concept_state_aggregation);
    }

    return Finish(action, CoordinatorKeynodes::concept_step_waiting_external, 0.0f);
  }

  ScResult StepReplanning(ScAction & action)
  {
    for (ScAddr const & subtaskAddr : SubtasksOfRequest())
    {
      if (!IsTerminalStatus(m_context, TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_subtask_status)))
        return TransitionTo(action, CoordinatorKeynodes::concept_state_replanning, CoordinatorKeynodes::concept_state_planning);
    }
    return Refuse(
        action,
        CoordinatorKeynodes::concept_state_replanning,
        CoordinatorKeynodes::concept_cause_temporarily_unavailable);
  }

  ScResult StepAggregation(ScAction & action)
  {
    ScAddr const strategyAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_aggregation_strategy);
    if (!m_context.IsElement(strategyAddr))
      return Finish(action, CoordinatorKeynodes::concept_step_waiting_seam, 0.0f);

    ScAddr const groupAddr = m_context.GenerateNode(ScType::ConstNode);
    for (ScAddr const & subtaskAddr : SubtasksOfRequest())
    {
      ScIterator5Ptr const resultsIt = m_context.CreateIterator5(
          ScType::Unknown, ScType::ConstCommonArc, subtaskAddr, ScType::ConstPermPosArc,
          CoordinatorKeynodes::nrel_caused_by_subtask);
      while (resultsIt->Next())
      {
        if (m_context.CheckConnector(CoordinatorKeynodes::concept_partial_result, resultsIt->Get(0), ScType::ConstPermPosArc))
          m_context.GenerateConnector(ScType::ConstPermPosArc, groupAddr, resultsIt->Get(0));
      }
    }

    // К1 (ратификация 29.12.2026, Conflict Resolution Routing
    // Commission): интегрированный результат с неразрешёнными
    // конфликтами сначала пытаем разрешить по доверию — но только для
    // конфликтов предпочтений и при допускающей это стратегии запроса
    // (статья §3.7). Фактический конфликт, несовместимая стратегия или
    // неудача разрешения идут в x_clar/отказ без изменений.
    ScAddr const existingIrAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_integrated_result);
    if (m_context.IsElement(existingIrAddr))
    {
      std::vector<ScAddr> const conflicts = UnresolvedConflictsOf(existingIrAddr);
      if (!conflicts.empty())
        return ResolveConflictsOrEscalate(action, groupAddr, strategyAddr, conflicts);

      // Результат уже интегрирован и конфликтов нет — повторная
      // агрегация не нужна, сразу в x_verify.
      return TransitionTo(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_verification);
    }

    ScAddr const aggNode = m_context.GenerateNode(ScType::ConstNode);
    float aggregated = 0.0f;
    ScAddr aggResultAddr;
    if (!InvokeAgent(
            m_context,
            CoordinatorKeynodes::sc_agent_of_aggregate_results,
            {groupAddr, strategyAddr, m_contextAddr, aggNode},
            aggNode,
            aggregated,
            &aggResultAddr))
      return action.FinishWithError();
    if (aggregated < 1.0f)
      return Refuse(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_cause_unresolved_conflict);

    // Интегрированный результат читается из структуры результата
    // суб-действия (rrel_1), а не поиском по группе: свежий IR однозначен,
    // тогда как у частичных результатов может остаться integrated_in от
    // IR предыдущей попытки.
    ScAddr const irAddr = StructureIntegratedResult(aggResultAddr);
    if (!m_context.IsElement(irAddr))
      return action.FinishWithError();
    SetFunctionalRelationTarget(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_integrated_result, irAddr);

    // Агент агрегации конфликты не создаёт; детектирование — внешний
    // шов платформы, овеществляющий конфликт дугой has_unresolved_conflict
    // на IR. Если шов сработал синхронно — обрабатываем здесь же.
    std::vector<ScAddr> const conflicts = UnresolvedConflictsOf(irAddr);
    if (!conflicts.empty())
      return ResolveConflictsOrEscalate(action, groupAddr, strategyAddr, conflicts);
    return TransitionTo(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_verification);
  }

  ScResult StepVerification(ScAction & action)
  {
    ScAddr const irAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_integrated_result);
    if (!m_context.IsElement(irAddr))
      return Finish(action, CoordinatorKeynodes::concept_step_waiting_seam, 0.0f);

    ScAddr const verifyNode = m_context.GenerateNode(ScType::ConstNode);
    float valid = 0.0f;
    if (!InvokeAgent(
            m_context,
            CoordinatorKeynodes::sc_agent_of_validate_integration,
            {irAddr, verifyNode, m_actorAddr},
            verifyNode,
            valid))
      return action.FinishWithError();

    if (valid < 1.0f)
    {
      ScAddr const stateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
      float dRem = 0.0f;
      if (ReadResource(m_context, stateAddr, CoordinatorKeynodes::nrel_remaining_replanning_depth, dRem) && dRem > 0.0f)
        return TransitionTo(action, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_replanning);
      return Refuse(action, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_cause_constraint_violation);
    }

    ScIterator5Ptr const authorsIt = m_context.CreateIterator5(
        ScType::Unknown, ScType::ConstCommonArc, m_requestAddr, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_formulates);
    if (!authorsIt->Next())
      return Refuse(action, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_cause_access_denied);
    ScAddr const userAddr = authorsIt->Get(0);

    ScAddr const publishNode = m_context.GenerateNode(ScType::ConstNode);
    float published = 0.0f;
    if (!InvokeAgent(
            m_context,
            CoordinatorKeynodes::sc_agent_of_publish_result,
            {irAddr, userAddr, publishNode},
            publishNode,
            published))
      return action.FinishWithError();
    if (published < 1.0f)
      return Refuse(action, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_cause_unresolved_conflict);

    return TransitionTo(action, CoordinatorKeynodes::concept_state_verification, CoordinatorKeynodes::concept_state_presentation);
  }

  ScResult Run(ScAction & action)
  {
    ScAddr const oldStateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
    ScAddr const fromClass = ClassOfState(m_context, oldStateAddr);
    if (!m_context.IsElement(fromClass))
      return action.FinishWithError();

    if (IsTerminalClass(m_context, fromClass))
      return Finish(action, CoordinatorKeynodes::concept_step_terminal, 1.0f);

    if (fromClass == CoordinatorKeynodes::concept_state_accepted)
      return StepAccepted(action);
    if (fromClass == CoordinatorKeynodes::concept_state_interpretation)
      return StepInterpretation(action);
    if (fromClass == CoordinatorKeynodes::concept_state_planning)
      return StepPlanning(action);
    if (fromClass == CoordinatorKeynodes::concept_state_assignment)
      return StepAssignment(action);
    if (fromClass == CoordinatorKeynodes::concept_state_execution)
      return StepExecution(action);
    if (fromClass == CoordinatorKeynodes::concept_state_replanning)
      return StepReplanning(action);
    if (fromClass == CoordinatorKeynodes::concept_state_aggregation)
      return StepAggregation(action);
    if (fromClass == CoordinatorKeynodes::concept_state_verification)
      return StepVerification(action);

    return action.FinishWithError();
  }

private:
  // FormResult sc-machine добавляет элементы в структуру результата
  // обычными дугами принадлежности (без rrel_*), поэтому искомый
  // интегрированный результат выбирается по классу среди элементов
  // структуры — единственный однозначный критерий.
  ScAddr StructureIntegratedResult(ScAddr const & resultAddr)
  {
    if (!m_context.IsElement(resultAddr))
      return ScAddr::Empty;
    ScIterator3Ptr const it3 = m_context.CreateIterator3(resultAddr, ScType::ConstPermPosArc, ScType::Unknown);
    while (it3->Next())
    {
      ScAddr const & elemAddr = it3->Get(2);
      if (m_context.CheckConnector(
              CoordinatorKeynodes::concept_integrated_result, elemAddr, ScType::ConstPermPosArc))
        return elemAddr;
    }
    return ScAddr::Empty;
  }

  std::vector<ScAddr> UnresolvedConflictsOf(ScAddr const & irAddr)
  {
    std::vector<ScAddr> conflicts;
    ScIterator5Ptr const it5 = m_context.CreateIterator5(
        irAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
        CoordinatorKeynodes::nrel_has_unresolved_conflict);
    while (it5->Next())
      conflicts.push_back(it5->Get(2));
    return conflicts;
  }

  // Вызов AgentResolveByTrustWeighted (3 аргумента, без узла уровня
  // результата — поэтому вне общего InvokeAgent). Успех = успешное
  // завершение действия + перевод конфликта в resolved; новый
  // интегрированный результат читается через rrel_1 структуры результата.
  bool InvokeResolver(ScAddr const & groupAddr, ScAddr const & conflictAddr, ScAddr & outIrAddr)
  {
    ScAddr const recordClass = ResolveActionClass(m_context, CoordinatorKeynodes::sc_agent_of_resolve_by_trust_weighted);
    if (!m_context.IsElement(recordClass))
      return false;
    ScAction subAction = m_context.GenerateAction(recordClass);
    subAction.SetArguments(groupAddr, conflictAddr, m_contextAddr);
    if (!subAction.InitiateAndWait(kSubActionTimeoutMs) || !subAction.IsFinishedSuccessfully())
      return false;
    if (TargetOf(m_context, conflictAddr, CoordinatorKeynodes::nrel_conflict_status)
        != CoordinatorKeynodes::concept_conflict_status_resolved)
      return false;
    outIrAddr = StructureIntegratedResult(subAction.GetResult());
    return m_context.IsElement(outIrAddr);
  }

  // К1: конфликты предпочтений при стратегии trust_weighted разрешаются
  // голосованием по доверию; всё остальное — уточнение либо отказ.
  ScResult ResolveConflictsOrEscalate(
      ScAction & action,
      ScAddr const & groupAddr,
      ScAddr const & strategyAddr,
      std::vector<ScAddr> const & conflicts)
  {
    bool const canResolveByTrust =
        IsClassMember(m_context, strategyAddr, CoordinatorKeynodes::concept_strategy_trust_weighted)
        && std::all_of(
            conflicts.begin(),
            conflicts.end(),
            [&](ScAddr const & conflictAddr)
            {
              return IsClassMember(m_context, conflictAddr, CoordinatorKeynodes::concept_preference_conflict)
                     && !IsClassMember(m_context, conflictAddr, CoordinatorKeynodes::concept_factual_conflict);
            });

    if (canResolveByTrust)
    {
      ScAddr resolvedIrAddr;
      bool allResolved = true;
      for (ScAddr const & conflictAddr : conflicts)
      {
        if (!InvokeResolver(groupAddr, conflictAddr, resolvedIrAddr))
        {
          allResolved = false;
          break;
        }
      }
      if (allResolved && m_context.IsElement(resolvedIrAddr))
      {
        // Разрешённый конфликт сохранён в провенансе, а запрос
        // переключается на интегрированный результат резолвера — он
        // несёт объяснение с resolves_conflict (статья, eq:integrated).
        SetFunctionalRelationTarget(
            m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_integrated_result, resolvedIrAddr);
        return TransitionTo(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_verification);
      }
    }

    ScAddr const stateAddr = TargetOf(m_context, m_requestAddr, CoordinatorKeynodes::nrel_has_state);
    float clarRem = 0.0f;
    if (ReadResource(m_context, stateAddr, CoordinatorKeynodes::nrel_remaining_clarification_rounds, clarRem)
        && clarRem > 0.0f)
      return TransitionTo(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_state_clarification);
    return Refuse(action, CoordinatorKeynodes::concept_state_aggregation, CoordinatorKeynodes::concept_cause_unresolved_conflict);
  }

  // Посттерминальное обновление t_rel (статья, §3.9, шаг 10): только по
  // наблюдаемым исходам — наличие частичного результата исполнителя для
  // завершённой подзадачи (nu_rel = 1) либо акт отказа (nu_rel = 0).
  // Вызывается один раз при входе в терминальное состояние.
  void UpdateTerminalTrust()
  {
    for (ScAddr const & subtaskAddr : SubtasksOfRequest())
    {
      ScAddr const statusAddr = TargetOf(m_context, subtaskAddr, CoordinatorKeynodes::nrel_subtask_status);
      bool const completed = statusAddr == CoordinatorKeynodes::concept_subtask_status_completed;
      bool failed = statusAddr == CoordinatorKeynodes::concept_subtask_status_failed;
      if (!failed)
      {
        ScIterator5Ptr const actsIt = m_context.CreateIterator5(
            ScType::Unknown, ScType::ConstCommonArc, subtaskAddr, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_executes);
        while (actsIt->Next())
        {
          if (m_context.CheckConnector(
                  CoordinatorKeynodes::concept_execution_act_failed, actsIt->Get(0), ScType::ConstPermPosArc))
          {
            failed = true;
            break;
          }
        }
      }
      if (!completed && !failed)
        continue;

      ScIterator5Ptr const assigneesIt = m_context.CreateIterator5(
          subtaskAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_assigned_to);
      while (assigneesIt->Next())
      {
        ScAddr const systemAddr = assigneesIt->Get(2);
        float outcome = failed ? 0.0f : 1.0f;
        if (completed)
        {
          bool reported = false;
          ScIterator5Ptr const resultsIt = m_context.CreateIterator5(
              ScType::Unknown, ScType::ConstCommonArc, systemAddr, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_produced_by);
          while (resultsIt->Next())
          {
            if (TargetOf(m_context, resultsIt->Get(0), CoordinatorKeynodes::nrel_caused_by_subtask) == subtaskAddr)
            {
              reported = true;
              break;
            }
          }
          if (!reported)
            continue;
        }

        ScAddr trustLevel = TargetOf(m_context, systemAddr, CoordinatorKeynodes::nrel_has_trust_level);
        if (!m_context.IsElement(trustLevel))
        {
          trustLevel = m_context.GenerateNode(ScType::ConstNode);
          m_context.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_trust_level, trustLevel);
          m_context.GenerateConnector(
              ScType::ConstPermPosArc, CoordinatorKeynodes::concept_trust_component_reliability, trustLevel);
          LinkByRelation(m_context, systemAddr, trustLevel, CoordinatorKeynodes::nrel_has_trust_level);
        }

        ScAddr const outcomeLink = m_context.GenerateLink(ScType::ConstNodeLink);
        WriteFloatLinkContent(m_context, outcomeLink, outcome);
        ScAddr const relNode = m_context.GenerateNode(ScType::ConstNode);
        float updated = 0.0f;
        if (!InvokeAgent(
                m_context,
                CoordinatorKeynodes::sc_agent_of_update_trust_reliability,
                {trustLevel, outcomeLink},
                relNode,
                updated))
          continue;

        ScAddr const accLevel = EnsureTrustComponent(systemAddr, CoordinatorKeynodes::concept_trust_component_accuracy);
        ScAddr const secLevel = EnsureTrustComponent(systemAddr, CoordinatorKeynodes::concept_trust_component_security);
        ScAddr const trLevel = EnsureTrustComponent(systemAddr, CoordinatorKeynodes::concept_trust_component_transparency);
        ScAddr const aggregateLevel = m_context.GenerateNode(ScType::ConstNode);
        m_context.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_trust_level, aggregateLevel);
        ScAddr const aggregateNode = m_context.GenerateNode(ScType::ConstNode);
        float aggregated = 0.0f;
        InvokeAgent(
            m_context,
            CoordinatorKeynodes::sc_agent_of_aggregate_trust,
            {trustLevel, accLevel, secLevel, trLevel, aggregateLevel},
            aggregateNode,
            aggregated);
      }
    }
  }

  ScAddr EnsureTrustComponent(ScAddr const & systemAddr, ScAddr const & componentClass)
  {
    ScIterator5Ptr const it5 = m_context.CreateIterator5(
        systemAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, CoordinatorKeynodes::nrel_has_trust_level);
    while (it5->Next())
    {
      if (m_context.CheckConnector(componentClass, it5->Get(2), ScType::ConstPermPosArc))
        return it5->Get(2);
    }
    ScAddr const componentAddr = m_context.GenerateNode(ScType::ConstNode);
    m_context.GenerateConnector(ScType::ConstPermPosArc, CoordinatorKeynodes::concept_trust_level, componentAddr);
    m_context.GenerateConnector(ScType::ConstPermPosArc, componentClass, componentAddr);
    LinkByRelation(m_context, systemAddr, componentAddr, CoordinatorKeynodes::nrel_has_trust_level);
    return componentAddr;
  }

  ScAgentContext & m_context;
  ScAddr m_requestAddr;
  ScAddr m_contextAddr;
  ScAddr m_actorAddr;
  ScAddr m_planVersionAddr;
  ScAddr m_nowLinkAddr;
  ScAddr m_resultLevelAddr;
};
}  // namespace

ScAddr AgentMediationLifecycleCoordinator::GetActionClass() const
{
  return CoordinatorKeynodes::action_advance_lifecycle;
}

ScResult AgentMediationLifecycleCoordinator::DoProgram(ScAction & action)
{
  auto const & [requestAddr, contextAddr, actorAddr, planVersionAddr, nowLinkAddr, resultLevelAddr] =
      action.GetArguments<6>();
  if (!m_context.IsElement(requestAddr) || !m_context.IsElement(contextAddr) || !m_context.IsElement(actorAddr)
      || !m_context.IsElement(planVersionAddr) || !m_context.IsElement(nowLinkAddr)
      || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentMediationLifecycleCoordinator: action does not have all six arguments.");
    return action.FinishWithError();
  }
  if (!m_context.IsElement(TargetOf(m_context, requestAddr, CoordinatorKeynodes::nrel_has_state)))
  {
    m_logger.Error("AgentMediationLifecycleCoordinator: request has no current state.");
    return action.FinishWithError();
  }

  std::shared_ptr<std::mutex> const requestLock = LockForRequest(requestAddr);
  std::lock_guard<std::mutex> const guard(*requestLock);
  StepRunner runner(m_context, requestAddr, contextAddr, actorAddr, planVersionAddr, nowLinkAddr, resultLevelAddr);
  return runner.Run(action);
}
