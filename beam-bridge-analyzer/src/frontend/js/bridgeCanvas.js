const BridgeCanvas = {
  draw(canvasId, input) {
    const canvas = document.getElementById(canvasId);
    const ctx = canvas.getContext("2d");
    const w = canvas.width;
    const h = canvas.height;
    ctx.clearRect(0, 0, w, h);

    const x0 = 70;
    const x1 = w - 70;
    const y = 115;
    const len = x1 - x0;

    // 梁体
    ctx.strokeStyle = "#1e3a5f";
    ctx.lineWidth = 6;
    ctx.beginPath();
    ctx.moveTo(x0, y);
    ctx.lineTo(x1, y);
    ctx.stroke();

    // 支座
    ctx.fillStyle = "#475569";
    if (input.beamType === "cantilever") {
      ctx.fillRect(x0 - 12, y - 35, 12, 70);
    } else {
      this._drawSupport(ctx, x0, y);
      this._drawSupport(ctx, x1, y);
    }

    // 集中荷载箭头
    const ratio = input.spanLength > 0 ? input.loadPos / input.spanLength : 0.5;
    const px = x0 + len * Math.max(0, Math.min(1, ratio));
    ctx.strokeStyle = "#dc2626";
    ctx.fillStyle = "#dc2626";
    ctx.lineWidth = 3;
    ctx.beginPath();
    ctx.moveTo(px, y - 62);
    ctx.lineTo(px, y - 6);
    ctx.stroke();

    ctx.beginPath();
    ctx.moveTo(px, y - 4);
    ctx.lineTo(px - 6, y - 16);
    ctx.lineTo(px + 6, y - 16);
    ctx.closePath();
    ctx.fill();

    ctx.font = "13px Microsoft YaHei";
    ctx.textAlign = "center";
    ctx.fillText(`P = ${input.loadValue} kN (a = ${input.loadPos} m)`, px, y - 70);

    // 跨度标注
    ctx.strokeStyle = "#64748b";
    ctx.fillStyle = "#334155";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(x0, y + 48);
    ctx.lineTo(x1, y + 48);
    ctx.stroke();
    ctx.fillText(`L = ${input.spanLength} m`, (x0 + x1) / 2, y + 66);
  },

  _drawSupport(ctx, x, y) {
    ctx.beginPath();
    ctx.moveTo(x, y + 3);
    ctx.lineTo(x - 10, y + 22);
    ctx.lineTo(x + 10, y + 22);
    ctx.closePath();
    ctx.fill();
  }
};