#include "platform/QrScanPolicy.hpp"

#include <QCoreApplication>

namespace ProxorPlatform {

namespace {
// Tr::tr rather than a helper taking a const char*, so lupdate finds every string.
struct Tr {
    Q_DECLARE_TR_FUNCTIONS(QrScan)
};
} // namespace

QString QrScanMessage(QrSource source, const QrScanResult &result, const CapabilityStatus &screenCapture) {
    if (result.decoded) return {};
    switch (source) {
        case QrSource::Screen: {
            if (!result.imageAvailable) {
                return Tr::tr("Proxor could not capture the screen here. %1 Use Add from QR Code in Image File or Add from QR Code in Clipboard Image instead.")
                    .arg(screenCapture.reason)
                    .simplified();
            }
            QString msg = Tr::tr("QR Code not found");
            if (screenCapture.support == Support::NeedsPermission || screenCapture.support == Support::Degraded) {
                if (!screenCapture.reason.isEmpty()) msg += QStringLiteral(". ") + screenCapture.reason;
            } else {
                msg += QStringLiteral(". ") + Tr::tr("You can also use Add from QR Code in Image File.");
            }
            return msg;
        }
        case QrSource::ImageFile:
            if (!result.imageAvailable) return Tr::tr("The selected file could not be read as an image.");
            return Tr::tr("No QR code found in this image");
        case QrSource::ClipboardImage:
            if (!result.imageAvailable) return Tr::tr("The clipboard does not contain an image");
            return Tr::tr("No QR code found in the clipboard image");
    }
    return {};
}

MacScreenScanDecision DecideMacScreenScan(bool preflightGranted, bool requestedThisSession) {
    MacScreenScanDecision d;
    if (preflightGranted) d.capture = true;
    else if (!requestedThisSession) d.requestAccess = true;
    return d;
}

} // namespace ProxorPlatform
