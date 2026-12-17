#pragma once

#include "ISearchStrategy.h"
#include "SearchCriteria.h"
#include "domain/Entry.h"

#include <QList>
#include <QString>
#include <memory>

namespace diary {

class SearchManager {
public:
    SearchManager();

    void setStrategy(std::unique_ptr<ISearchStrategy> strategy);
    bool setStrategyById(const QString &strategyId);

    const ISearchStrategy &strategy() const;
    QString activeStrategyId() const;
    QString activeStrategyName() const;
    QString activeStrategyPlaceholder() const;

    QList<Entry> search(const QList<Entry> &entries, const SearchCriteria &criteria) const;
    SqlSearchClause buildSql(const SearchCriteria &criteria) const;

    static std::unique_ptr<ISearchStrategy> createStrategy(const QString &strategyId);

private:
    bool matchesCommonFilters(const Entry &entry, const SearchCriteria &criteria) const;

    std::unique_ptr<ISearchStrategy> m_strategy;
};

} // namespace diary
