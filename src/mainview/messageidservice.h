// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QObject>

/// D-Bus entry point used by the "mid:" link handler (kmail-messageid-open).
/// It has its own bus name, owned by the process hosting the plugin, so the
/// handler does not need to know whether that is KMail or Kontact.
class MessageIdService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.aldolat.kmail_messageid")
public:
    explicit MessageIdService(QObject *parent = nullptr);
    ~MessageIdService() override;

public Q_SLOTS:
    /// Finds and selects the message. Accepts a Message-ID or a "mid:" URL;
    /// returns false if it is not valid.
    Q_SCRIPTABLE bool openMessage(const QString &messageId);

Q_SIGNALS:
    void openRequested(const QString &messageId);
};
