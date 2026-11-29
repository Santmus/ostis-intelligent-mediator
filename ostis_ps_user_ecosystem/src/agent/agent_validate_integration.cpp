#include "agent_validate_integration.hpp"

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/integration_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::WriteFloatLinkContent;

namespace
{
bool HasRelation(
    ScAgentContext & context,
    ScAddr const & sourceAddr,
    ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 = context.CreateIterator5(
      sourceAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  return it5->Next();
}

bool IsIntegratedResult(ScAgentContext & context, ScAddr const & resultAddr)
{
  return context.CheckConnector(
      IntegrationKeynodes::concept_integrated_result, resultAddr, ScType::ConstPermPosArc);
}
}  // namespace

ScAddr AgentValidateIntegration::GetActionClass() const
{
  return IntegrationKeynodes::action_validate_integration;
}

ScResult AgentValidateIntegration::DoProgram(ScAction & action)
{
  auto const & [integratedResultAddr, resultLevelAddr, mediatorAddr] = action.GetArguments<3>();
  if (!m_context.IsElement(integratedResultAddr) || !m_context.IsElement(resultLevelAddr)
      || !m_context.IsElement(mediatorAddr))
  {
    m_logger.Error("AgentValidateIntegration: action does not have all three arguments.");
    return action.FinishWithError();
  }

  if (!m_context.CheckConnector(
          IntegrationKeynodes::concept_intelligent_mediator, mediatorAddr, ScType::ConstPermPosArc))
  {
    m_logger.Error("AgentValidateIntegration: mediator argument is not an intelligent mediator.");
    return action.FinishWithError();
  }

  bool const valid = IsIntegratedResult(m_context, integratedResultAddr)
                     && HasRelation(m_context, integratedResultAddr, IntegrationKeynodes::nrel_explained_by)
                     && HasRelation(m_context, integratedResultAddr, IntegrationKeynodes::nrel_has_provenance)
                     && HasRelation(m_context, integratedResultAddr, IntegrationKeynodes::nrel_generated_in_context)
                     && !HasRelation(
                         m_context, integratedResultAddr, IntegrationKeynodes::nrel_has_unresolved_conflict);

  SetFunctionalRelationTarget(
      m_context,
      integratedResultAddr,
      IntegrationKeynodes::nrel_verified,
      valid ? IntegrationKeynodes::concept_verification_passed
            : IntegrationKeynodes::concept_verification_failed);

  if (valid)
  {
    LinkByRelation(m_context, integratedResultAddr, mediatorAddr, IntegrationKeynodes::nrel_validated_by);
    LinkByRelation(m_context, mediatorAddr, integratedResultAddr, IntegrationKeynodes::nrel_verifies);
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
  WriteFloatLinkContent(m_context, valueLinkAddr, valid ? 1.0f : 0.0f);

  action.FormResult(integratedResultAddr, valueLinkAddr);
  m_logger.Debug("AgentValidateIntegration: valid = ", valid);
  return action.FinishSuccessfully();
}
