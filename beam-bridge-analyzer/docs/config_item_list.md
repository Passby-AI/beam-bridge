# 配置项清单与基线说明

## 1. 命名规则
统一采用 **`项-类型-模块-版本`** 格式（例：`architecture-DOC-SYS-v1.0`）：
- 类型：`DOC`（文档）、`SRC`（源码）、`TST`（测试）、`DAT`（数据）、`CFG`（配置）。
- 模块：`SYS`（总体）、`FE`（前端）、`CORE`（计算核心）、`QA`（质量测试）。

## 2. 配置项清单与状态记录（基线 v1.0）
| 编号 | 配置项路径 | 配置项标识 | 当前版本 | 所在基线 | 最近变更单 | 验证状态 |
|---|---|---|---|---|---|---|
| CI-01 | `docs/architecture.md` | `architecture-DOC-SYS-v1.0` | v1.0 | v1.0 | INIT | 已建立 |
| CI-02 | `docs/api_contract.md` | `api_contract-DOC-SYS-v1.0` | v1.0 | v1.0 | INIT | 已建立 |
| CI-03 | `docs/config_item_list.md` | `config_item_list-DOC-QA-v1.0` | v1.0 | v1.0 | INIT | 已建立 |
| CI-04 | `src/frontend/index.html` | `index-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 本地运行通过 |
| CI-05 | `src/frontend/css/style.css` | `style-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 本地运行通过 |
| CI-06 | `src/frontend/js/app.js` | `app-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 本地运行通过 |
| CI-07 | `src/frontend/js/validator.js` | `validator-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 待补充单测 |
| CI-08 | `src/frontend/js/bridgeApi.js` | `bridgeApi-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | mock 回退通过 |
| CI-09 | `src/frontend/js/bridgeCanvas.js` | `bridgeCanvas-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 示意图渲染通过 |
| CI-10 | `src/frontend/js/forceChart.js` | `forceChart-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | M/V 图渲染通过 |
| CI-11 | `src/frontend/js/resultExport.js` | `resultExport-SRC-FE-v1.0` | v1.0 | v1.0 | INIT | 表格渲染通过 |
| CI-12 | `src/frontend/data/mock_data.json` | `mock_data-DAT-FE-v1.0` | v1.0 | v1.0 | INIT | 已校验 |

## 3. 基线 v1.0 说明
- **建立日期**：2026-12-24
- **包含范围**：CI-01 至 CI-12（总体设计、接口契约与纯 HTML+JS 前端可运行原型）。
- **评审结论**：接口字段、统一单位制与前端原型流程已冻结，可作为计算核心与测试组员并行开发的基准；后续如需修改 `api_contract.md`，须提交变更申请并升级基线标签至 `v1.1`。
