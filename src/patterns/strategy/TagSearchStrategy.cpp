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

SqlSearchClause TagSearchStrategy::buildSql(const SearchCriteria &criteria) const
{
    SqlSearchClause clause;
    const QString needle = criteria.query.trimmed();
    if (needle.isEmpty()) {
        return clause;
    }

    const QStringList terms = needle.split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts);
    QStringList conditions;
    int idx = 0;
    for (QString term : terms) {
        if (term.startsWith(QLatin1Char('#'))) {
            term.remove(0, 1);
        }
        if (term.isEmpty()) {
            continue;
        }
        const QString pOrig = QStringLiteral(":tag_q_orig_%1").arg(idx);
        const QString pLow = QStringLiteral(":tag_q_low_%1").arg(idx);
        conditions.append(QStringLiteral(
            "EXISTS (SELECT 1 FROM entry_tags et JOIN tags t ON t.id = et.tag_id "
            "WHERE et.entry_id = e.id AND (t.name = %1 COLLATE NOCASE OR t.name = %2))")
            .arg(pOrig, pLow));
        clause.bindings.insert(pOrig, term);
        clause.bindings.insert(pLow, term.toLower());
        ++idx;
    }

    if (!conditions.isEmpty()) {
        clause.whereSql = conditions.join(QStringLiteral(" AND "));
    }
    return clause;
}

} // namespace diary
