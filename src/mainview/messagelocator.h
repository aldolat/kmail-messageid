// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <Akonadi/Item>

#include <QElapsedTimer>
#include <QModelIndex>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QAbstractItemModel;
class QWidget;
namespace MessageList
{
class Pane;
}

/// Makes KMail jump to the folder of a message and select it in the message list.
///
/// KMail has no API for this, so:
///  - the folder is opened through KMMainWidget::slotSelectCollectionFolder()
///    (D-Bus showFolder() as fallback);
///  - the message is stored as "last selected" for that folder, so KMail's own
///    pre-selection picks it when the folder finishes loading;
///  - then the message list model is polled until the item shows up, and the
///    item is selected (and re-selected while the folder is still loading,
///    in case KMail's pre-selection moves the selection elsewhere), but only
///    until the user touches mouse or keyboard or leaves the folder.
/// If all this fails, the message is opened in a separate window.
class MessageLocator : public QObject
{
    Q_OBJECT
public:
    MessageLocator(QWidget *mainWidget, QObject *parent = nullptr);
    ~MessageLocator() override;

    /// \a statusText is shown in the status bar again when the message list
    /// overwrites it ("Ready") after loading the target folder.
    /// \a startingUp: KMail has just started, so be more patient and go back to
    /// the target folder if KMail itself moves away from it.
    void locate(const Akonadi::Item &item, const QString &statusText = {}, bool startingUp = false);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void openFolder();
    void storePreselection();
    void poll();
    [[nodiscard]] MessageList::Pane *findPane() const;
    [[nodiscard]] QModelIndex findIndex(const QAbstractItemModel *model, const QModelIndex &parent) const;
    [[nodiscard]] bool isTargetCurrent(MessageList::Pane *pane) const;
    void select(MessageList::Pane *pane, const QModelIndex &index);
    void watchModel(const QAbstractItemModel *model);
    void keepStatusText(const QString &text);
    void markSelected();
    void giveUp();
    void done();

    QPointer<QWidget> mMainWidget;
    Akonadi::Item mItem;
    QTimer mPollTimer;
    QElapsedTimer mElapsed; // since locate()
    QElapsedTimer mSinceOpen; // since the last request to open the folder
    QElapsedTimer mQuiet; // since the last change of the message list model
    QPointer<const QAbstractItemModel> mWatchedModel;
    bool mSelectedOnce = false;
    bool mFilterInstalled = false;
    bool mStartingUp = false;
    bool mUserActed = false;
    bool mFinished = false;
};
