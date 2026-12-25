const ForceChart = {
  drawLine(canvasId, sections, key, color, unit) {
    const canvas = document.getElementById(canvasId);
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    const pad = 34;
    const xs = sections.map((s) => s.x);
    const ys = sections.map((s) => s[key]);
    const maxX = Math.max(...xs, 1);
    const minY = Math.min(...ys, 0);
    const maxY = Math.max(...ys, 0);
    const spanY = maxY - minY || 1;

    const toPxX = (x) => pad + (x / maxX) * (w - pad * 2);
    const toPxY = (y) => h - pad - ((y - minY) / spanY) * (h - pad * 2);

    // 零轴
    const zeroY = toPxY(0);
    ctx.strokeStyle = "#94a3b8";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(pad, zeroY);
    ctx.lineTo(w - pad, zeroY);
    ctx.stroke();

    // 曲线
    ctx.strokeStyle = color;
    ctx.lineWidth = 2.5;
    ctx.beginPath();
    sections.forEach((s, i) => {
      const px = toPxX(s.x);
      const py = toPxY(s[key]);
      if (i === 0) ctx.moveTo(px, py);
      else ctx.lineTo(px, py);
    });
    ctx.stroke();

    // 极值标注
    ctx.fillStyle = "#334155";
    ctx.font = "11px sans-serif";
    ctx.fillText(`${maxY.toFixed(1)} ${unit}`, pad, 16);
    ctx.fillText(`${minY.toFixed(1)} ${unit}`, pad, h - 10);
  }
};