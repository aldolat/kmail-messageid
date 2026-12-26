// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidservice.h"
#include "messageid_debug.h"
#include "messageidutil.h"

#include <QDBusConnection>
#include <QDBusError>

using namespace Qt::Literals::StringLiterals;

namespace
{
const QString kServiceName = u"io.github.aldolat.kmail_messageid"_s;
const QString kObjectPath = u"/MessageId"_s;
}

MessageIdService::MessageIdService(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    // The object first: once the name is on the bus, calls may arrive
    if (!bus.registerObject(kObjectPath, this, QDBusConnection::ExportScriptableSlots) || !bus.registerService(kServiceName)) {
        qCWarning(MESSAGEID_LOG) << "Unable to register the D-Bus service, mid: links will not work:" << bus.lastError().message();
    }
}

MessageIdService::~MessageIdService()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.unregisterService(kServiceName);
    bus.unregisterObject(kObjectPath);
}

bool MessageIdService::openMessage(const QString &messageId)
{
    // Links can come from anywhere: accept nothing but a Message-ID
    const QString id = MessageIdUtil::normalize(messageId);
    if (!MessageIdUtil::looksValid(id)) {
        return false;
    }
    Q_EMIT openRequested(id);
    return true;
}

#include "moc_messageidservice.cpp"
