// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidutil.h"
#include "messageidsettings.h"

#include <KLocalizedString>
#include <PimCommon/BroadcastStatus>

#include <QClipboard>
#include <QGuiApplication>
#include <QUrl>

using namespace Qt::Literals::StringLiterals;

QString MessageIdUtil::normalize(const QString &input)
{
    QString id;
    const QStringList lines = input.split(u'\n');
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty()) {
            id = trimmed;
            break;
        }
    }

    if (id.startsWith("message-id:"_L1, Qt::CaseInsensitive)) {
        id = id.mid(11).trimmed();
    }
    if (id.startsWith("mid:"_L1, Qt::CaseInsensitive)) {
        // RFC 2392 "mid:" URL, the id is percent-encoded
        id = id.mid(4);
        // "mid:message-id/content-id" refers to a part of the message
        const qsizetype slash = id.indexOf(u'/');
        if (slash > 0 && QUrl::fromPercentEncoding(id.left(slash).toUtf8()).contains(u'@')) {
            id.truncate(slash);
        }
        id = QUrl::fromPercentEncoding(id.toUtf8()).trimmed();
    } else if (id.startsWith("mailto:"_L1, Qt::CaseInsensitive)) {
        // Some applications turn "id@host" into a mailto: link when it is
        // pasted and give it back with the scheme (RFC 6068, percent-encoded)
        id = QUrl::fromPercentEncoding(id.mid(7).toUtf8()).trimmed();
    }
    if (id.startsWith(u'<')) {
        id.remove(0, 1);
    }
    if (id.endsWith(u'>')) {
        id.chop(1);
    }
    return id.trimmed();
}

bool MessageIdUtil::looksValid(const QString &id)
{
    if (id.isEmpty() || id.size() > 998) {
        return false;
    }
    for (const QChar c : id) {
        if (c.isSpace() || c == u'<' || c == u'>') {
            return false;
        }
    }
    return id.contains(u'@');
}

QString MessageIdUtil::toMidUrl(const QString &id)
{
    // '/' must be encoded: in a "mid:" URL it introduces a Content-ID.
    // Parentheses too, so that the URL can be used in a Markdown link.
    return "mid:"_L1 + QString::fromLatin1(QUrl::toPercentEncoding(id, "@!$&'*+,;=:"));
}

void MessageIdUtil::copyToClipboard(const QStringList &ids)
{
    if (ids.isEmpty()) {
        showStatus(i18n("The selected message has no Message-ID."));
        return;
    }
    QStringList texts = ids;
    if (MessageIdSettings::copyWithMidPrefix()) {
        for (QString &text : texts) {
            text = toMidUrl(text);
        }
    }
    QGuiApplication::clipboard()->setText(texts.join(u'\n'), QClipboard::Clipboard);
    if (ids.size() == 1) {
        showStatus(i18n("Message-ID copied: %1", texts.first()));
    } else {
        showStatus(i18np("%1 Message-ID copied.", "%1 Message-IDs copied.", ids.size()));
    }
}

void MessageIdUtil::showStatus(const QString &text)
{
    PimCommon::BroadcastStatus::instance()->setStatusMsg(text);
}
