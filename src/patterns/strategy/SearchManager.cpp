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

SqlSearchClause SearchManager::buildSql(const SearchCriteria &criteria) const
{
    SqlSearchClause clause;
    QStringList wheres;

    if (criteria.favoritesOnly) {
        wheres.append(QStringLiteral("e.is_favorite = 1"));
    }

    if (criteria.moodTagId > 0) {
        wheres.append(QStringLiteral("e.mood_tag_id = :mood_tag_id"));
        clause.bindings.insert(QStringLiteral(":mood_tag_id"), criteria.moodTagId);
    }

    if (!criteria.monthKey.trimmed().isEmpty()) {
        const QString mk = criteria.monthKey.trimmed();
        wheres.append(QStringLiteral("e.entry_datetime >= :month_from AND e.entry_datetime < :month_to"));
        const QDate firstDay = QDate::fromString(mk + QStringLiteral("-01"), QStringLiteral("yyyy-MM-dd"));
        if (firstDay.isValid()) {
            clause.bindings.insert(QStringLiteral(":month_from"), firstDay.toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
            clause.bindings.insert(QStringLiteral(":month_to"), firstDay.addMonths(1).toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
        } else {
            clause.bindings.insert(QStringLiteral(":month_from"), mk + QStringLiteral("-01T00:00:00"));
            clause.bindings.insert(QStringLiteral(":month_to"), mk + QStringLiteral("-32T00:00:00"));
        }
    }

    if (criteria.dateFrom.isValid()) {
        wheres.append(QStringLiteral("e.entry_datetime >= :date_from"));
        clause.bindings.insert(QStringLiteral(":date_from"),
                               criteria.dateFrom.toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
    }
    if (criteria.dateTo.isValid()) {
        wheres.append(QStringLiteral("e.entry_datetime < :date_to_excl"));
        clause.bindings.insert(QStringLiteral(":date_to_excl"),
                               criteria.dateTo.addDays(1).toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
    }

    for (int i = 0; i < criteria.tagIds.size(); ++i) {
        const QString param = QStringLiteral(":req_tag_id_%1").arg(i);
        wheres.append(QStringLiteral(
            "EXISTS (SELECT 1 FROM entry_tags et_req WHERE et_req.entry_id = e.id AND et_req.tag_id = %1)").arg(param));
        clause.bindings.insert(param, criteria.tagIds.at(i));
    }

    if (m_strategy) {
        const SqlSearchClause sc = m_strategy->buildSql(criteria);
        if (!sc.joinSql.trimmed().isEmpty()) {
            clause.joinSql = sc.joinSql;
        }
        if (!sc.whereSql.trimmed().isEmpty()) {
            wheres.append(QStringLiteral("(") + sc.whereSql + QStringLiteral(")"));
        }
        for (auto it = sc.bindings.cbegin(); it != sc.bindings.cend(); ++it) {
            clause.bindings.insert(it.key(), it.value());
        }
    }

    clause.whereSql = wheres.join(QStringLiteral(" AND "));
    return clause;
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
