// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <PimCommonAkonadi/GenericPluginInterface>

#include <Akonadi/Item>

#include <QElapsedTimer>
#include <QPointer>
#include <QWidget>

class KActionCollection;
class KXMLGUIFactory;
class KXmlGuiWindow;
class QAction;
class QMenu;
class MessageLocator;

class MessageIdPluginInterface : public PimCommon::GenericPluginInterface
{
    Q_OBJECT
public:
    explicit MessageIdPluginInterface(QObject *parent = nullptr);
    ~MessageIdPluginInterface() override;

    void createAction(KActionCollection *ac) override;
    void exec() override;

    void setItems(const Akonadi::Item::List &items) override;
    void setCurrentItems(const Akonadi::Item::List &items) override;
    [[nodiscard]] PimCommon::GenericPluginInterface::RequireTypes requiresFeatures() const override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void copySelectedMessageIds();
    void findFromClipboard();
    void startSearch(const QString &messageId);
    void openLink(const QString &messageId);
    [[nodiscard]] QString askForMessageId(const QString &initialText);

    // The message list context menu is defined in KMail's XMLGUI file and has
    // no slot for plugins: our action is inserted at runtime, and again
    // whenever the GUI is rebuilt (e.g. when Kontact switches component).
    void attachToMessageListMenu();
    void scheduleAttach(int delayMs);

    // The reading pane context menus (main window and separate reader
    // windows) are QMenus built on the fly each time: we add our action when
    // they get polished, i.e. right before they are shown and sized.
    void addToMainReaderMenu(QMenu *menu);
    void addToSeparateReaderMenu(QMenu *menu, QWidget *window);

    // Separate reader windows have their own action collection and XMLGUI:
    // each one gets its own "Copy Message-ID" action (Message menu, toolbar,
    // shortcut, context menu), owned by the window.
    void setupReaderWindow(KXmlGuiWindow *window);
    [[nodiscard]] static QAction *readerWindowAction(QWidget *window);
    [[nodiscard]] bool insertAfter(QMenu *menu, QAction *anchor, QAction *action);
    void insertWithSeparator(QMenu *menu, QAction *before, QAction *action);

    [[nodiscard]] bool insertAfterSaveAs(QMenu *menu);

    // KMail's GUI client, action collection and main widget are destroyed
    // before this object (which belongs to a static singleton): never keep
    // raw pointers to them.
    QPointer<KActionCollection> mActionCollection;
    QPointer<QWidget> mMainWidget;
    QAction *mCopyAction = nullptr;
    QAction *mFindAction = nullptr;
    QPointer<KXMLGUIFactory> mConnectedFactory;
    int mAttachAttempts = 0;
    bool mAttachScheduled = false;
    bool mSearchRunning = false;
    QString mPendingLink; // requested while another search was running
    QElapsedTimer mSinceStart;

    Akonadi::Item::List mItems;
    QPointer<MessageLocator> mLocator;
};
