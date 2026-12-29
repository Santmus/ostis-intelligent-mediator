// Loads the real ostis_kb_user_ecosystem KB and verifies that NONE of this
// project's sc-keynotes (every static ScKeynode declared across
// src/keynodes/*.hpp -- TrustKeynodes, ProvenanceKeynodes, SecurityKeynodes,
// IntegrationKeynodes, TaskKeynodes, IntegrityKeynodes, ExplanationKeynodes,
// CoalitionKeynodes, AdaptiveInterfaceKeynodes, AllocationKeynodes) gets
// silently auto-created rather than resolved against an already-existing KB
// element -- AGENTS_AUDIT.md §7.7, item 1 ("a test that loads the real KB
// and resolves every keynode").
//
// Why a plain IsElement()/SearchElementBySystemIdentifier() check cannot do
// this: ScKeynode's own resolution (sc-memory/sc_keynodes.cpp,
// ScKeynode::Initialize -> ScMemoryContext::ResolveElementSystemIdentifier)
// is find-OR-CREATE, not find-or-fail -- a missing identifier is silently
// created, not reported. That resolution happens unconditionally inside
// ScMemory::Initialize() (which calls ScKeynodes::Initialize() directly,
// see sc_memory.cpp), before any test code gets control, for every
// ScKeynode ever statically constructed in the process -- project-specific
// ones included, since they all share one process-global registration list
// (internal::ScKeynodesRegister). So by the time this test's SetUp() can
// call anything, every keynote this binary declares has already been
// resolved one way or the other; searching for them again would always
// succeed regardless of whether they pre-existed.
//
// The only reliable signal left is the KB's total element count. This test
// compares it, right after loading the real KB with the full TrustModule
// linked in (registering every project keynote for auto-resolution),
// against a baseline captured by tools/kb_baseline_counter.cpp: a separate,
// minimal executable that links ONLY sc-machine::sc-memory (none of this
// project's keynote headers) against the exact same pre-built storage, so
// its own count reflects only the sc-machine built-in ScKeynodes plus
// whatever the real KB already contains. Any project keynote that does not
// already exist in the real KB inflates this test's count beyond that
// baseline, and the test fails.
//
// The KB copy loaded here (KB_TEST_REPO_DIR, from the generated
// kb_test_repo_config.hpp -- see CMakeLists.txt) lives under the build
// tree, NOT the production ostis_ps_user_ecosystem/repo/ that sc-server
// actually serves, and is loaded with clear=SC_FALSE / shut down with
// saveState=SC_FALSE, so this test never mutates or erases anything outside
// its own private, disposable copy.
//
// Coverage caveat: this only catches drift in a keynote that is
// odr-used somewhere in this project's linked code (every keynote
// currently is, since each one exists because some agent reads it) --
// a hypothetical keynote declared but never referenced anywhere could, in
// principle, be optimized away before ScKeynode's constructor runs. None
// of this project's keynotes are currently in that position.
#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/sc_action.hpp>
#include <sc-memory/sc_agent.hpp>
#include <sc-memory/sc_agent_context.hpp>
#include <sc-memory/sc_memory.hpp>

#include "agent/agent_aggregate_results.hpp"
#include "agent/agent_aggregate_trust.hpp"
#include "agent/agent_allocate_subtasks.hpp"
#include "agent/agent_check_acyclicity.hpp"
#include "agent/agent_compute_sim_type.hpp"
#include "agent/agent_dispatch_ready_subtask.hpp"
#include "agent/agent_execution_monitor.hpp"
#include "agent/agent_handle_no_admissible_assignment.hpp"
#include "agent/agent_mediation_lifecycle_coordinator.hpp"
#include "agent/agent_publish_result.hpp"
#include "agent/agent_reassign_subtask.hpp"
#include "agent/agent_record_state_transition.hpp"
#include "agent/agent_register_partial_result.hpp"
#include "agent/agent_resolve_by_trust_weighted.hpp"
#include "agent/agent_update_trust_reliability.hpp"
#include "agent/agent_validate_integration.hpp"
#include "common/float_link_io.hpp"
#include "common/relation_io.hpp"
#include "kb_test_repo_config.hpp"
#include "keynodes/allocation_keynodes.hpp"
#include "keynodes/similarity_keynodes.hpp"

namespace
{
class LoadRealKbTest : public testing::Test
{
protected:
  void SetUp() override
  {
#if !KB_TEST_REPO_AVAILABLE
    GTEST_SKIP() << "sc-builder was not found at CMake configure time -- see the warning "
                     "printed by ostis_ps_user_ecosystem/CMakeLists.txt";
#else
    sc_memory_params params;
    sc_memory_params_clear(&params);
    params.clear = SC_FALSE;  // load the pre-built copy, never wipe it
    params.storage = KB_TEST_REPO_DIR;
    params.dump_memory = SC_FALSE;
    params.dump_memory_statistics = SC_FALSE;
    params.log_level = "Error";

    ScMemory::LogMute();
    bool const initialized = ScMemory::Initialize(params);
    ScMemory::LogUnmute();
    ASSERT_TRUE(initialized) << "failed to load the isolated KB test copy at " << KB_TEST_REPO_DIR;

    m_ctx = std::make_unique<ScMemoryContext>();
#endif
  }

