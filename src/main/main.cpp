#include <csignal>

#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QFileInfo>
#include <QIcon>
#include <QStandardPaths>
#include <QLocalSocket>
#include <QLocalServer>
#include <QThread>

#include "3rdparty/RunGuard.hpp"
#include "main/ProxorGui.hpp"
#include "main/Translations.hpp"
#include "sys/AutoRun.hpp"
#include "sys/DesktopPortal.hpp"
#include "sys/LogFile.hpp"

#include "ui/mainwindow_interface.h"

#ifdef Q_OS_WIN
#include "sys/windows/MiniDump.h"
#endif

void signal_handler(int signum) {
    if (qApp) {
        GetMainWindow()->on_commitDataRequest();
        qApp->exit();
    }
}


#define LOCAL_SERVER_PREFIX "proxorlocalserver-"

int main(int argc, char* argv[]) {
    // Core dump
#ifdef Q_OS_WIN
    Windows_SetCrashHandler();
#endif

    // pre-init QApplication
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0) && QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
    QApplication::setAttribute(Qt::AA_DisableWindowContextHelpButton);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 7, 0)
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
#endif
    QApplication::setQuitOnLastWindowClosed(false);
    QApplication a(argc, argv);
#ifdef Q_OS_LINUX
    // The window's app id (Wayland) must name the installed .desktop file, or the dock shows a generic icon
    // and does not group the window with the launcher. Flatpak installs it under the app id.
    const QString flatpakId = qEnvironmentVariable("FLATPAK_ID");
    QGuiApplication::setDesktopFileName(flatpakId.isEmpty() ? QStringLiteral("proxor") : flatpakId);
#endif
    // Probe the desktop portals on a worker thread while the app starts (no-op on Windows/macOS).
    ProxorDesktop::StartPortalProbe();
    // The tray icon is initialized later; set this now so Linux taskbars identify the
    // first top-level window even while the proxy is inactive.
#ifndef Q_OS_MACOS // on macOS the Dock shows the app bundle icon; a window icon would replace it while running
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/proxor/proxor.png")));
#endif

    // Clean
    const auto packageRoot = ProxorGui::PackageRootPath();
    // An AppImage runs from a read-only FUSE mount, and a per-machine install can sit under
    // a read-only prefix. Portable mode keeps its working directory beside the executable,
    // so these housekeeping writes -- and later the config directory itself -- fail with
    // "No permissions to write ...". Decide once, here, and degrade instead of dying.
    const bool packageRootWritable = QFileInfo(packageRoot).isWritable();
    QDir::setCurrent(packageRoot);
    if (packageRootWritable) {
        if (QFile::exists("updater.old")) {
            QFile::remove("updater.old");
        }
        // macOS has no launcher or updater, and the package root is inside the signed
        // .app, so the symlink would dangle and invalidate the bundle seal.
#if !defined(Q_OS_WIN) && !defined(Q_OS_MACOS)
        if (!QFile::exists("updater")) {
            QFile::link("launcher", "updater");
        }
#endif
    }

    // Flags
    const auto commandLineArguments = QCoreApplication::arguments();
    if (commandLineArguments.contains("-many")) ProxorGui::dataStore->flag_many = true;
    if (commandLineArguments.contains("-appdata")) {
        ProxorGui::dataStore->flag_use_appdata = true;
        int appdataIndex = commandLineArguments.indexOf("-appdata");
        if (commandLineArguments.size() > appdataIndex + 1 && !commandLineArguments.at(appdataIndex + 1).startsWith("-")) {
            ProxorGui::dataStore->appdataDir = commandLineArguments.at(appdataIndex + 1);
        }
    }
    if (commandLineArguments.contains("-tray")) ProxorGui::dataStore->flag_tray = true;
    if (commandLineArguments.contains("-debug")) ProxorGui::dataStore->flag_debug = true;
    if (commandLineArguments.contains("-flag_restart_tun_on")) ProxorGui::dataStore->flag_restart_tun_on = true;
    if (commandLineArguments.contains("-flag_reorder")) ProxorGui::dataStore->flag_reorder = true;
