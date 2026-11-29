#include <algorithm>
#include <string>
#include <vector>

#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_action.hpp>

#include "agent/agent_allocate_subtasks.hpp"
#include "keynodes/allocation_keynodes.hpp"

using AgentAllocateSubtasksTest = ScMemoryTest;

namespace
{
ScAddr MakeLink(ScAgentContext & ctx, std::string const & content)
{
  ScAddr const linkAddr = ctx.GenerateLink(ScType::ConstNodeLink);
  ctx.SetLinkContent(linkAddr, content);
  return linkAddr;
}

void LinkByRelation(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & relationAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstCommonArc, src, dst);
  ctx.GenerateConnector(ScType::ConstPermPosArc, relationAddr, arcAddr);
}

void LinkByRole(ScAgentContext & ctx, ScAddr const & src, ScAddr const & dst, ScAddr const & roleAddr)
{
  ScAddr const arcAddr = ctx.GenerateConnector(ScType::ConstPermPosArc, src, dst);
  ctx.GenerateConnector(ScType::ConstPermPosArc, roleAddr, arcAddr);
}

ScAddr TargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & relationAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, relationAddr);
  if (it5->Next())
    return it5->Get(2);
  return ScAddr::Empty;
}

ScAddr RoleTargetOf(ScAgentContext & ctx, ScAddr const & src, ScAddr const & roleAddr)
{
  ScIterator5Ptr const it5 =
      ctx.CreateIterator5(src, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, roleAddr);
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

std::vector<ScAddr> AssigneesOf(ScAgentContext & ctx, ScAddr const & subtaskAddr)
{
  std::vector<ScAddr> assignees;
  ScIterator5Ptr const it5 = ctx.CreateIterator5(
      subtaskAddr,
      ScType::ConstCommonArc,
      ScType::Unknown,
      ScType::ConstPermPosArc,
      AllocationKeynodes::nrel_assigned_to);
  while (it5->Next())
    assignees.push_back(it5->Get(2));
  return assignees;
}

std::vector<ScAddr> AllocationActs(ScAgentContext & ctx, ScAddr const & resultLevelAddr)
{
  std::vector<ScAddr> acts;
  ScIterator3Ptr const it3 = ctx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::Unknown);
  while (it3->Next())
  {
    ScAddr const childAddr = it3->Get(2);
    if (ctx.CheckConnector(AllocationKeynodes::concept_process_allocation, childAddr, ScType::ConstPermPosArc))
      acts.push_back(childAddr);
  }
  return acts;
}

bool Contains(std::vector<ScAddr> const & addrs, ScAddr const & addr)
{
  return std::find(addrs.begin(), addrs.end(), addr) != addrs.end();
}

ScAddr MakeContext(ScAgentContext & ctx, bool complete = true)
{
  ScAddr const contextAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const roles[] = {
      AllocationKeynodes::rrel_goal_context,
      AllocationKeynodes::rrel_history_context,
      AllocationKeynodes::rrel_system_context,
      AllocationKeynodes::rrel_domain_context,
      AllocationKeynodes::rrel_user_situation_context,
  };
  size_t const count = complete ? 5 : 4;
  for (size_t i = 0; i < count; ++i)
    LinkByRole(ctx, contextAddr, ctx.GenerateNode(ScType::ConstNode), roles[i]);
  return contextAddr;
}

ScAddr MakeRegisteredSystem(ScAgentContext & ctx, bool active = true, bool permitted = true)
{
  ScAddr const systemAddr = ctx.GenerateNode(ScType::ConstNode);
  ScAddr const entryAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, systemAddr, AllocationKeynodes::nrel_entry_participant);

  ScAddr statusAddr = ctx.GenerateNode(ScType::ConstNode);
  if (active)
    statusAddr = AllocationKeynodes::concept_registry_status_active;
  LinkByRelation(ctx, entryAddr, statusAddr, AllocationKeynodes::nrel_entry_status);

  ScAddr const policyAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, entryAddr, policyAddr, AllocationKeynodes::nrel_entry_policy);
  if (permitted)
    LinkByRelation(ctx, policyAddr, systemAddr, AllocationKeynodes::nrel_permits);

  ScAddr const profileAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, systemAddr, profileAddr, AllocationKeynodes::nrel_has_capability_profile);
  return systemAddr;
}

