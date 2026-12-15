---
type: agent
tags: [agent, sc-agent, lifecycle, orchestration]
action_class: action_advance_lifecycle
version: step 3 of the lifecycle-orchestrator plan (15.12.2026)
status: implemented, covered by unit and real-KB end-to-end tests
---

# AgentMediationLifecycleCoordinator

← [[Agent Index]] · Step 3 of the lifecycle-orchestrator plan
(`agents_vault/Lifecycle Orchestrator Commission 15.12.2026.md`,
AGENTS_AUDIT.md §5.29/§7.1). Designed through a five-seat commission with
open debate; parameters-in-KB contract ratified by the author on
15.12.2026.

## Purpose

Non-blocking, single-step orchestrator of a request's lifecycle. One call
to `action_advance_lifecycle` inspects the request's current
`nrel_has_state`, runs the profile sub-agent(s) for that state and records
at most one transition through [[AgentRecordStateTransition]] — the sole
writer of `b_rem`/`d_rem`/`N_ph` and `n_pend` snapshots. It never loops
until a terminal state inside one `DoProgram`, never retries a timed-out
sub-action in the same tick, and never calls itself recursively.

## KB-driven wiring (no hardcoded sub-agent action classes)

- Sub-agent action classes are resolved at runtime from the step-1 bridge:
  `sc_agent_of_* => nrel_sc_agent_action_class: action_*`.
- Transition events are read from the declarative `rule_lifecycle_*` rules
  (`rrel_from_state` + `rrel_to_state` → `rrel_transition_event`).
- Platform specification: `sc_agent_of_mediation_lifecycle_coordinator`
  linked to `agent_lifecycle_monitor` (`concepts/sc_agent_realizations.scs`).

## Contract

**Arguments (`6`):** `request`, `context`, `actor`
(`concept_intelligent_mediator`), `plan_version` (current or new version
for `x_replan`), `now` (numeric or ISO-8601 UTC link), `result_level`.

**KB parameters read from the graph (never defaulted):**
- `nrel_assignment_threshold`, `nrel_coalition_multiplicity` on a subtask
  or inherited from the request (`relations/relations_task.scs`);
- `nrel_deadline` on the request (`relations/relations_execution.scs`);
- `nrel_aggregation_strategy` on the request;
- `nrel_has_integrated_result` links the aggregated result for `x_verify`.

**Outcomes** written on `result_level` (`nrel_step_outcome` →
`concept_lifecycle_step_outcome`, plus a numeric `1.0`/`0.0` indicator):
- `concept_step_transitioned` (`1.0`) — one non-terminal transition done;
- `concept_step_waiting_external` (`0.0`) — subtasks `in_progress`,
  deadline not exceeded; `N_ph` untouched;
- `concept_step_waiting_seam` (`0.0`) — missing external input (NLP
  interpretation, decomposition plan, allocation parameters, aggregation
  strategy, explanation);
- `concept_step_terminal` (`1.0`) — already terminal, or entered
  `x_present`/`x_clar`;
- `concept_step_refused` (`1.0`) — entered `x_refuse` and built
  `concept_processing_failure` `⟨c, ϱ, a⟩` (`nrel_resulted_in_failure`,
  `nrel_failure_cause` including `Timeout` and `Temporarily_Unavailable`,
  `nrel_recovery_recommendation`, `nrel_failure_audit_record`).

## Concurrency and safety

- Per-request `std::mutex` map in `agent_mediation_lifecycle_coordinator.cpp`
  serializes concurrent steps for the same request (sc-machine 0.10.5 has
  no transactions/CAS); different requests proceed independently.
- Nested `InitiateAndWait` checks both completion and the sub-agent's
  domain indicator (`0.0` = domain refusal, e.g. no reserve executor).
- Optional trailing action arguments (e.g. `eta` of
  [[AgentUpdateTrustReliability]]) are omitted rather than set to
  `ScAddr::Empty` (`ScAction::SetArgument` rejects invalid addresses).

## Post-terminal trust update

On entering a terminal state, updates `t_rel` via
[[AgentUpdateTrustReliability]] (`ν_rel = 1` for assignees with a partial
result on a completed subtask, `0` for failed subtasks/acts) and recomputes
aggregated trust via [[AgentAggregateTrust]].

## Files and tests

- `src/agent/agent_mediation_lifecycle_coordinator.{hpp,cpp}`,
  `src/keynodes/coordinator_keynodes.hpp`, `src/module/trust_module.cpp`.
- `tests/test_agent_mediation_lifecycle_coordinator.cpp` (8 unit tests).
- `tests/test_load_real_kb.cpp`:
  `CoordinatorUsesRealKbBridgeToAdvanceLifecycle` — ambiguous request to
  `x_clar` and full `x_plan → … → x_present` route on the isolated real KB.
