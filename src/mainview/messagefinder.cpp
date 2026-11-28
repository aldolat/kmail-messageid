// SPDX-License-Identifier: GPL-3.0-or-later
#include "messagefinder.h"
#include "messageid_debug.h"

#include <Akonadi/CollectionFetchJob>
#include <Akonadi/CollectionFetchScope>
#include <Akonadi/ItemFetchJob>
#include <Akonadi/ItemFetchScope>
#include <Akonadi/ItemSearchJob>
#include <Akonadi/MessageParts>
#include <Akonadi/SearchQuery>
#include <Akonadi/SpecialMailCollections>
#include <KMime/Message>

using namespace Qt::Literals::StringLiterals;

namespace
{
const QString kMailMimeType = u"message/rfc822"_s;

Akonadi::Collection::Id trashId()
{
    const Akonadi::Collection trash = Akonadi::SpecialMailCollections::self()->defaultCollection(Akonadi::SpecialMailCollections::Trash);
    return trash.isValid() ? trash.id() : -1;
}
}

MessageFinder::MessageFinder(QObject *parent)
    : QObject(parent)
{
}

MessageFinder::~MessageFinder()
{
    if (mScanJob) {
        mScanJob->kill(KJob::Quietly);
    }
}

void MessageFinder::start(const QString &messageId)
{
    mMessageId = messageId.toUtf8();
    startIndexedSearch();
}

void MessageFinder::addMatch(Akonadi::Item item)
{
    // Akonadi fills parentCollection() only when ancestors are fetched;
    // the folder id is always available as storageCollectionId().
    if (!item.parentCollection().isValid() && item.storageCollectionId() > 0) {
        item.setParentCollection(Akonadi::Collection(item.storageCollectionId()));
    }
    qCDebug(MESSAGEID_LOG) << "Match: item" << item.id() << "in folder" << item.parentCollection().id();
    mMatches << item;
}

bool MessageFinder::matches(const Akonadi::Item &item) const
{
    if (!item.hasPayload<std::shared_ptr<KMime::Message>>()) {
        return false;
    }
    const auto msg = item.payload<std::shared_ptr<KMime::Message>>();
    const KMime::Headers::MessageID *header = std::as_const(*msg).messageID();
    if (!header) {
        return false;
    }
    const QByteArray id = header->identifier();
    // Message-IDs are case sensitive in theory; accept a case-insensitive
    // match too, since some clients/servers alter the case.
    return id == mMessageId || id.compare(mMessageId, Qt::CaseInsensitive) == 0;
}

Akonadi::Item MessageFinder::bestMatch() const
{
    // Prefer a copy that is not in the trash.
    const Akonadi::Collection::Id trash = trashId();
    for (const Akonadi::Item &item : mMatches) {
        if (item.parentCollection().id() != trash) {
            return item;
        }
    }
    return mMatches.constFirst();
}

void MessageFinder::finishWithMatches()
{
    if (mDone) {
        return;
    }
    mDone = true;
    if (mMatches.isEmpty()) {
        Q_EMIT notFound();
    } else {
        Q_EMIT found(bestMatch());
    }
    deleteLater();
}

// --- 1. indexed search -----------------------------------------------------

void MessageFinder::startIndexedSearch()
{
    Akonadi::SearchQuery query;
    query.addTerm(Akonadi::EmailSearchTerm(Akonadi::EmailSearchTerm::Headers, QString::fromUtf8(mMessageId), Akonadi::SearchTerm::CondContains));

    auto job = new Akonadi::ItemSearchJob(query, this);
    job->setMimeTypes({kMailMimeType});
    job->setRecursive(true);
    job->setRemoteSearchEnabled(false);
    connect(job, &KJob::result, this, &MessageFinder::indexedSearchDone);
}

void MessageFinder::indexedSearchDone(KJob *job)
{
    auto searchJob = static_cast<Akonadi::ItemSearchJob *>(job);
    if (job->error()) {
        qCWarning(MESSAGEID_LOG) << "Indexed search failed, falling back to a full scan:" << job->errorString();
        startFullScan();
        return;
    }
    const Akonadi::Item::List candidates = searchJob->items();
    qCDebug(MESSAGEID_LOG) << "Indexed search returned" << candidates.size() << "candidates";
    if (candidates.isEmpty()) {
        startFullScan();
        return;
    }
    verifyCandidates(candidates);
}

void MessageFinder::verifyCandidates(const Akonadi::Item::List &candidates)
{
    auto job = new Akonadi::ItemFetchJob(candidates, this);
    job->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Envelope);
    job->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Header);
    job->fetchScope().setIgnoreRetrievalErrors(true);
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            qCWarning(MESSAGEID_LOG) << "Unable to fetch candidates:" << job->errorString();
        }
        const Akonadi::Item::List items = job->items();
        for (const Akonadi::Item &item : items) {
            if (matches(item)) {
                addMatch(item);
            }
        }
        if (mMatches.isEmpty()) {
            // The index can be stale: fall back to the full scan.
            startFullScan();
        } else {
            finishWithMatches();
        }
    });
}

// --- 2. full scan ----------------------------------------------------------

void MessageFinder::startFullScan()
{
    qCDebug(MESSAGEID_LOG) << "Starting full scan for" << mMessageId;
    auto job = new Akonadi::CollectionFetchJob(Akonadi::Collection::root(), Akonadi::CollectionFetchJob::Recursive, this);
    job->fetchScope().setContentMimeTypes({kMailMimeType});
    connect(job, &KJob::result, this, [this, job]() {
        if (job->error()) {
            mDone = true;
            Q_EMIT failed(job->errorString());
            deleteLater();
            return;
        }
        const Akonadi::Collection::Id trash = trashId();
        Akonadi::Collection::List trashLast;
        const Akonadi::Collection::List cols = job->collections();
        for (const Akonadi::Collection &col : cols) {
            if (col.isVirtual() || !col.contentMimeTypes().contains(kMailMimeType)) {
                continue;
            }
            if (col.id() == trash) {
                trashLast << col;
            } else {
                mCollections << col;
            }
        }
        mCollections << trashLast;
        scanNextCollection();
    });
}

void MessageFinder::scanNextCollection()
{
    if (mDone) {
        return;
    }
    if (!mMatches.isEmpty() || mCollections.isEmpty()) {
        finishWithMatches();
        return;
    }
    const Akonadi::Collection col = mCollections.takeFirst();
    auto job = new Akonadi::ItemFetchJob(col, this);
    job->setDeliveryOption(Akonadi::ItemFetchJob::EmitItemsInBatches);
    job->fetchScope().fetchPayloadPart(Akonadi::MessagePart::Envelope);
    job->fetchScope().setIgnoreRetrievalErrors(true);
    mScanJob = job;
    connect(job, &Akonadi::ItemFetchJob::itemsReceived, this, &MessageFinder::checkItems);
    connect(job, &KJob::result, this, [this, col](KJob *j) {
        if (j->error() && j->error() != KJob::KilledJobError) {
            qCWarning(MESSAGEID_LOG) << "Unable to scan folder" << col.name() << ":" << j->errorString();
        }
        mScanJob.clear();
        scanNextCollection();
    });
}

void MessageFinder::checkItems(const Akonadi::Item::List &items)
{
    for (const Akonadi::Item &item : items) {
        if (matches(item)) {
            addMatch(item);
        }
    }
    if (!mMatches.isEmpty() && mScanJob) {
        // Found: stop scanning this folder, result handler will finish.
        mScanJob->kill(KJob::EmitResult);
    }
}

#include "moc_messagefinder.cpp"
