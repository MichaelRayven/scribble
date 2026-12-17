#pragma once

#include "SearchCriteria.h"
#include "domain/Entry.h"

#include <QString>
#include <QVariantMap>

namespace diary {

struct SqlSearchClause {
    QString joinSql;
    QString whereSql;
    QVariantMap bindings;
};

class ISearchStrategy {
public:
    virtual ~ISearchStrategy() = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual QString placeholder() const = 0;
    virtual bool matches(const Entry &entry, const SearchCriteria &criteria) const = 0;
    virtual SqlSearchClause buildSql(const SearchCriteria &criteria) const = 0;
};

} // namespace diary
