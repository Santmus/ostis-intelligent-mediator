#include <gtest/gtest.h>

#include <cmath>

#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_action.hpp>
#include <sc-memory/sc_agent.hpp>

#include "agent/agent_compute_sim_type.hpp"
#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "keynodes/similarity_keynodes.hpp"

using trust_utils::LinkByRelation;
using trust_utils::ReadFloatLinkContent;
using trust_utils::TargetOf;

namespace
{
class AgentComputeSimTypeTest : public ScMemoryTest
{
protected:
  ScAddr rootAddr;
  ScAddr estimationAddr;
  ScAddr planningAddr;
  ScAddr resultLevelAddr;

  void SetUp() override
  {
    ScMemoryTest::SetUp();
    m_ctx->SubscribeAgent<AgentComputeSimType>();
    rootAddr = SimilarityKeynodes::concept_task_type;
    estimationAddr = MakeSubclass(rootAddr);
    planningAddr = MakeSubclass(rootAddr);
    resultLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
  }

  void TearDown() override
  {
    m_ctx->UnsubscribeAgent<AgentComputeSimType>();
    ScMemoryTest::TearDown();
  }

  // Воспроизводит формат sc-builder для `child <= nrel_inclusion: super`:
  // в памяти создаётся дуга super -> child, классифицированная nrel_inclusion.
  ScAddr MakeSubclass(ScAddr const & superAddr)
  {
    ScAddr const nodeAddr = m_ctx->GenerateNode(ScType::ConstNodeClass);
    LinkByRelation(*m_ctx, superAddr, nodeAddr, SimilarityKeynodes::nrel_inclusion);
    return nodeAddr;
  }

  ScAddr MakeSystemWithTypes(std::initializer_list<ScAddr> const & types)
  {
    ScAddr const systemAddr = m_ctx->GenerateNode(ScType::ConstNode);
    ScAddr const profileAddr = m_ctx->GenerateNode(ScType::ConstNode);
    m_ctx->GenerateConnector(
        ScType::ConstPermPosArc, SimilarityKeynodes::concept_capability_profile, profileAddr);
    LinkByRelation(*m_ctx, systemAddr, profileAddr, SimilarityKeynodes::nrel_has_capability_profile);
    for (ScAddr const & typeAddr : types)
      LinkByRelation(*m_ctx, profileAddr, typeAddr, SimilarityKeynodes::nrel_applies_to);
    return systemAddr;
  }

  bool RunAgent(ScAddr const & taskOrSubtask, ScAddr const & systemOrProfile, float & outSim)
  {
    ScAction action = m_ctx->GenerateAction(SimilarityKeynodes::action_compute_sim_type);
    action.SetArgument(1, taskOrSubtask);
    action.SetArgument(2, systemOrProfile);
    action.SetArgument(3, resultLevelAddr);
    action.InitiateAndWait();
    if (!action.IsFinishedSuccessfully())
      return false;

    ScIterator3Ptr const it3 =
        m_ctx->CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
    if (!it3->Next())
      return false;
    return ReadFloatLinkContent(*m_ctx, it3->Get(2), outSim);
  }
};
}  // namespace

TEST_F(AgentComputeSimTypeTest, IdenticalTypeReturnsOne)
{
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(estimationAddr, systemAddr, sim));
  EXPECT_FLOAT_EQ(sim, 1.0f);
}

TEST_F(AgentComputeSimTypeTest, SubtaskInstanceResolvesItsTaskType)
{
  ScAddr const subtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  m_ctx->GenerateConnector(ScType::ConstPermPosArc, estimationAddr, subtaskAddr);
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});

  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(subtaskAddr, systemAddr, sim));
  EXPECT_FLOAT_EQ(sim, 1.0f);
}