  void TearDown() override
  {
    if (m_ctx)
    {
      m_ctx->Destroy();
      ScMemory::LogMute();
      ScMemory::Shutdown(SC_FALSE);  // never persist -- see file header
      ScMemory::LogUnmute();
    }
  }

  std::unique_ptr<ScMemoryContext> m_ctx;
};
}  // namespace

TEST_F(LoadRealKbTest, EveryProjectKeynodeResolvesAgainstExistingKbElements)
{
  ScMemoryContext::ScMemoryStatistics const stats = m_ctx->CalculateStatistics();
  EXPECT_EQ(stats.GetAllNum(), KB_TEST_REPO_BASELINE_ELEMENT_COUNT)
      << "one or more project keynodes did not already exist in the real KB and were "
         "silently auto-created instead of resolved -- see this test's file header for why "
         "IsElement()-style checks cannot catch this directly; check every *_keynodes.hpp "
         "identifier under src/keynodes/ against ostis_kb_user_ecosystem for a rename/typo.";
}

TEST_F(LoadRealKbTest, AgentComputeSimTypeUsesFourLevelTaskTypeTaxonomy)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  ScAgentContext agentCtx;
  agentCtx.SubscribeAgent<AgentComputeSimType>();

  auto computeSim = [&](char const * typeA, char const * typeB, float & outSim) -> bool
  {
    ScAddr const addrA = m_ctx->SearchElementBySystemIdentifier(typeA);
    ScAddr const addrB = m_ctx->SearchElementBySystemIdentifier(typeB);
    if (!m_ctx->IsElement(addrA) || !m_ctx->IsElement(addrB))
      return false;

    ScAddr const systemAddr = m_ctx->GenerateNode(ScType::ConstNode);
    ScAddr const profileAddr = m_ctx->GenerateNode(ScType::ConstNode);
    m_ctx->GenerateConnector(
        ScType::ConstPermPosArc, SimilarityKeynodes::concept_capability_profile, profileAddr);
    ScAddr const profileArc = m_ctx->GenerateConnector(ScType::ConstCommonArc, systemAddr, profileAddr);
    m_ctx->GenerateConnector(
        ScType::ConstPermPosArc, SimilarityKeynodes::nrel_has_capability_profile, profileArc);
    ScAddr const typeArc = m_ctx->GenerateConnector(ScType::ConstCommonArc, profileAddr, addrB);
    m_ctx->GenerateConnector(ScType::ConstPermPosArc, SimilarityKeynodes::nrel_applies_to, typeArc);

    ScAddr const resultLevelAddr = m_ctx->GenerateNode(ScType::ConstNode);
    ScAction action = agentCtx.GenerateAction(SimilarityKeynodes::action_compute_sim_type);
    action.SetArguments(addrA, systemAddr, resultLevelAddr);
    if (!action.InitiateAndWait(2000) || !action.IsFinishedSuccessfully())
      return false;

    ScIterator3Ptr const it3 =
        agentCtx.CreateIterator3(resultLevelAddr, ScType::ConstPermPosArc, ScType::ConstNodeLink);
    if (!it3->Next())
      return false;
    return trust_utils::ReadFloatLinkContent(agentCtx, it3->Get(2), outSim);
  };

  float sim = -1.0f;
  // Уровни: concept_task_type(1) -> knowledge_inference(2) -> estimation_prediction(3) -> estimation/regression(4)
  ASSERT_TRUE(computeSim("concept_task_type_estimation", "concept_task_type_regression", sim));
  EXPECT_NEAR(sim, 0.75f, 1e-5f);

  // Общий предок perception_recognition (глубина 2): 2*2/(4+3) = 4/7
  ASSERT_TRUE(computeSim("concept_task_type_image_segmentation", "concept_task_type_classification", sim));
  EXPECT_NEAR(sim, 4.0f / 7.0f, 1e-5f);

  // Разные когнитивные ветви, общий только корень concept_task_type (глубина 1): 2*1/(4+3) = 2/7
  ASSERT_TRUE(computeSim("concept_task_type_estimation", "concept_task_type_planning", sim));
  EXPECT_NEAR(sim, 2.0f / 7.0f, 1e-5f);

  agentCtx.UnsubscribeAgent<AgentComputeSimType>();
#endif
}

