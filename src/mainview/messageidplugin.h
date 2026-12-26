// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <PimCommon/GenericPlugin>
#include <PimCommonAkonadi/GenericPluginInterface>

#include <QVariant>

class MessageIdPlugin : public PimCommon::GenericPlugin
{
    Q_OBJECT
public:
    explicit MessageIdPlugin(QObject *parent = nullptr, const QList<QVariant> & = {});
    ~MessageIdPlugin() override;

    [[nodiscard]] PimCommon::GenericPluginInterface *createInterface(QObject *parent = nullptr) override;
    [[nodiscard]] bool hasConfigureDialog() const override;
    void showConfigureDialog(QWidget *parent = nullptr) override;
};