TEST_F(AgentComputeSimTypeTest, DistinctLeafTypesGiveHalfWithLocalRoot)
{
  // Локальный корень concept_task_type (depth=1), листья depth=2:
  // 2*depth(lcs)/(2+2) = 2*1/4 = 0.5.
  ScAddr const systemAddr = MakeSystemWithTypes({planningAddr});
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(estimationAddr, systemAddr, sim));
  EXPECT_FLOAT_EQ(sim, 0.5f);
}

TEST_F(AgentComputeSimTypeTest, ParentChildPairUsesShortestPathDepths)
{
  // regression <= estimation: depth(estimation)=2, depth(regression)=3,
  // lcs=estimation (depth=2) -> 2*2/(2+3) = 0.8.
  ScAddr const regressionAddr = MakeSubclass(estimationAddr);
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});

  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(regressionAddr, systemAddr, sim));
  EXPECT_FLOAT_EQ(sim, 0.8f);
}

TEST_F(AgentComputeSimTypeTest, SelectsBestMatchingCompetenceFromProfile)
{
  ScAddr const systemAddr = MakeSystemWithTypes({planningAddr, estimationAddr});
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(estimationAddr, systemAddr, sim));
  EXPECT_FLOAT_EQ(sim, 1.0f);
}

TEST_F(AgentComputeSimTypeTest, AcceptsCapabilityProfileDirectly)
{
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});
  ScAddr const profileAddr =
      TargetOf(*m_ctx, systemAddr, SimilarityKeynodes::nrel_has_capability_profile);
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(estimationAddr, profileAddr, sim));
  EXPECT_FLOAT_EQ(sim, 1.0f);
}

TEST_F(AgentComputeSimTypeTest, DiamondHierarchyKeepsSimilarityInUnitInterval)
{
  ScAddr const branchA = MakeSubclass(estimationAddr);
  ScAddr const branchB = MakeSubclass(estimationAddr);
  ScAddr const leafAddr = MakeSubclass(branchA);
  LinkByRelation(*m_ctx, branchB, leafAddr, SimilarityKeynodes::nrel_inclusion);

  // Кратчайшие пути: estimation=2, branchA=branchB=3, leaf=4.
  // Общий предок estimation (min(2,4)=2): 2*2/(2+4) = 4/6.
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(leafAddr, systemAddr, sim));
  EXPECT_NEAR(sim, 4.0f / 6.0f, 1e-5f);
}

TEST_F(AgentComputeSimTypeTest, CyclicInclusionTerminates)
{
  ScAddr const cycleA = MakeSubclass(estimationAddr);
  ScAddr const cycleB = MakeSubclass(cycleA);
  LinkByRelation(*m_ctx, cycleB, cycleA, SimilarityKeynodes::nrel_inclusion);

  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});
  float sim = -1.0f;
  ASSERT_TRUE(RunAgent(cycleA, systemAddr, sim));
  EXPECT_GT(sim, 0.0f);
  EXPECT_LE(sim, 1.0f);
}

TEST_F(AgentComputeSimTypeTest, EmptyTaskTypesFailWithError)
{
  ScAddr const systemAddr = MakeSystemWithTypes({});
  float sim = 0.0f;
  EXPECT_FALSE(RunAgent(estimationAddr, systemAddr, sim));
}

TEST_F(AgentComputeSimTypeTest, UntypedSubtaskFailsWithError)
{
  ScAddr const untypedSubtask = m_ctx->GenerateNode(ScType::ConstNode);
  ScAddr const systemAddr = MakeSystemWithTypes({estimationAddr});
  float sim = 0.0f;
  EXPECT_FALSE(RunAgent(untypedSubtask, systemAddr, sim));
}

TEST_F(AgentComputeSimTypeTest, MissingArgumentsFailWithError)
{
  ScAction action = m_ctx->GenerateAction(SimilarityKeynodes::action_compute_sim_type);
  action.SetArgument(1, estimationAddr);
  action.InitiateAndWait();
  EXPECT_FALSE(action.IsFinishedSuccessfully());
}