TEST_F(LoadRealKbTest, LifecycleBridgeConnectsStatesToActionsAndValidRules)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  ScAgentContext ctx;
  auto targetOf = [&](ScAddr const & src, char const * relId) -> ScAddr
  {
    ScAddr const rel = ctx.SearchElementBySystemIdentifier(relId);
    ScIterator5Ptr const it5 =
        ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, rel);
    return it5->Next() ? it5->Get(2) : ScAddr::Empty;
  };
  auto roleTargetOf = [&](ScAddr const & src, char const * roleId) -> ScAddr
  {
    ScAddr const role = ctx.SearchElementBySystemIdentifier(roleId);
    ScIterator5Ptr const it5 =
        ctx.CreateIterator5(src, ScType::ConstPermPosArc, ScType::Unknown, ScType::ConstPermPosArc, role);
    return it5->Next() ? it5->Get(2) : ScAddr::Empty;
  };

  ScAddr const activatesRel = ctx.SearchElementBySystemIdentifier("nrel_activates_process");
  ScAddr const implementsRel = ctx.SearchElementBySystemIdentifier("nrel_implements_process");
  ScAddr const realizationRel = ctx.SearchElementBySystemIdentifier("nrel_agent_realization");
  ScAddr const actionClassRel = ctx.SearchElementBySystemIdentifier("nrel_sc_agent_action_class");
  ScAddr const transitionsRel = ctx.SearchElementBySystemIdentifier("nrel_transitions_to");

  // Собираем семейства агентов нисходящим обходом от concept_sc_agent
  // (включая кортежи разбиений nrel_subdividing).
  std::vector<ScAddr> const agentFamilies =
      trust_utils::CollectSubclasses(ctx, ctx.SearchElementBySystemIdentifier("concept_sc_agent"));
  ASSERT_GT(agentFamilies.size(), 10u);

  char const * workingStates[] = {
      "concept_state_interpretation", "concept_state_planning", "concept_state_assignment",
      "concept_state_execution", "concept_state_aggregation", "concept_state_verification",
      "concept_state_replanning"};

  for (char const * stateId : workingStates)
  {
    ScAddr const stateAddr = ctx.SearchElementBySystemIdentifier(stateId);
    ASSERT_TRUE(ctx.IsElement(stateAddr)) << stateId;
    ScIterator5Ptr const procIt =
        ctx.CreateIterator5(stateAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, activatesRel);
    ASSERT_TRUE(procIt->Next()) << "state has no nrel_activates_process: " << stateId;

    bool foundAction = false;
    do
    {
      for (ScAddr const & familyAddr : agentFamilies)
      {
        if (!ctx.CreateIterator5(
                familyAddr, ScType::ConstCommonArc, procIt->Get(2), ScType::ConstPermPosArc, implementsRel)
                ->Next())
          continue;
        ScIterator5Ptr const realIt = ctx.CreateIterator5(
            familyAddr, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, realizationRel);
        while (realIt->Next())
        {
          // Платформенная связь, которую читает ScAgentBuilder::ResolveActionClass.
          if (ctx.CreateIterator5(
                  realIt->Get(2), ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, actionClassRel)
                  ->Next())
            foundAction = true;
        }
      }
    } while (procIt->Next());
    // x_int обслуживает внешний NLP-шов (agent_request_interpreter), у которого
    // намеренно нет C++-реализации; остальные состояния обязаны иметь действие.
    if (std::string(stateId) != "concept_state_interpretation")
      EXPECT_TRUE(foundAction) << "no concrete action realization bridged for " << stateId;
  }

  ScAddr const ruleClass = ctx.SearchElementBySystemIdentifier("concept_sc_rule");
  ScAddr const guardRel = ctx.SearchElementBySystemIdentifier("nrel_transition_guard");
  ScIterator3Ptr const rulesIt = ctx.CreateIterator3(ruleClass, ScType::ConstPermPosArc, ScType::Unknown);
  size_t transitionRulesChecked = 0;
  while (rulesIt->Next())
  {
    ScAddr const fromState = roleTargetOf(rulesIt->Get(2), "rrel_from_state");
    if (!ctx.IsElement(fromState))
      continue;
    ++transitionRulesChecked;
    ScAddr const toState = roleTargetOf(rulesIt->Get(2), "rrel_to_state");
    ASSERT_TRUE(ctx.IsElement(toState));
    EXPECT_TRUE(ctx.IsElement(roleTargetOf(rulesIt->Get(2), "rrel_transition_event")));
    EXPECT_TRUE(ctx.IsElement(targetOf(rulesIt->Get(2), "nrel_transition_guard")));
    EXPECT_TRUE(ctx.CreateIterator5(
                    fromState, ScType::ConstCommonArc, toState, ScType::ConstPermPosArc, transitionsRel)
                    ->Next())
        << "orchestration rule declares an edge missing from nrel_transitions_to";
  }
  EXPECT_GE(transitionRulesChecked, 20u);
#endif
}

