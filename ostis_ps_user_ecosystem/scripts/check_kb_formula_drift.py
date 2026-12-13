#!/usr/bin/env python3
"""
Страж расхождений формул между KB (ostis_kb_user_ecosystem) и главой 2
диссертации / принятой статьёй OSTIS-2026.

Зачем: формулы в KB записаны текстом внутри sc-ссылок
(nrel_sc_text_translation, nrel_test_calculation и т.д.). sc-builder их
не разбирает, а C++-тесты не читают, поэтому правка одной копии формулы
(а в KB их 3-5) раньше проходила молча (HANDOFF.md §1.4).

Проверки:
  1. Запрещённые устаревшие паттерны во всех текстовых sc-ссылках KB.
  2. Обязательные компоненты каждой формулы-семейства во всех ссылках,
     где эта формула записана, плюс минимальное число её копий в KB.
  3. Наличие наследуемой схемы M_UC в concepts/users.scs (без дублей).
  4. Если локально доступен part2.tex диссертации -- сверка канонических
     якорей формул с текстом главы 2 (в CI без диссертации шаг пропускается).
  5. Режим --self-test проверяет, что страж действительно падает на
     заведомо устаревших редакциях формул.

Использование:
  python3 scripts/check_kb_formula_drift.py [--kb-dir PATH] [--dissertation PATH]
  python3 scripts/check_kb_formula_drift.py --self-test
"""
from __future__ import annotations

import argparse
import re
import sys
import tempfile
from dataclasses import dataclass
from pathlib import Path

DEFAULT_KB_DIR = Path(__file__).resolve().parents[2] / "ostis_kb_user_ecosystem"
DEFAULT_DISS_PART2 = (
    Path(__file__).resolve().parents[4]
    / "Аспирантура"
    / "Диссертация"
    / "Диссертация"
    / "Dissertation"
    / "part2.tex"
)

COMMENT_RE = re.compile(r"//[^\n]*")
TEXT_LINK_RE = re.compile(
    r"\[([^\[\]]*)\]\s*\(\*\s*<-\s*lang_(?:ru|en)\s*;;\s*\*\)", re.DOTALL
)


@dataclass
class Finding:
    path: str
    line: int
    rule: str
    detail: str

    def __str__(self) -> str:
        return f"{self.path}:{self.line}: [{self.rule}] {self.detail}"


