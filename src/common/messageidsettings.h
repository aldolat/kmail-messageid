// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace MessageIdSettings
{
/// Whether Message-IDs are copied as RFC 2392 URLs ("mid:id@host"),
/// which other applications can open with a click. Enabled by default.
[[nodiscard]] bool copyWithMidPrefix();
void setCopyWithMidPrefix(bool enabled);
}