#ifdef NKR_CPP_USE_APPDATA
    ProxorGui::dataStore->flag_use_appdata = true; // Example: Package & MacOS
#endif
#ifdef NKR_CPP_DEBUG
    ProxorGui::dataStore->flag_debug = true;
#endif

    // Falling back here rather than at the flag parsing above keeps an explicit -appdata
    // authoritative: this only forces the fallback when portable mode is impossible.
    if (!packageRootWritable) ProxorGui::dataStore->flag_use_appdata = true;

    // dirs & clean
    auto wd = QDir(packageRoot);
    if (ProxorGui::dataStore->flag_use_appdata) {
        QCoreApplication::setApplicationName("proxor");
        if (!ProxorGui::dataStore->appdataDir.isEmpty()) {
            wd.setPath(ProxorGui::dataStore->appdataDir);
        } else {
            wd.setPath(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation));
        }
    }
    if (!wd.exists()) wd.mkpath(wd.absolutePath());
    if (!wd.exists("config")) wd.mkdir("config");
    QDir::setCurrent(wd.absoluteFilePath("config"));
    QDir("temp").removeRecursively();

    // Before anything can log: until this existed the log lived only in the in-app
    // widget, so a crash took its own explanation with it.
    ProxorGui_log::Init();

    // Not debug-only: this is the only end-to-end assertion the native package tests
    // can make that detection actually read the installed marker, by grepping the
    // installed app's own log for this exact line inside a deb/rpm test container.
    ProxorGui_log::Write(ProxorGui_log::Level::Info,
                          "Install channel: " + PackageModeName(ProxorGui::CurrentPackageMode()));

    // dispatchers
    DS_cores = new QThread;
    DS_cores->start();

    // RunGuard
    RunGuard guard("proxor" + wd.absolutePath());
    quint64 guard_data_in = GetRandomUint64();
    quint64 guard_data_out = 0;
    if (!ProxorGui::dataStore->flag_many && !guard.tryToRun(&guard_data_in)) {
        // Some Good System
        if (guard.isAnotherRunning(&guard_data_out)) {
            // Wake up a running instance
            QLocalSocket socket;
            socket.connectToServer(LOCAL_SERVER_PREFIX + Int2String(guard_data_out));
            qDebug() << socket.fullServerName();
            if (!socket.waitForConnected(500)) {
                qDebug() << "Failed to wake a running instance.";
                return 0;
            }
            qDebug() << "connected to local server, try to raise another program";
            socket.write("1");
            socket.waitForBytesWritten(500);
            socket.waitForDisconnected(500);
            return 0;
        }
        // Some Bad System
        QMessageBox::warning(nullptr, "Proxor", "RunGuard disallow to run, use -many to force start.");
        return 0;
    }
    MF_release_runguard = [&] { guard.release(); };

// icons
#if (QT_VERSION >= QT_VERSION_CHECK(5, 11, 0))
    QIcon::setFallbackSearchPaths(QStringList{
        ":/proxor",
        ":/icon",
    });
