const testCases = [
  {
    id: "TC-01",
    category: "VE1-VE4",
    desc: "默认简支梁跨中集中荷载（L=10, EI=200000, P=100, a=5）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: 100, loadPos: 5 },
    expectValid: true,
    expectErrorIncludes: []
  },
  {
    id: "TC-02",
    category: "VE4 边界",
    desc: "荷载作用在左端支座/固定端（a=0）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: 100, loadPos: 0 },
    expectValid: true,
    expectErrorIncludes: []
  },
  {
    id: "TC-03",
    category: "VE4 边界",
    desc: "荷载作用在右端（a=L=10）",
    input: { beamType: "cantilever", spanLength: 10, eiValue: 200000, loadValue: 100, loadPos: 10 },
    expectValid: true,
    expectErrorIncludes: []
  },
  {
    id: "TC-04",
    category: "VE3",
    desc: "负向集中荷载（P=-50，向上荷载）",
    input: { beamType: "simply_supported", spanLength: 12, eiValue: 150000, loadValue: -50, loadPos: 4 },
    expectValid: true,
    expectErrorIncludes: []
  },
  {
    id: "TC-05",
    category: "IE1 边界",
    desc: "计算跨径 L 等于 0",
    input: { beamType: "simply_supported", spanLength: 0, eiValue: 200000, loadValue: 100, loadPos: 0 },
    expectValid: false,
    expectErrorIncludes: ["计算跨径 L 必须大于 0 m"]
  },
  {
    id: "TC-06",
    category: "IE1",
    desc: "计算跨径 L 为负数（L=-5）",
    input: { beamType: "simply_supported", spanLength: -5, eiValue: 200000, loadValue: 100, loadPos: 1 },
    expectValid: false,
    expectErrorIncludes: ["计算跨径 L 必须大于 0 m"]
  },
  {
    id: "TC-07",
    category: "IE1",
    desc: "计算跨径 L 为 NaN（非数字/非法输入）",
    input: { beamType: "simply_supported", spanLength: NaN, eiValue: 200000, loadValue: 100, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: ["计算跨径 L 必须大于 0 m"]
  },
  {
    id: "TC-08",
    category: "IE2 边界",
    desc: "抗弯刚度 EI 等于 0",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 0, loadValue: 100, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: ["抗弯刚度 EI 必须大于 0 kN·m²"]
  },
  {
    id: "TC-09",
    category: "IE2",
    desc: "抗弯刚度 EI 为负数（EI=-1000）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: -1000, loadValue: 100, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: ["抗弯刚度 EI 必须大于 0 kN·m²"]
  },
  {
    id: "TC-10",
    category: "IE3 边界",
    desc: "集中荷载 P 等于 0",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: 0, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: ["集中荷载 P 必须为非零数值"]
  },
  {
    id: "TC-11",
    category: "IE3",
    desc: "集中荷载 P 为 Infinity（非有限数）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: Infinity, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: ["集中荷载 P 必须为非零数值"]
  },
  {
    id: "TC-12",
    category: "IE4 边界",
    desc: "荷载位置 a 小于 0（a=-0.1）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: 100, loadPos: -0.1 },
    expectValid: false,
    expectErrorIncludes: ["荷载位置 a 必须在 [0, L] 范围内"]
  },
  {
    id: "TC-13",
    category: "IE4 边界",
    desc: "荷载位置 a 大于跨径 L（a=10.1 > 10）",
    input: { beamType: "simply_supported", spanLength: 10, eiValue: 200000, loadValue: 100, loadPos: 10.1 },
    expectValid: false,
    expectErrorIncludes: ["荷载位置 a 必须在 [0, L] 范围内"]
  },
  {
    id: "TC-14",
    category: "IE1-IE4",
    desc: "多项参数同时非法（L=-1, EI=0, P=0, a=5）",
    input: { beamType: "simply_supported", spanLength: -1, eiValue: 0, loadValue: 0, loadPos: 5 },
    expectValid: false,
    expectErrorIncludes: [
      "计算跨径 L 必须大于 0 m",
      "抗弯刚度 EI 必须大于 0 kN·m²",
      "集中荷载 P 必须为非零数值",
      "荷载位置 a 必须在 [0, L] 范围内"
    ]
  }
];

(function runValidatorTests() {
  const tbody = document.getElementById("testBody");
  const summaryEl = document.getElementById("summary");
  let passedCount = 0;

  const rowsHtml = testCases
    .map((tc) => {
      const actual = Validator.validateInput(tc.input);
      const validOk = actual.valid === tc.expectValid;
      const msgOk = tc.expectErrorIncludes.every((msg) => actual.errors.includes(msg));
      const pass = validOk && msgOk;
      if (pass) passedCount += 1;

      return `
        <tr>
          <td><code>${tc.id}</code></td>
          <td>${tc.category}</td>
          <td>${tc.desc}</td>
          <td><code>${tc.expectValid}</code></td>
          <td><code>${actual.valid}</code></td>
          <td>${actual.errors.length ? actual.errors.join("；") : "—"}</td>
          <td><span class="badge ${pass ? "pass" : "fail"}">${pass ? "PASS" : "FAIL"}</span></td>
        </tr>`;
    })
    .join("");

  tbody.innerHTML = rowsHtml;

  const total = testCases.length;
  const allPass = passedCount === total;
  summaryEl.className = `summary ${allPass ? "pass" : "fail"}`;
  summaryEl.textContent = `执行完成：共 ${total} 条用例，通过 ${passedCount} 条，失败 ${total - passedCount} 条（通过率 ${((passedCount / total) * 100).toFixed(1)}%）`;
})();