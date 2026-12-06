#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_record_prov_entity.hpp"
#include "keynodes/provenance_keynodes.hpp"

using AgentRecordProvEntityTest = ScMemoryTest;

namespace
{
ScAddr TargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}
}  // namespace

// Базовый случай: результат, деятельность и агент существуют --
// создаётся PROV Entity, связанная wasGeneratedBy/wasAttributedTo/
// has_provenance.
TEST_F(AgentRecordProvEntityTest, RecordsEntityWithGeneratedByAndAttributedTo)
{
  m_ctx->SubscribeAgent<AgentRecordProvEntity>();

  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const activityAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const agentAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(ProvenanceKeynodes::action_record_prov_entity);
  action.SetArguments(resultAddr, activityAddr, agentAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());

  ScAddr const entityAddr = TargetOf(*m_ctx, resultAddr, ProvenanceKeynodes::nrel_has_provenance);
  ASSERT_TRUE(m_ctx->IsElement(entityAddr));
  EXPECT_TRUE(m_ctx->CheckConnector(ProvenanceKeynodes::concept_prov_entity, entityAddr, ScType::ConstPermPosArc));
  EXPECT_EQ(TargetOf(*m_ctx, entityAddr, ProvenanceKeynodes::nrel_prov_was_generated_by), activityAddr);
  EXPECT_EQ(TargetOf(*m_ctx, entityAddr, ProvenanceKeynodes::nrel_prov_was_attributed_to), agentAddr);

  m_ctx->UnsubscribeAgent<AgentRecordProvEntity>();
}

// Существующая общая провенансная запись дополняется до PROV Entity и
// сохраняется при повторном вызове: прежний след не перезаписывается.
TEST_F(AgentRecordProvEntityTest, PreservesAndEnrichesExistingProvenanceRecord)
{
  m_ctx->SubscribeAgent<AgentRecordProvEntity>();

  ScAddr const resultAddr = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const existingRecordAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(
      ScType::ConstPermPosArc, ProvenanceKeynodes::concept_provenance_record, existingRecordAddr);
  ScAddr const existingArcAddr = m_ctx->GenerateConnector(ScType::ConstCommonArc, resultAddr, existingRecordAddr);
  m_ctx->GenerateConnector(
      ScType::ConstPermPosArc, ProvenanceKeynodes::nrel_has_provenance, existingArcAddr);

  ScAddr const activityAddr1 = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const agentAddr1 = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const activityAddr2 = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const agentAddr2 = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction firstAction = m_ctx->GenerateAction(ProvenanceKeynodes::action_record_prov_entity);
  firstAction.SetArguments(resultAddr, activityAddr1, agentAddr1);
  EXPECT_TRUE(firstAction.InitiateAndWait(2000));
  EXPECT_TRUE(firstAction.IsFinishedSuccessfully());

  ScAction secondAction = m_ctx->GenerateAction(ProvenanceKeynodes::action_record_prov_entity);
  secondAction.SetArguments(resultAddr, activityAddr2, agentAddr2);
  EXPECT_TRUE(secondAction.InitiateAndWait(2000));
  EXPECT_TRUE(secondAction.IsFinishedSuccessfully());

  ScIterator5Ptr const it5 = m_ctx->CreateIterator5(
      resultAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
      ProvenanceKeynodes::nrel_has_provenance);
  ASSERT_TRUE(it5->Next());
  EXPECT_EQ(it5->Get(2), existingRecordAddr);
  EXPECT_FALSE(it5->Next());
  EXPECT_TRUE(m_ctx->CheckConnector(
      ProvenanceKeynodes::concept_prov_entity, existingRecordAddr, ScType::ConstPermPosArc));
  EXPECT_TRUE(m_ctx->CheckConnector(
      ProvenanceKeynodes::concept_provenance_record, existingRecordAddr, ScType::ConstPermPosArc));

  ScIterator5Ptr const activitiesIt = m_ctx->CreateIterator5(
      existingRecordAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc,
      ProvenanceKeynodes::nrel_prov_was_generated_by);
  bool foundFirstActivity = false;
  bool foundSecondActivity = false;
  size_t activityCount = 0;
  while (activitiesIt->Next())
  {
    ++activityCount;
    foundFirstActivity |= activitiesIt->Get(2) == activityAddr1;
    foundSecondActivity |= activitiesIt->Get(2) == activityAddr2;
  }
  EXPECT_EQ(activityCount, 2u);
  EXPECT_TRUE(foundFirstActivity);
  EXPECT_TRUE(foundSecondActivity);

  m_ctx->UnsubscribeAgent<AgentRecordProvEntity>();
}

// Проверяет, что действие с некорректными (пустыми) аргументами
// завершается с ошибкой, а не молча.
TEST_F(AgentRecordProvEntityTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentRecordProvEntity>();

  ScAction action = m_ctx->GenerateAction(ProvenanceKeynodes::action_record_prov_entity);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());

  m_ctx->UnsubscribeAgent<AgentRecordProvEntity>();
}
