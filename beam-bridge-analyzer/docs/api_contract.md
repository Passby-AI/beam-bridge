# 前后端接口与数据契约（API Contract）

- **版本**：v1.0
- **接口地址**：`POST /api/analyze`
- **数据格式**：`application/json; charset=utf-8`

## 1. 统一单位制
| 物理量 | 字段 | 单位 |
|---|---|---|
| 跨径 / 位置坐标 | `spanLength`, `loadPos`, `x` | `m` |
| 抗弯刚度 | `eiValue` | `kN·m²` |
| 集中荷载 / 支座反力 / 剪力 | `loadValue`, `RA`, `RB`, `shear`, `maxShear` | `kN` |
| 弯矩 | `moment`, `maxMoment` | `kN·m` |
| 挠度 | `deflectionMm`, `maxDeflectionMm` | `mm` |

## 2. 请求体（Request JSON）
前端 `bridgeApi.js` 当前发送的字段结构如下：

```json
{
  "beamType": "simply_supported",
  "spanLength": 10,
  "eiValue": 200000,
  "loadValue": 100,
  "loadPos": 5
}

## 3. 响应体（Response JSON）
成功时返回 HTTP 200，`code` 为 `0`：

```json
{
  "code": 0,
  "message": "ok",
  "input": {
    "beamType": "simply_supported",
    "spanLength": 10,
    "eiValue": 200000,
    "loads": [{ "type": "point", "magnitude": 100, "position": 5 }]
  },
  "reactions": { "RA": 50, "RB": 50 },
  "summary": {
    "maxMoment": 250,
    "maxMomentX": 5,
    "maxShear": 50,
    "maxDeflectionMm": 10.42
  },
  "sections": [
    { "x": 0, "moment": 0, "shear": 50, "deflectionMm": 0 },
    { "x": 5, "moment": 250, "shear": 50, "deflectionMm": 10.42 },
    { "x": 5.01, "moment": 250, "shear": -50, "deflectionMm": 10.42 },
    { "x": 10, "moment": 0, "shear": -50, "deflectionMm": 0 }
  ]
}
```

> 说明：集中荷载作用点处需输出左右邻近截面（如 `x = 5` 与 `x = 5.01`），以便剪力图准确呈现阶跃。

## 4. 错误码约定
| `code` | 含义 | 前端处理方式 |
|---|---|---|
| `0` | 计算成功 | 渲染受力图、M/V 图与结果表 |
| `1001` | 参数缺失或非数字 | 状态栏红色提示具体字段错误 |
| `1002` | 参数越界（$L \le 0$ / $EI \le 0$ / $a \notin [0, L]$） | 状态栏红色提示越界范围 |
| `1003` | 不支持的 `beamType` | 提示不支持的桥梁类型 |
| `2001` | 求解器内部异常（如除零、数值发散） | 提示计算失败原因并保留当前输入 |