// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidconfiguredialog.h"
#include "messageidsettings.h"

#include <KLocalizedString>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QVBoxLayout>

MessageIdConfigureDialog::MessageIdConfigureDialog(QWidget *parent)
    : QDialog(parent)
    , mMidPrefix(new QCheckBox(i18nc("@option:check", "Copy the Message-ID with the \"mid:\" prefix"), this))
{
    // Product name, not translated (as in the plugin list)
    setWindowTitle(QStringLiteral("Message-ID Tools for KMail"));

    mMidPrefix->setToolTip(i18nc("@info:tooltip", "Copy \"mid:id@host\", the standard form for links to messages, instead of \"id@host\""));
    mMidPrefix->setChecked(MessageIdSettings::copyWithMidPrefix());

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &MessageIdConfigureDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &MessageIdConfigureDialog::reject);

    auto layout = new QVBoxLayout(this);
    layout->addWidget(mMidPrefix);
    layout->addStretch();
    layout->addWidget(buttons);
}

MessageIdConfigureDialog::~MessageIdConfigureDialog() = default;

void MessageIdConfigureDialog::accept()
{
    MessageIdSettings::setCopyWithMidPrefix(mMidPrefix->isChecked());
    QDialog::accept();
}

#include "moc_messageidconfiguredialog.cpp"
