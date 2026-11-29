// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <Akonadi/Collection>
#include <Akonadi/Item>

#include <QObject>
#include <QPointer>

class KJob;

/// Finds the Akonadi item whose Message-ID header matches exactly.
///
/// 1. Fast path: Akonadi indexed search (akonadi-search/Xapian) on the
///    message headers, then exact verification of each candidate.
/// 2. Fallback (index disabled or incomplete): scan of the envelopes of
///    every mail folder, stopping at the first match.
///
/// The object deletes itself after emitting one of its signals.
class MessageFinder : public QObject
{
    Q_OBJECT
public:
    explicit MessageFinder(QObject *parent = nullptr);
    ~MessageFinder() override;

    void start(const QString &messageId);

Q_SIGNALS:
    void found(const Akonadi::Item &item);
    void notFound();
    void failed(const QString &error);

private:
    void startIndexedSearch();
    void indexedSearchDone(KJob *job);
    void verifyCandidates(const Akonadi::Item::List &candidates);
    void startFullScan();
    void scanNextCollection();
    void checkItems(const Akonadi::Item::List &items);
    void finishWithMatches();

    void addMatch(Akonadi::Item item);
    [[nodiscard]] bool matches(const Akonadi::Item &item) const;
    [[nodiscard]] Akonadi::Item bestMatch() const;

    QByteArray mMessageId;
    Akonadi::Item::List mMatches;
    Akonadi::Collection::List mCollections;
    QPointer<KJob> mScanJob;
    bool mDone = false;
};