TEST_F(LoadRealKbTest, CoordinatorUsesRealKbBridgeToAdvanceLifecycle)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  ScAgentContext ctx;
  ctx.SubscribeAgent<AgentMediationLifecycleCoordinator>();
  ctx.SubscribeAgent<AgentRecordStateTransition>();
  ctx.SubscribeAgent<AgentCheckAcyclicity>();
  ctx.SubscribeAgent<AgentAllocateSubtasks>();
  ctx.SubscribeAgent<AgentDispatchReadySubtask>();
  ctx.SubscribeAgent<AgentHandleNoAdmissibleAssignment>();
  ctx.SubscribeAgent<AgentExecutionMonitor>();
  ctx.SubscribeAgent<AgentReassignSubtask>();
  ctx.SubscribeAgent<AgentAggregateResults>();
  ctx.SubscribeAgent<AgentResolveByTrustWeighted>();
  ctx.SubscribeAgent<AgentValidateIntegration>();
  ctx.SubscribeAgent<AgentPublishResult>();
  ctx.SubscribeAgent<AgentUpdateTrustReliability>();
  ctx.SubscribeAgent<AgentAggregateTrust>();
  ctx.SubscribeAgent<AgentRegisterPartialResult>();

  auto find = [&](char const * id) -> ScAddr { return ctx.SearchElementBySystemIdentifier(id); };
  auto link = [&](ScAddr const & src, ScAddr const & dst, char const * relId)
  {
    ScAddr const arc = ctx.GenerateConnector(ScType::ConstCommonArc, src, dst);
    ctx.GenerateConnector(ScType::ConstPermPosArc, find(relId), arc);
  };
  auto role = [&](ScAddr const & src, ScAddr const & dst, char const * roleId)
  {
    ScAddr const arc = ctx.GenerateConnector(ScType::ConstPermPosArc, src, dst);
    ctx.GenerateConnector(ScType::ConstPermPosArc, find(roleId), arc);
  };
  auto targetOf = [&](ScAddr const & src, char const * relId) -> ScAddr
  {
    ScIterator5Ptr const it5 =
        ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, find(relId));
    return it5->Next() ? it5->Get(2) : ScAddr::Empty;
  };
  auto makeLink = [&](char const * content) -> ScAddr
  {
    ScAddr const linkAddr = ctx.GenerateLink(ScType::ConstNodeLink);
    ctx.SetLinkContent(linkAddr, content);
    return linkAddr;
  };
  auto advance = [&](ScAddr const & request, ScAddr const & context, ScAddr const & mediator, ScAddr const & pv,
                     ScAddr const & now, float & outIndicator) -> bool
  {
    ScAddr const resultNode = ctx.GenerateNode(ScType::ConstNode);
    ScAction action = ctx.GenerateAction(find("action_advance_lifecycle"));
    action.SetArguments(request, context, mediator, pv, now, resultNode);
    if (!action.InitiateAndWait(10000) || !action.IsFinishedSuccessfully())
      return false;
    ScIterator3Ptr const it3 = ctx.CreateIterator3(resultNode, ScType::ConstPermPosArc, ScType::ConstNodeLink);
    return it3->Next() && trust_utils::ReadFloatLinkContent(ctx, it3->Get(2), outIndicator);
  };

  ScAddr const user = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_user"), user);
  ScAddr const mediator = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_intelligent_mediator"), mediator);
  ScAddr const contextAddr = ctx.GenerateNode(ScType::ConstNode);
  for (char const * r : {"rrel_goal_context", "rrel_history_context", "rrel_system_context", "rrel_domain_context",
                         "rrel_user_situation_context"})
    role(contextAddr, ctx.GenerateNode(ScType::ConstNode), r);
  ScAddr const nowLink = makeLink("100");
  ScAddr const planVersion = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_plan_version"), planVersion);

  ScAddr const system = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_intelligent_system"), system);

  // 1. Неоднозначный валидный запрос: x_0 -> x_clar по rule_lifecycle_accept_ambiguous из KB.
  ScAddr const ambiguousReq = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_valid_user_request"), ambiguousReq);
  link(user, ambiguousReq, "nrel_formulates");
  ScAddr const ambState = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_state_accepted"), ambState);
  link(ambState, makeLink("2"), "nrel_remaining_reassignment_budget");
  link(ambState, makeLink("1"), "nrel_remaining_replanning_depth");
  link(ambState, makeLink("2"), "nrel_remaining_clarification_rounds");
  link(ambState, makeLink("4"), "nrel_remaining_phase_transitions");
  link(ambiguousReq, ambState, "nrel_has_state");

  float indicator = 0.0f;
  ASSERT_TRUE(advance(ambiguousReq, contextAddr, mediator, planVersion, nowLink, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(ctx.CheckConnector(find("concept_state_clarification"), targetOf(ambiguousReq, "nrel_has_state"), ScType::ConstPermPosArc));

  // 2. Полный маршрут: x_plan -> x_assign -> x_exec -> x_aggregate -> x_verify -> x_present.
  ScAddr const request = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_valid_user_request"), request);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_resolved_user_request"), request);
  link(user, request, "nrel_formulates");
  link(request, makeLink("0.5"), "nrel_assignment_threshold");
  link(request, makeLink("1"), "nrel_coalition_multiplicity");
  link(request, find("concept_strategy_trust_weighted"), "nrel_aggregation_strategy");

  ScAddr const subtask = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_subtask"), subtask);
  link(request, subtask, "nrel_decomposed_into");
  link(subtask, find("concept_subtask_status_proposed"), "nrel_subtask_status");
  link(subtask, makeLink("0.5"), "nrel_assignment_threshold");
  link(subtask, makeLink("1"), "nrel_coalition_multiplicity");

  // Допустимый исполнитель (реестр, политика, профиль, контракт, оценка match).
  ScAddr const entry = ctx.GenerateNode(ScType::ConstNode);
  link(entry, system, "nrel_entry_participant");
  link(entry, find("concept_registry_status_active"), "nrel_entry_status");
  ScAddr const policy = ctx.GenerateNode(ScType::ConstNode);
  link(entry, policy, "nrel_entry_policy");
  link(policy, system, "nrel_permits");
  ScAddr const profile = ctx.GenerateNode(ScType::ConstNode);
  link(system, profile, "nrel_has_capability_profile");
  ScAddr const view = ctx.GenerateNode(ScType::ConstNode);
  link(view, contextAddr, "nrel_context_view_of");
  link(view, system, "nrel_context_view_for_executor");
  ScAddr const contract = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_semantic_contract"), contract);
  link(contract, subtask, "nrel_contract_for_subtask");
  link(contract, system, "nrel_contract_for_executor");
  link(contract, view, "nrel_contract_context_view");
  link(contract, policy, "nrel_contract_access_policy");
  ScAddr const assessment = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_match_assessment"), assessment);
  role(assessment, subtask, "rrel_subtask");
  role(assessment, system, "rrel_assignee");
  role(assessment, contextAddr, "rrel_context");
  link(assessment, makeLink("0.9"), "nrel_match_value");

  ScAddr const planState = ctx.GenerateNode(ScType::ConstNode);
  ctx.GenerateConnector(ScType::ConstPermPosArc, find("concept_state_planning"), planState);
  link(planState, makeLink("2"), "nrel_remaining_reassignment_budget");
  link(planState, makeLink("1"), "nrel_remaining_replanning_depth");
  link(planState, makeLink("2"), "nrel_remaining_clarification_rounds");
  link(planState, makeLink("4"), "nrel_remaining_phase_transitions");
  link(request, planState, "nrel_has_state");

  ASSERT_TRUE(advance(request, contextAddr, mediator, planVersion, nowLink, indicator));  // -> x_assign
  ASSERT_TRUE(advance(request, contextAddr, mediator, planVersion, nowLink, indicator));  // -> x_exec
  EXPECT_TRUE(ctx.CheckConnector(find("concept_state_execution"), targetOf(request, "nrel_has_state"), ScType::ConstPermPosArc));

  ScAddr const partialResult = ctx.GenerateNode(ScType::ConstNode);
  ScAction regAction = ctx.GenerateAction(find("action_register_partial_result"));
  regAction.SetArguments(system, partialResult, subtask, contextAddr);
  ASSERT_TRUE(regAction.InitiateAndWait(5000));
  ASSERT_TRUE(regAction.IsFinishedSuccessfully());

  ASSERT_TRUE(advance(request, contextAddr, mediator, planVersion, nowLink, indicator));  // -> x_aggregate
  ASSERT_TRUE(advance(request, contextAddr, mediator, planVersion, nowLink, indicator));  // -> x_verify
  ScAddr const ir = targetOf(request, "nrel_has_integrated_result");
  ASSERT_TRUE(ctx.IsElement(ir));
  link(ir, ctx.GenerateNode(ScType::ConstNode), "nrel_explained_by");

  ASSERT_TRUE(advance(request, contextAddr, mediator, planVersion, nowLink, indicator));  // -> x_present
  EXPECT_TRUE(ctx.CheckConnector(find("concept_state_presentation"), targetOf(request, "nrel_has_state"), ScType::ConstPermPosArc));
  EXPECT_EQ(targetOf(ir, "nrel_delivered_to"), user);
