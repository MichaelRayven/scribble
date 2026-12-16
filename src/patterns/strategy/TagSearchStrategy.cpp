#include "TagSearchStrategy.h"

#include <QRegularExpression>

namespace diary {

bool TagSearchStrategy::matches(const Entry &entry, const SearchCriteria &criteria) const
{
    // Selected tag IDs must all be present on the entry
    for (int requiredTagId : criteria.tagIds) {
        if (!entry.hasTagId(requiredTagId)) {
            return false;
        }
    }

    const QString needle = criteria.query.trimmed();
    if (needle.isEmpty()) {
        return true;
    }

    // Allow comma- or space-separated tag names, optionally prefixed with '#'
    const QStringList terms = needle.split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts);
    for (QString term : terms) {
        if (term.startsWith(QLatin1Char('#'))) {
            term.remove(0, 1);
        }
        if (term.isEmpty()) {
            continue;
        }
        if (!entry.hasTagName(term)) {
            return false;
        }
    }
    return true;
}

} // namespace diary
