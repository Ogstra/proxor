#include "ExternalProcess.hpp"
#include "main/ProxorGui.hpp"

#include <QTimer>
#include <QDir>
#include <QApplication>
#include <QElapsedTimer>
#include <QRegularExpression>

namespace ProxorGui_sys {

    namespace {
        // Naive takes its server as https://user:password@host, and the log is what people paste in bug reports.
        QString WithoutUrlCredentials(QString text) {
            static const QRegularExpression userInfo(QStringLiteral("://[^/@\\s]+@"));
            return text.replace(userInfo, QStringLiteral("://***@"));
        }
    } // namespace

    ExternalProcess::ExternalProcess() : QProcess() {
        // qDebug() << "[Debug] ExternalProcess()" << this << running_ext;
        this->env = QProcessEnvironment::systemEnvironment().toStringList();
    }

    ExternalProcess::~ExternalProcess() {
        // qDebug() << "[Debug] ~ExternalProcess()" << this << running_ext;
    }

    void ExternalProcess::Start() {
        if (started) return;
        started = true;

        if (managed) {
            connect(this, &QProcess::readyReadStandardOutput, this, [&]() {
                auto raw = readAllStandardOutput();
                if (logCounter.fetchAndAddRelaxed(raw.count("\n")) > ProxorGui::dataStore->max_log_line) return;
                // Filter router process-lookup lines — redundant with the Connection tab
                auto lines = QString::fromUtf8(raw).split('\n');
                QStringList kept;
                for (const auto &line : lines) {
                    if (!line.contains("router: found process path") &&
                        !line.contains("router: failed to search process"))
                        kept << line;
                }
                auto log = kept.join('\n');
                if (!log.isEmpty()) MW_show_log_ext_vt100(log);
            });
            connect(this, &QProcess::readyReadStandardError, this, [&]() {
                auto lines = QString::fromUtf8(readAllStandardError()).split('\n');
                QStringList kept;
                for (const auto &line : lines) {
                    if (!line.contains("router: found process path") &&
                        !line.contains("router: failed to search process"))
                        kept << line;
                }
                auto log = kept.join('\n').trimmed();
                if (!log.isEmpty()) MW_show_log_ext_vt100(log);
            });
            connect(this, &QProcess::errorOccurred, this, [&](QProcess::ProcessError error) {
                if (!killed) {
                    crashed = true;
                    MW_show_log_ext(tag, "errorOccurred:" + errorString());
                    MW_dialog_message("ExternalProcess", "Crashed");
                }
            });
            connect(this, &QProcess::stateChanged, this, [&](QProcess::ProcessState state) {
                if (state == QProcess::NotRunning) {
                    if (killed) { // 用户命令退出
                        MW_show_log_ext(tag, "External core stopped");
                    } else if (!crashed) { // 异常退出
                        crashed = true;
                        MW_show_log_ext(tag, "[Error] Program exited accidentally: " + errorString());
                        Kill();
                        MW_dialog_message("ExternalProcess", "Crashed");
                    }
                }
            });
            MW_show_log_ext(tag, "External core starting: " + env.join(" ") + " " + program + " " + WithoutUrlCredentials(arguments.join(" ")));
        }

        QProcess::setEnvironment(env);
        QProcess::start(program, arguments);
    }

    void ExternalProcess::Kill() {
        if (killed) return;
        killed = true;

        if (!crashed) {
            QProcess::kill();
            QProcess::waitForFinished(500);
        }
    }

    //

    QElapsedTimer coreRestartTimer;

    CoreProcess::CoreProcess(const QString &core_path, const QStringList &args) : ExternalProcess() {
        ExternalProcess::managed = false;
        ExternalProcess::program = core_path;
        ExternalProcess::arguments = args;

        connect(this, &QProcess::readyReadStandardOutput, this, [&]() {
            auto raw = readAllStandardOutput();
            if (!ProxorGui::dataStore->core_running) {
                if (raw.contains("grpc server listening")) {
                    // The core really started
                    ProxorGui::dataStore->core_running = true;
                    if (start_profile_when_core_is_up >= 0) {
                        MW_dialog_message("ExternalProcess", "CoreStarted," + Int2String(start_profile_when_core_is_up));
                        start_profile_when_core_is_up = -1;
                    }
                } else if (raw.contains("failed to serve")) {
                    // The core failed to start
                    QProcess::kill();
                }
            }
            if (logCounter.fetchAndAddRelaxed(raw.count("\n")) > ProxorGui::dataStore->max_log_line) return;
            // Filter router process-lookup lines — redundant with the Connection tab
            auto lines = QString::fromUtf8(raw).split('\n');
            QStringList kept;
            for (const auto &line : lines) {
                if (!line.contains("router: found process path") &&
                    !line.contains("router: failed to search process"))
                    kept << line;
            }
            auto log = kept.join('\n').toUtf8();
            if (!log.isEmpty()) MW_show_log(log);
        });
        connect(this, &QProcess::readyReadStandardError, this, [&]() {
            auto raw = readAllStandardError();
            if (show_stderr) {
                auto lines = QString::fromUtf8(raw).split('\n');
                QStringList kept;
                for (const auto &line : lines) {
                    if (!line.contains("router: found process path") &&
                        !line.contains("router: failed to search process"))
                        kept << line;
                }
                auto log = kept.join('\n').toUtf8().trimmed();
                if (!log.isEmpty()) MW_show_log(log);
                return;
            }
            auto log = raw.trimmed();
            if (log.contains("token is set")) {
                show_stderr = true;
            }
        });
        connect(this, &QProcess::errorOccurred, this, [&](QProcess::ProcessError error) {
            if (error == QProcess::ProcessError::FailedToStart) {
                failed_to_start = true;
                MW_show_log("start core error occurred: " + errorString() + "\n");
            }
        });
        connect(this, &QProcess::stateChanged, this, [&](QProcess::ProcessState state) {
            if (state == QProcess::NotRunning) {
                ProxorGui::dataStore->core_running = false;
            }

            if (!ProxorGui::dataStore->prepare_exit && state == QProcess::NotRunning) {
                if (failed_to_start) return; // no retry
                if (restarting) return;

                MW_dialog_message("ExternalProcess", "CoreCrashed");

                // Retry rate limit
                if (coreRestartTimer.isValid()) {
                    if (coreRestartTimer.restart() < 10 * 1000) {
                        coreRestartTimer = QElapsedTimer();
                        MW_show_log("[Error] " + QObject::tr("Core exits too frequently, stop automatic restart this profile."));
                        return;
                    }
                } else {
                    coreRestartTimer.start();
                }

                // Restart
                start_profile_when_core_is_up = ProxorGui::dataStore->started_id;
                MW_show_log("[Error] " + QObject::tr("Core exited, restarting."));
                setTimeout([=] { Restart(); }, this, 1000);
            }
        });
    }

    void CoreProcess::Start() {
        show_stderr = false;
        // cwd: same as GUI, at ./config
        ExternalProcess::Start();
        write((ProxorGui::dataStore->core_token + "\n").toUtf8());
    }

    void CoreProcess::Restart() {
        restarting = true;
        QProcess::kill();
        QProcess::waitForFinished(500);
        ExternalProcess::started = false;
        Start();
        restarting = false;
    }

} // namespace ProxorGui_sys
