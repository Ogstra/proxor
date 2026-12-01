<div dir="rtl">

# Proxor

[![Latest release](https://img.shields.io/github/v/release/Ogstra/proxor?include_prereleases&label=release)](https://github.com/Ogstra/proxor/releases)
[![Downloads](https://img.shields.io/github/downloads/Ogstra/proxor/total?label=downloads)](https://github.com/Ogstra/proxor/releases)
[![License](https://img.shields.io/github/license/Ogstra/proxor)](LICENSE)

[English](README.md) | [简体中文](README_zh.md) | [Русский](README_ru.md) | **فارسی**

کلاینت دسکتاپ Qt بر پایه **sing-box** برای ویندوز، مک و لینوکس. دارای پشتیبانی از پروفایل‌ها، لینک‌های اشتراک (Subscription)، قوانین مسیریابی، حالت Tun و پروکسی سیستم.

<img width="717" height="559" alt="رابط کاربری Proxor" src="https://github.com/user-attachments/assets/d9b86402-7301-4e4e-971b-fef3ff2db247" />

## نصب

آخرین نسخه را از صفحه [GitHub Releases](https://github.com/Ogstra/proxor/releases) دانلود کنید. تمام نسخه‌ها به‌صورت خودکار با GitHub Actions ساخته می‌شوند و شامل فایل `SHA256SUMS` هستند.

### ویندوز

1. فایل `proxor-<version>-windows64.zip` را دانلود و از حالت فشرده خارج کنید.
2. فایل `proxor.exe` را اجرا کنید.

> [!NOTE]
> فایل‌های اجرایی فاقد امضای دیجیتال هستند، بنابراین ممکن است Windows SmartScreen در اولین اجرا هشدار نمایش دهد (روی **More info → Run anyway** کلیک کنید). می‌توانید اصالت فایل را با `SHA256SUMS` در صفحه انتشار بررسی کنید.

اگر ویندوز خطای نبود فایل‌های DLL را نمایش داد، بسته [Visual C++ Redistributable](https://aka.ms/vs/17/release/vc_redist.x64.exe) را نصب کنید.

### مک (Apple Silicon و Intel)

</div>

```bash
brew install --cask ogstra/tap/proxor
```

<div dir="rtl">

به‌روزرسانی:

</div>

```bash
brew upgrade --cask proxor
```

<div dir="rtl">

برای فعال‌سازی حالت Tun و پروکسی سیستم، یک بار رمز عبور مدیر سیستم (Administrator) جهت نصب یک سرویس پس‌زمینه کوچک درخواست می‌شود. جزئیات بیشتر: [Build macOS](docs/Build_macOS.md#tun-and-system-proxy).

### لینوکس (x86_64)

AppImage:

</div>

```bash
chmod +x proxor-<version>-linux64.AppImage
./proxor-<version>-linux64.AppImage
```

<div dir="rtl">

دبیان و اوبونتو:

</div>

```bash
sudo apt install ./proxor_<version>-1_amd64.deb
```

<div dir="rtl">

فدورا:

</div>

```bash
sudo dnf install ./proxor-<version>-1.fc44.x86_64.rpm
```

<div dir="rtl">

آرچ و CachyOS (بدون نیاز به AUR):

</div>

```bash
git clone --depth 1 https://github.com/Ogstra/proxor
cd proxor
./packaging/arch/build-from-release.sh v<version>
```

<div dir="rtl">

گزینه‌های بیشتر، checksumها و دسترسی‌های Tun: [Install on Linux](docs/Install_Linux.md).

## پیش‌نیازها

| سیستم‌عامل | پیش‌نیاز |
|---|---|
| ویندوز | Windows 10 (نسخه 1809 یا جدیدتر) یا Windows 11، نسخه 64 بیتی |
| مک | Apple Silicon: macOS 15 یا جدیدتر. Intel: macOS 12 یا جدیدتر |
| لینوکس | x86_64 |

## پروتکل‌های پشتیبانی‌شده

SOCKS (4/4a/5)، HTTP(S)، Shadowsocks، VMess، VLESS، Trojan، TUIC، NaiveProxy، Hysteria2، outbound سفارشی، کانفیگ سفارشی، هسته سفارشی.

## مستندات

- [Install on Linux](docs/Install_Linux.md)
- [Linux runtime guide](docs/Run_Linux.md)
- [Build Windows](docs/Build_Windows.md)
- [Build macOS](docs/Build_macOS.md)
- [Build Linux](docs/Build_Linux.md)
- [Build Core](docs/Build_Core.md)
- [Run flags](docs/RunFlags.md)

## مجوز

GPL-3.0. فایل [LICENSE](LICENSE) را ببینید.

## منابع و قدردانی

- پروژه دسکتاپ اصلی: [MatsuriDayo/nekoray](https://github.com/MatsuriDayo/nekoray)
- هسته پشتیبان: [sing-box](https://github.com/SagerNet/sing-box)، `sing` و `proxorlib`
- برخی اجزای رابط کاربری برگرفته از [Qv2ray](https://github.com/Qv2ray/Qv2ray)
- کتابخانه‌ها: Qt، protobuf، yaml-cpp، zxing-cpp، QHotkey

</div>
