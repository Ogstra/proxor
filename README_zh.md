# Proxor

[![Latest release](https://img.shields.io/github/v/release/Ogstra/proxor?include_prereleases&label=release)](https://github.com/Ogstra/proxor/releases)
[![Downloads](https://img.shields.io/github/downloads/Ogstra/proxor/total?label=downloads)](https://github.com/Ogstra/proxor/releases)
[![License](https://img.shields.io/github/license/Ogstra/proxor)](LICENSE)

[English](README.md) | **简体中文** | [Русский](README_ru.md) | [فارسی](README_fa.md)

基于 **sing-box** 的 Qt 桌面代理客户端，支持 Windows、macOS 和 Linux。提供节点配置、订阅、路由规则、Tun 模式与系统代理功能。

<img width="717" height="559" alt="Proxor 桌面界面" src="https://github.com/user-attachments/assets/d9b86402-7301-4e4e-971b-fef3ff2db247" />

## 安装

前往 [GitHub Releases](https://github.com/Ogstra/proxor/releases) 下载最新版本。每个版本均由 GitHub Actions 自动构建并附带 `SHA256SUMS` 校验文件。

### Windows

1. 下载 `proxor-<version>-windows64.zip` 并解压。
2. 运行 `proxor.exe`。

> [!NOTE]
> 发布包未进行代码签名，首次运行时 Windows SmartScreen 可能会弹出警告（点击 **更多信息 → 仍要运行**）。你可以使用发布页中的 `SHA256SUMS` 校验压缩包完整性。

如果 Windows 提示缺少 DLL 文件，请安装 [Visual C++ Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe)。

### macOS（Apple Silicon 与 Intel）

```bash
brew install --cask ogstra/tap/proxor
```

更新：

```bash
brew upgrade --cask proxor
```

首次启用 Tun 模式或系统代理时会请求一次管理员密码，用于安装轻量后台服务。详情请参阅 [Build macOS](docs/Build_macOS.md#tun-and-system-proxy)。

### Linux (x86_64)

AppImage：

```bash
chmod +x proxor-<version>-linux64.AppImage
./proxor-<version>-linux64.AppImage
```

Debian / Ubuntu：

```bash
sudo apt install ./proxor_<version>-1_amd64.deb
```

Fedora：

```bash
sudo dnf install ./proxor-<version>-1.fc44.x86_64.rpm
```

Arch / CachyOS（无需 AUR）：

```bash
git clone --depth 1 https://github.com/Ogstra/proxor
cd proxor
./packaging/arch/build-from-release.sh v<version>
```

更多选项、校验和与 Tun 权限配置请参阅 [Install on Linux](docs/Install_Linux.md)。

## 系统要求

| 系统 | 要求 |
|---|---|
| Windows | Windows 10 (1809 及以上) 或 Windows 11，64 位 |
| macOS | Apple Silicon：macOS 15 及以上；Intel：macOS 12 及以上 |
| Linux | x86_64 |

## 支持的代理协议

SOCKS (4/4a/5)、HTTP(S)、Shadowsocks、VMess、VLESS、Trojan、TUIC、NaiveProxy、Hysteria2、自定义出站、自定义配置、自定义核心。

## 文档

- [Install on Linux](docs/Install_Linux.md)
- [Linux runtime guide](docs/Run_Linux.md)
- [Build Windows](docs/Build_Windows.md)
- [Build macOS](docs/Build_macOS.md)
- [Build Linux](docs/Build_Linux.md)
- [Build Core](docs/Build_Core.md)
- [Run flags](docs/RunFlags.md)

## 许可证

GPL-3.0，详见 [LICENSE](LICENSE)。

## 致谢

- 原始桌面项目：[MatsuriDayo/nekoray](https://github.com/MatsuriDayo/nekoray)
- 核心后端：[sing-box](https://github.com/SagerNet/sing-box)、`sing` 与 `proxorlib`
- 部分 UI 组件改编自 [Qv2ray](https://github.com/Qv2ray/Qv2ray)
- 依赖库：Qt、protobuf、yaml-cpp、zxing-cpp、QHotkey