#endif
}

namespace
{
// Общий каркас сквозных сценариев §7.7 на реальной KB: подписка всех
// агентов конвейера и хелперы построения экземпляров поверх онтологии
// (test repo -- одноразовая копия, мутировать безопасно).
class RealKbLifecycleHarness
{
public:
  RealKbLifecycleHarness()
  {
    m_ctx.SubscribeAgent<AgentMediationLifecycleCoordinator>();
    m_ctx.SubscribeAgent<AgentRecordStateTransition>();
    m_ctx.SubscribeAgent<AgentCheckAcyclicity>();
    m_ctx.SubscribeAgent<AgentAllocateSubtasks>();
    m_ctx.SubscribeAgent<AgentDispatchReadySubtask>();
    m_ctx.SubscribeAgent<AgentHandleNoAdmissibleAssignment>();
    m_ctx.SubscribeAgent<AgentExecutionMonitor>();
    m_ctx.SubscribeAgent<AgentReassignSubtask>();
    m_ctx.SubscribeAgent<AgentAggregateResults>();
    m_ctx.SubscribeAgent<AgentResolveByTrustWeighted>();
    m_ctx.SubscribeAgent<AgentValidateIntegration>();
    m_ctx.SubscribeAgent<AgentPublishResult>();
    m_ctx.SubscribeAgent<AgentUpdateTrustReliability>();
    m_ctx.SubscribeAgent<AgentAggregateTrust>();
    m_ctx.SubscribeAgent<AgentRegisterPartialResult>();
  }

