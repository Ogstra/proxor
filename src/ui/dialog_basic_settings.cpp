#include "dialog_basic_settings.h"
#include "ui_dialog_basic_settings.h"
#include "sub/ImportedCustomConfig.hpp"

#include "3rdparty/qv2ray/v2/ui/widgets/editors/w_JsonEditor.hpp"
#include "fmt/Preset.hpp"
#include "ui/ThemeManager.hpp"
#include "ui/Icon.hpp"
#include "ui/dialog_manage_routes.h"
#include "ui/dialog_vpn_settings.h"
#include "ui/dialog_ssid_settings.h"
#include "ui/dialog_hotkey.h"
#include "main/GuiUtils.hpp"
#include "main/ProxorGui.hpp"
#include "main/Translations.hpp"
#include "sys/AutoRun.hpp"
#include "platform/PlatformCapabilitiesApp.hpp"
#include "platform/CapabilityUi.hpp"

#include <QBoxLayout>
#include <QDialogButtonBox>

#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QEvent>
#include <QListWidget>
#include <QMessageBox>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QSignalBlocker>
#include <QColor>
#include <QPalette>
#include <QStandardItemModel>
#include <QTimer>
#ifdef Q_OS_MACOS
#include <QFile>
#include <QPushButton>
#include "platform/MacLoginItemPolicy.hpp"
#include "sys/macos/MacLoginItem.h"
#endif

namespace {
// On Windows the native style resolves light and dark from the OS setting itself, so the
// System theme has no mode to choose and the row is greyed out there. Every other platform
// reports that setting unreliably, so the mode stays selectable and Proxor applies the
// palette it asks for.
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
constexpr bool kSystemThemeFollowsOsMode = true;
#else
constexpr bool kSystemThemeFollowsOsMode = false;
#endif

int ThemeModeIndexForTheme(const QString &themeName) {
    // The suffix is read first: "System|Dark" carries a mode even though it normalizes to
    // the System theme.
    if (themeName.endsWith(QStringLiteral("|Light"), Qt::CaseInsensitive)) return 1;
    if (themeName.endsWith(QStringLiteral("|Dark"), Qt::CaseInsensitive)) return 2;
    if (themeManager->NormalizeTheme(themeName) == QStringLiteral("System")) return 0;
    if (themeName.endsWith(QStringLiteral("|System"), Qt::CaseInsensitive)) return 0;
    const auto normalized = themeManager->NormalizeTheme(themeName);
    if (normalized == QStringLiteral("FusionLight")) return 1;
    if (normalized == QStringLiteral("FusionDark") ||
        normalized == QStringLiteral("FusionArcDark") ||
        normalized == QStringLiteral("QDarkStyle")) {
        return 2;
    }
    return 0;
}

QString ThemeComboKeyForTheme(const QString &themeName) {
    const auto normalized = themeManager->NormalizeTheme(themeName);
    if (normalized == QStringLiteral("Fusion") ||
        normalized == QStringLiteral("FusionLight") ||
        normalized == QStringLiteral("FusionDark")) {
        return QStringLiteral("Fusion");
    }
    return normalized;
}

QString ResolveThemeSelection(const QString &comboTheme, int modeIndex) {
    if (comboTheme == QStringLiteral("Fusion")) {
        if (modeIndex == 1) return QStringLiteral("FusionLight");
        if (modeIndex == 2) return QStringLiteral("FusionDark");
        return QStringLiteral("Fusion");
    }
    if (comboTheme == QStringLiteral("System")) {
        if (kSystemThemeFollowsOsMode) return QStringLiteral("System");
        if (modeIndex == 1) return QStringLiteral("System|Light");
        if (modeIndex == 2) return QStringLiteral("System|Dark");
        return QStringLiteral("System");
    }
    if (comboTheme == QStringLiteral("QDarkStyle") || comboTheme == QStringLiteral("FusionArcDark")) {
        return comboTheme;
    }
    if (modeIndex == 1) return comboTheme + QStringLiteral("|Light");
    if (modeIndex == 2) return comboTheme + QStringLiteral("|Dark");
    return comboTheme + QStringLiteral("|System");
}

void RefreshThemeModeOptions(QComboBox *themeCombo, QComboBox *modeCombo) {
    const auto themeKey = themeCombo->currentData().toString();
    // These follow the OS setting only where the OS reports it to the native style.
    const bool systemModeOnly = kSystemThemeFollowsOsMode &&
                                (themeKey.compare(QStringLiteral("System"), Qt::CaseInsensitive) == 0 ||
                                 themeKey.compare(QStringLiteral("Windows"), Qt::CaseInsensitive) == 0);
    const bool darkModeOnly = themeKey.compare(QStringLiteral("QDarkStyle"), Qt::CaseInsensitive) == 0 ||
                              themeKey.compare(QStringLiteral("FusionArcDark"), Qt::CaseInsensitive) == 0;

    // Single-mode themes: disable the whole combo (reliably greyed by every
    // style, unlike per-item disabling).
    const bool singleMode = systemModeOnly || darkModeOnly;
    modeCombo->setEnabled(!singleMode);
    modeCombo->update();

    const int forcedIndex = systemModeOnly ? 0 : (darkModeOnly ? 2 : -1);
    if (forcedIndex >= 0 && modeCombo->currentIndex() != forcedIndex) {
        const QSignalBlocker blocker(modeCombo);
        modeCombo->setCurrentIndex(forcedIndex);
    }
}

QString SettingsListStyleForTheme(const QString &themeName) {
#ifdef Q_OS_MACOS
    // Dormant today: NormalizeTheme maps System to Fusion on macOS, so this branch only runs once the
    // native System theme is enabled again.
    if (themeManager->NormalizeTheme(themeName) == QStringLiteral("System")) {
        // Sidebar-like navigation that follows light/dark through palette roles.
        return QStringLiteral(
            "QListWidget{background:transparent;border:none;outline:0;}"
            "QListWidget::item{padding:5px 12px;margin:1px 6px;border-radius:6px;}"
            "QListWidget::item:selected{background:palette(highlight);color:palette(highlighted-text);}"
        );
    }
#endif
    QString style = QStringLiteral("QListWidget::item{padding:4px 10px;}");
    if (themeManager->NormalizeTheme(themeName) != QStringLiteral("System")) {
        style += QStringLiteral(
            "QListWidget::item:selected{background:palette(highlight);color:palette(highlighted-text);}"
            "QListWidget::item:selected:active{background:palette(highlight);color:palette(highlighted-text);}"
            "QListWidget::item:selected:!active{background:palette(highlight);color:palette(highlighted-text);}"
        );
    }
    return style;
}
}

