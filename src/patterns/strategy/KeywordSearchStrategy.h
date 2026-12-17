#pragma once

#include "ISearchStrategy.h"

namespace diary {

class KeywordSearchStrategy final : public ISearchStrategy {
public:
    QString id() const override { return QStringLiteral("keyword"); }
    QString displayName() const override { return QStringLiteral("По тексту"); }
    QString placeholder() const override { return QStringLiteral("Поиск по заголовку и тексту записей..."); }
    bool matches(const Entry &entry, const SearchCriteria &criteria) const override;
    SqlSearchClause buildSql(const SearchCriteria &criteria) const override;
};

} // namespace diary
