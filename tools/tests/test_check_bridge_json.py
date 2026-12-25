"""check_bridge_json.py 的回归测试。

用法（在仓库根目录）：
    python tools/tests/test_check_bridge_json.py
    python -m unittest discover -s tools/tests -v

覆盖 PR #12 评审提出的两类回归：
  1. 理论指标缺失时不得输出"通过校验"（含把 V-003 的 caseId 改成 V-001 的场景）；
  2. 结构类型与参考值不符时必须报错并返回非零退出码。
"""

import contextlib
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
ROOT = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)

import check_bridge_json as chk  # noqa: E402

MODELS = os.path.join(ROOT, "models")
SCRIPT = os.path.join(TOOLS, "check_bridge_json.py")

V_001 = os.path.join(MODELS, "V-001_simply_supported_udl.bridge.json")
V_003 = os.path.join(MODELS, "V-003_cantilever_tip.bridge.json")

V_001_COMPLETE = {
    "w_mid_mm": -16.075103,
    "M_mid_kNm": 250.0,
    "R_kN": [100.0, 100.0],
    "sigma_max_MPa": 13.888889,
}


def load(path):
    with open(path, "r", encoding="utf-8") as fh:
        return json.load(fh)


def run_check(path, show_theory=True):
    """调用 check_file 并返回 (是否通过, 输出文本)。"""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        ok = chk.check_file(path, show_theory)
    return ok, buf.getvalue()


class CompareReferenceTest(unittest.TestCase):
    def test_complete_values_pass(self):
        rows, errors = chk.compare_reference("V-001", V_001_COMPLETE, "simply_supported")
        self.assertEqual(errors, [])
        self.assertTrue(rows)
        self.assertTrue(all(rel <= 1e-4 for _k, _r, _a, rel in rows))

    def test_missing_indicator_is_error(self):
        values = dict(V_001_COMPLETE)
        values.pop("M_mid_kNm")
        _rows, errors = chk.compare_reference("V-001", values, "simply_supported")
        self.assertIn("缺少必需指标：M_mid_kNm", errors)

    def test_only_sigma_max_is_error(self):
        """评审现场：只剩最大应力时以前会静默通过。"""
        _rows, errors = chk.compare_reference("V-001", {"sigma_max_MPa": 13.888889},
                                              "simply_supported")
        self.assertEqual(len(errors), 3)  # w_mid / M_mid / R_kN 三项缺失
        self.assertTrue(any("缺少必需指标：w_mid_mm" in e for e in errors))

    def test_dimension_mismatch_is_error(self):
        values = dict(V_001_COMPLETE)
        values["R_kN"] = [100.0]
        _rows, errors = chk.compare_reference("V-001", values, "simply_supported")
        self.assertTrue(any("指标维度不匹配：R_kN" in e for e in errors))

    def test_kind_mismatch_is_error(self):
        _rows, errors = chk.compare_reference("V-001", V_001_COMPLETE, "cantilever")
        self.assertTrue(any("结构类型不匹配" in e for e in errors))

    def test_unknown_case_id_has_no_reference(self):
        rows, errors = chk.compare_reference("V-005", V_001_COMPLETE, "simply_supported")
        self.assertEqual((rows, errors), ([], []))


class CheckFileTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="bridge-check-")
        self.addCleanup(shutil.rmtree, self.tmp, True)

    def write_doc(self, doc, name="case.bridge.json"):
        path = os.path.join(self.tmp, name)
        with open(path, "w", encoding="utf-8") as fh:
            json.dump(doc, fh, ensure_ascii=False)
        return path

    def test_repo_samples_all_expected(self):
        """仓库内 10 个样例（5 合法 + 5 非法）全部符合预期。"""
        files = []
        for root, _dirs, names in os.walk(MODELS):
            for n in sorted(names):
                if n.endswith(".json"):
                    files.append(os.path.join(root, n))
        self.assertEqual(len(files), 10)
        for f in files:
            ok, _out = run_check(f)
            self.assertTrue(ok, os.path.basename(f))

    def test_cantilever_marked_as_v001_fails(self):
        """评审场景：把 V-003 的 caseId 改成 V-001，必须判失败并说明原因。"""
        doc = load(V_003)
        doc["meta"]["caseId"] = "V-001"
        path = self.write_doc(doc)
        ok, out = run_check(path)
        self.assertFalse(ok)
        self.assertIn("结构类型不匹配", out)
        self.assertIn("缺少必需指标", out)
        self.assertIn("结论：未通过", out)
        self.assertNotIn("通过校验（含闭式解核对）", out)

    def test_cantilever_marked_as_v001_exit_code(self):
        """命令行模式必须返回非零退出码。"""
        doc = load(V_003)
        doc["meta"]["caseId"] = "V-001"
        path = self.write_doc(doc)
        proc = subprocess.run([sys.executable, SCRIPT, path, "--theory"],
                              capture_output=True, text=True, encoding="utf-8")
        self.assertNotEqual(proc.returncode, 0, proc.stdout)
        self.assertIn("未通过", proc.stdout)

    def test_wrong_numeric_value_fails(self):
        """参考值不变、数值被改坏 → 判失败（保留数值误差核对）。"""
        doc = load(V_001)
        doc["section"]["h_m"] = 0.5   # 截面变小 → 挠度/应力偏离参考值
        path = self.write_doc(doc)
        ok, out = run_check(path)
        self.assertFalse(ok)
        self.assertIn("偏差过大", out)


if __name__ == "__main__":
    unittest.main(verbosity=2)