class ExtraCoreWidget : public QWidget {
public:
    QString coreName;

    QLabel *label_name;
    MyLineEdit *lineEdit_path;
    QPushButton *pushButton_pick;

    explicit ExtraCoreWidget(QJsonObject *extraCore, const QString &coreName_,
                             QWidget *parent = nullptr)
        : QWidget(parent) {
        coreName = coreName_;
        label_name = new QLabel;
        label_name->setText(coreName);
        lineEdit_path = new MyLineEdit;
        lineEdit_path->setText(extraCore->value(coreName).toString());
        pushButton_pick = new QPushButton;
        pushButton_pick->setText(QObject::tr("Select"));
        auto layout = new QHBoxLayout;
        layout->addWidget(label_name);
        layout->addWidget(lineEdit_path);
        layout->addWidget(pushButton_pick);
        setLayout(layout);
        setContentsMargins(0, 0, 0, 0);
        //
        connect(pushButton_pick, &QPushButton::clicked, this, [=] {
            auto fn = QFileDialog::getOpenFileName(this, QObject::tr("Select"), QDir::currentPath(),
                                                   "", nullptr, QFileDialog::Option::ReadOnly);
            if (!fn.isEmpty()) {
                lineEdit_path->setText(fn);
            }
        });
        connect(lineEdit_path, &QLineEdit::textChanged, this, [=](const QString &newTxt) {
            extraCore->insert(coreName, newTxt);
        });
    }
};

