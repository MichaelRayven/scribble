#pragma once

#include "SearchCriteria.h"
#include "domain/Entry.h"

#include <QString>

namespace diary {

class ISearchStrategy {
public:
    virtual ~ISearchStrategy() = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual QString placeholder() const = 0;
    virtual bool matches(const Entry &entry, const SearchCriteria &criteria) const = 0;
};

} // namespace diary
