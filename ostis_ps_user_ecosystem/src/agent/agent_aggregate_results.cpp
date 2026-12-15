#include "agent_aggregate_results.hpp"

#include <vector>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/integration_keynodes.hpp"

using trust_utils::IsClassMember;
using trust_utils::LinkByRelation;
using trust_utils::WriteFloatLinkContent;

ScAddr AgentAggregateResults::GetActionClass() const
{
  return IntegrationKeynodes::action_aggregate_results;
}

ScResult AgentAggregateResults::DoProgram(ScAction & action)
{
  auto const & [partialResultsGroupAddr, strategyAddr, contextAddr, resultLevelAddr] = action.GetArguments<4>();
  if (!m_context.IsElement(partialResultsGroupAddr) || !m_context.IsElement(strategyAddr)
      || !m_context.IsElement(contextAddr) || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentAggregateResults: action does not have all four arguments.");
    return action.FinishWithError();
  }

  // В реальной KB стратегии входят в concept_decision_aggregation_strategy
  // через кортеж разбиения nrel_subdividing (concepts/decisions.scs).
  if (!IsClassMember(m_context, strategyAddr, IntegrationKeynodes::concept_decision_aggregation_strategy))
  {
    m_logger.Error("AgentAggregateResults: strategy argument is not a decision aggregation strategy.");
    return action.FinishWithError();
  }

  std::vector<ScAddr> partialResults;
  ScIterator3Ptr const membersIt =
      m_context.CreateIterator3(partialResultsGroupAddr, ScType::ConstPermPosArc, ScType::Unknown);
  while (membersIt->Next())
    partialResults.push_back(membersIt->Get(2));
  if (partialResults.empty())
  {
    m_logger.Error("AgentAggregateResults: partial results group is empty, nothing to integrate.");
    return action.FinishWithError();
  }

  ScAddr const integratedResultAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_integrated_result, integratedResultAddr);
  LinkByRelation(m_context, integratedResultAddr, contextAddr, IntegrationKeynodes::nrel_generated_in_context);

  for (ScAddr const & partialResultAddr : partialResults)
  {
    LinkByRelation(m_context, partialResultAddr, integratedResultAddr, IntegrationKeynodes::nrel_integrated_in);
    LinkByRelation(m_context, integratedResultAddr, partialResultAddr, IntegrationKeynodes::nrel_aggregates);
    LinkByRelation(m_context, integratedResultAddr, partialResultAddr, IntegrationKeynodes::nrel_derived_from);
  }

  ScAddr const provenanceAddr = m_context.GenerateNode(ScType::ConstNode);
  m_context.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_provenance_record, provenanceAddr);
  LinkByRelation(m_context, integratedResultAddr, provenanceAddr, IntegrationKeynodes::nrel_has_provenance);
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

  action.FormResult(integratedResultAddr, valueLinkAddr);
  m_logger.Debug("AgentAggregateResults: integrated ", partialResults.size(), " partial result(s).");
  return action.FinishSuccessfully();
}
