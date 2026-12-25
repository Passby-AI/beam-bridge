#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""模型文件（.bridge.json）校验与算例数据核对脚本。

职责：model（成员 3，胡敏乐）。参数与工况设置的前处理校验，外加工程算例的
数据级核对（闭式解对照），用于：

1. 在 BridgeModelIO 实现之前先把 JSON 字段、单位、取值边界固定下来；
2. 提交前自检 models/ 下的算例文件，避免把坏文件带进测试；
3. 作为测试用例 T-002（JSON 往返/导入）、T-010~T-012（边界值）的输入侧证据。

重要边界：本脚本只校验**模型数据**并计算**闭式解参考值**，不替代 BeamBridge
软件（BridgeCore / BeamSolver）的求解与实测，输出不能写成"软件实测结果"。

用法：
    python tools/check_bridge_json.py                 # 校验 models/ 全部文件
    python tools/check_bridge_json.py models/V-001*.json
    python tools/check_bridge_json.py models --theory  # 附闭式解核对表

退出码：0 全部符合预期；1 存在不符合预期的文件；2 参数/路径错误。
"""

import json
import math
import os
import re
import sys

SCHEMA_ID = "BeamBridge/1.0"
DEFAULT_G = 9.81

# ---------------------------------------------------------------------------
# 输出编码：Windows 控制台默认 GBK，直接 print 中文会抛 UnicodeEncodeError
# ---------------------------------------------------------------------------
try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
except Exception:  # pragma: no cover - 仅老版本 Python / 重定向场景
    pass


# ---------------------------------------------------------------------------
# 1. 校验：规则 → 错误码，与《软件需求与设计说明书》5.2 错误码表一一对应
# ---------------------------------------------------------------------------
class Problem(object):
    def __init__(self, code, field, message):
        self.code = code
        self.field = field
        self.message = message

    def __str__(self):
        return "%s @ %s：%s" % (self.code, self.field or "-", self.message)


def _is_num(v):
    return isinstance(v, (int, float)) and not isinstance(v, bool) and math.isfinite(v)


def _get(obj, key):
    return obj.get(key) if isinstance(obj, dict) else None


def validate(doc):
    """返回 (problems, warnings)。problems 非空表示文件应被拒绝。"""
    problems = []
    warnings = []

    def bad(code, field, message):
        problems.append(Problem(code, field, message))

    # ---- 文件级：schema 版本（E006）----
    schema = _get(doc, "schema")
    if schema is None:
        bad("E006", "schema", "缺少 schema 字段，无法确认文件格式")
    elif schema != SCHEMA_ID:
        bad("E006", "schema", "schema 版本为 %r，首版仅接受 %r" % (schema, SCHEMA_ID))
    if problems:
        return problems, warnings  # 版本不明时不再往下判，避免误报

    # ---- 跨径（E001 缺项 / E002 非法）----
    spans = _get(doc, "spans_m")
    if not isinstance(spans, list) or not spans:
        bad("E001", "spans_m", "缺少跨径或跨径列表为空")
    else:
        for i, s in enumerate(spans):
            if not _is_num(s) or s <= 0:
                bad("E002", "spans_m[%d]" % i, "跨径必须为有限正数，当前 %r" % (s,))
    if problems:
        return problems, warnings
    L = float(sum(spans))

    # ---- 网格密度（E001 / E002）----
    nepm = _get(doc, "n_elem_per_m")
    if nepm is None:
        bad("E001", "n_elem_per_m", "缺少每米目标单元数")
    elif not _is_num(nepm) or nepm <= 0 or nepm > 1e6:
        bad("E002", "n_elem_per_m", "每米单元数必须为 (0, 1e6] 内的有限数，当前 %r" % (nepm,))

    # ---- 支座（E001 缺项 / E002 类型非法 / E003 位置越界 / E004 约束不足）----
    supports = _get(doc, "supports")
    if not isinstance(supports, list) or not supports:
        bad("E001", "supports", "至少需要一个支座定义")
        supports = []
    else:
        n_fixed = 0
        for i, sup in enumerate(supports):
            x = _get(sup, "x_m")
            t = _get(sup, "type")
            if not _is_num(x):
                bad("E003", "supports[%d].x_m" % i, "支座位置必须为有限数，当前 %r" % (x,))
            elif x < -1e-9 or x > L + 1e-9:
                bad("E003", "supports[%d].x_m" % i, "支座位置 %.3f m 超出 [0, %.3f] m" % (x, L))
            if t not in ("Roller", "Fixed"):
                bad("E002", "supports[%d].type" % i, "支座类型必须是 Roller 或 Fixed，当前 %r" % (t,))
            elif t == "Fixed":
                n_fixed += 1
        if not problems and len(supports) < 2 and n_fixed == 0:
            bad("E004", "supports",
                "仅 1 个 Roller 支座且无固定端，竖向刚体位移未约束（机构），"
                "刚度矩阵将奇异")
        if not problems:
            xs = sorted(round(float(_get(s, "x_m")), 9) for s in supports)
            if len(set(xs)) != len(xs):
                bad("E002", "supports", "同一位置存在重复支座定义")

    # ---- 材料（E001 / E002）----
    mat = _get(doc, "material")
    if not isinstance(mat, dict):
        bad("E001", "material", "缺少 material 对象")
        mat = {}
    else:
        E = _get(mat, "E_GPa")
        if E is None:
            bad("E001", "material.E_GPa", "缺少弹性模量")
        elif not _is_num(E) or E <= 0:
            bad("E002", "material.E_GPa", "弹性模量必须为有限正数，当前 %r（GPa）" % (E,))
        rho = _get(mat, "rho_kg_m3")
        if rho is None:
            warnings.append("material.rho_kg_m3 缺省，按 0 处理；selfWeight=true 的工况将无自重贡献")
        elif not _is_num(rho) or rho < 0:
            bad("E002", "material.rho_kg_m3", "密度必须为有限非负数，当前 %r（kg/m³）" % (rho,))
        allow = _get(mat, "allowStress_MPa")
        if allow is not None and (not _is_num(allow) or allow < 0):
            bad("E002", "material.allowStress_MPa",
                "容许应力必须为有限非负数或留空，当前 %r（MPa）" % (allow,))

    # ---- 截面（E001 / E002）----
    sec = _get(doc, "section")
    if not isinstance(sec, dict):
        bad("E001", "section", "缺少 section 对象，无法计算 A、I、W")
        sec = {}
    else:
        stype = _get(sec, "type")
        if stype == "Rect":
            for key in ("b_m", "h_m"):
                v = _get(sec, key)
                if v is None:
                    bad("E001", "section.%s" % key, "缺少矩形截面尺寸")
                elif not _is_num(v) or v <= 0:
                    bad("E002", "section.%s" % key, "截面尺寸必须为有限正数，当前 %r（m）" % (v,))
        elif stype == "Custom":
            for key in ("A_m2", "I_m4", "c_m"):
                v = _get(sec, key)
                if v is None:
                    bad("E001", "section.%s" % key, "自定义截面缺少 %s" % key)
                elif not _is_num(v) or v <= 0:
                    bad("E002", "section.%s" % key, "自定义截面参数必须为有限正数，当前 %r" % (v,))
        else:
            bad("E002", "section.type", "截面类型必须是 Rect 或 Custom，当前 %r（工字形请用 Custom 填 A/I/c）" % (stype,))

    # ---- 其它可选标量（E002）----
    g = doc.get("g_m_s2", DEFAULT_G)
    if not _is_num(g) or g <= 0:
        bad("E002", "g_m_s2", "重力加速度必须为有限正数，当前 %r" % (g,))
    ratio = doc.get("allowDeflectionRatio", 0.0)
    if not _is_num(ratio) or ratio < 0:
        bad("E002", "allowDeflectionRatio", "挠度限值分母必须为有限非负数（0 表示未设限值），当前 %r" % (ratio,))

    # ---- 基本工况（E001 / E002 / E003）----
    basic = _get(doc, "basicCases")
    if not isinstance(basic, list) or not basic:
        bad("E001", "basicCases", "至少需要一个基本工况")
        basic = []
    names = []
    for i, case in enumerate(basic):
        f = "basicCases[%d]" % i
        if not isinstance(case, dict):
            bad("E001", f, "工况必须是对象")
            continue
        name = case.get("name")
        if not isinstance(name, str) or not name.strip():
            bad("E001", f + ".name", "工况名不能为空")
        elif name in names:
            bad("E002", f + ".name", "工况名 %r 重复，必须唯一" % (name,))
        else:
            names.append(name)
        for j, pt in enumerate(case.get("point") or []):
            fx = "%s.point[%d]" % (f, j)
            x, P = _get(pt, "x_m"), _get(pt, "P_kN")
            if not _is_num(x):
                bad("E003", fx + ".x_m", "集中力位置必须为有限数，当前 %r" % (x,))
            elif x < -1e-9 or x > L + 1e-9:
                bad("E003", fx + ".x_m", "集中力位置 %.3f m 超出 [0, %.3f] m" % (x, L))
            if not _is_num(P):
                bad("E003", fx + ".P_kN", "集中力必须为有限数，当前 %r（kN）" % (P,))
        for j, udl in enumerate(case.get("udl") or []):
            fx = "%s.udl[%d]" % (f, j)
            x1, x2, q = _get(udl, "x1_m"), _get(udl, "x2_m"), _get(udl, "q_kN_per_m")
            if not (_is_num(x1) and _is_num(x2)):
                bad("E003", fx, "均布荷载区间端点必须为有限数，当前 x1=%r x2=%r" % (x1, x2))
                continue
            if x1 < -1e-9 or x2 > L + 1e-9:
                bad("E003", fx, "均布荷载区间 [%.3f, %.3f] 超出 [0, %.3f] m" % (x1, x2, L))
            if not (x1 < x2):
                bad("E003", fx, "均布荷载要求 x1 < x2，当前 x1=%.3f x2=%.3f" % (x1, x2))
            if not _is_num(q):
                bad("E003", fx + ".q_kN_per_m", "均布荷载集度必须为有限数，当前 %r（kN/m）" % (q,))
        if case.get("selfWeight") is True:
            rho = _get(mat, "rho_kg_m3") or 0.0
            if _is_num(rho) and rho == 0:
                warnings.append("工况 %r 开启自重但 rho=0，自重贡献为 0（需求 3.2 要求提示）"
                                % (case.get("name"),))

    # ---- 组合工况（E003）----
    combine = _get(doc, "combineCases") or []
    comb_names = []
    for i, case in enumerate(combine):
        f = "combineCases[%d]" % i
        if not isinstance(case, dict):
            bad("E003", f, "组合工况必须是对象")
            continue
        name = case.get("name")
        if not isinstance(name, str) or not name.strip():
            bad("E003", f + ".name", "组合工况名不能为空")
        elif name in names or name in comb_names:
            bad("E003", f + ".name", "工况名 %r 与已有工况重名" % (name,))
        else:
            comb_names.append(name)
        factors = case.get("factors")
        if not isinstance(factors, list) or not factors:
            bad("E003", f + ".factors", "组合工况至少需要一个系数项")
            continue
        for j, fa in enumerate(factors):
            fx = "%s.factors[%d]" % (f, j)
            ref, val = _get(fa, "caseName"), _get(fa, "factor")
            if ref not in names:
                bad("E003", fx + ".caseName",
                    "引用的工况 %r 不存在或不是基本工况（首版禁止嵌套组合）" % (ref,))
            if not _is_num(val):
                bad("E003", fx + ".factor", "组合系数必须为有限数，当前 %r" % (val,))

    return problems, warnings


# ---------------------------------------------------------------------------
# 2. 派生量与摘要（A、I、W、EI、自重集度、网格规模、各工况总荷载）
# ---------------------------------------------------------------------------
def section_props(doc):
    sec = doc.get("section") or {}
    if sec.get("type") == "Rect":
        b, h = float(sec["b_m"]), float(sec["h_m"])
        A = b * h
        I = b * h ** 3 / 12.0
        c = h / 2.0
        W = I / c
        src = "矩形 b=%.3f m × h=%.3f m" % (b, h)
    else:
        A = float(sec["A_m2"])
        I = float(sec["I_m4"])
        c = float(sec["c_m"])
        W = I / c
        src = "自定义 A=%.6g m², I=%.6g m⁴, c=%.3f m" % (A, I, c)
    E = float(doc["material"]["E_GPa"]) * 1e9
    return {"A": A, "I": I, "W": W, "c": c, "EI": E * I, "E": E, "src": src}


def build_mesh(doc):
    """复刻 bridge-core/src/solver/BridgeModel.cpp 的节点生成规则（仅用于规模估算）。"""
    spans = [float(s) for s in doc["spans_m"]]
    L = sum(spans)
    target = 1.0 / float(doc["n_elem_per_m"])
    xs, acc = [], 0.0
    for s in spans:
        acc += s
        xs.append(acc)
    start = 0.0
    for s in spans:
        nseg = max(1, int(math.ceil(s / target - 1e-12)))
        for i in range(1, nseg):
            xs.append(start + s * i / nseg)
        start += s
    must = []
    for sup in doc.get("supports") or []:
        must.append(min(L, max(0.0, float(sup["x_m"]))))
    for case in doc.get("basicCases") or []:
        for pt in case.get("point") or []:
            must.append(min(L, max(0.0, float(pt["x_m"]))))
        for u in case.get("udl") or []:
            must.append(min(L, max(0.0, float(u["x1_m"]))))
            must.append(min(L, max(0.0, float(u["x2_m"]))))
    xs.extend(must)
    xs.sort()
    uniq = []
    for v in xs:
        if not uniq or abs(v - uniq[-1]) > 1e-7:
            uniq.append(v)
    if uniq:
        uniq[0], uniq[-1] = 0.0, L
    return {"L": L, "nodes": len(uniq), "elems": max(0, len(uniq) - 1),
            "spacing": (uniq[1] - uniq[0]) if len(uniq) > 1 else 0.0}


def case_loads(doc, case, props):
    """把一个基本工况展开成等价荷载列表：('P', x, kN) / ('q', x1, x2, kN/m)。"""
    out = []
    for pt in case.get("point") or []:
        out.append(("P", float(pt["x_m"]), float(pt["P_kN"])))
    for u in case.get("udl") or []:
        out.append(("q", float(u["x1_m"]), float(u["x2_m"]), float(u["q_kN_per_m"])))
    if case.get("selfWeight"):
        rho = float((doc.get("material") or {}).get("rho_kg_m3") or 0.0)
        g = float(doc.get("g_m_s2", DEFAULT_G))
        q_self_kN_per_m = rho * props["A"] * g / 1e3
        L = sum(float(s) for s in doc["spans_m"])
        out.append(("q", 0.0, L, q_self_kN_per_m))
    return out


def total_load(loads):
    s = 0.0
    for item in loads:
        if item[0] == "P":
            s += item[2]
        else:
            s += item[3] * (item[2] - item[1])
    return s


# ---------------------------------------------------------------------------
# 3. 闭式解核对（只覆盖首版四个标准算例的结构形式）
# ---------------------------------------------------------------------------
REFERENCE = {
    "V-001": {"kind": "simply_supported",
              "structure": "简支梁 L=10 m，全跨均布 20 kN/m",
              "w_mid_mm": -16.075103, "M_mid_kNm": 250.0,
              "R_kN": [100.0, 100.0], "sigma_max_MPa": 13.888889},
    "V-002": {"kind": "simply_supported",
              "structure": "简支梁 L=10 m，跨中集中 100 kN",
              "w_mid_mm": -12.860082, "M_mid_kNm": 250.0,
              "R_kN": [50.0, 50.0], "sigma_max_MPa": 13.888889},
    "V-003": {"kind": "cantilever",
              "structure": "悬臂梁 L=5 m，自由端集中 50 kN",
              "w_tip_mm": -12.860082, "M_root_kNm": -250.0,
              "R_vert_kN": 50.0, "R_moment_kNm": 250.0},
    "V-004": {"kind": "two_span_continuous",
              "structure": "两跨连续 2×10 m，全跨均布 20 kN/m",
              "M_B_kNm": -250.0, "R_kN": [75.0, 250.0, 75.0],
              "w_max_mm": -6.686570},
}


def detect_structure(doc):
    spans = [float(s) for s in doc["spans_m"]]
    L = sum(spans)
    sups = sorted((float(s["x_m"]), s["type"]) for s in doc["supports"])
    if len(spans) == 1:
        xs = [round(x, 6) for x, _ in sups]
        types = [t for _, t in sups]
        if xs == [0.0, round(L, 6)] and types == ["Roller", "Roller"]:
            return "simply_supported"
        if xs == [0.0] and types == ["Fixed"]:
            return "cantilever"
        return "unsupported"
    if len(spans) == 2 and abs(spans[0] - spans[1]) < 1e-9:
        xs = [round(x, 6) for x, _ in sups]
        if xs == [0.0, round(spans[0], 6), round(L, 6)] and all(t == "Roller" for _, t in sups):
            return "two_span_continuous"
    return "unsupported"


def ss_w(x, L, EI, loads):
    """简支梁任意截面挠度（向下为负，m）。仅支持全跨均布与集中力。"""
    w = 0.0
    for item in loads:
        if item[0] == "q":
            q = item[3] * 1e3
            w += -q * x * (L ** 3 - 2 * L * x ** 2 + x ** 3) / (24.0 * EI)
        else:
            a, P = item[1], item[2] * 1e3
            b = L - a
            if x <= a:
                w += -P * b * x * (L ** 2 - b ** 2 - x ** 2) / (6.0 * L * EI)
            else:
                w += -P * a * (L - x) * (L ** 2 - a ** 2 - (L - x) ** 2) / (6.0 * L * EI)
    return w


def ss_M(x, L, loads):
    M = 0.0
    for item in loads:
        if item[0] == "q":
            q = item[3]
            M += q * x * (L - x) / 2.0
        else:
            a, P = item[1], item[2]
            b = L - a
            M += P * b * x / L if x <= a else P * a * (L - x) / L
    return M


def ss_R(L, loads):
    R = [0.0, 0.0]
    for item in loads:
        if item[0] == "q":
            q = item[3]
            R[0] += q * L / 2.0
        else:
            a, P = item[1], item[2]
            b = L - a
            R[0] += P * b / L
    R[1] = total_load(loads) - R[0]
    return R


def cantilever_values(L, EI, loads):
    """悬臂梁固定端（x=0）与自由端结果；仅支持全跨均布与集中力。

    符号：M_root 为根部内力弯矩（负弯矩，上缘受拉）；R_moment 为固定端支反力偶
    （逆时针为正 = -M_root）；w_tip 自由端挠度（向上为正）。
    """
    M_root = 0.0
    w_tip = 0.0
    R_vert = total_load(loads)
    M_r = 0.0
    for item in loads:
        if item[0] == "q":
            q = item[3]                        # kN/m
            M_root += -q * L ** 2 / 2.0        # kN·m
            M_r += q * L ** 2 / 2.0
            w_tip += -q * 1e3 * L ** 4 / (8.0 * EI)   # m
        else:
            a, P = item[1], item[2]            # m, kN
            M_root += -P * a
            M_r += P * a
            w_tip += -P * 1e3 * a ** 2 * (3.0 * L - a) / (6.0 * EI)
    return {"M_root": M_root, "w_tip": w_tip, "R_vert": R_vert, "R_moment": M_r}


def two_span_values(L1, EI, loads):
    """两跨等跨连续梁、全跨均布：中支点弯矩、反力、跨内最大挠度。"""
    L = L1
    q_total = 0.0
    for item in loads:
        assert item[0] == "q", "两跨闭式解仅实现全跨均布"
        assert abs(item[1]) < 1e-9 and abs(item[2] - 2 * L) < 1e-9, "两跨闭式解要求全跨均布"
        q_total += item[3]
    q = q_total
    M_B = -q * L ** 2 / 8.0
    R = [3 * q * L / 8.0, 5 * q * L / 4.0, 3 * q * L / 8.0]
    # 第一跨：EI w'' = M(x) = R_A x - q x^2 / 2
    RA = R[0]
    C1 = q * L ** 3 / 24.0 - RA * L ** 2 / 6.0
    best = (0.0, 0.0)
    n = 4000
    for i in range(n + 1):
        x = L * i / n
        # 分子单位 kN·m³，EI/1e3 为 kN·m²，故 w 单位为 m
        w = (RA * x ** 3 / 6.0 - q * x ** 4 / 24.0 + C1 * x) / (EI / 1e3)
        if w < best[1]:
            best = (x, w)
    return {"M_B": M_B, "R": R, "w_max": best[1] * 1e3, "x_at_max": best[0]}


def theory_for_document(doc, props):
    """返回 {工况名: 指标字典}；无闭式解的结构返回 None。"""
    kind = detect_structure(doc)
    if kind == "unsupported":
        return kind, None
    L = sum(float(s) for s in doc["spans_m"])
    EI = props["EI"]                     # N·m²
    W = props["W"]                       # m³
    basic = {c["name"]: c for c in doc.get("basicCases") or []}
    out = {}

    def eval_case(loads):
        if kind == "simply_supported":
            w_mid = ss_w(L / 2.0, L, EI, loads)
            M_mid = ss_M(L / 2.0, L, loads)
            R = ss_R(L, loads)
            xs = [L * i / 2000.0 for i in range(2001)]
            Mmax = max(abs(ss_M(x, L, loads)) for x in xs)
            return {"w_mid_mm": w_mid * 1e3, "M_mid_kNm": M_mid,
                    "R_kN": R, "sigma_max_MPa": Mmax * 1e3 / W / 1e6}
        if kind == "cantilever":
            v = cantilever_values(L, EI, loads)
            return {"w_tip_mm": v["w_tip"] * 1e3, "M_root_kNm": v["M_root"],
                    "R_vert_kN": v["R_vert"], "R_moment_kNm": v["R_moment"],
                    "sigma_max_MPa": abs(v["M_root"]) * 1e3 / W / 1e6}
        v = two_span_values(float(doc["spans_m"][0]), EI, loads)
        return {"M_B_kNm": v["M_B"], "R_kN": v["R"], "w_max_mm": v["w_max"],
                "x_at_max_m": v["x_at_max"],
                "sigma_max_MPa": abs(v["M_B"]) * 1e3 / W / 1e6}

    for name, case in basic.items():
        out[name] = eval_case(case_loads(doc, case, props))
    for comb in doc.get("combineCases") or []:
        if kind == "two_span_continuous":
            out[comb["name"]] = None   # 组合叠加不在两跨闭式解范围，见说明
            continue
        agg = {}
        for fa in comb["factors"]:
            sub = out.get(fa["caseName"])
            if not sub:
                continue
            for k, v in sub.items():
                if isinstance(v, list):
                    agg.setdefault(k, [0.0] * len(v))
                    for i, vi in enumerate(v):
                        agg[k][i] += fa["factor"] * vi
                else:
                    agg[k] = agg.get(k, 0.0) + fa["factor"] * v
        out[comb["name"]] = agg
    return kind, out


def compare_reference(case_id, values, kind=None):
    """与发布参考值逐项比对。

    返回 (rows, errors)：
      rows   —— [(指标, 参考值, 计算值, 相对误差)]，供逐项打印；
      errors —— 无法比对的原因（结构类型不符、缺必需指标、指标维度不符），
                非空即表示核对未完成，调用方必须判失败。
    """
    ref = REFERENCE.get(case_id)
    if not ref:
        return [], []
    errors = []
    want = ref.get("kind")
    if kind is not None and want and kind != want:
        errors.append("结构类型不匹配：文件为 %s，参考值 %s 对应 %s（%s）"
                      % (kind, case_id, want, ref.get("structure", "")))
    if not values:
        errors.append("没有可核对的闭式解指标（工况为空或结构形式不受支持）")
        return [], errors
    rows = []
    for key, rv in ref.items():
        if key in ("structure", "kind"):
            continue
        av = values.get(key)
        if av is None:
            errors.append("缺少必需指标：%s" % key)
            continue
        if isinstance(rv, list):
            if not isinstance(av, list) or len(av) != len(rv):
                errors.append("指标维度不匹配：%s（参考 %d 项，计算 %s 项）"
                              % (key, len(rv), len(av) if isinstance(av, list) else "非列表"))
                continue
            for i, r in enumerate(rv):
                a = av[i]
                rel = abs(a - r) / abs(r) if r else abs(a - r)
                rows.append((key + "[%d]" % i, r, a, rel))
        else:
            rel = abs(av - rv) / abs(rv) if rv else abs(av - rv)
            rows.append((key, rv, av, rel))
    return rows, errors


# ---------------------------------------------------------------------------
# 4. 主流程
# ---------------------------------------------------------------------------
def check_file(path, show_theory):
    print("=" * 78)
    print("文件：%s" % os.path.relpath(path))
    try:
        with open(path, "r", encoding="utf-8") as fh:
            doc = json.load(fh)
    except FileNotFoundError:
        print("  [E006] 文件不存在")
        return False
    except json.JSONDecodeError as exc:
        print("  [E006] JSON 语法错误：第 %d 行第 %d 列 %s" % (exc.lineno, exc.colno, exc.msg))
        return False
    except UnicodeDecodeError:
        print("  [E006] 文件不是 UTF-8 编码")
        return False

    problems, warnings = validate(doc)
    meta = doc.get("meta") or {}
    case_id = meta.get("caseId") or "-"
    expected = None
    m = re.match(r"^BAD-(E\d{3})$", str(case_id))
    if m:
        expected = m.group(1)
    print("  算例：%s  %s" % (case_id, meta.get("title") or ""))

    for w in warnings:
        print("  [提示] %s" % w)

    if problems:
        for p in problems:
            print("  [拒绝] %s" % p)
        ok = (expected is not None and problems[0].code == expected)
        if expected:
            print("  预期错误码 %s，实际 %s → %s"
                  % (expected, problems[0].code, "符合" if ok else "不符合"))
        return ok

    if expected:
        print("  预期错误码 %s，但文件通过校验 → 不符合（非法样例未被拦截）" % expected)
        return False

    props = section_props(doc)
    mesh = build_mesh(doc)
    print("  截面：%s" % props["src"])
    print("  A=%.6g m²  I=%.6g m⁴  W=%.6g m³  EI=%.6g N·m²"
          % (props["A"], props["I"], props["W"], props["EI"]))
    print("  总长 L=%.3f m  估算网格：%d 节点 / %d 单元，首段间距 %.4f m"
          % (mesh["L"], mesh["nodes"], mesh["elems"], mesh["spacing"]))
    rho = (doc.get("material") or {}).get("rho_kg_m3") or 0.0
    q_self = rho * props["A"] * float(doc.get("g_m_s2", DEFAULT_G)) / 1e3
    print("  自重集度 ρAg=%.4f kN/m（仅 selfWeight=true 的工况计入一次）" % q_self)

    for case in doc.get("basicCases") or []:
        loads = case_loads(doc, case, props)
        tags = ["%s@%.3f m=%.3f kN" % (i[1], i[1], i[2]) if i[0] == "P"
                else "[%.3f, %.3f] q=%.4f kN/m" % (i[1], i[2], i[3]) for i in loads]
        print("  基本工况 %-4s 总向下荷载 %8.3f kN   荷载：%s"
              % (case["name"], total_load(loads), "；".join(tags) if tags else "（空工况）"))
    for comb in doc.get("combineCases") or []:
        expr = " + ".join("%g×%s" % (fa["factor"], fa["caseName"]) for fa in comb["factors"])
        print("  组合工况 %-4s = %s" % (comb["name"], expr))

    ok = True
    theory_state = "not_requested"   # 结论文案必须与核对状态绑定，不能一律打印"通过"
    if show_theory:
        kind, values = theory_for_document(doc, props)
        if kind == "unsupported":
            print("  闭式解核对：结构形式 %s 无内置闭式解，跳过" % kind)
            theory_state = "unsupported"
        else:
            print("  闭式解核对（结构形式：%s；参考值来自解析解，不是软件实测）：" % kind)
            for name, vals in (values or {}).items():
                if not vals:
                    print("    %s：组合/两跨组合超出内置闭式解范围，未核对" % name)
                    continue
                parts = []
                for k, v in vals.items():
                    if isinstance(v, list):
                        parts.append("%s=%s" % (k, "/".join("%.6g" % x for x in v)))
                    else:
                        parts.append("%s=%.6g" % (k, v))
                print("    工况 %s：%s" % (name, "；".join(parts)))
            first_case = ((doc.get("basicCases") or [{}])[0] or {}).get("name")
            rows, errors = compare_reference(case_id, (values or {}).get(first_case), kind)
            bad_keys = []
            if rows:
                print("    与发布参考值对比：")
                for key, ref, act, rel in rows:
                    flag = "OK" if (rel <= 1e-4 or (ref == 0 and abs(act) < 1e-6)) else "偏差过大"
                    print("      %-16s 参考 %12.6f  计算 %12.6f  相对误差 %.2e  %s"
                          % (key, ref, act, rel, flag))
                    if flag != "OK":
                        bad_keys.append(key)
            if errors:
                print("    参考值核对未通过：")
                for err in errors:
                    print("      - %s" % err)
                ok = False
                theory_state = "incomplete"
            elif bad_keys:
                ok = False
                theory_state = "mismatch"
                print("    偏差过大项：%s" % "、".join(bad_keys))
            elif rows:
                theory_state = "ok"
            else:
                print("    无发布参考值，未核对")
                theory_state = "no_reference"

    if theory_state == "mismatch":
        print("  结论：未通过（模型数据符合规则，但闭式解核对存在偏差）")
    elif theory_state == "incomplete":
        print("  结论：未通过（参考值核对缺项或结构类型不符，见上方原因）")
    elif theory_state == "ok":
        print("  结论：通过校验（含闭式解核对）")
    elif theory_state == "unsupported":
        print("  结论：模型数据通过规则校验；闭式解未核对（该结构形式无内置闭式解），不得当作理论值已验证")
    elif theory_state == "no_reference":
        print("  结论：模型数据通过规则校验；闭式解未核对（无发布参考值），不得当作理论值已验证")
    else:
        print("  结论：通过校验（仅规则校验，未做闭式解核对）")
    return ok


def main(argv):
    targets, show_theory = [], False
    for a in argv[1:]:
        if a in ("--theory", "-t"):
            show_theory = True
        elif a in ("--help", "-h"):
            print(__doc__)
            return 0
        else:
            targets.append(a)
    if not targets:
        here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        targets = [os.path.join(here, "models")]
    files = []
    for t in targets:
        if os.path.isdir(t):
            for root, _dirs, names in os.walk(t):
                for n in sorted(names):
                    if n.endswith(".json"):
                        files.append(os.path.join(root, n))
        elif os.path.isfile(t):
            files.append(t)
        else:
            print("路径不存在：%s" % t)
            return 2
    if not files:
        print("未找到 .json 文件")
        return 2

    all_ok = True
    for f in sorted(files):
        all_ok = check_file(f, show_theory) and all_ok
    print("=" * 78)
    print("汇总：%d 个文件，%s" % (len(files), "全部符合预期" if all_ok else "存在不符合预期的文件"))
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