DialogBasicSettings::DialogBasicSettings(QWidget *parent)
    : QDialog(parent), ui(new Ui::DialogBasicSettings) {
    ui->setupUi(this);
    ADD_ASTERISK(this);

    setWindowTitle(tr("Settings"));
    if (auto *grid = qobject_cast<QGridLayout *>(this->layout())) {
        grid->setContentsMargins(8, 8, 8, 8);
        grid->setSpacing(8);
    }
    ui->tabWidget->tabBar()->hide();
    ui->tabWidget->setDocumentMode(true);

    ui->verticalLayout->addWidget(ui->extra_core_box);
    if (const int extraCoreIdx = ui->tabWidget->indexOf(ui->tab_6); extraCoreIdx >= 0) {
        ui->tabWidget->removeTab(extraCoreIdx);
    }

    const auto hideButtonBox = [](QWidget *page) {
        page->setWindowFlags(Qt::Widget);
        if (auto *bb = page->findChild<QDialogButtonBox *>()) bb->hide();
    };
    auto *routingHost = new QWidget(this);
    routingHost->setObjectName(QStringLiteral("Routing"));
    auto *routingLay = new QVBoxLayout(routingHost);
    routingLay->setContentsMargins(0, 0, 0, 0);
    const int routingIdx = ui->tabWidget->addTab(routingHost, tr("Routing"));
    auto *vpnHost = new QWidget(this);
    vpnHost->setObjectName(QStringLiteral("Tun"));
    auto *vpnLay = new QVBoxLayout(vpnHost);
    vpnLay->setContentsMargins(0, 0, 0, 0);
    const int vpnIdx = ui->tabWidget->addTab(vpnHost, tr("Tun"));
    auto *ssidHost = new QWidget(this);
    ssidHost->setObjectName(QStringLiteral("On-Demand"));
    auto *ssidLay = new QVBoxLayout(ssidHost);
    ssidLay->setContentsMargins(0, 0, 0, 0);
    const int ssidIdx = ui->tabWidget->addTab(ssidHost, tr("On-Demand"));
    auto *hotkeyHost = new QWidget(this);
    hotkeyHost->setObjectName(QStringLiteral("Hotkeys"));
    auto *hotkeyLay = new QVBoxLayout(hotkeyHost);
    hotkeyLay->setContentsMargins(0, 0, 0, 0);
    const int hotkeyIdx = ui->tabWidget->addTab(hotkeyHost, tr("Hotkeys"));

    connect(ui->tabWidget, &QTabWidget::currentChanged, this, [=](int idx) {
        if (idx == routingIdx && m_routingPage == nullptr) {
            m_routingPage = new DialogManageRoutes(routingHost);
            hideButtonBox(m_routingPage);
            connect(m_routingPage, &DialogManageRoutes::activePageGeometryChanged, this, [this] {
                QTimer::singleShot(0, this, [this] { relayoutSettingsScroll(); });
            });
            routingLay->addWidget(m_routingPage);
        } else if (idx == vpnIdx && m_vpnPage == nullptr) {
            m_vpnPage = new DialogVPNSettings(vpnHost);
            hideButtonBox(m_vpnPage);
            vpnLay->addWidget(m_vpnPage);
        } else if (idx == ssidIdx && m_ssidPage == nullptr) {
            m_ssidPage = new DialogSSIDSettings(ssidHost);
            hideButtonBox(m_ssidPage);
            ssidLay->addWidget(m_ssidPage);
        } else if (idx == hotkeyIdx && m_hotkeyPage == nullptr) {
            m_hotkeyPage = new DialogHotkey(hotkeyHost);
            hideButtonBox(m_hotkeyPage);
            hotkeyLay->addWidget(m_hotkeyPage);
        }
    });

    m_settingsNav = new QListWidget(this);
    m_settingsNav->setAccessibleName(tr("Settings sections"));
    m_settingsNav->setObjectName(QStringLiteral("settingsNav"));
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        m_settingsNav->addItem(ui->tabWidget->tabText(i));
    }
    m_settingsNav->setCurrentRow(ui->tabWidget->currentIndex());
    m_settingsNav->setFrameShape(QFrame::NoFrame);
    m_settingsNav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_settingsNav->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_settingsNav->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    m_settingsNav->setStyleSheet(SettingsListStyleForTheme(ProxorGui::dataStore->theme));
    m_settingsNav->setFixedWidth(m_settingsNav->sizeHintForColumn(0) + 32);
    connect(m_settingsNav, &QListWidget::currentRowChanged, ui->tabWidget, &QTabWidget::setCurrentIndex);
    m_settingsScroll = new QScrollArea(this);
    m_settingsScroll->setFrameShape(QFrame::NoFrame);
    m_settingsScroll->setWidgetResizable(false);
    m_settingsScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_settingsScroll->setWidget(ui->tabWidget);
    m_settingsScroll->viewport()->installEventFilter(this);
    connect(ui->tabWidget, &QTabWidget::currentChanged, this, [this](int) {
        QTimer::singleShot(0, this, [this] { relayoutSettingsScroll(); });
    });
    connect(themeManager, &ThemeManager::themeChanged, this, [this](const QString &) {
        QTimer::singleShot(0, this, [this] { relayoutSettingsScroll(); });
    });
    connect(themeManager, &ThemeManager::themeChanged, this, [this](const QString &themeName) {
        m_settingsNav->setStyleSheet(SettingsListStyleForTheme(themeName));
    });
    if (auto *grid = qobject_cast<QGridLayout *>(this->layout())) {
        auto *navRow = new QHBoxLayout();
        navRow->setContentsMargins(0, 0, 0, 0);
        navRow->setSpacing(8);
        navRow->addWidget(m_settingsNav);
        navRow->addWidget(m_settingsScroll, 1);
        grid->addLayout(navRow, 2, 3);
    }
    resize(820, 560);

    // Common

    ui->log_level->addItems(QStringLiteral("trace debug info warn error fatal panic").split(" "));
    ui->mux_protocol->addItems({"h2mux", "smux", "yamux"});

    refresh_auth();

    D_LOAD_STRING(inbound_address)
    D_LOAD_COMBO_STRING(log_level)
    CACHE.custom_inbound = ProxorGui::dataStore->custom_inbound;
    D_LOAD_INT(inbound_socks_port)
    D_LOAD_INT(test_concurrent)
    D_LOAD_INT(test_download_timeout)
    D_LOAD_STRING(test_latency_url)
    D_LOAD_STRING(test_download_url)
    ui->ping_type->setCurrentIndex(ProxorGui::dataStore->ping_type);
    D_LOAD_BOOL(old_share_link_format)
    ui->start_with_system->setChecked(AutoRun_IsEnabled());
    {
        const auto autoStart = ProxorPlatform::CurrentCapability(ProxorPlatform::Capability::AutoStart);
        auto *autoStartNote = ProxorPlatform::MakeCapabilityNote(ui->start_with_system->parentWidget());
        ui->verticalLayout_app_behavior->insertWidget(ui->verticalLayout_app_behavior->indexOf(ui->start_with_system) + 1, autoStartNote);
        ProxorPlatform::ApplyCapability(ui->start_with_system, autoStart, autoStartNote);
        if (autoStart.support == ProxorPlatform::Support::Unsupported) ui->start_with_system->setChecked(false);
#ifdef Q_OS_MACOS
        // macOS has its own say over login items: show what it will really do and let the user fix it.
        mac_autostart_loaded = ui->start_with_system->isChecked();
        {
            const auto agent = ProxorPlatform::MacLaunchAgentFile(ProxorMac::LaunchAgentsDir(), ProxorPlatform::MacAutostartLabel());
            QStringList args;
            if (QFile f(agent); f.open(QIODevice::ReadOnly)) args = ProxorPlatform::ParseMacLaunchAgentArguments(f.readAll());
            const auto view = ProxorPlatform::DecideMacAutostartView(QFile::exists(agent), ProxorPlatform::MacLaunchAgentTarget(args),
                                                                     ProxorMac::CurrentAppBundlePath(), ProxorMac::LegacyAgentStatus(agent));
            if (!view.note.isEmpty()) {
                autoStartNote->setText(view.note);
                autoStartNote->setVisible(true);
            }
            if (view.needsAttention || autoStart.support == ProxorPlatform::Support::Unsupported) {
                auto *openLogin = new QPushButton(tr("Open Login Items Settings"), ui->start_with_system->parentWidget());
                ui->verticalLayout_app_behavior->insertWidget(ui->verticalLayout_app_behavior->indexOf(autoStartNote) + 1, openLogin);
                connect(openLogin, &QPushButton::clicked, this, [this] {
                    if (!ProxorMac::OpenLoginItemsSettings())
                        MessageBoxWarning(tr("Login Items"), tr("Could not open System Settings. Open %1 yourself.").arg(ProxorPlatform::MacLoginItemsLocation()));
                });
            }
        }
#endif

        const auto icmp = ProxorPlatform::CurrentCapability(ProxorPlatform::Capability::IcmpPing);
        if (icmp.support != ProxorPlatform::Support::Supported) {
            ui->ping_type->setItemData(1, icmp.reason, Qt::ToolTipRole);
            // The reason stays in tooltips only (no extra visible text): the item tooltip above, and the
            // combo box tooltip/accessible description while the unsupported ICMP item is selected.
            auto refreshIcmpNote = [this, icmp](int index) {
                const QString reason = index == 1 ? icmp.reason : QString();
                ui->ping_type->setToolTip(reason);
                ui->ping_type->setAccessibleDescription(reason);
            };
            connect(ui->ping_type, QOverload<int>::of(&QComboBox::currentIndexChanged), this, refreshIcmpNote);
            refreshIcmpNote(ui->ping_type->currentIndex());
        }
    }
    ui->remember_enable->setChecked(ProxorGui::dataStore->remember_enable);
    ui->allow_lan->setChecked(QStringList{"::", "0.0.0.0"}.contains(ProxorGui::dataStore->inbound_address));

    connect(ui->custom_inbound_edit, &QPushButton::clicked, this, [=] {
        C_EDIT_JSON_ALLOW_EMPTY(custom_inbound)
    });