  ScAddr Find(char const * id) { return m_ctx.SearchElementBySystemIdentifier(id); }

  void Link(ScAddr const & src, ScAddr const & dst, char const * relId)
  {
    ScAddr const arc = m_ctx.GenerateConnector(ScType::ConstCommonArc, src, dst);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find(relId), arc);
  }

  ScAddr Target(ScAddr const & src, char const * relId)
  {
    ScIterator5Ptr const it5 =
        m_ctx.CreateIterator5(src, ScType::ConstCommonArc, ScType::Unknown, ScType::ConstPermPosArc, Find(relId));
    return it5->Next() ? it5->Get(2) : ScAddr::Empty;
  }

  ScAddr MakeLink(char const * content)
  {
    ScAddr const linkAddr = m_ctx.GenerateLink(ScType::ConstNodeLink);
    m_ctx.SetLinkContent(linkAddr, content);
    return linkAddr;
  }

  ScAddr MakeUser()
  {
    ScAddr const user = m_ctx.GenerateNode(ScType::ConstNode);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find("concept_user"), user);
    return user;
  }

  ScAddr MakeMediator()
  {
    ScAddr const mediator = m_ctx.GenerateNode(ScType::ConstNode);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find("concept_intelligent_mediator"), mediator);
    return mediator;
  }

  ScAddr MakeContext()
  {
    ScAddr const contextAddr = m_ctx.GenerateNode(ScType::ConstNode);
    for (char const * r : {"rrel_goal_context", "rrel_history_context", "rrel_system_context", "rrel_domain_context",
                           "rrel_user_situation_context"})
    {
      ScAddr const arc = m_ctx.GenerateConnector(ScType::ConstPermPosArc, contextAddr, m_ctx.GenerateNode(ScType::ConstNode));
      m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find(r), arc);
    }
    return contextAddr;
  }

  // Валидный разрешённый запрос в состоянии stateClass с ресурсной
  // бухгалтерией (b_q, d_max, n_clar, N_ph).
  ScAddr MakeRequestInState(
      ScAddr const & user,
      char const * stateClass,
      char const * b,
      char const * d,
      char const * clar,
      char const * nph,
      bool formulates = true)
  {
    ScAddr const request = m_ctx.GenerateNode(ScType::ConstNode);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find("concept_valid_user_request"), request);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find("concept_resolved_user_request"), request);
    if (formulates)
      Link(user, request, "nrel_formulates");
    ScAddr const state = m_ctx.GenerateNode(ScType::ConstNode);
    m_ctx.GenerateConnector(ScType::ConstPermPosArc, Find(stateClass), state);
    Link(state, MakeLink(b), "nrel_remaining_reassignment_budget");
    Link(state, MakeLink(d), "nrel_remaining_replanning_depth");
    Link(state, MakeLink(clar), "nrel_remaining_clarification_rounds");
    Link(state, MakeLink(nph), "nrel_remaining_phase_transitions");
    Link(request, state, "nrel_has_state");
    return request;
  }

  bool Advance(ScAddr const & request, ScAddr const & contextAddr, ScAddr const & mediator, float & outIndicator)
  {
    ScAddr const resultNode = m_ctx.GenerateNode(ScType::ConstNode);
    ScAddr const planVersion = m_ctx.GenerateNode(ScType::ConstNode);
    ScAction action = m_ctx.GenerateAction(Find("action_advance_lifecycle"));
    action.SetArguments(request, contextAddr, mediator, planVersion, MakeLink("100"), resultNode);
    if (!action.InitiateAndWait(10000) || !action.IsFinishedSuccessfully())
      return false;
    ScIterator3Ptr const it3 = m_ctx.CreateIterator3(resultNode, ScType::ConstPermPosArc, ScType::ConstNodeLink);
    return it3->Next() && trust_utils::ReadFloatLinkContent(m_ctx, it3->Get(2), outIndicator);
  }

  bool InClass(ScAddr const & elem, char const * classId)
  {
    return m_ctx.CheckConnector(Find(classId), elem, ScType::ConstPermPosArc);
  }

  ScAgentContext m_ctx;
};
}  // namespace

