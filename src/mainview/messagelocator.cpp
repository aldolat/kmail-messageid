// SPDX-License-Identifier: GPL-2.0-or-later
#include "messagelocator.h"
#include "messageid_debug.h"
#include "messageidutil.h"

#include <Akonadi/EntityTreeModel>
#include <messagelist/messagelistsettings.h>
#include <MessageList/Pane>

#include <KConfigGroup>
#include <KLocalizedString>

#include <QAbstractItemModel>
#include <QApplication>
#include <QEvent>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QItemSelectionModel>
#include <QTreeView>
#include <QWidget>

#include <memory>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr int kPollIntervalMs = 150;
constexpr int kTimeoutMs = 30000;
constexpr int kSettleMs = 1500; // keep the selection while the folder is still loading
constexpr int kReopenMs = 1000; // KMail ignores folders it has not loaded yet: ask again
// Right after KMail has started: it may still restore the last folder used
constexpr int kStartupTimeoutMs = 60000;
constexpr int kStartupSettleMs = 5000;

// Our own process exports KMail's D-Bus interface: talk to it through our
// unique bus name so this works both in KMail and in Kontact.
QDBusMessage kmailCall(const QString &method)
{
    return QDBusMessage::createMethodCall(QDBusConnection::sessionBus().baseService(), u"/KMail"_s, u"org.kde.kmail.kmail"_s, method);
}
}

MessageLocator::MessageLocator(QWidget *mainWidget, QObject *parent)
    : QObject(parent)
    , mMainWidget(mainWidget)
{
    mPollTimer.setInterval(kPollIntervalMs);
    connect(&mPollTimer, &QTimer::timeout, this, &MessageLocator::poll);
}

MessageLocator::~MessageLocator()
{
    if (mFilterInstalled) {
        qApp->removeEventFilter(this);
    }
}

void MessageLocator::markSelected()
{
    // From now on, any user input means "hands off the selection".
    mSelectedOnce = true;
}

bool MessageLocator::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
    case QEvent::KeyPress:
        mUserActed = true; // don't bring the user back to our folder
        if (!mFinished && mSelectedOnce) {
            done();
        }
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event); // never swallow the event
}

void MessageLocator::locate(const Akonadi::Item &item, const QString &statusText, bool startingUp)
{
    mStartingUp = startingUp;
    mItem = item;
    if (!mItem.parentCollection().isValid() && mItem.storageCollectionId() > 0) {
        mItem.setParentCollection(Akonadi::Collection(mItem.storageCollectionId()));
    }
    qCDebug(MESSAGEID_LOG) << "Locating item" << mItem.id() << "in folder" << mItem.parentCollection().id();
    if (!mMainWidget || !mItem.parentCollection().isValid()) {
        qCWarning(MESSAGEID_LOG) << "Missing main widget or folder";
        giveUp();
        return;
    }
    qApp->installEventFilter(this);
    mFilterInstalled = true;
    mElapsed.start();
    mQuiet.start();
    storePreselection();
    keepStatusText(statusText);
    openFolder();
    mPollTimer.start();
}

void MessageLocator::keepStatusText(const QString &text)
{
    MessageList::Pane *pane = findPane();
    if (!pane || text.isEmpty()) {
        return;
    }
    // When the target folder finishes loading, the message list writes "Ready"
    // in the status bar, overwriting our message. For a few seconds, write ours
    // again right after it. Not tied to this object's lifetime: the locator may
    // finish (user input) before the folder has finished loading.
    const Akonadi::Collection::Id folder = mItem.parentCollection().id();
    QPointer<MessageList::Pane> guardedPane(pane);
    auto connection = std::make_shared<QMetaObject::Connection>();
    *connection = connect(pane, &MessageList::Pane::statusMessage, pane, [guardedPane, folder, text](const QString &) {
        if (guardedPane && guardedPane->currentFolder().id() == folder) {
            // queued: run after KMail's own handler has shown its text
            QTimer::singleShot(0, guardedPane, [text]() {
                MessageIdUtil::showStatus(text);
            });
        }
    });
    QTimer::singleShot(10000, pane, [connection]() {
        QObject::disconnect(*connection);
    });
}

void MessageLocator::storePreselection()
{
    // Same storage used by MessageList::StorageModel::savePreSelectedMessage():
    // when KMail is configured to select the last selected message on folder
    // entry (the default), it will pick our message by itself.
    KConfigGroup conf(MessageList::MessageListSettings::self()->config(), u"MessageListView::StorageModelSelectedMessages"_s);
    conf.writeEntry(u"MessageUniqueIdForStorageModel%1"_s.arg(mItem.parentCollection().id()), static_cast<qulonglong>(mItem.id()));
}

void MessageLocator::openFolder()
{
    mSinceOpen.start();
    QDBusMessage msg = kmailCall(u"showFolder"_s);
    msg << QString::number(mItem.parentCollection().id());
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        if (w->isError()) {
            qCWarning(MESSAGEID_LOG) << "showFolder failed:" << w->error().message() << "- trying slotSelectCollectionFolder";
            if (mMainWidget) {
                QMetaObject::invokeMethod(mMainWidget, "slotSelectCollectionFolder", Q_ARG(Akonadi::Collection, mItem.parentCollection()));
            }
        }
    });
}