#endif

    // icon for no theme
    if (QIcon::themeName().isEmpty()) {
        QIcon::setThemeName("breeze");
    }

    // Dir
    QDir dir;
    bool dir_success = true;
    if (!dir.exists("profiles")) {
        dir_success &= dir.mkdir("profiles");
    }
    if (!dir.exists("groups")) {
        dir_success &= dir.mkdir("groups");
    }
    if (!dir.exists(ROUTES_PREFIX_NAME)) {
        dir_success &= dir.mkdir(ROUTES_PREFIX_NAME);
    }
    if (!dir_success) {
        QMessageBox::warning(nullptr, "Error", "No permission to write " + dir.absolutePath());
        return 1;
    }

    // Load dataStore
    switch (ProxorGui::coreType) {
        case ProxorGui::CoreType::SING_BOX:
            ProxorGui::dataStore->fn = "groups/proxor.json";
            break;
        default:
            MessageBoxWarning("Error", "Unknown coreType.");
            return 0;
    }
    auto isLoaded = ProxorGui::dataStore->Load();
    // Before any window or translated string exists: the language applies to the whole session.
    ProxorI18n::Install(ProxorGui::dataStore->ui_language);
    auto normalizeVersion = [](QString version) {
        version = SubStrBefore(version, "-").trimmed();
        return version;
    };
    auto versionLessThan = [&](QString lhs, QString rhs) {
        const auto left = normalizeVersion(lhs).split(".");
        const auto right = normalizeVersion(rhs).split(".");
        const int count = qMax(left.count(), right.count());
        for (int i = 0; i < count; i++) {
            const int lv = i < left.count() ? left[i].toInt() : 0;
            const int rv = i < right.count() ? right[i].toInt() : 0;
            if (lv != rv) return lv < rv;
        }
        return false;
    };
    const QString currentVersion = normalizeVersion(NKR_VERSION);
    if (!isLoaded) {
        ProxorGui::dataStore->last_run_version = currentVersion;
        ProxorGui::dataStore->Save();
    } else if (!ProxorGui::dataStore->fake_dns_migrated) {
        // One-time migration: enable fake-dns for existing installs upgrading from pre-1.2.3.
        // Without fake-dns, every new connection incurs a 400ms-1.3s DNS round-trip through the proxy.
        ProxorGui::dataStore->fake_dns = true;
        ProxorGui::dataStore->fake_dns_migrated = true;
    }

    const QString previousVersion = normalizeVersion(ProxorGui::dataStore->last_run_version);
    if (previousVersion.isEmpty() || versionLessThan(previousVersion, "1.4.3")) {
        if (ProxorGui::dataStore->sub_auto_update <= 0) {
            ProxorGui::dataStore->sub_auto_update = 30;
        }
    }
    if (ProxorGui::dataStore->last_run_version != currentVersion) {
        ProxorGui::dataStore->last_run_version = currentVersion;
        ProxorGui::dataStore->Save();
    }

    // Datastore & Flags
    if (ProxorGui::dataStore->start_minimal) ProxorGui::dataStore->flag_tray = true;
    if (const auto autostartNote = AutoRun_RefreshStaleEntry(); !autostartNote.isEmpty())
        ProxorGui_log::Write(ProxorGui_log::Level::Info, autostartNote);

    // load routing
    ProxorGui::dataStore->routing = std::make_unique<ProxorGui::Routing>();
    ProxorGui::dataStore->routing->fn = ROUTES_PREFIX + ProxorGui::dataStore->active_routing;
    isLoaded = ProxorGui::dataStore->routing->Load();
    if (!isLoaded) {
        ProxorGui::dataStore->routing->Save();
    } else if (!ProxorGui::dataStore->routing->use_dns_object &&
               ProxorGui::dataStore->routing->direct_dns == "local") {
        // Keep the original direct DoH default outside Tun mode. Tun startup
        // now forces a temporary local resolver in the generated config.
        ProxorGui::dataStore->routing->direct_dns = "https://doh.pub/dns-query";
        ProxorGui::dataStore->routing->Save();
    }


    // Signals
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);

    // QLocalServer
    QLocalServer server;
    auto server_name = LOCAL_SERVER_PREFIX + Int2String(guard_data_in);
    QLocalServer::removeServer(server_name);
    server.setSocketOptions(QLocalServer::WorldAccessOption);
    server.listen(server_name);
    QObject::connect(&server, &QLocalServer::newConnection, &a, [&] {
        auto socket = server.nextPendingConnection();
        qDebug() << "nextPendingConnection:" << server_name << socket;
        socket->deleteLater();
        // raise main window
        MW_dialog_message("", "Raise");
    });

    UI_InitMainWindow();
    return QApplication::exec();
}
