// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>
#include <QStringList>

namespace MessageIdUtil
{
/// Cleans up a Message-ID typed or pasted by the user:
/// trims whitespace, removes a leading "Message-ID:" or "mid:" prefix,
/// percent-decoding for "mid:" URLs (dropping any Content-ID part) and the surrounding angle brackets.
/// Only the first non-empty line is considered.
[[nodiscard]] QString normalize(const QString &input);

/// True when the (already normalized) string looks like a Message-ID:
/// non-empty, no whitespace, no angle brackets, contains '@'.
[[nodiscard]] bool looksValid(const QString &normalizedId);

/// Returns the RFC 2392 "mid:" URL of a Message-ID (without angle brackets),
/// percent-encoding the characters not allowed there. normalize() reverts it.
[[nodiscard]] QString toMidUrl(const QString &id);

/// Copies the given Message-IDs (without angle brackets) to the clipboard,
/// one per line, as "mid:" URLs if so configured, and reports it in the KMail status bar.
void copyToClipboard(const QStringList &ids);

/// Shows a short message in the KMail status bar.
void showStatus(const QString &text);
}
