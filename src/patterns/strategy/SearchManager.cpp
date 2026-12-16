#include "SearchManager.h"

#include "CombinedSearchStrategy.h"
#include "DateSearchStrategy.h"
#include "KeywordSearchStrategy.h"
#include "TagSearchStrategy.h"

namespace diary {

SearchManager::SearchManager()
    : m_strategy(std::make_unique<CombinedSearchStrategy>())
{
}

void SearchManager::setStrategy(std::unique_ptr<ISearchStrategy> strategy)
{
    if (strategy) {
        m_strategy = std::move(strategy);
    }
}

bool SearchManager::setStrategyById(const QString &strategyId)
{
    auto next = createStrategy(strategyId);
    if (!next) {
        return false;
    }
    m_strategy = std::move(next);
    return true;
}

const ISearchStrategy &SearchManager::strategy() const
{
    return *m_strategy;
}

QString SearchManager::activeStrategyId() const
{
    return m_strategy ? m_strategy->id() : QStringLiteral("combined");
}

QString SearchManager::activeStrategyName() const
{
    return m_strategy ? m_strategy->displayName() : QStringLiteral("Везде");
}

QString SearchManager::activeStrategyPlaceholder() const
{
    return m_strategy ? m_strategy->placeholder() : QString();
}

bool SearchManager::matchesCommonFilters(const Entry &entry, const SearchCriteria &criteria) const
{
    if (criteria.favoritesOnly && !entry.isFavorite()) {
        return false;
    }

    if (criteria.moodTagId > 0 && entry.moodTagId() != criteria.moodTagId) {
        return false;
    }

    if (!criteria.monthKey.trimmed().isEmpty() && entry.monthKey() != criteria.monthKey.trimmed()) {
        return false;
    }

    for (int tagId : criteria.tagIds) {
        if (!entry.hasTagId(tagId)) {
            return false;
        }
    }

    const QDate entryDate = entry.dateTime().date();
    if (criteria.dateFrom.isValid() && entryDate < criteria.dateFrom) {
        return false;
    }
    if (criteria.dateTo.isValid() && entryDate > criteria.dateTo) {
        return false;
    }

    return true;
}

QList<Entry> SearchManager::search(const QList<Entry> &entries, const SearchCriteria &criteria) const
{
    QList<Entry> result;
    result.reserve(entries.size());

    for (const Entry &entry : entries) {
        if (!matchesCommonFilters(entry, criteria)) {
            continue;
        }
        if (m_strategy && !m_strategy->matches(entry, criteria)) {
            continue;
        }
        result.append(entry);
    }
    return result;
}

std::unique_ptr<ISearchStrategy> SearchManager::createStrategy(const QString &strategyId)
{
    if (strategyId == QStringLiteral("keyword")) {
        return std::make_unique<KeywordSearchStrategy>();
    }
    if (strategyId == QStringLiteral("tag")) {
        return std::make_unique<TagSearchStrategy>();
    }
    if (strategyId == QStringLiteral("date")) {
        return std::make_unique<DateSearchStrategy>();
    }
    if (strategyId == QStringLiteral("combined")) {
        return std::make_unique<CombinedSearchStrategy>();
    }
    return nullptr;
}

} // namespace diary
