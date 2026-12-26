// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidsettings.h"

#include <KConfigGroup>
#include <kconfig_version.h>
#include <KSharedConfig>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr auto kMidPrefixKey = "CopyWithMidPrefix";

KConfigGroup configGroup()
{
    return KSharedConfig::openConfig(u"kmail_messageidrc"_s)->group(u"General"_s);
}
}

bool MessageIdSettings::copyWithMidPrefix()
{
    return configGroup().readEntry(kMidPrefixKey, true);
}

void MessageIdSettings::setCopyWithMidPrefix(bool enabled)
{
    KConfigGroup group = configGroup();
    group.writeEntry(kMidPrefixKey, enabled);
#if KCONFIG_VERSION >= QT_VERSION_CHECK(6, 33, 0)
    group.syncNow();
#else
    group.sync();
#endif
}