#ifdef Q_OS_WIN
    connect(ui->sys_proxy_format, &QPushButton::clicked, this, [=] {
        bool ok;
        auto str = QInputDialog::getItem(this, ui->sys_proxy_format->text() + " (Windows)",
                                         tr("Advanced system proxy settings. Please select a format."),
                                         Preset::Windows::system_proxy_format,
                                         Preset::Windows::system_proxy_format.indexOf(ProxorGui::dataStore->system_proxy_format),
                                         false, &ok);
        if (ok) ProxorGui::dataStore->system_proxy_format = str;
    });
#else
    ui->sys_proxy_format->hide();
#endif

    // Style
    D_LOAD_BOOL(check_update_on_start)
    D_LOAD_BOOL(check_include_pre)
#ifdef Q_OS_MACOS
    {
        // Every Proxor release is a prerelease, so on macOS the update check always includes them.
        const auto preNote = PrereleaseSettingNote(ProxorGui::CurrentPackageMode());
        ui->check_include_pre->setChecked(true);
        ui->check_include_pre->setEnabled(false);
        ui->check_include_pre->setToolTip(preNote);
        auto *preLabel = ProxorPlatform::MakeCapabilityNote(ui->check_include_pre->parentWidget());
        if (auto *box = qobject_cast<QBoxLayout *>(ui->check_include_pre->parentWidget()->layout()))
            box->insertWidget(box->indexOf(ui->check_include_pre) + 1, preLabel);
        preLabel->setText(preNote);
        preLabel->setVisible(true);
    }
#endif
    D_LOAD_BOOL(start_minimal)
    {
        const auto tray = ProxorPlatform::CurrentCapability(ProxorPlatform::Capability::SystemTray);
        auto *trayNote = ProxorPlatform::MakeCapabilityNote(ui->start_minimal->parentWidget());
        if (auto *box = qobject_cast<QBoxLayout *>(ui->start_minimal->parentWidget()->layout()))
            box->insertWidget(box->indexOf(ui->start_minimal) + 1, trayNote);
        ProxorPlatform::ApplyCapability(ui->start_minimal, tray, trayNote);
    }
    D_LOAD_INT(max_log_line)
    //
    if (ProxorGui::dataStore->traffic_loop_interval == 500) {
        ui->rfsh_r->setCurrentIndex(0);
    } else if (ProxorGui::dataStore->traffic_loop_interval == 1000) {
        ui->rfsh_r->setCurrentIndex(1);
    } else if (ProxorGui::dataStore->traffic_loop_interval == 2000) {
        ui->rfsh_r->setCurrentIndex(2);
    } else if (ProxorGui::dataStore->traffic_loop_interval == 3000) {
        ui->rfsh_r->setCurrentIndex(3);
    } else if (ProxorGui::dataStore->traffic_loop_interval == 5000) {
        ui->rfsh_r->setCurrentIndex(4);
    } else {
        ui->rfsh_r->setCurrentIndex(5);
    }
    //
    ui->theme->clear();
    for (const auto &themeOption: themeManager->AvailableThemes()) {
        ui->theme->addItem(themeOption.second, themeOption.first);
    }

    const auto storedTheme = ProxorGui::dataStore->theme;
    const auto currentTheme = themeManager->NormalizeTheme(storedTheme);
    const int currentThemeIndex = ui->theme->findData(ThemeComboKeyForTheme(currentTheme));
    if (currentThemeIndex >= 0) {
        ui->theme->setCurrentIndex(currentThemeIndex);
    }
    ui->theme_mode->setCurrentIndex(ThemeModeIndexForTheme(storedTheme));
