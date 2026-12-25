```markdown
# 梁桥受力分析软件开发与质量保障（`beam-bridge-analyzer`）

面向《工程软件过程与质量》课程项目的梁桥受力分析软件。当前已完成总体设计、接口契约冻结（基线 `v1.0`）、纯 HTML + CSS + 原生 JS 前端可运行原型及参数校验单元测试。

## 1. 目录结构

```text
beam-bridge-analyzer/
├── docs/                          # 设计、接口、配置管理与测试用例文档
│   ├── architecture.md            # 软件体系结构设计
│   ├── api_contract.md            # 前后端接口与数据契约（统一单位制、JSON、错误码）
│   ├── ui_wireframe.md            # 界面布局草图与交互流程说明
│   ├── config_item_list.md        # 配置项清单与基线记录
│   └── ui_test_cases.md           # 前端校验等价类与边界值测试用例表
├── src/
│   └── frontend/                  # 纯 HTML + JS 前端工程（零外部依赖）
│       ├── index.html             # 主页面入口
│       ├── css/style.css          # 全局样式
│       ├── js/                    # 业务控制、校验、接口、绘图与导出模块
│       ├── data/mock_data.json    # 联调模拟数据
│       └── assets/                # 静态资源（可选本地图表库）
├── tests/
│   └── frontend/
│       ├── validator.html         # 浏览器端单元测试运行页
│       └── validator.test.js      # 参数校验断言脚本（14 条用例）
├── build/                         # 构建与发布产物占位目录
├── .gitignore                     # Git 忽略规则
└── README.md                      # 项目说明文档

```

## 2. 快速运行

* **运行前端原型**：直接双击打开 `src/frontend/index.html` 即可预览（在 `file://` 协议下 `bridgeApi.js` 会自动回退到内置默认算例数据）。若使用 VS Code **Live Server** 或本地 HTTP 服务打开，则会优先读取 `src/frontend/data/mock_data.json`。
* **运行前端单元测试**：直接双击打开 `tests/frontend/validator.html`，查看 `validator.js` 的 14 条等价类与边界值测试结果。

## 3. 统一单位制与模块对接

* **统一单位制**：跨径/位置 `m`、抗弯刚度 `kN·m²`、荷载/剪力/反力 `kN`、弯矩 `kN·m`、挠度 `mm`。
* **后端/计算核心对接方式**：严格按 `docs/api_contract.md` 实现 `POST /api/analyze` 接口。联调时，将 `src/frontend/js/bridgeApi.js` 中的 `USE_MOCK` 改为 `false`，并按需更新 `ENDPOINT` 即可。

## 4. 协作与版本约定

* 以 `v1.0` 标签作为并行开发基线，新功能或缺陷修复请从基线拉出分支开发。
* 若需调整 `docs/api_contract.md` 中的字段、单位或错误码，须先记录变更申请并在 `docs/config_item_list.md` 更新版本与基线。

```