// §7.7 п.4: тайм-аут исполнителя — переход в отказ с кодом Timeout и
// структурированным отказом ⊥ = ⟨c, ρ, a⟩ по правилам главы 2.
TEST_F(LoadRealKbTest, RefusesOnTimeoutWithStructuredCauseOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const user = h.MakeUser();
  ScAddr const mediator = h.MakeMediator();
  ScAddr const contextAddr = h.MakeContext();
  ScAddr const request = h.MakeRequestInState(user, "concept_state_execution", "2", "1", "2", "4");
  ScAddr const subtask = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_subtask"), subtask);
  h.Link(request, subtask, "nrel_decomposed_into");
  h.Link(subtask, h.Find("concept_subtask_status_in_progress"), "nrel_subtask_status");
  h.Link(request, h.MakeLink("50"), "nrel_deadline");  // now = 100 → now > dl

  float indicator = 0.0f;
  ASSERT_TRUE(h.Advance(request, contextAddr, mediator, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(h.InClass(h.Target(request, "nrel_has_state"), "concept_state_refusal"));

  ScAddr const failure = h.Target(request, "nrel_resulted_in_failure");
  ASSERT_TRUE(h.m_ctx.IsElement(failure));
  EXPECT_TRUE(h.InClass(failure, "concept_processing_failure"));
  EXPECT_EQ(h.Target(failure, "nrel_failure_cause"), h.Find("concept_cause_timeout"));
  EXPECT_TRUE(h.m_ctx.IsElement(h.Target(failure, "nrel_recovery_recommendation")));
  ScAddr const audit = h.Target(failure, "nrel_failure_audit_record");
  ASSERT_TRUE(h.m_ctx.IsElement(audit));
  EXPECT_TRUE(h.InClass(audit, "concept_audit_record"));
  EXPECT_TRUE(h.m_ctx.IsElement(h.Target(audit, "nrel_has_provenance")));
#endif
}

// §7.7 п.5: исчерпание b_q при отказавшей подзадаче — перепланирование
// с расходом d_max (1 → 0 на переходе execution → replanning).
TEST_F(LoadRealKbTest, ReplansWhenReassignmentBudgetExhaustedOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const user = h.MakeUser();
  ScAddr const mediator = h.MakeMediator();
  ScAddr const contextAddr = h.MakeContext();
  ScAddr const request = h.MakeRequestInState(user, "concept_state_execution", "0", "1", "2", "4");
  ScAddr const system = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_intelligent_system"), system);
  ScAddr const subtask = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_subtask"), subtask);
  h.Link(request, subtask, "nrel_decomposed_into");
  h.Link(subtask, h.Find("concept_subtask_status_failed"), "nrel_subtask_status");
  h.Link(subtask, system, "nrel_assigned_to");

  float indicator = 0.0f;
  ASSERT_TRUE(h.Advance(request, contextAddr, mediator, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  ScAddr const state = h.Target(request, "nrel_has_state");
  EXPECT_TRUE(h.InClass(state, "concept_state_replanning"));

  std::string dContent;
  ScAddr const dLink = h.Target(state, "nrel_remaining_replanning_depth");
  ASSERT_TRUE(h.m_ctx.GetLinkContent(dLink, dContent));
  EXPECT_NEAR(std::stof(dContent), 0.0f, 0.0001f);
#endif
}

// §7.7 п.6: исчерпание b_q и d_max — структурированный отказ
// ⊥ = ⟨No_Competence, ρ, a_audit⟩.
TEST_F(LoadRealKbTest, StructuredRefusalWhenRecoveryResourcesExhaustedOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const user = h.MakeUser();
  ScAddr const mediator = h.MakeMediator();
  ScAddr const contextAddr = h.MakeContext();
  ScAddr const request = h.MakeRequestInState(user, "concept_state_execution", "0", "0", "2", "4");
  ScAddr const system = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_intelligent_system"), system);
  ScAddr const subtask = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_subtask"), subtask);
  h.Link(request, subtask, "nrel_decomposed_into");
  h.Link(subtask, h.Find("concept_subtask_status_failed"), "nrel_subtask_status");
  h.Link(subtask, system, "nrel_assigned_to");

  float indicator = 0.0f;
  ASSERT_TRUE(h.Advance(request, contextAddr, mediator, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(h.InClass(h.Target(request, "nrel_has_state"), "concept_state_refusal"));

  ScAddr const failure = h.Target(request, "nrel_resulted_in_failure");
  ASSERT_TRUE(h.m_ctx.IsElement(failure));
  EXPECT_EQ(h.Target(failure, "nrel_failure_cause"), h.Find("concept_cause_no_competence"));
  EXPECT_TRUE(h.m_ctx.IsElement(h.Target(failure, "nrel_recovery_recommendation")));
  EXPECT_TRUE(h.m_ctx.IsElement(h.Target(failure, "nrel_failure_audit_record")));
#endif
}

// §7.7 п.7: неразрешённый конфликт блокирует публикацию результата
// (constraint_integrated_result); после снятия конфликта публикация
// проходит и фиксирует delivered_to.
TEST_F(LoadRealKbTest, UnresolvedConflictBlocksPublicationOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const user = h.MakeUser();
  ScAddr const ir = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_integrated_result"), ir);
  h.Link(ir, h.Find("concept_verification_passed"), "nrel_verified");
  h.Link(ir, h.m_ctx.GenerateNode(ScType::ConstNode), "nrel_explained_by");
  ScAddr const conflict = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_result_conflict"), conflict);
  h.Link(ir, conflict, "nrel_has_unresolved_conflict");

  auto publish = [&](float & outIndicator) -> bool
  {
    ScAddr const resultNode = h.m_ctx.GenerateNode(ScType::ConstNode);
    ScAction action = h.m_ctx.GenerateAction(h.Find("action_publish_result"));
    action.SetArguments(ir, user, resultNode);
    if (!action.InitiateAndWait(5000) || !action.IsFinishedSuccessfully())
      return false;
    ScIterator3Ptr const it3 = h.m_ctx.CreateIterator3(resultNode, ScType::ConstPermPosArc, ScType::ConstNodeLink);
    return it3->Next() && trust_utils::ReadFloatLinkContent(h.m_ctx, it3->Get(2), outIndicator);
  };

  float indicator = 1.0f;
  ASSERT_TRUE(publish(indicator));
  EXPECT_NEAR(indicator, 0.0f, 0.0001f);
  EXPECT_FALSE(h.m_ctx.IsElement(h.Target(ir, "nrel_delivered_to")));

  // Снятие конфликта (как после разрешения) открывает публикацию.
  ScIterator5Ptr const unresolvedIt = h.m_ctx.CreateIterator5(
      ir, ScType::ConstCommonArc, conflict, ScType::ConstPermPosArc, h.Find("nrel_has_unresolved_conflict"));
  ASSERT_TRUE(unresolvedIt->Next());
  h.m_ctx.EraseElement(unresolvedIt->Get(1));

  ASSERT_TRUE(publish(indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_EQ(h.Target(ir, "nrel_delivered_to"), user);
#endif
}

// §7.7 п.9 (часть «отказ в доступе»): запрос без nrel_formulates от
// пользователя не проходит шаг x_verify — отказ с кодом Access_Denied.
TEST_F(LoadRealKbTest, RefusesAccessDeniedWhenUserDoesNotFormulateRequestOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const user = h.MakeUser();
  ScAddr const mediator = h.MakeMediator();
  ScAddr const contextAddr = h.MakeContext();
  ScAddr const request = h.MakeRequestInState(user, "concept_state_verification", "2", "1", "2", "4", false);

  ScAddr const ir = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_integrated_result"), ir);
  h.Link(ir, h.Find("concept_verification_passed"), "nrel_verified");
  h.Link(ir, h.m_ctx.GenerateNode(ScType::ConstNode), "nrel_explained_by");
  h.Link(ir, h.m_ctx.GenerateNode(ScType::ConstNode), "nrel_has_provenance");
  h.Link(ir, contextAddr, "nrel_generated_in_context");
  h.Link(request, ir, "nrel_has_integrated_result");

  float indicator = 0.0f;
  ASSERT_TRUE(h.Advance(request, contextAddr, mediator, indicator));
  EXPECT_NEAR(indicator, 1.0f, 0.0001f);
  EXPECT_TRUE(h.InClass(h.Target(request, "nrel_has_state"), "concept_state_refusal"));
  ScAddr const failure = h.Target(request, "nrel_resulted_in_failure");
  ASSERT_TRUE(h.m_ctx.IsElement(failure));
  EXPECT_EQ(h.Target(failure, "nrel_failure_cause"), h.Find("concept_cause_access_denied"));
#endif
}

// §7.7 п.10: каждый ExecutionAct несёт AuditRecord, а тот —
// ProvenanceRecord; частичный результат тоже имеет провенанс.
TEST_F(LoadRealKbTest, ExecutionActCarriesAuditAndProvenanceOnRealKb)
{
#if !KB_TEST_REPO_AVAILABLE
  GTEST_SKIP() << "sc-builder not found";
#else
  RealKbLifecycleHarness h;
  ScAddr const contextAddr = h.MakeContext();
  ScAddr const system = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_intelligent_system"), system);
  ScAddr const subtask = h.m_ctx.GenerateNode(ScType::ConstNode);
  h.m_ctx.GenerateConnector(ScType::ConstPermPosArc, h.Find("concept_subtask"), subtask);
  h.Link(subtask, system, "nrel_assigned_to");
  h.Link(subtask, h.Find("concept_subtask_status_in_progress"), "nrel_subtask_status");

  ScAddr const result = h.m_ctx.GenerateNode(ScType::ConstNode);
  ScAction regAction = h.m_ctx.GenerateAction(h.Find("action_register_partial_result"));
  regAction.SetArguments(system, result, subtask, contextAddr);
  ASSERT_TRUE(regAction.InitiateAndWait(5000));
  ASSERT_TRUE(regAction.IsFinishedSuccessfully());

  EXPECT_TRUE(h.InClass(result, "concept_partial_result"));

  ScAddr actAddr;
  ScIterator3Ptr const actsIt = h.m_ctx.CreateIterator3(
      h.Find("concept_execution_act"), ScType::ConstPermPosArc, ScType::Unknown);
  while (actsIt->Next())
  {
    if (h.Target(actsIt->Get(2), "nrel_executes") == subtask)
    {
      actAddr = actsIt->Get(2);
      break;
    }
  }
  ASSERT_TRUE(h.m_ctx.IsElement(actAddr));
  ScAddr const audit = h.Target(actAddr, "nrel_recorded_in");
  ASSERT_TRUE(h.m_ctx.IsElement(audit));
  EXPECT_TRUE(h.InClass(audit, "concept_audit_record"));
  EXPECT_TRUE(h.InClass(h.Target(audit, "nrel_has_provenance"), "concept_provenance_record"));
  EXPECT_TRUE(h.m_ctx.IsElement(h.Target(result, "nrel_has_provenance")));
#endif
}
