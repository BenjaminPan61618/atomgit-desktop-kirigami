# AtomGit Desktop (Kirigami)

AtomGit Desktop 是 [ag-cli](https://atomgit.com/hust-open-atom-club/atomgit-cli)（AtomGit 命令行工具）的简易图形界面前端，基于 Qt5/QML 与 KDE Kirigami 构建，风格类似 GitHub Desktop。所有数据均通过调用本机 `ag-cli` 的 `--json` 输出获取，应用本身不直接访问网络，也不保存任何凭据。

## 截图预览

| 仓库列表 | Pull Request | 本地更改 |
| :---: | :---: | :---: |
| ![仓库列表](docs/screenshots/repo_list.png) | ![Pull Request](docs/screenshots/repo_pr.png) | ![本地更改](docs/screenshots/repo_local_changes.png) |

| 初始化引导 | 浏览器登录 | 通知中心 |
| :---: | :---: | :---: |
| ![初始化引导](docs/screenshots/first_run.png) | ![浏览器登录](docs/screenshots/auth_browser.png) | ![通知中心](docs/screenshots/notify.png) |

| 账户 | 关于 | 已收藏 |
| :---: | :---: | :---: |
| ![账户](docs/screenshots/account.png) | ![关于](docs/screenshots/about.png) | ![已收藏](docs/screenshots/repo_starred.png) |

更多截图见 [docs/screenshots/](docs/screenshots/)。

## 功能

- **初始化引导**：检测 `ag-cli` 是否安装、是否已登录，缺失时给出指引，可手动指定 `ag-cli` 可执行文件路径（记住选择）
- **集成登录**：未登录时直接在应用内完成认证——「通过浏览器登录」运行 `ag-cli auth login` 自动打开 atomgit.com 授权页（附直达链接兜底），也可粘贴个人访问令牌（`auth login --with-token`）；登录过程实时输出日志，可随时取消，成功后自动进入主界面
- **账户管理**：账户页显示当前登录账号（来自 `ag-cli auth status`），支持一键退出登录（确认后删除本地凭据并自动返回登录页）与重新检查认证状态
- **仓库列表**：查看、搜索你的 AtomGit 仓库（描述、语言、星标、可见性徽章）
- **已收藏 / 已关注**：仓库页顶部按钮切换浏览你 star 与 watch 的仓库（基于 `ag-cli user starred` / `ag-cli user watching`），点击条目同样进入详情页，可克隆或关联本地路径
- **克隆仓库**：对话框选择目标目录，实时显示 git 克隆进度；克隆成功后自动记住本地路径
- **本地更改**：仓库详情页工具栏进入。已关联本地克隆的仓库直接打开更改页；未关联的仓库会弹出文件夹选择对话框，选中该仓库的本地克隆（自动校验 origin 匹配）后关联并打开，关联会被记住
- **拉取/推送**：显示当前分支与上游的领先/落后提交数，一键 `pull --ff-only` 与 `push`（未发布分支自动 `push -u`）
- **通知中心**：查看 AtomGit 通知（未读通知高亮显示），点击即可浏览器中打开
- **关于页面**：显示应用版本；系统信息（系统版本、`ag-cli` 版本与路径、git 版本、Qt 版本等）
- **中英双语**：按系统语言自动切换（中文界面，其他语言则自动回退英文）

## 依赖

运行时：

- `ag-cli` 在 `PATH` 中；登录可直接在应用内完成（浏览器 OAuth 或粘贴令牌），也可以提前在终端运行 `ag-cli auth login`

构建时：

- CMake ≥ 3.16，C++17 编译器
- Qt ≥ 5.15：`qtbase`、`qtdeclarative`、`qtquickcontrols2`、`qttools`（lupdate/lrelease）
- KDE Frameworks 5：Kirigami 2（`kirigami2-dev`）

详细的各发行版安装步骤见 [docs/installation.md](docs/installation.md)。

## 构建

```bash
cmake -B build -S .
cmake --build build
```

产物为 `build/atomgit-desktop`，翻译文件自动编译并嵌入资源。

## 使用

1. 启动应用：

   ```bash
   ./build/atomgit-desktop
   ```

2. 界面导览：
   - 左上角菜单切换 **仓库 / 通知 / 关于** 页面
   - 仓库页顶部 **我的仓库 / 已收藏 / 已关注** 按钮切换浏览范围；搜索仅作用于我的仓库
   - 点击仓库条目进入详情页，顶部标签切换 PR / Issue / 提交 / 分支 / Release
   - 详情页工具栏的 **本地更改** 进入 Changes 页面：勾选文件、查看 Diff、提交、拉取、推送（需先克隆过该仓库）
   - 列表项点击后在浏览器中打开对应页面；仓库条目右侧按钮打开克隆对话框
   - 若启动时提示未找到 `ag-cli`，可点击 **浏览...** 通过文件对话框选择，或在输入框直接填入完整路径后点击 **使用此路径**（选择会被记住）；处理完也可点击 **重新检查**，无需重启应用

## 目录结构

```
atomgit-desktop-kirigami/
├── CMakeLists.txt          # 构建脚本（含翻译提取/编译/嵌入）
├── src/
│   ├── main.cpp            # 入口：QApplication、翻译加载、QML 引擎
│   ├── agclibridge.h/.cpp  # 与 ag-cli 的桥接层（QProcess 异步调用、JSON 解析）
│   ├── gitbridge.h/.cpp    # 本地 git 操作桥接层（status/diff/add/commit/pull/push，串行队列）
├── qml/
│   ├── main.qml            # 应用窗口、全局抽屉、页面栈、初始化引导逻辑
│   ├── SetupPage.qml       # 未安装/未登录引导页
│   ├── ReposPage.qml       # 仓库列表与搜索
│   ├── RepoDetailPage.qml  # 仓库详情（五标签页）
│   ├── ChangesPage.qml     # 本地更改（文件列表 + Diff + 提交/拉取/推送）
│   ├── ListTab.qml         # 详情页通用列表组件
│   ├── CloneDialog.qml     # 克隆对话框
│   ├── NotificationsPage.qml
│   ├── AboutPage.qml
│   ├── Format.js           # 日期/URL 格式化工具
│   └── qml.qrc             # QML 资源清单
└── i18n/
    ├── atomgit-desktop_zh_CN.ts   # 中文翻译
    └── atomgit-desktop_en.ts      # 英文（源语言回退）
```

## 开发说明

- 界面文案用 `qsTr()` 标记；修改后 `lupdate` 会自动同步到 `.ts` 文件，构建时 `lrelease` 编译嵌入
- `AgCliBridge` 通过 `QProcess` 调用 `ag-cli ... --json`，每个请求一个进程，最多 4 并发，结果以 Qt 信号发回 QML
- `GitBridge` 直接调用本地 `git`（ag-cli 只做远程 API），单个 `QProcess` 串行执行任务队列；仓库本地路径通过 `QSettings` 按 `owner/repo` 记住
- 新增 ag-cli 子命令对接时：在 `agclibridge.h/.cpp` 加一个 `Q_INVOKABLE` 方法、`Op` 枚举值和 `*Ready` 信号即可

## 特别注意
本项目依赖 `ag-cli` ，选择路径后，若当前用户已登陆 ag-cli，无需重新登录。未登录的情况下，用户可以直接打开应用，程序会通过界面来引导用户登录。
