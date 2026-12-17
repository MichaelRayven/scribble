#include "DateSearchStrategy.h"

namespace diary {

bool DateSearchStrategy::matches(const Entry &entry, const SearchCriteria &criteria) const
{
    const QDate entryDate = entry.dateTime().date();
    if (!entryDate.isValid()) {
        return false;
    }

    if (criteria.dateFrom.isValid() && entryDate < criteria.dateFrom) {
        return false;
    }
    if (criteria.dateTo.isValid() && entryDate > criteria.dateTo) {
        return false;
    }

    const QString q = criteria.query.trimmed();
    if (q.isEmpty()) {
        return true;
    }

    // Exact date parsing in common formats
    const QDate isoDate = QDate::fromString(q, QStringLiteral("yyyy-MM-dd"));
    if (isoDate.isValid()) {
        return entryDate == isoDate;
    }
    const QDate ruDate = QDate::fromString(q, QStringLiteral("dd.MM.yyyy"));
    if (ruDate.isValid()) {
        return entryDate == ruDate;
    }

    // Fallback: partial string match against ISO or localized formats (e.g. "2026-12", "04.12", "2026")
    const QString isoStr = entryDate.toString(QStringLiteral("yyyy-MM-dd"));
    const QString ruStr = entryDate.toString(QStringLiteral("dd.MM.yyyy"));
    return isoStr.contains(q, Qt::CaseInsensitive) || ruStr.contains(q, Qt::CaseInsensitive);
}

SqlSearchClause DateSearchStrategy::buildSql(const SearchCriteria &criteria) const
{
    SqlSearchClause clause;
    const QString q = criteria.query.trimmed();
    if (q.isEmpty()) {
        return clause;
    }

    const QDate isoDate = QDate::fromString(q, QStringLiteral("yyyy-MM-dd"));
    const QDate ruDate = QDate::fromString(q, QStringLiteral("dd.MM.yyyy"));
    const QDate exact = isoDate.isValid() ? isoDate : ruDate;
    if (exact.isValid()) {
        clause.whereSql = QStringLiteral("e.entry_datetime >= :q_date_from AND e.entry_datetime < :q_date_to");
        clause.bindings.insert(QStringLiteral(":q_date_from"), exact.toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
        clause.bindings.insert(QStringLiteral(":q_date_to"), exact.addDays(1).toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral("T00:00:00"));
        return clause;
    }

    clause.whereSql = QStringLiteral("e.entry_datetime LIKE :q_date_like");
    clause.bindings.insert(QStringLiteral(":q_date_like"), QStringLiteral("%") + q + QStringLiteral("%"));
    return clause;
}

} // namespace diary
