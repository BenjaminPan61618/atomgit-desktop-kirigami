# AGENTS.md

面向 AI 编码助手与贡献者的项目指南。人读的介绍见 [README.md](README.md)。

## 项目概述

AtomGit Desktop (Kirigami) 是 [ag-cli](https://atomgit.com/hust-open-atom-club/atomgit-cli) 的桌面图形前端，基于 **Qt 5.15 + QML + KDE Kirigami 2.15**。应用本身不直接访问网络、不保存凭据——所有远程数据都通过 `QProcess` 调用本机 `ag-cli ... --json` 获得；本地 git 操作直接调用系统 `git`。

- 版本号：**只**在 `CMakeLists.txt` 的 `project(atomgit-desktop VERSION x.y.z)` 维护，经编译宏 `ATOMGIT_DESKTOP_VERSION` 传入，QML 通过上下文属性 `appVersion` 读取。不要在代码里另行硬编码版本号。
- 许可：Mulan PSL v2（见 `LICENSE`）。

## 构建与运行

```bash
cmake -B build -S .
cmake --build build
./build/atomgit-desktop
```

构建依赖：CMake ≥ 3.16、C++17、Qt 5.15（qtbase / qtdeclarative / qtquickcontrols2 / qttools）、Kirigami 2 开发包。运行依赖：`ag-cli` 在 `PATH` 中（或由用户在引导页指定路径）。开发时可直接复用兄弟仓库的预编译二进制 `../atomgit-cli/bin/ag-cli`，无需额外构建。

翻译在构建时自动完成：`lupdate` 从 `qml/` 与 `src/` 刷新 `.ts`，`lrelease` 编译为 `.qm` 并经 qrc 嵌入。新增 `qsTr()` 文案后需人工补全 `i18n/atomgit-desktop_zh_CN.ts` 中的中文翻译（en 为源语言回退）。

## 架构

```
src/main.cpp          入口：QApplication、翻译加载、外观方案释放、QML 引擎与上下文属性
src/agclibridge.*     ag-cli 桥：QProcess 异步队列（最多 4 并发），JSON 解析，结果以信号发回 QML
src/gitbridge.*       本地 git 桥：status/diff/add/commit/pull/push，单 QProcess 串行队列
src/settingsbridge.*  设置持久化（QSettings）
src/netenv.*          网络/代理环境
qml/                  全部界面（Kirigami Page），经 qml.qrc 打包
i18n/                 zh_CN / en 翻译
```

QML 根上下文属性：`agCli`、`git`、`settings`、`qtVersion`、`osInfo`、`appVersion`。

### 对接新的 ag-cli 子命令（固定套路）

1. `agclibridge.h`：`Op` 枚举加一项；声明 `Q_INVOKABLE` 方法与 `*Ready` 信号。
2. `agclibridge.cpp`：实现方法（`enqueue(Op::X, {... "--json"})`）；在 `dispatch()` 加分支解析 JSON 并 emit 信号；`opName()` 加名字用于错误上报。
3. QML 页用 `Connections { target: agCli; function onXReady(...) }` 接收。
4. 参考现有实现（如 `listNotifications` / `listRepoContents`）。带仓库上下文的操作把 repo 存入 `Job.repo` 以便 QML 匹配响应。

## 硬性约定（踩坑沉淀，务必遵守）

### QML / UI

- **Kirigami 导入版本统一 `import org.kde.kirigami 2.15`**，不要随意升降。
- 新增 QML 文件要同时加进两处：`CMakeLists.txt` 的 `QML_SOURCES`（否则 lupdate 扫不到）和 `qml/qml.qrc`（否则运行时找不到）。
- 按钮使用自定义图片图标时用 `icon.source`，并显式设置 `icon.width/height`（否则布局尺寸异常）。
- 锚定布局（anchors）的子项不向父级传递隐式宽度， anchors 结构需显式给尺寸约束防塌缩。
- 声明式绑定在渲染格式切换等场景有惰性求值时序问题，涉及视图状态切换用命令式赋值。
- 长文件名标题要配合布局约束，避免与操作按钮重叠、避免头部与下方内容重叠。
- CodeTab：文件树需设最大宽度上限，防止撑爆布局挤压右侧预览区；Markdown 渲染/源码切换用独立双视图，避免切换时图片重复加载。Markdown 图片加载要配置正确的 baseUrl 指向仓库 raw 地址。
- 仓库详情页标题栏操作按钮顺序固定：**本地更改、克隆、更多下拉菜单**。克隆成功后克隆按钮短暂显示对勾约 2–3 秒再恢复。
- SetupPage 中 ag-cli 未找到场景的操作按钮保持同一行并列布局。
- 关于页系统信息条目顺序固定：Qt 版本、git 版本、操作系统、CLI 版本、CLI 路径。

### 进程与 git

- 执行 git 命令固定 `LC_ALL=C`（中文本地化输出会让错误模式匹配失效），并强制 `GIT_ASKPASS=/bin/false`、`SSH_ASKPASS_REQUIRE=never`（无 TTY 下图形凭据提示会永久挂起进程）。
- 认证凭据只能通过单次任务的临时配置注入，**绝不写入任何持久化 git 配置文件**。
- 本地操作错误处理覆盖全场景：认证失败、未提交本地更改、分支分叉、push 被拒绝、网络故障、合并冲突；未匹配到已知模式时保留原始错误输出兜底。**无仓库写入权限的 push 错误（403）要单独分类，优先级高于通用认证失败和网络错误**。
- 推送失败后也要刷新仓库状态（不能只在成功时刷新）。
- 通知功能必须显式传 `owner/repo` 给 `ag-cli notification list`，不能依赖当前目录 git 仓库回退。

### 外观（浅色/深色/跟随系统）

Qt5 + Kirigami 5.103 + plasma-integration 下，`QPalette::setPalette` 与 `Kirigami.Theme` 附加属性覆写均无效。正确做法与 KColorSchemeManager 一致：

1. `qApp->setProperty("KDE_COLOR_SCHEME_PATH", schemeFile)`（恢复跟随系统则置空）；
2. `qApp->setPalette(...)` 触发 `ApplicationPaletteChange`，由 plasma-integration 统一推送配色与图标反白。

方案文件 `resources/BreezeDark.colors` / `BreezeLight.colors` 随 qrc 打包，运行时释放到 `AppDataLocation/color-schemes/` 供平台主题打开。

## 验证方式（用户硬性偏好）

功能改动后必须**端到端实机验证**：重新构建 → 重启应用 → 实际操作确认效果；UI/布局问题可截图辅助定位。本机（X11）可用：

- `wmctrl -l` 找窗口，`import -window <id> shot.png` 截图，`xdotool` 模拟点击；
- 结束进程用 `pkill -x atomgit-desktop`（**不要**用 `pkill -f` 带 AppRun 之类字样，会误杀自身 shell）。

## 打包

打包工程在兄弟目录，不在本仓库：

- `../atomgit-desktop-kirigami-flatpak/`：Flatpak 清单。核心策略——Breeze 与 Breeze-dark 图标主题以**完整文件**（`index.theme` + SVG）安装到 `/app/share/icons/`（仅 `.rcc` 资源包在非 KDE 桌面加载失败）；入口 `QIcon::setFallbackThemeName("breeze")`；finish-args 设 `--env=QT_QPA_PLATFORMTHEME=kde` 强制 KDE 平台主题，保证任意桌面环境下外观统一为 Breeze。
- `../atomgit-desktop-kirigami-appimage/`：AppImage（`build.sh` 可复现）。与 Flatpak 同一视觉统一策略：`QT_QPA_PLATFORMTHEME=kde`、捆绑标准 breeze/breeze-dark 图标（发行版魔改主题会导致暗色模式图标不反白）。当前产物依赖 glibc 2.38（Ubuntu 24.04+）。

## 已知上游问题

- `ag-cli kanban items` 在部分看板上因 `KanbanItemValue.values.value` 返回非字符串导致 JSON 反序列化失败（`json: cannot unmarshal object into ... of type string`）。桌面端看板功能因此暂缓，等上游（`atomgit-cli`）修复后再接入；接口结构已探明：`kanban list <org>` / `kanban view <org> <id>` / `kanban items <org> <id> --json`。
