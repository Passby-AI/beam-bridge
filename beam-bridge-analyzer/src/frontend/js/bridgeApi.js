const DEFAULT_MOCK_DATA = {
  code: 0,
  message: "ok (内置 mock 数据)",
  reactions: { RA: 50, RB: 50 },
  summary: {
    maxMoment: 250,
    maxMomentX: 5,
    maxShear: 50,
    maxDeflectionMm: 10.42
  },
  sections: [
    { x: 0, moment: 0, shear: 50, deflectionMm: 0 },
    { x: 1, moment: 50, shear: 50, deflectionMm: 3.08 },
    { x: 2, moment: 100, shear: 50, deflectionMm: 5.92 },
    { x: 3, moment: 150, shear: 50, deflectionMm: 8.25 },
    { x: 4, moment: 200, shear: 50, deflectionMm: 9.83 },
    { x: 5, moment: 250, shear: 50, deflectionMm: 10.42 },
    { x: 5.01, moment: 250, shear: -50, deflectionMm: 10.42 },
    { x: 6, moment: 200, shear: -50, deflectionMm: 9.83 },
    { x: 7, moment: 150, shear: -50, deflectionMm: 8.25 },
    { x: 8, moment: 100, shear: -50, deflectionMm: 5.92 },
    { x: 9, moment: 50, shear: -50, deflectionMm: 3.08 },
    { x: 10, moment: 0, shear: -50, deflectionMm: 0 }
  ]
};

const BridgeApi = {
  USE_MOCK: true,
  ENDPOINT: "/api/analyze",

  async analyze(input) {
    if (this.USE_MOCK) {
      let data = DEFAULT_MOCK_DATA;
      try {
        const resp = await fetch("./data/mock_data.json");
        if (resp.ok) {
          data = await resp.json();
        }
      } catch (_) {
        // 直接双击 file:// 打开时忽略 fetch 错误，使用内置数据
      }
      return {
        ...data,
        input: {
          beamType: input.beamType,
          spanLength: input.spanLength,
          eiValue: input.eiValue,
          loads: [{ type: "point", magnitude: input.loadValue, position: input.loadPos }]
        }
      };
    }

    const resp = await fetch(this.ENDPOINT, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(input)
    });
    if (!resp.ok) throw new Error(`接口请求失败 (HTTP ${resp.status})`);
    return resp.json();
  }
};