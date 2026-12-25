# 梁桥受力分析软件体系结构设计

- **项目名称**：梁桥受力分析软件开发与质量保障（`beam-bridge-analyzer`）
- **版本**：v1.0
- **更新日期**：2026-12-24

## 1. 分层架构
系统采用前后端解耦的分层设计，严禁在界面层硬编码力学计算公式：

1. **界面表现层（`src/frontend/`）**
   - `index.html` + `css/style.css`：页面骨架与布局。
   - `js/bridgeCanvas.js`：绘制梁桥结构、支座与集中荷载示意图。
   - `js/forceChart.js`：绘制弯矩图 $M(x)$ 与剪力图 $V(x)$。
   - `js/resultExport.js`：渲染关键截面结果表并导出 CSV。
2. **业务控制与校验层（`src/frontend/js/`）**
   - `js/app.js`：绑定表单事件、协调校验/请求/绘图流程、管理状态提示。
   - `js/validator.js`：前端边界校验（空值、非数字、$L \le 0$、$EI \le 0$、$P = 0$、$a \notin [0, L]$）。
   - `js/bridgeApi.js`：统一通信封装，通过 `USE_MOCK` 在本地模拟模式与真实后端接口间切换。
3. **力学计算核心层（后端 / 求解模块，待接入）**
   - 负责根据输入结构参数与荷载进行支座反力、内力 $M(x)/V(x)$ 与挠度 $w(x)$ 求解。
   - 对外暴露标准接口 `POST /api/analyze`（详见 `docs/api_contract.md`）。
4. **测试与质量保障层（`tests/`）**
   - `tests/frontend/validator.html` + `validator.test.js`：前端参数校验的等价类与边界值测试。
   - 后续补充计算核心单元测试与前后端联调回归用例。

## 2. 标准数据流
用户输入参数 → `validator.js` 校验 → `bridgeCanvas.js` 预览受力图 → `bridgeApi.js` 发送请求（或读取 mock） → `forceChart.js` 渲染 M/V 图 → `resultExport.js` 展示结果表/导出 CSV。

## 3. 目录与代码规范
- 仓库按“文档（`docs/`）、源码（`src/`）、测试（`tests/`）、构建（`build/`）”四目录管理。
- 命名约定：模块文件使用小驼峰（JS）或小写下划线（Python/C++），全局对象使用大驼峰（如 `Validator`、`BridgeApi`）。
- 复杂度控制：校验、通信、绘图、导出拆分为独立模块，避免单函数过长或嵌套过深。