const Validator = {
  validateInput(input) {
    const errors = [];
    if (!Number.isFinite(input.spanLength) || input.spanLength <= 0) {
      errors.push("计算跨径 L 必须大于 0 m");
    }
    if (!Number.isFinite(input.eiValue) || input.eiValue <= 0) {
      errors.push("抗弯刚度 EI 必须大于 0 kN·m²");
    }
    if (!Number.isFinite(input.loadValue) || input.loadValue === 0) {
      errors.push("集中荷载 P 必须为非零数值");
    }
    if (!Number.isFinite(input.loadPos) || input.loadPos < 0 || input.loadPos > input.spanLength) {
      errors.push("荷载位置 a 必须在 [0, L] 范围内");
    }
    return { valid: errors.length === 0, errors };
  }
};