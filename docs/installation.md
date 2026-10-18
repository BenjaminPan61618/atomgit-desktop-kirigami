# 安装指南

本文介绍如何在 Linux 上准备依赖、从源码构建并安装 AtomGit Desktop (Kirigami)。

## 前置要求

### 运行时依赖

| 依赖 | 用途 | 是否必需 |
| --- | --- | --- |
| [`ag-cli`](https://atomgit.com/hust-open-atom-club/atomgit-cli) | 登录认证与全部远程数据（仓库 / PR / Issue / 通知等） | 必需 |
| `git` | 本地更改、克隆、拉取、推送 | 必需 |
| Qt 5 ≥ 5.15 + Kirigami 2 QML 模块 | 图形界面运行时 | 必需 |

`ag-cli` 的安装方式请参考其官方仓库。应用启动时会自动在 `PATH` 中查找 `ag-cli`，找不到时可在初始化引导页手动指定可执行文件路径（会被记住）。

### 构建时依赖

- CMake ≥ 3.16
- C++17 编译器（GCC 或 Clang）
- Qt ≥ 5.15：`qtbase`、`qtdeclarative`、`qtquickcontrols2`、`qttools`（提供 `lupdate` / `lrelease`，用于编译翻译）
- KDE Frameworks 5：Kirigami 2 开发包

## 各发行版安装构建依赖

### Debian / Ubuntu / openKylin / Deepin

```bash
sudo apt update
sudo apt install cmake g++ qtbase5-dev qtdeclarative5-dev \
    qtquickcontrols2-5-dev qttools5-dev kirigami2-dev
```

运行时若提示 `module "org.kde.kirigami" is not installed`，再安装 QML 运行时模块：

```bash
sudo apt install qml-module-org-kde-kirigami2 qml-module-qtquick-controls2 \
    qml-module-qtquick-layouts qml-module-qtquick-window2
```

### Fedora / RHEL / CentOS Stream

```bash
sudo dnf install cmake gcc-c++ qt5-qtbase-devel qt5-qtdeclarative-devel \
    qt5-qtquickcontrols2-devel qt5-qttools-devel kf5-kirigami2-devel
```

### Arch Linux / Manjaro

```bash
sudo pacman -S --needed cmake gcc qt5-base qt5-declarative \
    qt5-quickcontrols2 qt5-tools kirigami2
```

### openSUSE Leap / Tumbleweed

```bash
sudo zypper install cmake gcc-c++ libqt5-qtbase-devel \
    libqt5-qtdeclarative-devel libqt5-qtquickcontrols2-devel \
    libqt5-qttools-devel kf5-kirigami2-devel
```

## 从源码构建

```bash
git clone https://atomgit.com/hust-open-atom-club/atomgit-desktop-kirigami.git
cd atomgit-desktop-kirigami

cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

构建产物为 `build/atomgit-desktop`。翻译文件（`i18n/*.ts`）会在构建过程中自动经由 `lupdate` 同步、`lrelease` 编译为 `.qm` 并嵌入 Qt 资源，无需额外操作。

## 运行

直接运行构建产物：

```bash
./build/atomgit-desktop
```

首次启动会进入初始化引导：

1. 检测 `ag-cli` 是否可用——未找到时可点击「浏览...」或输入完整路径后「使用此路径」，选择会被记住
2. 检测登录状态——未登录时可「通过浏览器登录」（自动打开 atomgit.com 授权页），或粘贴个人访问令牌登录
3. 登录成功后自动进入主界面

## 安装到系统（可选）

项目提供了简单的 `install` 目标，仅安装可执行文件：

```bash
sudo cmake --install build
# 默认安装到 /usr/local/bin/atomgit-desktop
```

如需更改安装前缀：

```bash
cmake -B build -S . -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
sudo cmake --install build
```

> 注意：当前未附带 `.desktop` 启动器文件与图标。安装到系统后可通过终端 `atomgit-desktop` 启动，或自行在 `~/.local/share/applications/` 创建桌面入口。

## 卸载

- 仅构建未安装：删除整个源码目录即可
- 已 `cmake --install`：删除安装前缀下的可执行文件

```bash
sudo rm -f /usr/local/bin/atomgit-desktop
```

应用自身配置（记住的 `ag-cli` 路径、仓库本地克隆路径等）通过 `QSettings` 保存，如需彻底清除：

```bash
rm -rf ~/.config/AtomGit
```

## 常见问题

**`cmake` 报错找不到 Qt5**
确认已安装 `qtbase5-dev` / `qt5-qtbase-devel` 等开发包；若 Qt 安装在非标准位置，可通过 `-DCMAKE_PREFIX_PATH=/path/to/qt` 显式指定。

**构建时出现 `lupdate/lrelease not found; building without translations`**
缺少 Qt 翻译工具，安装 `qttools5-dev`（Debian/Ubuntu）或 `qt5-qttools-devel`（Fedora）后重新构建。该警告不影响应用运行，仅界面文案回退为源语言（英文）。

**启动后提示未找到 `ag-cli`**
确认 `ag-cli` 在 `PATH` 中（`which ag-cli`）。不在时可在引导页直接指定可执行文件的绝对路径，选择会被记住，下次启动无需重复操作。

**QML 报错 `module "org.kde.kirigami" is not installed`**
Kirigami QML 运行时模块未安装。Debian/Ubuntu 下安装 `qml-module-org-kde-kirigami2`；其他发行版装上文表格中对应的 Kirigami 2 包即可。

**界面显示为英文而非中文**
应用按 `QLocale::system()` 加载语言：系统语言为中文时显示中文，其他语言回退英文。检查系统区域设置（`localectl` / `echo $LANG`）。
