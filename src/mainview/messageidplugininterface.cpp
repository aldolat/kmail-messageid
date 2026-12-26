// SPDX-License-Identifier: GPL-2.0-or-later
#include "messageidplugininterface.h"
#include "messagefinder.h"
#include "messageid_debug.h"
#include "messageidservice.h"
#include "messageidutil.h"
#include "messagelocator.h"

#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/MessageParts>
#include <KMime/Message>
#include <MessageViewer/Viewer>

#include <KActionCollection>
#include <KLocalizedString>
#include <KMessageBox>
#include <KXMLGUIClient>
#include <KXMLGUIFactory>
#include <KXmlGuiWindow>

#include <QAction>
#include <QApplication>
#include <QChildEvent>
#include <QClipboard>
#include <QGuiApplication>
#include <QIcon>
#include <QInputDialog>
#include <QMenu>
#include <QTimer>

#include <utility>

using namespace Qt::Literals::StringLiterals;

namespace
{
constexpr auto kCopyActionName = "kmail_copy_message_id";
constexpr auto kFindActionName = "kmail_find_message_by_id";
constexpr auto kMessageListMenu = "akonadi_messagelist_contextmenu";
// Separate reader window (KMReaderMainWin): its XMLGUI file has an empty
// action list for plugins at the bottom of the Message menu.
constexpr auto kReaderWindowClass = "KMReaderMainWin";
constexpr auto kReaderPluginList = "kmail_plugins_message";
constexpr auto kReaderSetupProperty = "_kmail_messageid_setup";
// KMail restores its last folder asynchronously after starting
constexpr int kStartupMs = 60000;
constexpr int kMaxAttachAttempts = 120; // ~2 minutes at 1 s
}

MessageIdPluginInterface::MessageIdPluginInterface(QObject *parent)
    : PimCommon::GenericPluginInterface(parent)
{
}

MessageIdPluginInterface::~MessageIdPluginInterface() = default;

void MessageIdPluginInterface::createAction(KActionCollection *ac)
{
    mActionCollection = ac;
    mMainWidget = parentWidget();
    // Application-wide filter, to catch the reading pane context menus of the
    // main window and of the separate reader windows (cheap: we only look at
    // ChildPolished events of QMenus).
    qApp->installEventFilter(this);
    // Stop everything once KMail's GUI goes away (e.g. on quit)
    connect(ac, &QObject::destroyed, this, [this]() {
        if (mConnectedFactory) {
            disconnect(mConnectedFactory, nullptr, this, nullptr);
        }
        mConnectedFactory.clear();
    });

    mCopyAction = new QAction(QIcon::fromTheme(u"edit-copy"_s), i18nc("@action", "Copy Message-ID"), this);
    mCopyAction->setToolTip(i18nc("@info:tooltip", "Copy the Message-ID of the selected message to the clipboard"));
    ac->addAction(QLatin1StringView(kCopyActionName), mCopyAction);
    // Ctrl+Alt+C is taken by KMail ("Edit > Copy Message"), Ctrl+Alt+I by KXMLGUI ("Find Action")
    ac->setDefaultShortcut(mCopyAction, QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K));
    connect(mCopyAction, &QAction::triggered, this, [this]() {
        // KMail fills in the current selection (setItems) and then calls exec()
        Q_EMIT emitPluginActivated(this);
    });
    addActionType(PimCommon::ActionType(mCopyAction, PimCommon::ActionType::Message));

    mFindAction = new QAction(QIcon::fromTheme(u"edit-find-mail"_s, QIcon::fromTheme(u"edit-find"_s)), i18nc("@action", "Find by Message-ID"), this);
    mFindAction->setToolTip(i18nc("@info:tooltip", "Find and select the message whose Message-ID is in the clipboard"));
    ac->addAction(QLatin1StringView(kFindActionName), mFindAction);
    // Ctrl+Shift+M is taken by Kontact ("New Message…")
    ac->setDefaultShortcut(mFindAction, QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_M));
    connect(mFindAction, &QAction::triggered, this, &MessageIdPluginInterface::findFromClipboard);
    addActionType(PimCommon::ActionType(mFindAction, PimCommon::ActionType::Tools));

    scheduleAttach(0);

    mSinceStart.start();
    auto service = new MessageIdService(this);
    // Queued: reply to the caller first, dialogs may follow
    connect(service, &MessageIdService::openRequested, this, &MessageIdPluginInterface::openLink, Qt::QueuedConnection);
}