#ifdef Q_OS_MACOS
    {
        // The System (native macOS) theme is hidden on macOS; say what is used instead.
        auto *themeNote = ProxorPlatform::MakeCapabilityNote(ui->theme_mode->parentWidget());
        if (auto *box = qobject_cast<QBoxLayout *>(ui->theme_mode->parentWidget()->layout()))
            box->addWidget(themeNote);
        themeNote->setText(tr("The native macOS (System) theme is not available yet. Fusion is the default and "
                              "follows the macOS light/dark appearance when Mode is System."));
        themeNote->setVisible(true);
    }
#endif
    ui->ui_language->addItem(tr("Auto (system language)"), QString());
    for (const auto &language: ProxorI18n::AvailableLanguages()) {
        ui->ui_language->addItem(language.second, language.first);
    }
    if (const int languageIndex = ui->ui_language->findData(ProxorGui::dataStore->ui_language); languageIndex >= 0) {
        ui->ui_language->setCurrentIndex(languageIndex);
    }
    ui->ui_language->setToolTip(tr("Takes effect after Proxor restarts."));

    RefreshThemeModeOptions(ui->theme, ui->theme_mode);
    // Re-run once shown so the disabled combo repaints greyed (the construction
    // -time call runs before the widget is visible, so its repaint is a no-op).
    QTimer::singleShot(0, this, [this] { RefreshThemeModeOptions(ui->theme, ui->theme_mode); });

    connect(ui->theme, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=](int index) {
        const auto comboThemeName = ui->theme->itemData(index).toString();
        RefreshThemeModeOptions(ui->theme, ui->theme_mode);
        const auto themeName = ResolveThemeSelection(comboThemeName, ui->theme_mode->currentIndex());
        if (themeName.isEmpty()) return;
        const QSignalBlocker blocker(ui->theme_mode);
        ui->theme_mode->setCurrentIndex(ThemeModeIndexForTheme(themeName));
        themeManager->ApplyTheme(themeName);
        ProxorGui::dataStore->theme = themeName;
        ProxorGui::dataStore->Save();
        // Re-run after applying so the greyed state uses the new palette.
        RefreshThemeModeOptions(ui->theme, ui->theme_mode);
        repaint();
        mainwindow->repaint();
    });

    connect(ui->theme_mode, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [=](int index) {
        const auto comboThemeName = ui->theme->currentData().toString();
        const auto themeName = ResolveThemeSelection(comboThemeName, index);
        const int themeIndex = ui->theme->findData(ThemeComboKeyForTheme(themeName));
        if (themeIndex >= 0) {
            const QSignalBlocker blocker(ui->theme);
            ui->theme->setCurrentIndex(themeIndex);
        }
        themeManager->ApplyTheme(themeName);
        ProxorGui::dataStore->theme = themeName;
        ProxorGui::dataStore->Save();
        RefreshThemeModeOptions(ui->theme, ui->theme_mode);
        repaint();
        mainwindow->repaint();
    });

    // Subscription

    ui->user_agent->setText(ProxorGui::dataStore->user_agent);
    ui->user_agent->setPlaceholderText(ProxorGui::dataStore->GetUserAgent(true));
    D_LOAD_BOOL(ua_include_cpu)
    D_LOAD_BOOL(ua_include_hwid)
    D_LOAD_BOOL(ua_include_computer)
    D_LOAD_BOOL(ua_include_username)
#ifdef Q_OS_MACOS
    // On macOS X-Device-Model is always the hardware model identifier, so these two options
    // have no effect there. Hidden rather than left lying; their stored values are kept.
    ui->ua_include_computer->setVisible(false);
    ui->ua_include_username->setVisible(false);
#endif
#ifdef Q_OS_MACOS
    {
        // Menu-bar icon: colored (status colors) or monochrome template glyph. macOS only; applied
        // live through the UpdateDataStore message handled in MainWindow.
        auto *trayColored = new QCheckBox(tr("Colored menu bar icon"), ui->tray_icon_box);
        trayColored->setObjectName(QStringLiteral("tray_icon_colored"));
        trayColored->setToolTip(tr("Off: a monochrome icon that follows the light/dark menu bar."));
        trayColored->setChecked(ProxorGui::dataStore->tray_icon_colored);
        ui->horizontalLayout_tray_icon->insertWidget(1, trayColored);
        auto *traySpeed = new QCheckBox(tr("Show speed in the menu bar"), ui->tray_icon_box);
        traySpeed->setObjectName(QStringLiteral("tray_speed_view"));
        traySpeed->setToolTip(tr("Shows the live upload and download speed next to the icon while a profile is running."));
        traySpeed->setChecked(ProxorGui::dataStore->tray_speed_view);
        ui->horizontalLayout_tray_icon->insertWidget(2, traySpeed);
    }
