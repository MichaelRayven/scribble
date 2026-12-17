#pragma once

#include "ISearchStrategy.h"

namespace diary {

class DateSearchStrategy final : public ISearchStrategy {
public:
    QString id() const override { return QStringLiteral("date"); }
    QString displayName() const override { return QStringLiteral("По дате"); }
    QString placeholder() const override { return QStringLiteral("Дата в формате ГГГГ-ММ-ДД, ДД.ММ.ГГГГ или ГГГГ-ММ..."); }
    bool matches(const Entry &entry, const SearchCriteria &criteria) const override;
    SqlSearchClause buildSql(const SearchCriteria &criteria) const override;
};

} // namespace diary
