#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_aggregate_results.hpp"
#include "keynodes/integration_keynodes.hpp"

using AgentAggregateResultsTest = ScMemoryTest;

namespace
{
void LinkByRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & trg, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstCommonArc, src, trg);
  ctx.GenerateConnector(ScType::ConstPermPosArc, relationAddr, arcAddr);
}

bool HasRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & trg, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, trg, ScType::ConstPermPosArc, relationAddr);
  return it5->Next();
}

ScAddr TargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

float ReadIndicator(ScAgentContext & ctx, ScAddr const & resultLevelAddr)
{
  ScIterator3Ptr const it3 = ctx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
  EXPECT_TRUE(it3->Next());
  std::string content;
  EXPECT_TRUE(ctx.GetLinkContent(it3->Get(2), content));
  return std::stof(content);
}

ScAddr MakeStrategy(ScAgentContext & ctx)
{
  ScAddr const strategyAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(
      ScType::ConstPermPosArc, IntegrationKeynodes::concept_decision_aggregation_strategy, strategyAddr);
  return strategyAddr;
}

ScAddr MakePartialResultsGroup(ScAgentContext & ctx, size_t count)
{
  ScAddr const groupAddr = ctx.GenerateNode(ScType::ConstNode);
  for (size_t i = 0; i < count; ++i)
    ctx.GenerateConnector(ScType::ConstPermPosArc, groupAddr, ctx.GenerateNode(ScType::ConstNode));
  return groupAddr;
}

ScAddr RunAggregation(ScAgentContext & ctx, ScAddr const & groupAddr, ScAddr const & strategyAddr, ScAddr const & contextAddr)
{
  ScAddr const resultLevelAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAction action = ctx.GenerateAction(IntegrationKeynodes::action_aggregate_results);
  action.SetArguments(groupAddr, strategyAddr, contextAddr, resultLevelAddr);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  return resultLevelAddr;
}
}  // namespace

TEST_F(AgentAggregateResultsTest, IntegratesGroupMembersIntoNewIntegratedResult)
{
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  ScAddr const groupAddr = MakePartialResultsGroup(*m_ctx, 3);
  ScAddr const strategyAddr = MakeStrategy(*m_ctx);
  ScAddr const contextAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAddr const resultLevelAddr = RunAggregation(*m_ctx, groupAddr, strategyAddr, contextAddr);

  ScIterator3Ptr const resultsIt =
      m_ctx->CreateIterator3(IntegrationKeynodes::concept_integrated_result, ScType::ConstPermPosArc, ScType::Unknown);
  ASSERT_TRUE(resultsIt->Next());
  ScAddr const integratedResultAddr = resultsIt->Get(2);

  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  EXPECT_TRUE(HasRelation(*m_ctx, integratedResultAddr, contextAddr, IntegrationKeynodes::nrel_generated_in_context));
  ScAddr const provenanceAddr = TargetOf(*m_ctx, integratedResultAddr, IntegrationKeynodes::nrel_has_provenance);
  EXPECT_TRUE(m_ctx->IsElement(provenanceAddr));
  EXPECT_TRUE(HasRelation(
      *m_ctx, provenanceAddr, IntegrationKeynodes::agent_result_integrator,
      IntegrationKeynodes::nrel_recorded_by_sc_agent));

  ScIterator3Ptr const membersIt = m_ctx->CreateIterator3(groupAddr, ScType::ConstPermPosArc, ScType::Unknown);
  size_t checked = 0;
  while (membersIt->Next())
  {
    ScAddr const memberAddr = membersIt->Get(2);
    EXPECT_TRUE(HasRelation(*m_ctx, memberAddr, integratedResultAddr, IntegrationKeynodes::nrel_integrated_in));
    EXPECT_TRUE(HasRelation(*m_ctx, integratedResultAddr, memberAddr, IntegrationKeynodes::nrel_aggregates));
    EXPECT_TRUE(HasRelation(*m_ctx, integratedResultAddr, memberAddr, IntegrationKeynodes::nrel_derived_from));
    ++checked;
  }
  EXPECT_EQ(checked, 3u);
  m_ctx->UnsubscribeAgent<AgentAggregateResults>();
}

TEST_F(AgentAggregateResultsTest, AcceptsStrategyFromKbSubdivisionTuple)
{
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  ScAddr const strategyAddr = m_ctx->GenerateNode(ScType::NodeConstClass);
  ScAddr const tupleAddr = m_ctx->GenerateNode(ScType::ConstNodeStructure);
  LinkByRelation(
      *m_ctx, tupleAddr, IntegrationKeynodes::concept_decision_aggregation_strategy,
      IntegrationKeynodes::nrel_subdividing);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, tupleAddr, strategyAddr);

  ScAddr const resultLevelAddr =
      RunAggregation(*m_ctx, MakePartialResultsGroup(*m_ctx, 2), strategyAddr, m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_NEAR(ReadIndicator(*m_ctx, resultLevelAddr), 1.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentAggregateResults>();
}

TEST_F(AgentAggregateResultsTest, FailsWhenStrategyIsNotAnAggregationStrategy)
{
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  ScAddr const groupAddr = MakePartialResultsGroup(*m_ctx, 2);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_aggregate_results);
  action.SetArguments(
      groupAddr, m_ctx->GenerateNode(ScType::ConstNode), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentAggregateResults>();
}

TEST_F(AgentAggregateResultsTest, FailsWhenGroupIsEmpty)
{
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  ScAddr const emptyGroupAddr = m_ctx->GenerateNode(ScType::ConstNode);

  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_aggregate_results);
  action.SetArguments(
      emptyGroupAddr, MakeStrategy(*m_ctx), m_ctx->GenerateNode(ScType::ConstNode),
      m_ctx->GenerateNode(ScType::ConstNode));
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentAggregateResults>();
}

TEST_F(AgentAggregateResultsTest, FinishesWithErrorOnMissingArguments)
{
  m_ctx->SubscribeAgent<AgentAggregateResults>();
  ScAction action = m_ctx->GenerateAction(IntegrationKeynodes::action_aggregate_results);
  action.SetArguments();
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentAggregateResults>();
}