MessageList::Pane *MessageLocator::findPane() const
{
    if (!mMainWidget) {
        return nullptr;
    }
    return mMainWidget->findChild<MessageList::Pane *>();
}

QModelIndex MessageLocator::findIndex(const QAbstractItemModel *model, const QModelIndex &parent) const
{
    const int rows = model->rowCount(parent);
    for (int row = 0; row < rows; ++row) {
        const QModelIndex idx = model->index(row, 0, parent);
        if (idx.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong() == mItem.id()) {
            return idx;
        }
        if (model->hasChildren(idx)) {
            const QModelIndex child = findIndex(model, idx);
            if (child.isValid()) {
                return child;
            }
        }
    }
    return {};
}

bool MessageLocator::isTargetCurrent(MessageList::Pane *pane) const
{
    QItemSelectionModel *sel = pane->currentItemSelectionModel();
    if (!sel) {
        return false;
    }
    const QModelIndex current = sel->currentIndex();
    return current.isValid() && sel->isSelected(current) && current.data(Akonadi::EntityTreeModel::ItemIdRole).toLongLong() == mItem.id();
}

void MessageLocator::watchModel(const QAbstractItemModel *model)
{
    if (mWatchedModel == model) {
        return;
    }
    if (mWatchedModel) {
        disconnect(mWatchedModel, nullptr, this, nullptr);
    }
    mWatchedModel = model;
    mQuiet.restart();
    auto bump = [this]() {
        mQuiet.restart();
    };
    connect(model, &QAbstractItemModel::rowsInserted, this, bump);
    connect(model, &QAbstractItemModel::rowsRemoved, this, bump);
    connect(model, &QAbstractItemModel::modelReset, this, bump);
    connect(model, &QAbstractItemModel::layoutChanged, this, bump);
}

void MessageLocator::select(MessageList::Pane *pane, const QModelIndex &index)
{
    QItemSelectionModel *sel = pane->currentItemSelectionModel();
    QWidget *tab = pane->currentWidget();
    auto view = tab ? tab->findChild<QTreeView *>() : nullptr;
    if (view) {
        for (QModelIndex p = index.parent(); p.isValid(); p = p.parent()) {
            view->expand(p);
        }
    }
    sel->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows | QItemSelectionModel::Current);
    if (view) {
        view->scrollTo(index, QAbstractItemView::PositionAtCenter);
        view->setFocus(Qt::OtherFocusReason);
    }
    markSelected();
}

void MessageLocator::poll()
{
    if (mFinished) {
        return;
    }
    if (!mMainWidget) {
        done();
        return;
    }
    if (mElapsed.elapsed() > (mStartingUp ? kStartupTimeoutMs : kTimeoutMs)) {
        if (mSelectedOnce) {
            done();
        } else {
            giveUp();
        }
        return;
    }

    MessageList::Pane *pane = findPane();
    if (!pane || pane->currentFolder().id() != mItem.parentCollection().id()) {
        if (mSelectedOnce && !mStartingUp) {
            done(); // moved to another folder
        } else if (!mUserActed && mSinceOpen.elapsed() > kReopenMs) {
            openFolder();
        }
        return; // folder not open yet
    }
    QItemSelectionModel *sel = pane->currentItemSelectionModel();
    if (!sel || !sel->model()) {
        return;
    }
    watchModel(sel->model());

    if (isTargetCurrent(pane)) {
        markSelected();
        if (mQuiet.elapsed() > (mStartingUp ? kStartupSettleMs : kSettleMs)) {
            done();
        }
        return;
    }

    const QModelIndex index = findIndex(sel->model(), QModelIndex());
    if (index.isValid()) {
        select(pane, index);
    }
}

void MessageLocator::giveUp()
{
    if (mFinished) {
        return;
    }
    mFinished = true;
    mPollTimer.stop();
    qCWarning(MESSAGEID_LOG) << "Unable to select item" << mItem.id() << "in the message list, opening it in a separate window";
    MessageIdUtil::showStatus(i18n("Unable to select the message in the list: opening it in a separate window."));
    QDBusMessage msg = kmailCall(u"showMail"_s);
    msg << static_cast<qlonglong>(mItem.id());
    QDBusConnection::sessionBus().asyncCall(msg);
    deleteLater();
}

void MessageLocator::done()
{
    if (mFinished) {
        return;
    }
    mFinished = true;
    if (mFilterInstalled) {
        qApp->removeEventFilter(this);
        mFilterInstalled = false;
    }
    qCDebug(MESSAGEID_LOG) << "Locator finished after" << mElapsed.elapsed() << "ms, selected:" << mSelectedOnce;
    mPollTimer.stop();
    deleteLater();
}

#include "moc_messagelocator.cpp"
