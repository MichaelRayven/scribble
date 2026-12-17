#pragma once

#include "ISearchStrategy.h"

namespace diary {

class TagSearchStrategy final : public ISearchStrategy {
public:
    QString id() const override { return QStringLiteral("tag"); }
    QString displayName() const override { return QStringLiteral("По тегам"); }
    QString placeholder() const override { return QStringLiteral("Введите название тега или настроения (например: учёба, радость)..."); }
    bool matches(const Entry &entry, const SearchCriteria &criteria) const override;
    SqlSearchClause buildSql(const SearchCriteria &criteria) const override;
};

} // namespace diary