void EnsureContract(
    ScAgentContext & ctx,
    ScAddr const & subtaskAddr,
    ScAddr const & systemAddr,
    ScAddr const & contextAddr)
{
  ScIterator5Ptr const entriesIt = ctx.CreateIterator5(
      ScType::Unknown,
      ScType::ConstCommonArc,
      systemAddr,
      ScType::ConstPermPosArc,
      AllocationKeynodes::nrel_entry_participant);
  if (!entriesIt->Next())
    return;
  ScAddr const policyAddr = TargetOf(ctx, entriesIt->Get(0), AllocationKeynodes::nrel_entry_policy);

  ScAddr const viewAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, viewAddr, contextAddr, AllocationKeynodes::nrel_context_view_of);
  LinkByRelation(ctx, viewAddr, systemAddr, AllocationKeynodes::nrel_context_view_for_executor);

  ScAddr const contractAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_semantic_contract, contractAddr);
  LinkByRelation(ctx, contractAddr, subtaskAddr, AllocationKeynodes::nrel_contract_for_subtask);
  LinkByRelation(ctx, contractAddr, systemAddr, AllocationKeynodes::nrel_contract_for_executor);
  LinkByRelation(ctx, contractAddr, viewAddr, AllocationKeynodes::nrel_contract_context_view);
  LinkByRelation(ctx, contractAddr, policyAddr, AllocationKeynodes::nrel_contract_access_policy);
}

void MakeAssessment(
    ScAgentContext & ctx,
    ScAddr const & subtaskAddr,
    ScAddr const & systemAddr,
    ScAddr const & contextAddr,
    std::string const & value,
    bool bindContext = true,
    bool makeContract = true)
{
  ScAddr const assessmentAddr = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, AllocationKeynodes::concept_match_assessment, assessmentAddr);
  LinkByRole(ctx, assessmentAddr, subtaskAddr, AllocationKeynodes::rrel_subtask);
  LinkByRole(ctx, assessmentAddr, systemAddr, AllocationKeynodes::rrel_assignee);
  if (bindContext)
    LinkByRole(ctx, assessmentAddr, contextAddr, AllocationKeynodes::rrel_context);
  LinkByRelation(ctx, assessmentAddr, MakeLink(ctx, value), AllocationKeynodes::nrel_match_value);
  if (makeContract)
    EnsureContract(ctx, subtaskAddr, systemAddr, contextAddr);
}

void AddResourceConstraint(
    ScAgentContext & ctx,
    ScAddr const & systemAddr,
    ScAddr const & contextAddr,
    bool satisfied)
{
  ScAddr const profileAddr = TargetOf(ctx, systemAddr, AllocationKeynodes::nrel_has_capability_profile);
  ScAddr const constraintAddr = ctx.GenerateNode(ScType::ConstNode);
  LinkByRelation(ctx, profileAddr, constraintAddr, AllocationKeynodes::nrel_resource_constraint);
  if (satisfied)
    LinkByRelation(ctx, constraintAddr, contextAddr, AllocationKeynodes::nrel_satisfied_in_context);
}

struct Fixture
{
  ScAddr subtask;
  ScAddr context;
  ScAddr time;
  ScAddr resultLevel;
};

Fixture MakeFixture(ScAgentContext & ctx, bool completeContext = true)
{
  return {
      ctx.GenerateNode(ScType::ConstNode),
      MakeContext(ctx, completeContext),
      MakeLink(ctx, "2026-09-13T10:00:00Z"),
      ctx.GenerateNode(ScType::ConstNode)};
}

void RunAllocation(ScAgentContext & ctx, Fixture const & f, std::string const & theta, std::string const & k)
{
  ScAction action = ctx.GenerateAction(AllocationKeynodes::action_allocate_subtasks);
  action.SetArguments(f.subtask, MakeLink(ctx, theta), MakeLink(ctx, k), f.context, f.time, f.resultLevel);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedSuccessfully());
}
}  // namespace

