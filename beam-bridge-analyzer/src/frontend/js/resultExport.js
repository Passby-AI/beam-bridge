const ResultExport = {
  renderTable(data) {
    const summary = document.getElementById("summaryBar");
    summary.textContent =
      `最大弯矩: ${data.summary.maxMoment} kN·m (x=${data.summary.maxMomentX} m) | ` +
      `最大剪力: ${data.summary.maxShear} kN | ` +
      `最大挠度: ${data.summary.maxDeflectionMm} mm`;

    const tbody = document.getElementById("resultBody");
    tbody.innerHTML = data.sections
      .map(
        (s) => `
        <tr>
          <td>${s.x.toFixed(2)}</td>
          <td>${s.moment.toFixed(2)}</td>
          <td>${s.shear.toFixed(2)}</td>
          <td>${s.deflectionMm.toFixed(2)}</td>
        </tr>`
      )
      .join("");
  },

  exportCsv(sections) {
    if (!sections || sections.length === 0) return;
    const header = "x(m),M(kN·m),V(kN),w(mm)\n";
    const rows = sections
      .map((s) => `${s.x},${s.moment},${s.shear},${s.deflectionMm}`)
      .join("\n");
    const blob = new Blob([header + rows], { type: "text/csv;charset=utf-8;" });
    const url = URL.createObjectURL(blob);
    const a = document.createElement("a");
    a.href = url;
    a.download = "beam_bridge_results.csv";
    a.click();
    URL.revokeObjectURL(url);
  }
};