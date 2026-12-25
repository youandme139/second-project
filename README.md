## 项目名称：小明羽找妈妈
一款基于 C++ 和 EasyX 开发的类《月圆之夜》回合制卡牌策略游戏
## 技术栈
- **语言**：C++20
- **图形库**：EasyX
- **开发工具**：Visual Studio (MSVC)

## 项目架构
项目采用分层架构，各模块职责如下：
- `service.h / service.cpp`：战斗规则、静态/动态数据表、章节流程、页面状态管理
- `view.h / view.cpp`：加载背景与卡牌图片、绘制界面、鼠标命中判定及调用 `service` 接口
- `main.cpp`：程序入口、主循环与退出处理

## 核心流程
- 主菜单 (`PAGE_MENU`) → 选角 (`PAGE_CLASS`) / 音量设置 (`PAGE_VOLUME`)
- 开始游戏 → 三选一关卡 (`PAGE_CHOICE`：商店 / 奖励 / 小怪或 Boss)
- 战斗界面 (`PAGE_BATTLE`) → 弹窗提示 (`PAGE_MESSAGE`) / 失败页 (`PAGE_DEFEAT`)

## 分支管理规范
- `main`：稳定主分支（仅保留定版内容与说明文档）
- `doc`：项目文档分支（临时开发分支：`doc-prd`、`doc-proto` 等）
- `shh-framework`：项目架构分支（临时开发分支：``shh-framework-service.cpp-name`` 等）
- `dev-1.0.0`：版本开发分支（功能分支：`fun-xxx-姓名缩写`，修复分支：`fix-xxx`）

## 本地编译提示
- 如果编译时遇到中文编码警告或注释报错（`C4819` / `C1071`），请在 Visual Studio 中右键项目 **`second-project`** → **属性** → **C/C++** → **命令行** → **其他选项** 中添加：
  ```text
  /utf-8