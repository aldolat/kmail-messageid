// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDialog>

class QCheckBox;

class MessageIdConfigureDialog : public QDialog
{
    Q_OBJECT
public:
    explicit MessageIdConfigureDialog(QWidget *parent = nullptr);
    ~MessageIdConfigureDialog() override;

    void accept() override;

private:
    QCheckBox *const mMidPrefix;
};