#endif
    D_LOAD_BOOL(sub_use_proxy)
    D_LOAD_BOOL(sub_clear)
    D_LOAD_BOOL(sub_insecure)
    ui->import_custom_config->setCurrentIndex(
        static_cast<int>(ProxorGui_sub::ImportedCustomConfigPolicyFromInt(ProxorGui::dataStore->import_custom_config)));
    D_LOAD_BOOL(sub_update_on_start)
    D_LOAD_INT_ENABLE(sub_auto_update, sub_auto_update_enable)

    // Core

    ui->groupBox_core->setTitle(software_core_name);
    D_LOAD_BOOL(core_enable_color)
    //
    CACHE.extraCore = QString2QJsonObject(ProxorGui::dataStore->extraCore->core_map);
    if (!CACHE.extraCore.contains("naive")) CACHE.extraCore.insert("naive", "");
    if (!CACHE.extraCore.contains("hysteria2")) CACHE.extraCore.insert("hysteria2", "");
    if (!CACHE.extraCore.contains("tuic")) CACHE.extraCore.insert("tuic", "");
    //
    auto extra_core_layout = ui->extra_core_box->layout();
    for (const auto &s: CACHE.extraCore.keys()) {
        extra_core_layout->addWidget(new ExtraCoreWidget(&CACHE.extraCore, s));
    }
    //
    connect(ui->extra_core_add, &QPushButton::clicked, this, [=] {
        bool ok;
        auto s = QInputDialog::getText(nullptr, tr("Add"),
                                       tr("Please input the core name."),
                                       QLineEdit::Normal, "", &ok)
                     .trimmed();
        if (s.isEmpty() || !ok) return;
        if (CACHE.extraCore.contains(s)) return;
        extra_core_layout->addWidget(new ExtraCoreWidget(&CACHE.extraCore, s));
        CACHE.extraCore.insert(s, "");
    });
    connect(ui->extra_core_del, &QPushButton::clicked, this, [=] {
        bool ok;
        auto s = QInputDialog::getItem(nullptr, tr("Delete"),
                                       tr("Please select the core name."),
                                       CACHE.extraCore.keys(), 0, false, &ok);
        if (s.isEmpty() || !ok) return;
        for (int i = 0; i < extra_core_layout->count(); i++) {
            auto item = extra_core_layout->itemAt(i);
            auto ecw = dynamic_cast<ExtraCoreWidget *>(item->widget());
            if (ecw != nullptr && ecw->coreName == s) {
                ecw->deleteLater();
                CACHE.extraCore.remove(s);
                return;
            }
        }
    });

    // Mux
    D_LOAD_INT(mux_concurrency)
    D_LOAD_COMBO_STRING(mux_protocol)
    D_LOAD_BOOL(mux_padding)
    D_LOAD_BOOL(mux_default_on)

    // Security

    ui->utlsFingerprint->addItems(Preset::SingBox::UtlsFingerPrint);

    D_LOAD_BOOL(skip_cert)
    ui->utlsFingerprint->setCurrentText(ProxorGui::dataStore->utlsFingerprint);
}

DialogBasicSettings::~DialogBasicSettings() {
    delete ui;
}

