let latestResult = null;

function readInput() {
  return {
    beamType: document.getElementById("beamType").value,
    spanLength: Number(document.getElementById("spanLength").value),
    eiValue: Number(document.getElementById("eiValue").value),
    loadValue: Number(document.getElementById("loadValue").value),
    loadPos: Number(document.getElementById("loadPos").value)
  };
}

function setStatus(text, type = "ok") {
  const el = document.getElementById("statusMsg");
  el.textContent = text;
  el.className = `status-msg ${type}`;
}

async function runAnalysis() {
  const input = readInput();
  const check = Validator.validateInput(input);
  if (!check.valid) {
    setStatus(check.errors.join("；"), "error");
    return;
  }

  BridgeCanvas.draw("bridgeCanvas", input);
  try {
    setStatus("正在计算...", "ok");
    const data = await BridgeApi.analyze(input);
    latestResult = data;

    ForceChart.drawLine("momentChart", data.sections, "moment", "#2563eb", "kN·m");
    ForceChart.drawLine("shearChart", data.sections, "shear", "#059669", "kN");
    ResultExport.renderTable(data);
    setStatus(`分析完成：${data.message}`, "ok");
  } catch (err) {
    setStatus(err.message, "error");
  }
}

document.getElementById("btnAnalyze").addEventListener("click", runAnalysis);
document.getElementById("btnReset").addEventListener("click", () => {
  document.getElementById("beamType").value = "simply_supported";
  document.getElementById("spanLength").value = 10;
  document.getElementById("eiValue").value = 200000;
  document.getElementById("loadValue").value = 100;
  document.getElementById("loadPos").value = 5;
  runAnalysis();
});
document.getElementById("btnExportCsv").addEventListener("click", () => {
  if (latestResult) ResultExport.exportCsv(latestResult.sections);
});

// 首次加载自动运行默认算例
runAnalysis();