PimCommon::GenericPluginInterface::RequireTypes MessageIdPluginInterface::requiresFeatures() const
{
    return PimCommon::GenericPluginInterface::CurrentItems;
}

void MessageIdPluginInterface::setItems(const Akonadi::Item::List &items)
{
    mItems = items;
}

void MessageIdPluginInterface::setCurrentItems(const Akonadi::Item::List &items)
{
    mItems = items;
}

void MessageIdPluginInterface::exec()
{
    copySelectedMessageIds();
}

// ---------------------------------------------------------------------------
// Copy
// ---------------------------------------------------------------------------

void MessageIdPluginInterface::copySelectedMessageIds()
{
    if (mItems.isEmpty()) {
        MessageIdUtil::showStatus(i18n("No message selected."));
        return;
    }

    auto job = new Akonadi::ItemFetchJob(mItems, this);
    job->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Envelope);
    job->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Header);
    connect(job, &KJob::result, this, [job]() {
        if (job->error()) {
            qCWarning(MESSAGEID_LOG) << "Unable to fetch the selected messages:" << job->errorString();
            MessageIdUtil::showStatus(i18n("Unable to read the selected message: %1", job->errorString()));
            return;
        }
        QStringList ids;
        const Akonadi::Item::List items = job->items();
        for (const Akonadi::Item &item : items) {
            if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
                continue;
            }
            const auto msg = item.payload<std::shared_ptr<KMime::Message>>();
            const KMime::Headers::MessageID *header = std::as_const(*msg).messageID();
            if (header) {
                const QString id = QString::fromUtf8(header->identifier());
                if (!id.isEmpty()) {
                    ids << id;
                }
            }
        }
        MessageIdUtil::copyToClipboard(ids);
    });
}

// ---------------------------------------------------------------------------
// Find
// ---------------------------------------------------------------------------

QString MessageIdPluginInterface::askForMessageId(const QString &initialText)
{
    QString text = initialText;
    // First time: the problem is the clipboard; afterwards: what the user typed.
    QString label = i18n("The clipboard does not contain a valid Message-ID.\nEnter the Message-ID to search for:");
    while (true) {
        bool ok = false;
        text = QInputDialog::getText(mMainWidget.data(),
                                     i18nc("@title:window", "Find by Message-ID"),
                                     label,
                                     QLineEdit::Normal,
                                     text,
                                     &ok);
        if (!ok) {
            return {};
        }
        const QString id = MessageIdUtil::normalize(text);
        if (!id.isEmpty() && !id.contains(u' ') && !id.contains(u'\t')) {
            return id;
        }
        KMessageBox::error(mMainWidget.data(), i18n("\"%1\" is not a valid Message-ID.", text), i18nc("@title:window", "Find by Message-ID"));
        label = i18n("The text entered is not a valid Message-ID.\nEnter the Message-ID to search for:");
    }
}

void MessageIdPluginInterface::findFromClipboard()
{
    if (mSearchRunning) {
        return;
    }
    const QString clip = QGuiApplication::clipboard()->text(QClipboard::Clipboard);
    QString id = MessageIdUtil::normalize(clip);
    if (!MessageIdUtil::looksValid(id)) {
        id = askForMessageId(id.left(200));
        if (id.isEmpty()) {
            return;
        }
    }
    startSearch(id);
}

void MessageIdPluginInterface::openLink(const QString &messageId)
{
    if (mSearchRunning) {
        mPendingLink = messageId; // the last link clicked wins
        return;
    }
    startSearch(messageId);
}

