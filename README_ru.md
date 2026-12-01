# Proxor

[![Latest release](https://img.shields.io/github/v/release/Ogstra/proxor?include_prereleases&label=release)](https://github.com/Ogstra/proxor/releases)
[![Downloads](https://img.shields.io/github/downloads/Ogstra/proxor/total?label=downloads)](https://github.com/Ogstra/proxor/releases)
[![License](https://img.shields.io/github/license/Ogstra/proxor)](LICENSE)

[English](README.md) | [简体中文](README_zh.md) | **Русский** | [فارسی](README_fa.md)

Десктопный Qt-клиент прокси на базе **sing-box** для Windows, macOS и Linux. Поддерживает профили, подписки, правила маршрутизации, режим Tun и системный прокси.

<img width="717" height="559" alt="Интерфейс Proxor" src="https://github.com/user-attachments/assets/d9b86402-7301-4e4e-971b-fef3ff2db247" />

## Установка

Скачайте последнюю версию на странице [GitHub Releases](https://github.com/Ogstra/proxor/releases). Каждый релиз собирается автоматически через GitHub Actions и содержит файл `SHA256SUMS`.

### Windows

1. Скачайте `proxor-<version>-windows64.zip` и распакуйте архив.
2. Запустите `proxor.exe`.

> [!NOTE]
> Бинарные файлы не подписаны цифровой подписью, поэтому при первом запуске Windows SmartScreen может показать предупреждение (нажмите **Подробнее → Выполнить в любом случае**). Архив можно проверить по `SHA256SUMS` на странице релиза.

Если Windows сообщает об отсутствии DLL, установите [Visual C++ Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe).

### macOS (Apple Silicon и Intel)

```bash
brew install --cask ogstra/tap/proxor
```

Обновление:

```bash
brew upgrade --cask proxor
```

При первом включении Tun или системного прокси система один раз запросит пароль администратора для установки небольшой фоновой службы. Подробнее: [Build macOS](docs/Build_macOS.md#tun-and-system-proxy).

### Linux (x86_64)

AppImage:

```bash
chmod +x proxor-<version>-linux64.AppImage
./proxor-<version>-linux64.AppImage
```

Debian и Ubuntu:

```bash
sudo apt install ./proxor_<version>-1_amd64.deb
```

Fedora:

```bash
sudo dnf install ./proxor-<version>-1.fc44.x86_64.rpm
```

Arch и CachyOS (без AUR):

```bash
git clone --depth 1 https://github.com/Ogstra/proxor
cd proxor
./packaging/arch/build-from-release.sh v<version>
```

Дополнительные варианты установки, контрольные суммы и права для Tun: [Install on Linux](docs/Install_Linux.md).

## Системные требования

| Система | Требования |
|---|---|
| Windows | Windows 10 (1809 или новее) либо Windows 11, 64-bit |
| macOS | Apple Silicon: macOS 15 и новее. Intel: macOS 12 и новее |
| Linux | x86_64 |

## Поддерживаемые протоколы

SOCKS (4/4a/5), HTTP(S), Shadowsocks, VMess, VLESS, Trojan, TUIC, NaiveProxy, Hysteria2, пользовательский outbound, пользовательский конфиг, пользовательское ядро.

## Документация

- [Install on Linux](docs/Install_Linux.md)
- [Linux runtime guide](docs/Run_Linux.md)
- [Build Windows](docs/Build_Windows.md)
- [Build macOS](docs/Build_macOS.md)
- [Build Linux](docs/Build_Linux.md)
- [Build Core](docs/Build_Core.md)
- [Run flags](docs/RunFlags.md)

## Лицензия

GPL-3.0. См. [LICENSE](LICENSE).

## Благодарности

- Оригинальный десктопный проект: [MatsuriDayo/nekoray](https://github.com/MatsuriDayo/nekoray)
- Бэкенд: [sing-box](https://github.com/SagerNet/sing-box), `sing` и `proxorlib`
- Элементы интерфейса адаптированы из [Qv2ray](https://github.com/Qv2ray/Qv2ray)
- Библиотеки: Qt, protobuf, yaml-cpp, zxing-cpp, QHotkey
