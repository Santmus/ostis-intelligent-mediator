#include "agent_compute_sim_type.hpp"

#include <vector>

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "common/taxonomy_utils.hpp"
#include "keynodes/similarity_keynodes.hpp"

using trust_utils::CollectTaxonomyDepths;
using trust_utils::ComputePairTypeSimilarity;
using trust_utils::ResolveTaskTypes;
using trust_utils::TargetOf;
using trust_utils::WriteFloatLinkContent;

ScAddr AgentComputeSimType::GetActionClass() const
{
  return SimilarityKeynodes::action_compute_sim_type;
}

ScResult AgentComputeSimType::DoProgram(ScAction & action)
{
  auto const & [taskOrSubtaskAddr, systemOrProfileAddr, resultLevelAddr] = action.GetArguments<3>();
  if (!m_context.IsElement(taskOrSubtaskAddr) || !m_context.IsElement(systemOrProfileAddr)
      || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentComputeSimType: action does not have all three arguments.");
    return action.FinishWithError();
  }

  ScAddr const rootAddr = SimilarityKeynodes::concept_task_type;
  std::vector<ScAddr> const sigmaTypes = ResolveTaskTypes(m_context, taskOrSubtaskAddr, rootAddr);
  if (sigmaTypes.empty())
  {
    m_logger.Error("AgentComputeSimType: first argument has no task type in concept_task_type.");
    return action.FinishWithError();
  }

  ScAddr profileAddr = systemOrProfileAddr;
  if (!m_context.CheckConnector(
          SimilarityKeynodes::concept_capability_profile, systemOrProfileAddr, ScType::ConstPermPosArc))
  {
    profileAddr = TargetOf(m_context, systemOrProfileAddr, SimilarityKeynodes::nrel_has_capability_profile);
  }
  if (!m_context.IsElement(profileAddr))
  {
    m_logger.Error("AgentComputeSimType: second argument has no capability profile.");
    return action.FinishWithError();
  }

  std::vector<ScAddr> systemTypes;
  ScIterator5Ptr const typesIt = m_context.CreateIterator5(
      profileAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      SimilarityKeynodes::nrel_applies_to);
  while (typesIt->Next())
  {
    if (!CollectTaxonomyDepths(m_context, typesIt->Get(2), rootAddr).empty())
      systemTypes.push_back(typesIt->Get(2));
  }
  if (systemTypes.empty())
  {
    m_logger.Error("AgentComputeSimType: capability profile has no valid T_s (nrel_applies_to).");
    return action.FinishWithError();
  }

  double bestSim = 0.0;
  for (ScAddr const & tauSigma : sigmaTypes)
  {
    for (ScAddr const & tauS : systemTypes)
    {
      double const pairSim = ComputePairTypeSimilarity(m_context, tauSigma, tauS, rootAddr);
      if (pairSim < 0.0)
      {
        m_logger.Error("AgentComputeSimType: task type outside concept_task_type taxonomy.");
        return action.FinishWithError();
      }
      if (pairSim > bestSim)
        bestSim = pairSim;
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
  WriteFloatLinkContent(m_context, valueLinkAddr, static_cast<float>(bestSim));

  action.FormResult(taskOrSubtaskAddr, systemOrProfileAddr, valueLinkAddr);
  m_logger.Debug("AgentComputeSimType: sim_T = ", bestSim);

  return action.FinishSuccessfully();
}