void MessageIdPluginInterface::startSearch(const QString &messageId)
{
    mSearchRunning = true;
    mFindAction->setEnabled(false);
    QApplication::setOverrideCursor(Qt::BusyCursor);
    MessageIdUtil::showStatus(i18n("Searching for message %1…", messageId));

    auto finder = new MessageFinder(this);
    auto finish = [this]() {
        mSearchRunning = false;
        mFindAction->setEnabled(true);
        QApplication::restoreOverrideCursor();
        if (!mPendingLink.isEmpty()) {
            QTimer::singleShot(0, this, [this]() {
                if (!mPendingLink.isEmpty()) {
                    openLink(std::exchange(mPendingLink, QString()));
                }
            });
        }
    };

    connect(finder, &MessageFinder::found, this, [this, finish, messageId](const Akonadi::Item &item) {
        finish();
        const QString foundText = i18n("Message %1 found.", messageId);
        MessageIdUtil::showStatus(foundText);
        if (!mMainWidget) {
            return;
        }
        if (mLocator) {
            mLocator->deleteLater();
        }
        mLocator = new MessageLocator(mMainWidget.data(), this);
        mLocator->locate(item, foundText, mSinceStart.elapsed() < kStartupMs);
    });
    connect(finder, &MessageFinder::notFound, this, [this, finish, messageId]() {
        finish();
        MessageIdUtil::showStatus(QString());
        KMessageBox::information(mMainWidget.data(),
                                 i18n("No message with Message-ID <b>%1</b> was found.", messageId.toHtmlEscaped()),
                                 i18nc("@title:window", "Find by Message-ID"));
    });
    connect(finder, &MessageFinder::failed, this, [this, finish](const QString &error) {
        finish();
        MessageIdUtil::showStatus(QString());
        KMessageBox::error(mMainWidget.data(), i18n("The search failed: %1", error), i18nc("@title:window", "Find by Message-ID"));
    });

    finder->start(messageId);
}

// ---------------------------------------------------------------------------
// Message list context menu
// ---------------------------------------------------------------------------

void MessageIdPluginInterface::scheduleAttach(int delayMs)
{
    if (mAttachScheduled) {
        return;
    }
    mAttachScheduled = true;
    QTimer::singleShot(delayMs, this, [this]() {
        mAttachScheduled = false;
        attachToMessageListMenu();
    });
}

void MessageIdPluginInterface::attachToMessageListMenu()
{
    if (!mActionCollection || !mCopyAction || !mMainWidget) {
        return; // KMail's GUI has been destroyed (quitting)
    }
    auto client = const_cast<KXMLGUIClient *>(mActionCollection->parentGUIClient());
    KXMLGUIFactory *factory = client ? client->factory() : nullptr;
    if (!factory) {
        // GUI not built yet: retry later
        if (++mAttachAttempts <= kMaxAttachAttempts) {
            scheduleAttach(1000);
        }
        return;
    }

    if (mConnectedFactory != factory) {
        mConnectedFactory = factory;
        if (mConnectedFactory) {
            disconnect(mConnectedFactory, nullptr, this, nullptr);
        }
        connect(factory, &KXMLGUIFactory::makingChanges, this, [this](bool changing) {
            if (!changing) {
                scheduleAttach(0);
            }
        });
        connect(factory, &KXMLGUIFactory::clientAdded, this, [this]() {
            scheduleAttach(0);
        });
    }

    auto menu = qobject_cast<QMenu *>(factory->container(QLatin1StringView(kMessageListMenu), client));
    if (!menu) {
        if (++mAttachAttempts <= kMaxAttachAttempts) {
            scheduleAttach(1000);
        }
        return;
    }
    mAttachAttempts = 0;
    if (menu->actions().contains(mCopyAction)) {
        return;
    }

    if (!insertAfterSaveAs(menu)) {
        menu->addSeparator();
        menu->addAction(mCopyAction);
    }
}

bool MessageIdPluginInterface::insertAfter(QMenu *menu, QAction *anchor, QAction *action)
{
    const QList<QAction *> actions = menu->actions();
    const int pos = anchor ? actions.indexOf(anchor) : -1;
    if (pos < 0) {
        return false;
    }
    QAction *before = (pos + 1 < actions.size()) ? actions.at(pos + 1) : nullptr;
    insertWithSeparator(menu, before, action);
    return true;
}

void MessageIdPluginInterface::insertWithSeparator(QMenu *menu, QAction *before, QAction *action)
{
    // The separator belongs to the menu: it goes away with it, never duplicated.
    auto separator = new QAction(menu);
    separator->setSeparator(true);
    menu->insertAction(before, separator);
    menu->insertAction(before, action);
}

bool MessageIdPluginInterface::insertAfterSaveAs(QMenu *menu)
{
    // Right after "Save As…", otherwise before "Move to Trash".
    if (!mActionCollection) {
        return false;
    }
    if (insertAfter(menu, mActionCollection->action(u"file_save_as"_s), mCopyAction)) {
        return true;
    }
    QAction *trash = mActionCollection->action(u"akonadi_move_to_trash"_s);
    if (trash && menu->actions().contains(trash)) {
        insertWithSeparator(menu, trash, mCopyAction);
        menu->insertSeparator(trash);
        return true;
    }
    return false;
}