TEST_F(AgentAllocateSubtasksTest, ReproducesChapterTwoWorkedExample)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const s1 = MakeRegisteredSystem(*m_ctx);
  ScAddr const s2 = MakeRegisteredSystem(*m_ctx);
  ScAddr const s4 = MakeRegisteredSystem(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, s1, f.context, "0.895");
  MakeAssessment(*m_ctx, f.subtask, s2, f.context, "0.828");
  MakeAssessment(*m_ctx, f.subtask, s4, f.context, "0.608");

  RunAllocation(*m_ctx, f, "0.70", "2");

  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 1.0f, 0.0001f);
  std::vector<ScAddr> const assignees = AssigneesOf(*m_ctx, f.subtask);
  ASSERT_EQ(assignees.size(), 2u);
  EXPECT_TRUE(Contains(assignees, s1));
  EXPECT_TRUE(Contains(assignees, s2));
  EXPECT_FALSE(Contains(assignees, s4));
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, ReifiesAllocationActWithContractAndProvenance)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const priorityAddr = m_ctx->GenerateNode(ScType::ConstNode);
  LinkByRelation(*m_ctx, f.subtask, priorityAddr, AllocationKeynodes::nrel_subtask_priority);
  ScAddr const systemAddr = MakeRegisteredSystem(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, systemAddr, f.context, "0.92");

  RunAllocation(*m_ctx, f, "0.70", "1");

  std::vector<ScAddr> const acts = AllocationActs(*m_ctx, f.resultLevel);
  ASSERT_EQ(acts.size(), 1u);
  ScAddr const actAddr = acts.front();
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_subtask), f.subtask);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_assignee), systemAddr);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_context), f.context);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_assignment_time), f.time);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_priority), priorityAddr);
  EXPECT_EQ(RoleTargetOf(*m_ctx, actAddr, AllocationKeynodes::rrel_initiator), AllocationKeynodes::agent_task_allocator);

  ScAddr const contractAddr = TargetOf(*m_ctx, actAddr, AllocationKeynodes::nrel_assignment_uses_contract);
  EXPECT_TRUE(m_ctx->IsElement(contractAddr));
  ScAddr const provenanceAddr = TargetOf(*m_ctx, actAddr, AllocationKeynodes::nrel_has_provenance);
  EXPECT_TRUE(m_ctx->IsElement(provenanceAddr));
  EXPECT_EQ(
      TargetOf(*m_ctx, provenanceAddr, AllocationKeynodes::nrel_recorded_by_sc_agent),
      AllocationKeynodes::agent_task_allocator);
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, OmitsPriorityRoleWhenSubtaskHasNone)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.92");
  RunAllocation(*m_ctx, f, "0.70", "1");
  std::vector<ScAddr> const acts = AllocationActs(*m_ctx, f.resultLevel);
  ASSERT_EQ(acts.size(), 1u);
  EXPECT_FALSE(m_ctx->IsElement(RoleTargetOf(*m_ctx, acts.front(), AllocationKeynodes::rrel_priority)));
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, ExcludesSystemWithInactiveRegistryEntry)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const suspendedAddr = MakeRegisteredSystem(*m_ctx, false);
  ScAddr const activeAddr = MakeRegisteredSystem(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, suspendedAddr, f.context, "0.99");
  MakeAssessment(*m_ctx, f.subtask, activeAddr, f.context, "0.75");
  RunAllocation(*m_ctx, f, "0.70", "1");
  std::vector<ScAddr> const assignees = AssigneesOf(*m_ctx, f.subtask);
  ASSERT_EQ(assignees.size(), 1u);
  EXPECT_EQ(assignees.front(), activeAddr);
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, ExcludesSystemWithoutPermittingPolicy)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const unpermittedAddr = MakeRegisteredSystem(*m_ctx, true, false);
  MakeAssessment(*m_ctx, f.subtask, unpermittedAddr, f.context, "0.99");
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, ReportsFailureWhenAdmissibleFewerThanMultiplicity)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.92");
  RunAllocation(*m_ctx, f, "0.70", "2");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  EXPECT_TRUE(AllocationActs(*m_ctx, f.resultLevel).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, IgnoresAssessmentsOfOtherSubtasks)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const otherSubtaskAddr = m_ctx->GenerateNode(ScType::ConstNode);
  MakeAssessment(*m_ctx, otherSubtaskAddr, MakeRegisteredSystem(*m_ctx), f.context, "0.99");
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, IgnoresAssessmentOfAnotherContext)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const otherContextAddr = MakeContext(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), otherContextAddr, "0.99");
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, RejectsAssessmentWithoutContextBinding)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.99", false);
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, RejectsIncompleteInteractionContext)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx, false);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.99");
  ScAction action = m_ctx->GenerateAction(AllocationKeynodes::action_allocate_subtasks);
  action.SetArguments(
      f.subtask, MakeLink(*m_ctx, "0.70"), MakeLink(*m_ctx, "1"), f.context, f.time, f.resultLevel);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, RejectsUnsatisfiedResourceConstraint)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const systemAddr = MakeRegisteredSystem(*m_ctx);
  AddResourceConstraint(*m_ctx, systemAddr, f.context, false);
  MakeAssessment(*m_ctx, f.subtask, systemAddr, f.context, "0.99");
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, AcceptsExplicitlySatisfiedResourceConstraint)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const systemAddr = MakeRegisteredSystem(*m_ctx);
  AddResourceConstraint(*m_ctx, systemAddr, f.context, true);
  MakeAssessment(*m_ctx, f.subtask, systemAddr, f.context, "0.99");
  RunAllocation(*m_ctx, f, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 1.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, DoesNotCountDuplicateAssessmentsAsDistinctSystems)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAddr const systemAddr = MakeRegisteredSystem(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, systemAddr, f.context, "0.80");
  MakeAssessment(*m_ctx, f.subtask, systemAddr, f.context, "0.95");
  RunAllocation(*m_ctx, f, "0.70", "2");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 0.0f, 0.0001f);
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, ThresholdIsTakenFromArgument)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.608");
  RunAllocation(*m_ctx, f, "0.60", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, f.resultLevel), 1.0f, 0.0001f);

  Fixture const g = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, g.subtask, MakeRegisteredSystem(*m_ctx), g.context, "0.608");
  RunAllocation(*m_ctx, g, "0.70", "1");
  EXPECT_NEAR(ReadIndicator(*m_ctx, g.resultLevel), 0.0f, 0.0001f);
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, FailsOnThresholdOutsideUnitInterval)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  MakeAssessment(*m_ctx, f.subtask, MakeRegisteredSystem(*m_ctx), f.context, "0.92");
  ScAction action = m_ctx->GenerateAction(AllocationKeynodes::action_allocate_subtasks);
  action.SetArguments(
      f.subtask, MakeLink(*m_ctx, "1.4"), MakeLink(*m_ctx, "1"), f.context, f.time, f.resultLevel);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_FALSE(action.IsFinishedSuccessfully());
  EXPECT_TRUE(AssigneesOf(*m_ctx, f.subtask).empty());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, FailsOnNonIntegerMultiplicity)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAction action = m_ctx->GenerateAction(AllocationKeynodes::action_allocate_subtasks);
  action.SetArguments(
      f.subtask, MakeLink(*m_ctx, "0.70"), MakeLink(*m_ctx, "1.5"), f.context, f.time, f.resultLevel);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_TRUE(action.IsFinishedWithError());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}

TEST_F(AgentAllocateSubtasksTest, FailsOnMultiplicityBelowOne)
{
  m_ctx->SubscribeAgent<AgentAllocateSubtasks>();
  Fixture const f = MakeFixture(*m_ctx);
  ScAction action = m_ctx->GenerateAction(AllocationKeynodes::action_allocate_subtasks);
  action.SetArguments(
      f.subtask, MakeLink(*m_ctx, "0.70"), MakeLink(*m_ctx, "0"), f.context, f.time, f.resultLevel);
  EXPECT_TRUE(action.InitiateAndWait(2000));
  EXPECT_FALSE(action.IsFinishedSuccessfully());
  m_ctx->UnsubscribeAgent<AgentAllocateSubtasks>();
}
