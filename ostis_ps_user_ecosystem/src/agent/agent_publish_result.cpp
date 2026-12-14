#include "agent_publish_result.hpp"

#include <sc-memory/sc_memory_headers.hpp>

#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/integration_keynodes.hpp"

using trust_utils::IsClassMember;
using trust_utils::SetFunctionalRelationTarget;
using trust_utils::TargetOf;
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
}  // namespace

ScAddr AgentPublishResult::GetActionClass() const
{
  return IntegrationKeynodes::action_publish_result;
}

ScResult AgentPublishResult::DoProgram(ScAction & action)
{
  auto const & [integratedResultAddr, userAddr, resultLevelAddr] = action.GetArguments<3>();
  if (!m_context.IsElement(integratedResultAddr) || !m_context.IsElement(userAddr)
      || !m_context.IsElement(resultLevelAddr))
  {
    m_logger.Error("AgentPublishResult: action does not have all three arguments.");
    return action.FinishWithError();
  }

  if (!m_context.CheckConnector(
          IntegrationKeynodes::concept_integrated_result, integratedResultAddr, ScType::ConstPermPosArc))
  {
    m_logger.Error("AgentPublishResult: result argument is not an integrated result.");
    return action.FinishWithError();
  }
  // В реальной KB пользователи типизированы подклассами concept_user
  // (concept_end_user, concept_domain_expert и др.) через nrel_subdividing
  // и nrel_inclusion без обязательной прямой дуги concept_user.
  if (!IsClassMember(m_context, userAddr, IntegrationKeynodes::concept_user))
  {
    m_logger.Error("AgentPublishResult: user argument is not a user.");
    return action.FinishWithError();
  }

  // constraint_integrated_result: final(r) → verified(r) ∧
  // (∃e. explained_by(r, e)) ∧ ¬has_unresolved_conflict(r).
  // Единственный писатель nrel_verified → concept_verification_passed --
  // AgentValidateIntegration (§5.7), повторная проверка подписей вместо
  // доверия записанному предикату означала бы дублирование валидатора.
  bool const admissible =
      TargetOf(m_context, integratedResultAddr, IntegrationKeynodes::nrel_verified)
          == IntegrationKeynodes::concept_verification_passed
      && HasRelation(m_context, integratedResultAddr, IntegrationKeynodes::nrel_explained_by)
      && !HasRelation(m_context, integratedResultAddr, IntegrationKeynodes::nrel_has_unresolved_conflict);

  if (admissible)
  {
    // nrel_delivered_to функционально: повторная публикация сменит цель,
    // а не породит вторую дугу.
    SetFunctionalRelationTarget(m_context, integratedResultAddr, IntegrationKeynodes::nrel_delivered_to, userAddr);
  }
  else
  {
    m_logger.Debug("AgentPublishResult: publication blocked (constraint_integrated_result).");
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
  WriteFloatLinkContent(m_context, valueLinkAddr, admissible ? 1.0f : 0.0f);

  action.FormResult(integratedResultAddr, valueLinkAddr);
  m_logger.Debug("AgentPublishResult: published = ", admissible);
  return action.FinishSuccessfully();
}