void MessageIdPluginInterface::addToMainReaderMenu(QMenu *menu)
{
    if (!mCopyAction || !mActionCollection || menu->actions().contains(mCopyAction)) {
        return;
    }
    // Only the "message" popup has "Save As…": the popups for links,
    // images or selected text are left alone.
    QAction *saveAs = mActionCollection->action(u"file_save_as"_s);
    if (!saveAs || !menu->actions().contains(saveAs)) {
        return;
    }
    // Cannot fail here: "Save As…" is in the menu
    (void)insertAfterSaveAs(menu);
}

void MessageIdPluginInterface::setupReaderWindow(KXmlGuiWindow *window)
{
    // Called while the window is still being constructed, before its
    // setupGUI(): the action must already be in the window's collection so
    // that the toolbar layout and shortcuts saved by the user are applied.
    // Do NOT call into the viewer here (it may still be under construction).
    window->setProperty(kReaderSetupProperty, true);

    // Created without parent and named before being reparented: setParent()
    // sends ChildAdded to the window, which comes back to our event filter.
    auto action = new QAction(QIcon::fromTheme(u"edit-copy"_s), i18nc("@action", "Copy Message-ID"));
    action->setToolTip(i18nc("@info:tooltip", "Copy the Message-ID of the selected message to the clipboard"));
    action->setObjectName(QLatin1StringView(kCopyActionName));
    action->setParent(window);
    window->actionCollection()->addAction(QLatin1StringView(kCopyActionName), action);
    window->actionCollection()->setDefaultShortcut(action, QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_K));

    QPointer<KXmlGuiWindow> win(window);
    connect(action, &QAction::triggered, this, [win]() {
        QStringList ids;
        auto viewer = win ? win->findChild<MessageViewer::Viewer *>() : nullptr;
        if (viewer) {
            if (const auto msg = viewer->message()) {
                const KMime::Headers::MessageID *header = std::as_const(*msg).messageID();
                if (header && !header->identifier().isEmpty()) {
                    ids << QString::fromUtf8(header->identifier());
                }
            }
        }
        MessageIdUtil::copyToClipboard(ids);
    });

    // Message menu: (re)plug our action list every time the window's GUI is
    // built (setupGUI() now, createGUI() after "Configure Toolbars").
    connect(window->guiFactory(), &KXMLGUIFactory::clientAdded, action, [win, action](KXMLGUIClient *client) {
        if (!win || client != win.data()) {
            return;
        }
        QTimer::singleShot(0, action, [win, action]() {
            if (win && win->factory()) {
                win->plugActionList(QLatin1StringView(kReaderPluginList), {action});
            }
        });
    });
}

QAction *MessageIdPluginInterface::readerWindowAction(QWidget *window)
{
    return window ? window->findChild<QAction *>(QLatin1StringView(kCopyActionName), Qt::FindDirectChildrenOnly) : nullptr;
}

void MessageIdPluginInterface::addToSeparateReaderMenu(QMenu *menu, QWidget *window)
{
    QAction *copyAction = readerWindowAction(window);
    if (!copyAction || menu->actions().contains(copyAction)) {
        return;
    }
    // The message popup of a reader window contains the viewer's "Save Message…"
    // action, registered as "save_message". Identify it by name only: do NOT
    // call into the viewer here (it may still be under construction).
    const QList<QAction *> actions = menu->actions();
    for (QAction *action : actions) {
        if (action->objectName() == "save_message"_L1) {
            (void)insertAfter(menu, action, copyAction);
            return;
        }
    }
}

bool MessageIdPluginInterface::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::ChildAdded && watched->isWidgetType() && watched->inherits(kReaderWindowClass)
        && !watched->property(kReaderSetupProperty).toBool()) {
        // The first children of a reader window are added in its constructor,
        // before its GUI is built (base class parts give a different class name).
        if (auto window = qobject_cast<KXmlGuiWindow *>(watched)) {
            setupReaderWindow(window);
        }
    } else if (event->type() == QEvent::ChildPolished && watched->isWidgetType()) {
        auto menu = qobject_cast<QMenu *>(static_cast<QChildEvent *>(event)->child());
        if (menu) {
            if (watched == mMainWidget) {
                addToMainReaderMenu(menu);
            } else {
                addToSeparateReaderMenu(menu, static_cast<QWidget *>(watched)->window());
            }
        }
    }
    return PimCommon::GenericPluginInterface::eventFilter(watched, event);
}

#include "moc_messageidplugininterface.cpp"