def normalize_ws(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


def iter_text_links(kb_dir: Path):
    for scs_file in sorted(kb_dir.rglob("*.scs")):
        raw = scs_file.read_text(encoding="utf-8")
        code = COMMENT_RE.sub("", raw)
        rel = scs_file.relative_to(kb_dir).as_posix()
        for match in TEXT_LINK_RE.finditer(code):
            line = code.count("\n", 0, match.start()) + 1
            yield rel, line, match.group(1)


FORBIDDEN_PATTERNS: list[tuple[str, str, str]] = [
    (r"\bw_In\b|\bw_Out\b", "match.stale_weights", "устаревшие веса w_In/w_Out (канон: w_I, w_O)"),
    (r"\bsim_In\b|\bsim_Out\b", "match.stale_sim", "устаревшие sim_In/sim_Out (канон: sim_I, sim_O)"),
    (r"qos\(Q_s", "match.stale_qos", "устаревшая сигнатура qos(Q_s, ...) (канон: qos_score(s, τ_σ))"),
    (r"trust\(s,\s*σ", "trust.stale_sigma", "устаревший аргумент σ в trust (канон: τ_σ)"),
    (
        r"Σ_\{σ\s*∈\s*T\(q\)\}\s*Σ_\{s\s*∈\s*χ\(σ\)\}",
        "coalition.raw_sum",
        "сумма по коалиции без усреднения 1/k(σ) (статья eq:opt)",
    ),
    (
        r"χ\s*:\s*T\(q\)\s*→\s*S",
        "coalition.functional_map",
        "функциональное χ : T(q) → S вместо частичного χ : T(q) ⇀ P(S) ∖ {∅}",
    ),
    (r"allow\(q,\s*P_k\)", "assign.undefined_allow", "неопределённый предикат allow(q, P_k)"),
    (r"⟨c,\s*ρ,\s*a⟩", "failure.rho_collision", "символ ρ в отказе вместо ϱ (коллизия с интеграцией)"),
    (
        r"θ\s*=\s*0[.,]6(?!\d)",
        "match.stale_theta",
        "устаревший порог θ = 0,6 (канон гл. 2: θ = 0,70)",
    ),
    (
        r"момент или версия состояния реестра",
        "trust.stale_tau_meaning",
        "τ в T(s, τ) означает класс задачи, а не версию реестра",
    ),
    (
        r"\(1−α\)|\(1−γ\)",
        "trust.stale_smoothing_coeff",
        "устаревшее обозначение коэффициента сглаживания α/γ (канон статьи: η)",
    ),
    (
        r"γ\s*=\s*0[.,]10",
        "trust.stale_gamma_coeff",
        "γ=0.10 как коэффициент сглаживания (γ — оценка качества; канон: η)",
    ),
    (
        r"α\s*:\s*T\s*×\s*S",
        "mapping.stale_alpha_map",
        "устаревшее отображение α : T × S (в статье отсутствует; канон: match(σ, s | C) → assignable(σ, s, C) = 1)",
    ),
    (
        r"trust\(s(_i)?,\s*τ,\s*h\)",
        "trust.stale_h_notation",
        "устаревшая запись trust(s, τ, h) (канон: trust(s, τ_σ | C_h(s)))",
    ),
]


@dataclass
class FormulaFamily:
    name: str
    detect: re.Pattern[str]
    required: list[tuple[str, str]]
    min_links: int


FORMULA_FAMILIES: list[FormulaFamily] = [
    FormulaFamily(
        name="assignment_admissibility",
        detect=re.compile(r"\bassign(?:able)?\s*\(\s*σ\s*,\s*s\s*,\s*C\s*\)\s*=\s*1\s*⟺"),
        required=[
            (r"match\s*\([^)]*\)\s*≥\s*θ", "семантический порог match ≥ θ"),
            (r"valid\(C,\s*L_s\)\s*=\s*1", "совместимость ограничений valid(C, L_s) = 1"),
            (r"permit\(", "политика передачи permit(...)"),
            (r"available\(s,\s*C\)\s*=\s*1", "доступность available(s, C) = 1"),
        ],
        min_links=4,
    ),
    FormulaFamily(
        name="match_weighted_sum",
        detect=re.compile(r"match\(σ,\s*s\s*\|\s*C\)\s*=\s*w_T"),
        required=[
            (r"w_T·sim_T(?:\(τ_σ,\s*T_s\))?", "компонента типа w_T·sim_T"),
            (r"w_I·sim_I(?:\(In_σ,\s*In_s\))?", "компонента входа w_I·sim_I"),
            (r"w_O·sim_O(?:\(Out_σ,\s*Out_s\))?", "компонента выхода w_O·sim_O"),
            (r"w_C·ctx_compat(?:\(C,\s*s\))?", "контекстная компонента w_C·ctx_compat"),
            (r"w_Q·qos_score(?:\(s,\s*τ_σ\))?", "компонента качества w_Q·qos_score"),
            (r"w_R·trust\(s,\s*τ_σ\s*\|\s*C_h\(s\)\)", "доверие w_R·trust(s, τ_σ | C_h(s))"),
        ],
        min_links=2,
    ),
    FormulaFamily(
        name="coalition_optimization",
        detect=re.compile(r"(?:max_χ|arg\s+max_\{χ)"),
        required=[
            (r"1/k\(σ\)", "усреднение по коалиции 1/k(σ)"),
            (r"match\(σ,\s*s\s*\|\s*C\)", "целевая функция match"),
            (r"\|χ\(σ\)\|\s*=\s*k\(σ\)", "фиксированная кратность |χ(σ)| = k(σ)"),
            (r"consistent\(C,\s*χ\)\s*=\s*1", "связывающее ограничение consistent(C, χ) = 1"),
        ],
        min_links=2,
    ),
    FormulaFamily(
        name="wu_palmer_sim_T",
        detect=re.compile(r"sim_T\([^)]*\)\s*=\s*(?:max_\{[^}]*\}\s*)?2·depth\(lcs"),
        required=[
            (r"depth\(τ_σ\)\s*\+\s*depth\(τ_s\)", "нормировка depth(τ_σ) + depth(τ_s)"),
            (r"depth\(root\)\s*=\s*1", "конвенция depth(root) = 1"),
        ],
        min_links=1,
    ),
    FormulaFamily(
        name="trust_ema",
        detect=re.compile(r"t_(?:rel|acc|sec|tr)\(s,\s*τ\)\s*←"),
        required=[
            (r"\(1[−-]η\)", "инерционный множитель (1−η)"),
            (r"η\s*·\s*(?:ν_|q_res)", "новое наблюдение с коэффициентом η"),
        ],
        min_links=4,
    ),
    FormulaFamily(
        name="trust_aggregation",
        detect=re.compile(r"trust\(s,\s*τ_σ\s*\|\s*C_h\(s\)\)\s*=\s*(?:Σ|λ_)"),
        required=[
            (r"λ_", "веса свёртки λ_k"),
            (r"C_h\(s\)", "история конкретного участника C_h(s)"),
        ],
        min_links=2,
    ),
    FormulaFamily(
        name="ctx_compat_sum",
        detect=re.compile(r"ctx_compat\(C,\s*s\)\s*=\s*Σ"),
        required=[
            (r"\{g,\s*h,\s*s,\s*d,\s*u\}", "пять компонент контекста {g,h,s,d,u}"),
            (r"ω_k", "веса ω_k"),
        ],
        min_links=1,
    ),
    FormulaFamily(
        name="transparency_pi",
        detect=re.compile(r"π_proc\s*=\s*\|"),
        required=[
            (r"Proc", "множество процессов Proc"),
            (r"π_dec", "метрика π_dec"),
            (r"π_data", "метрика π_data"),
        ],
        min_links=1,
    ),
]

M_UC_REQUIRED_CLASSES = [
    "concept_user_personal_information",
    "concept_user_demographic_data",
    "concept_user_ability_and_skill",
    "concept_user_character_trait",
    "concept_user_characteristic",
    "concept_user_emotional_state",
    "concept_user_physiological_state",
    "concept_user_mental_state",
    "concept_user_mobility",
    "concept_user_domain_role",
    "concept_user_nutrition_state",
    "concept_user_facial_expression",
    "concept_preference_dietary",
    "concept_mouse_action",
    "concept_speech_action",
    "concept_tangible_action",
    "concept_touch_action",
    "concept_pen_based_action",
    "concept_environment_lighting",
    "concept_environment_noise",
    "concept_environment_wind",
    "concept_environment_weather",
    "concept_environment_temperature",
    "concept_environment_location",
    "concept_device_screen_size",
    "concept_device_screen_type",
    "concept_device_keyboard",
]


def check_kb(kb_dir: Path) -> tuple[list[Finding], int]:
    findings: list[Finding] = []
    links = list(iter_text_links(kb_dir))
    if not links:
        return [Finding(str(kb_dir), 0, "kb.empty", "не найдено ни одной текстовой sc-ссылки")], 0

    for rel, line, raw_text in links:
        text = normalize_ws(raw_text)
        for pattern, rule, detail in FORBIDDEN_PATTERNS:
            if re.search(pattern, text):
                findings.append(Finding(rel, line, rule, detail))

    for family in FORMULA_FAMILIES:
        matched = 0
        for rel, line, raw_text in links:
            text = normalize_ws(raw_text)
            if not family.detect.search(text):
                continue
            matched += 1
            for pattern, desc in family.required:
                if not re.search(pattern, text):
                    findings.append(
                        Finding(rel, line, f"{family.name}.missing", f"нет компонента: {desc}")
                    )
        if matched < family.min_links:
            findings.append(
                Finding(
                    "<kb>",
                    0,
                    f"{family.name}.too_few",
                    f"найдено {matched} копий формулы при минимуме {family.min_links} "
                    "(формула удалена или переименована?)",
                )
            )

    users_scs = kb_dir / "concepts" / "users.scs"
    if not users_scs.is_file():
        findings.append(Finding("concepts/users.scs", 0, "m_uc.missing_file", "файл не найден"))
    else:
        users_code = COMMENT_RE.sub("", users_scs.read_text(encoding="utf-8"))
        for cls in M_UC_REQUIRED_CLASSES:
            decls = re.findall(rf"^{re.escape(cls)}\s*\n\s*<-", users_code, re.MULTILINE)
            if len(decls) != 1:
                findings.append(
                    Finding(
                        "concepts/users.scs",
                        0,
                        "m_uc.class_declaration",
                        f"{cls}: объявлений {len(decls)}, ожидалось ровно 1",
                    )
                )
        event_decls = re.findall(
            r"^concept_user_interaction_event\s*\n\s*<-", users_code, re.MULTILINE
        )
        if len(event_decls) != 1:
            findings.append(
                Finding(
                    "concepts/users.scs",
                    0,
                    "m_uc.event_declaration",
                    f"concept_user_interaction_event: объявлений {len(event_decls)}, ожидалось 1",
                )
            )

    findings.extend(check_taxonomy(kb_dir))
    findings.extend(check_allocation_contour(kb_dir))
    return findings, len(links)


ALLOCATION_CONTOUR_ANCHORS: list[tuple[str, list[tuple[str, str]]]] = [
    (
        "affirmation_greedy_allocation_optimal",
        [(r"1/k\(σ\)", "усреднение 1/k(σ)"), (r"consistent\(C,\s*χ\)", "условие сепарабельности consistent(C, χ)")],
    ),
    (
        "algorithm_greedy_subtask_allocation",
        [(r"2\.3\.", "шаг 2.3 выбора top-k"), (r"2\.5\.", "шаг 2.5 переназначения по b_q"), (r"depth\(C\)", "оценка сложности")],
    ),
    (
        "affirmation_coalition_competency_coverage",
        [(r"\|∪_\{s\s*∈\s*K\}\s*T_s\|", "покрытие типов компетенций"), (r"субмодулярн", "субмодулярность f(K)")],
    ),
    (
        "theorem_nemhauser_wolsey_fisher_coverage",
        [(r"1\s*−\s*1/e", "гарантия 1 − 1/e"), (r"неправомерен", "запрет переноса гарантии на задачу назначения")],
    ),
]


def check_allocation_contour(kb_dir: Path) -> list[Finding]:
    capabilities = kb_dir / "concepts" / "capabilities.scs"
    if not capabilities.is_file():
        return [Finding("concepts/capabilities.scs", 0, "alloc.missing_file", "файл не найден")]
    code = COMMENT_RE.sub("", capabilities.read_text(encoding="utf-8"))
    findings: list[Finding] = []
    for element_idtf, anchors in ALLOCATION_CONTOUR_ANCHORS:
        if not re.search(rf"\b{re.escape(element_idtf)}\b", code):
            findings.append(
                Finding("concepts/capabilities.scs", 0, "alloc.missing_block", f"отсутствует блок {element_idtf}")
            )
            continue
        normalized = normalize_ws(code)
        for pattern, desc in anchors:
            if not re.search(pattern, normalized):
                findings.append(
                    Finding("concepts/capabilities.scs", 0, f"alloc.{element_idtf}", f"нет маркера: {desc}")
                )
    return findings


ENTITY_GROUPS = [
    "concept_entity_group_subject",
    "concept_entity_group_goal",
    "concept_entity_group_participant",
    "concept_entity_group_process",
    "concept_entity_group_context",
    "concept_entity_group_result",
    "concept_entity_group_control",
]


def check_taxonomy(kb_dir: Path) -> list[Finding]:
    findings: list[Finding] = []
    parents: dict[str, set[str]] = {}
    task_type_classes: set[str] = set()

    for scs_file in sorted(kb_dir.rglob("*.scs")):
        rel = scs_file.relative_to(kb_dir).as_posix()
        raw = scs_file.read_text(encoding="utf-8")
        code = COMMENT_RE.sub("", raw)
        for idx, line in enumerate(code.splitlines(), start=1):
            if re.match(r"^\s*[a-zA-Z0-9_.]+\s*<=\s*nrel_inclusion:\s*[a-zA-Z0-9_.]+;\s*$", line):
                findings.append(
                    Finding(rel, idx, "taxonomy.single_semicolon", "standalone-дуга nrel_inclusion должна завершаться ';;'")
                )
        for m in re.finditer(r"^([a-zA-Z0-9_.]+)\s*\n\s*<-\s*sc_node_class\s*;", code, re.M):
            if m.group(1).startswith("concept_task_type"):
                task_type_classes.add(m.group(1))
        for m in re.finditer(r"^([a-zA-Z0-9_.]+)\s*<=\s*nrel_inclusion:\s*([a-zA-Z0-9_.]+)\s*;;", code, re.M):
            parents.setdefault(m.group(1), set()).add(m.group(2))
        for m in re.finditer(r"^([a-zA-Z0-9_.]+)\s*\n([\s\S]*?);;", code, re.M):
            if "<-" in m.group(0):
                for im in re.finditer(r"<=\s*nrel_inclusion:\s*([a-zA-Z0-9_.]+)\s*;", m.group(0)):
                    parents.setdefault(m.group(1), set()).add(im.group(1))

    children: dict[str, set[str]] = {}
    for child, sups in parents.items():
        for sup in sups:
            children.setdefault(sup, set()).add(child)

    def ancestor_distances(node: str) -> dict[str, int]:
        dist = {node: 0}
        queue = [node]
        while queue:
            cur = queue.pop(0)
            for sup in parents.get(cur, set()):
                if sup not in dist:
                    dist[sup] = dist[cur] + 1
                    queue.append(sup)
        return dist

    def descendant_distances(root: str) -> dict[str, int]:
        dist = {root: 0}
        queue = [root]
        while queue:
            cur = queue.pop(0)
            for child in children.get(cur, set()):
                if child not in dist:
                    dist[child] = dist[cur] + 1
                    queue.append(child)
        return dist

    task_desc = descendant_distances("concept_task_type")
    max_task_depth = 0
    for cls in sorted(task_type_classes - {"concept_task_type_similarity_function"}):
        if cls not in task_desc:
            findings.append(
                Finding("concepts/capabilities.scs", 0, "taxonomy.task_type_unreachable", f"{cls} не достижим из concept_task_type по nrel_inclusion")
            )
        else:
            max_task_depth = max(max_task_depth, task_desc[cls] + 1)
    if max_task_depth < 4:
        findings.append(
            Finding("concepts/capabilities.scs", 0, "taxonomy.task_type_too_shallow", f"глубина таксономии concept_task_type = {max_task_depth}, требуется >= 4")
        )

    for group in ENTITY_GROUPS:
        if "concept_interaction_entity" not in ancestor_distances(group):
            findings.append(
                Finding("concepts/meta_model.scs", 0, "taxonomy.entity_group_detached", f"{group} не привязана к concept_interaction_entity")
            )

    for cls in sorted(parents):
        dist = ancestor_distances(cls)
        for sup in list(dist)[1:]:
            if sup in dist and cls in ancestor_distances(sup):
                findings.append(
                    Finding("<kb>", 0, "taxonomy.cycle", f"обнаружен цикл nrel_inclusion, проходящий через {cls} и {sup}")
                )
                break

    return findings


DISSERTATION_ANCHORS: list[tuple[str, str, str]] = [
    (r"k\(\\sigma\)\^\{-1\}|\\frac\{1\}\{\|\\chi\(\\sigma\)\|\}", "coalition_average", "средняя оценка коалиции"),
    (r"\\operatorname\{depth\}\(root\)=1", "wu_palmer_root", "depth(root)=1"),
    (r"\\max\(\|B\|,1\)", "coverage_max", "max(|B|,1)"),
    (r"w_I\\operatorname\{sim\}_I", "match_wi", "w_I·sim_I"),
    (r"w_O\\operatorname\{sim\}_O", "match_wo", "w_O·sim_O"),
    (r"\\operatorname\{qos\\_score\}", "match_qos", "qos_score"),
    (r"\\operatorname\{valid\}\(C,L_s\)=1", "assign_valid", "valid(C,L_s)=1"),
    (r"\\operatorname\{permit\}\(\\operatorname\{view\}\(C,s\),s,C\)=1", "assign_permit", "permit=1"),
    (r"\\operatorname\{available\}\(s,C\)=1", "assign_available", "available(s,C)=1"),
    (r"\\theta=0\{,\}70", "theta_default", "θ = 0,70"),
    (r"t_\{\\mathrm\{rel\}\},(?:\\,)?t_\{\\mathrm\{acc\}\},(?:\\,)?t_\{\\mathrm\{sec\}\}", "trust_vector", "4 компоненты доверия"),
]


def check_dissertation(part2_path: Path) -> list[Finding]:
    text = part2_path.read_text(encoding="utf-8")
    compact = re.sub(r"\s+", "", text)
    findings: list[Finding] = []
    for pattern, rule, desc in DISSERTATION_ANCHORS:
        if not re.search(pattern, compact):
            findings.append(
                Finding(
                    str(part2_path),
                    0,
                    f"dissertation.{rule}",
                    f"в главе 2 не найден канонический якорь: {desc}",
                )
            )
    return findings


SELF_TEST_CASES: list[tuple[str, str, str]] = [
    (
        "two_conjunct_assign",
        "rule_assignment_admissibility",
        "assignable(σ, s, C) = 1 ⟺ match(σ, s | C) ≥ θ ∧ valid(C, L_s) = 1.",
        "assignment_admissibility.missing",
    ),
    (
        "raw_sum_coalition",
        "rule_coalition_optimization",
        "χ* = arg max_{χ : T(q) ⇀ P(S) ∖ {∅}} Σ_{σ ∈ T(q)} Σ_{s ∈ χ(σ)} match(σ, s | C) "
        "при |χ(σ)| = k(σ), consistent(C, χ) = 1.",
        "coalition.raw_sum",
    ),
    (
        "stale_match_weights",
        "rule_compute_match_function",
        "match(σ, s | C) = w_T·sim_T(τ_σ, T_s) + w_In·sim_In(σ, In_s).",
        "match.stale_weights",
    ),
    (
        "functional_chi",
        "agent_task_allocator",
        "χ : T(q) → S, match(σ, s | C).",
        "coalition.functional_map",
    ),
    (
        "stale_smoothing_alpha",
        "rule_update_t_rel_on_outcome",
        "t_rel_new = (1−α)·t_rel_old + α·ν_rel, α=0.10.",
        "trust.stale_smoothing_coeff",
    ),
    (
        "stale_gamma_coeff",
        "rule_update_t_sec_on_incident",
        "Инцидент безопасности (ν_sec=0, γ=0.10) снижает t_sec.",
        "trust.stale_gamma_coeff",
    ),
    (
        "stale_alpha_mapping",
        "concept_process_allocation",
        "α : T × S → 0;1 на основе match(σ, s | C).",
        "mapping.stale_alpha_map",
    ),
    (
        "stale_trust_h",
        "rule_aggregate_results",
        "для каждого r_i вычислить вес w_i = trust(s_i, τ, h).",
        "trust.stale_h_notation",
    ),
]


def run_self_test(kb_dir: Path) -> int:
    base_findings, _ = check_kb(kb_dir)
    if base_findings:
        print("SELF-TEST FAILED: исходная KB уже содержит расхождения:", file=sys.stderr)
        for f in base_findings:
            print(f"  {f}", file=sys.stderr)
        return 1

    with tempfile.TemporaryDirectory() as tmp:
        tmp_kb = Path(tmp) / "kb"
        (tmp_kb / "rules").mkdir(parents=True)
        for idx, (case_name, _, formula, expected_rule) in enumerate(SELF_TEST_CASES):
            case_dir = tmp_kb / "rules" / f"case_{idx}.scs"
            case_dir.write_text(
                f"{case_name}\n=> nrel_main_idtf: [{formula}] (* <- lang_ru;; *);;\n",
                encoding="utf-8",
            )

        # Каждая порочная копия проверяется независимо, чтобы убедиться,
        # что конкретно её паттерн ловится своим правилом.
        for idx, (case_name, _, _, expected_rule) in enumerate(SELF_TEST_CASES):
            single_dir = tmp_kb / "single"
            single_dir.mkdir(exist_ok=True)
            src = (tmp_kb / "rules" / f"case_{idx}.scs").read_text(encoding="utf-8")
            (single_dir / "probe.scs").write_text(src, encoding="utf-8")
            # Подменяем iter_text_links только для probe-файла, сохраняя
            # минимальное число срабатываний семейств через полную KB.
            findings = check_text_against_rules(src)
            if not any(expected_rule in f.rule for f in findings):
                print(
                    f"SELF-TEST FAILED: кейс {case_name} не пойман правилом {expected_rule}",
                    file=sys.stderr,
                )
                return 1

    print(f"SELF-TEST OK: все {len(SELF_TEST_CASES)} регрессионных паттерна обнаружены.")
    return 0


def check_text_against_rules(raw_text: str) -> list[Finding]:
    findings: list[Finding] = []
    text = normalize_ws(raw_text)
    for pattern, rule, detail in FORBIDDEN_PATTERNS:
        if re.search(pattern, text):
            findings.append(Finding("<self-test>", 1, rule, detail))
    for family in FORMULA_FAMILIES:
        if family.detect.search(text):
            for pattern, desc in family.required:
                if not re.search(pattern, text):
                    findings.append(
                        Finding("<self-test>", 1, f"{family.name}.missing", desc)
                    )
    return findings


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--kb-dir", type=Path, default=DEFAULT_KB_DIR)
    parser.add_argument("--dissertation", type=Path, default=DEFAULT_DISS_PART2)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()

    if args.self_test:
        return run_self_test(args.kb_dir)

    if not args.kb_dir.is_dir():
        print(f"ERROR: каталог KB не найден: {args.kb_dir}", file=sys.stderr)
        return 2

    findings, link_count = check_kb(args.kb_dir)
    if args.dissertation.is_file():
        findings.extend(check_dissertation(args.dissertation))
        diss_status = f"сверено с {args.dissertation.name}"
    else:
        diss_status = f"part2.tex не найден ({args.dissertation}), сверка с главой пропущена"

    if findings:
        print(f"DRIFT DETECTED: {len(findings)} проблем (проверено {link_count} sc-ссылок):", file=sys.stderr)
        for f in findings:
            print(f"  {f}", file=sys.stderr)
        return 1

    print(f"OK: {link_count} текстовых sc-ссылок согласованы ({diss_status}).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
