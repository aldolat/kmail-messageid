// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidplugin.h"
#include "messageidconfiguredialog.h"
#include "messageidplugininterface.h"

#include <KPluginFactory>

K_PLUGIN_CLASS_WITH_JSON(MessageIdPlugin, "kmail_messageidplugin.json")

MessageIdPlugin::MessageIdPlugin(QObject *parent, const QList<QVariant> &)
    : PimCommon::GenericPlugin(parent)
{
}

MessageIdPlugin::~MessageIdPlugin() = default;

PimCommon::GenericPluginInterface *MessageIdPlugin::createInterface(QObject *parent)
{
    return new MessageIdPluginInterface(parent);
}

bool MessageIdPlugin::hasConfigureDialog() const
{
    return true;
}

void MessageIdPlugin::showConfigureDialog(QWidget *parent)
{
    MessageIdConfigureDialog dialog(parent);
    dialog.exec();
}

#include "messageidplugin.moc"
#include "moc_messageidplugin.cpp"
