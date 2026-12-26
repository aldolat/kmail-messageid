// SPDX-License-Identifier: GPL-2.0-or-later
//
// kmail-messageid-open: handler of "mid:" links (RFC 2392). Brings KMail to
// the front, starting it if needed, and asks the plugin to find the message.

#include <KLocalizedString>
#include <KMessageBox>

#include <QApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QEventLoop>
#include <QIcon>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>

#include <chrono>

using namespace Qt::Literals::StringLiterals;
using namespace std::chrono_literals;

namespace
{
const QString kPluginService = u"io.github.aldolat.kmail_messageid"_s;
// Owned by KMail, or by Kontact on its behalf even before loading KMail
const QString kKMailService = u"org.kde.kmail2"_s;
constexpr auto kRunningTimeout = 20s;
constexpr auto kStartTimeout = 90s;

bool isRegistered(const QString &service)
{
    return QDBusConnection::sessionBus().interface()->isServiceRegistered(service);
}

bool launch(const QString &program, const QStringList &arguments = {})
{
    const QString path = QStandardPaths::findExecutable(program);
    return !path.isEmpty() && QProcess::startDetached(path, arguments);
}

bool waitForPlugin(std::chrono::milliseconds timeout)
{
    QEventLoop loop;
    QDBusServiceWatcher watcher(kPluginService, QDBusConnection::sessionBus(), QDBusServiceWatcher::WatchForRegistration);
    QObject::connect(&watcher, &QDBusServiceWatcher::serviceRegistered, &loop, &QEventLoop::quit);
    QTimer::singleShot(timeout, &loop, &QEventLoop::quit);
    // Checked after the watcher is active, not to miss the registration
    if (!isRegistered(kPluginService)) {
        loop.exec();
    }
    return isRegistered(kPluginService);
}

int fail(const QString &text)
{
    KMessageBox::error(nullptr, text, u"Message-ID Tools for KMail"_s);
    return 1;
}
}

int main(int argc, char *argv[])
{
    // Qt may remove the token from the environment: keep it for the program we
    // launch, which needs it to raise its window on Wayland.
    const QByteArray token = qgetenv("XDG_ACTIVATION_TOKEN");
    QApplication app(argc, argv);
    if (!token.isEmpty()) {
        qputenv("XDG_ACTIVATION_TOKEN", token);
    }
    KLocalizedString::setApplicationDomain(QByteArrayLiteral("kmail_messageid"));
    QApplication::setApplicationName(u"kmail-messageid-open"_s);
    QApplication::setDesktopFileName(u"io.github.aldolat.kmail_messageid"_s);
    QApplication::setWindowIcon(QIcon::fromTheme(u"kmail"_s));

    const QStringList arguments = QApplication::arguments();
    if (arguments.size() != 2 || !arguments.at(1).startsWith("mid:"_L1, Qt::CaseInsensitive)) {
        return fail(i18n("This program opens links to messages, such as \"mid:id@host\"."));
    }

    // Without arguments, "kmail" brings to the front the running KMail, or
    // Kontact switching it to the Mail component.
    const bool running = isRegistered(kKMailService);
    const bool launched = running ? launch(u"kmail"_s) : (launch(u"kontact"_s, {u"--module"_s, u"kontact_kmailplugin"_s}) || launch(u"kmail"_s));
    if (!launched) {
        return fail(i18n("Unable to start KMail."));
    }
    if (!waitForPlugin(running ? kRunningTimeout : kStartTimeout)) {
        return fail(i18n("KMail is not responding. Make sure that the Message-ID Tools for KMail plugin is enabled in the KMail settings."));
    }

    QDBusMessage call = QDBusMessage::createMethodCall(kPluginService, u"/MessageId"_s, kPluginService, u"openMessage"_s);
    call.setAutoStartService(false);
    call << arguments.at(1);
    const QDBusReply<bool> reply = QDBusConnection::sessionBus().call(call);
    if (!reply.isValid()) {
        return fail(i18n("Unable to communicate with KMail: %1", reply.error().message()));
    }
    if (!reply.value()) {
        return fail(i18n("\"%1\" is not a valid Message-ID.", arguments.at(1)));
    }
    return 0;
}