void DialogBasicSettings::accept() {
    // Common

    D_SAVE_STRING(inbound_address)
    D_SAVE_COMBO_STRING(log_level)
    ProxorGui::dataStore->custom_inbound = CACHE.custom_inbound;
    D_SAVE_INT(inbound_socks_port)
    D_SAVE_INT(test_concurrent)
    D_SAVE_INT(test_download_timeout)
    D_SAVE_STRING(test_latency_url)
    D_SAVE_STRING(test_download_url)
    ProxorGui::dataStore->ping_type = ui->ping_type->currentIndex();
    D_SAVE_BOOL(old_share_link_format)
#ifdef Q_OS_MACOS
    // Only a real change touches the login agent: saving other settings must not rewrite or delete it.
    if (ProxorPlatform::IsUsable(ProxorPlatform::CurrentCapability(ProxorPlatform::Capability::AutoStart)) &&
        ui->start_with_system->isChecked() != mac_autostart_loaded)
        AutoRun_SetEnabled(ui->start_with_system->isChecked());
#else
    if (ProxorPlatform::IsUsable(ProxorPlatform::CurrentCapability(ProxorPlatform::Capability::AutoStart)))
        AutoRun_SetEnabled(ui->start_with_system->isChecked());
#endif
    ProxorGui::dataStore->remember_enable = ui->remember_enable->isChecked();
    ProxorGui::dataStore->inbound_address = ui->allow_lan->isChecked() ? "::" : "127.0.0.1";

    // Style

    D_SAVE_BOOL(check_update_on_start)
    D_SAVE_BOOL(check_include_pre)
    D_SAVE_BOOL(start_minimal)
    D_SAVE_INT(max_log_line)
    if (const auto language = ui->ui_language->currentData().toString(); language != ProxorGui::dataStore->ui_language) {
        ProxorGui::dataStore->ui_language = language;
        CACHE.needRestart = true;
    }

    if (ProxorGui::dataStore->max_log_line <= 0) {
        ProxorGui::dataStore->max_log_line = 200;
    }

    if (ui->rfsh_r->currentIndex() == 0) {
        ProxorGui::dataStore->traffic_loop_interval = 500;
    } else if (ui->rfsh_r->currentIndex() == 1) {
        ProxorGui::dataStore->traffic_loop_interval = 1000;
    } else if (ui->rfsh_r->currentIndex() == 2) {
        ProxorGui::dataStore->traffic_loop_interval = 2000;
    } else if (ui->rfsh_r->currentIndex() == 3) {
        ProxorGui::dataStore->traffic_loop_interval = 3000;
    } else if (ui->rfsh_r->currentIndex() == 4) {
        ProxorGui::dataStore->traffic_loop_interval = 5000;
    } else {
        ProxorGui::dataStore->traffic_loop_interval = 0;
    }

    // Subscription

    if (ui->sub_auto_update_enable->isChecked()) {
        TM_auto_update_subsctiption_Reset_Minute(ui->sub_auto_update->text().toInt());
    } else {
        TM_auto_update_subsctiption_Reset_Minute(0);
    }

    ProxorGui::dataStore->user_agent = ui->user_agent->text();
    D_SAVE_BOOL(ua_include_cpu)
    D_SAVE_BOOL(ua_include_hwid)
    D_SAVE_BOOL(ua_include_computer)
    D_SAVE_BOOL(ua_include_username)
#ifdef Q_OS_MACOS
    if (auto *trayColored = findChild<QCheckBox *>(QStringLiteral("tray_icon_colored"))) {
        ProxorGui::dataStore->tray_icon_colored = trayColored->isChecked();
    }
    if (auto *traySpeed = findChild<QCheckBox *>(QStringLiteral("tray_speed_view"))) {
        ProxorGui::dataStore->tray_speed_view = traySpeed->isChecked();
    }
#endif
    D_SAVE_BOOL(sub_use_proxy)
    D_SAVE_BOOL(sub_clear)
    D_SAVE_BOOL(sub_insecure)
    ProxorGui::dataStore->import_custom_config = ui->import_custom_config->currentIndex();
    D_SAVE_BOOL(sub_update_on_start)
    D_SAVE_INT_ENABLE(sub_auto_update, sub_auto_update_enable)

    // Core
    D_SAVE_BOOL(core_enable_color)
    ProxorGui::dataStore->extraCore->core_map = QJsonObject2QString(CACHE.extraCore, true);

    // Mux
    D_SAVE_INT(mux_concurrency)
    D_SAVE_COMBO_STRING(mux_protocol)
    D_SAVE_BOOL(mux_padding)
    D_SAVE_BOOL(mux_default_on)

    // Security

    D_SAVE_BOOL(skip_cert)
    ProxorGui::dataStore->utlsFingerprint = ui->utlsFingerprint->currentText();

    // 停止刷新前清空记录。
    if (ProxorGui::dataStore->traffic_loop_interval == 0) {
        MW_dialog_message("", "ClearConnectionList");
    }

    QStringList str{"UpdateDataStore"};
    if (CACHE.needRestart) str << "NeedRestart";
    if (m_routingPage && !m_routingPage->save(str)) return;
    if (m_vpnPage && !m_vpnPage->save(str)) return;
    if (m_ssidPage && !m_ssidPage->save(str)) return;
    if (m_hotkeyPage && !m_hotkeyPage->save(str)) return;
    MW_dialog_message(Dialog_DialogBasicSettings, str.join(","));
    QDialog::accept();
}

void DialogBasicSettings::relayoutSettingsScroll() {
    if (m_settingsScroll == nullptr) return;
    auto *page = ui->tabWidget->currentWidget();
    const int w = m_settingsScroll->viewport()->width();
    int h = ui->tabWidget->sizeHint().height();
    if (page != nullptr) {
        h = qMax(page->sizeHint().height(), page->minimumSizeHint().height()) + 12;
        if (m_routingPage != nullptr && page->findChild<DialogManageRoutes *>() == m_routingPage) {
            h = m_routingPage->activePageHeightHint() + 12;
            const int viewportHeight = m_settingsScroll->viewport()->height();
            if (viewportHeight > 0) h = viewportHeight;
        }
    }
    ui->tabWidget->resize(qMax(w, 0), qMax(h, 0));
}

bool DialogBasicSettings::eventFilter(QObject *watched, QEvent *event) {
    if (m_settingsScroll != nullptr && watched == m_settingsScroll->viewport() &&
        event->type() == QEvent::Resize) {
        relayoutSettingsScroll();
    }
    return QDialog::eventFilter(watched, event);
}

void DialogBasicSettings::selectSection(const QString &key) {
    if (m_settingsNav == nullptr) return;
    // By page object name, not the tab title: the title is translated.
    for (int i = 0; i < ui->tabWidget->count(); ++i) {
        if (ui->tabWidget->widget(i)->objectName() == key) {
            m_settingsNav->setCurrentRow(i);
            break;
        }
    }
}

// slots

void DialogBasicSettings::changeEvent(QEvent *event) {
    QDialog::changeEvent(event);
    // The lock icons are tinted with the palette text color: tint again when the palette changes.
    // (isVisible: palette events also arrive while the dialog is still being constructed.)
    if (isVisible() && (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange)) {
        refresh_auth();
    }
}

void DialogBasicSettings::refresh_auth() {
    ui->inbound_auth->setText({});
    if (ProxorGui::dataStore->inbound_auth->NeedAuth()) {
        ui->inbound_auth->setIcon(Icon::GetMaterialIcon("lock-outline"));
    } else {
        ui->inbound_auth->setIcon(Icon::GetMaterialIcon("lock-open-outline"));
    }
}

