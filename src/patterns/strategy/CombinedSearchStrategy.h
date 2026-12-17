#pragma once

#include "DateSearchStrategy.h"
#include "ISearchStrategy.h"
#include "KeywordSearchStrategy.h"
#include "TagSearchStrategy.h"

namespace diary {

class CombinedSearchStrategy final : public ISearchStrategy {
public:
    QString id() const override { return QStringLiteral("combined"); }
    QString displayName() const override { return QStringLiteral("Везде"); }
    QString placeholder() const override { return QStringLiteral("Поиск по тексту, тегам или дате..."); }
    bool matches(const Entry &entry, const SearchCriteria &criteria) const override;
    SqlSearchClause buildSql(const SearchCriteria &criteria) const override;

private:
    KeywordSearchStrategy m_keywordStrategy;
    TagSearchStrategy m_tagStrategy;
    DateSearchStrategy m_dateStrategy;
};

} // namespace diary