void DialogBasicSettings::on_set_custom_icon_clicked() {
    auto title = ui->set_custom_icon->text();
    QString user_icon_path = "./" + software_name.toLower() + ".png";
    auto c = QMessageBox::question(this, title, tr("Please select a PNG file."),
                                   tr("Select"), tr("Reset"), tr("Cancel"), 2, 2);
    if (c == 0) {
        auto fn = QFileDialog::getOpenFileName(this, QObject::tr("Select"), QDir::currentPath(),
                                               "*.png", nullptr, QFileDialog::Option::ReadOnly);
        QImage img(fn);
        if (img.isNull() || img.height() != img.width()) {
            MessageBoxWarning(title, tr("Please select a valid square image."));
            return;
        }
        QFile::remove(user_icon_path);
        QFile::copy(fn, user_icon_path);
    } else if (c == 1) {
        QFile::remove(user_icon_path);
    } else {
        return;
    }
    MW_dialog_message(Dialog_DialogBasicSettings, "UpdateIcon");
}

void DialogBasicSettings::on_inbound_auth_clicked() {
    auto w = new QDialog(this);
    w->setWindowTitle(tr("Inbound Auth"));
    auto layout = new QGridLayout;
    w->setLayout(layout);
    //
    auto user_l = new QLabel(tr("Username"));
    auto pass_l = new QLabel(tr("Password"));
    auto user = new MyLineEdit;
    auto pass = new MyLineEdit;
    user->setText(ProxorGui::dataStore->inbound_auth->username);
    pass->setText(ProxorGui::dataStore->inbound_auth->password);
    //
    layout->addWidget(user_l, 0, 0);
    layout->addWidget(user, 0, 1);
    layout->addWidget(pass_l, 1, 0);
    layout->addWidget(pass, 1, 1);
    auto box = new QDialogButtonBox;
    box->setOrientation(Qt::Horizontal);
    box->setStandardButtons(QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
    connect(box, &QDialogButtonBox::accepted, w, [=] {
        ProxorGui::dataStore->inbound_auth->username = user->text();
        ProxorGui::dataStore->inbound_auth->password = pass->text();
        MW_dialog_message(Dialog_DialogBasicSettings, "UpdateDataStore");
        w->accept();
    });
    connect(box, &QDialogButtonBox::rejected, w, &QDialog::reject);
    layout->addWidget(box, 2, 1);
    //
    w->exec();
    w->deleteLater();
    refresh_auth();
}

void DialogBasicSettings::on_core_settings_clicked() {
    auto w = new QDialog(this);
    w->setWindowTitle(software_core_name + " Core Options");
    auto layout = new QGridLayout;
    w->setLayout(layout);
    //
    auto line = -1;
    QCheckBox *core_box_enable_clash_api;
    MyLineEdit *core_box_clash_api;
    MyLineEdit *core_box_clash_api_secret;
    MyLineEdit *core_box_underlying_dns;
    //
    auto core_box_underlying_dns_l = new QLabel(tr("Override underlying DNS"));
    core_box_underlying_dns = new MyLineEdit;
    core_box_underlying_dns->setText(ProxorGui::dataStore->core_box_underlying_dns);
    core_box_underlying_dns->setMinimumWidth(300);
    layout->addWidget(core_box_underlying_dns_l, ++line, 0);
    layout->addWidget(core_box_underlying_dns, line, 1);
    //
    auto core_box_enable_clash_api_l = new QLabel(tr("Enable Clash API"));
    core_box_enable_clash_api = new QCheckBox;
    core_box_enable_clash_api->setChecked(ProxorGui::dataStore->core_box_clash_api > 0);
    layout->addWidget(core_box_enable_clash_api_l, ++line, 0);
    layout->addWidget(core_box_enable_clash_api, line, 1);
    //
    auto core_box_clash_api_l = new QLabel(tr("Clash API Listen Port"));
    core_box_clash_api = new MyLineEdit;
    core_box_clash_api->setText(Int2String(std::abs(ProxorGui::dataStore->core_box_clash_api)));
    layout->addWidget(core_box_clash_api_l, ++line, 0);
    layout->addWidget(core_box_clash_api, line, 1);
    //
    auto core_box_clash_api_secret_l = new QLabel(tr("Clash API Secret"));
    core_box_clash_api_secret = new MyLineEdit;
    core_box_clash_api_secret->setText(ProxorGui::dataStore->core_box_clash_api_secret);
    layout->addWidget(core_box_clash_api_secret_l, ++line, 0);
    layout->addWidget(core_box_clash_api_secret, line, 1);
    //
    auto box = new QDialogButtonBox;
    box->setOrientation(Qt::Horizontal);
    box->setStandardButtons(QDialogButtonBox::Cancel | QDialogButtonBox::Ok);
    connect(box, &QDialogButtonBox::accepted, w, [=] {
        ProxorGui::dataStore->core_box_underlying_dns = core_box_underlying_dns->text();
        ProxorGui::dataStore->core_box_clash_api = core_box_clash_api->text().toInt() * (core_box_enable_clash_api->isChecked() ? 1 : -1);
        ProxorGui::dataStore->core_box_clash_api_secret = core_box_clash_api_secret->text();
        MW_dialog_message(Dialog_DialogBasicSettings, "UpdateDataStore");
        w->accept();
    });
    connect(box, &QDialogButtonBox::rejected, w, &QDialog::reject);
    layout->addWidget(box, ++line, 1);
    //
    ADD_ASTERISK(w)
    w->exec();
    w->deleteLater();
    refresh_auth();
}
