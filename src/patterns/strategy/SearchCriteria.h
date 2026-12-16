#pragma once

#include <QDate>
#include <QList>
#include <QString>

namespace diary {

struct SearchCriteria {
    QString query;           // keyword, tag query, or date query depending on active strategy
    QList<int> tagIds;       // selected topic tag IDs
    int moodTagId = 0;       // selected mood filter (0 = any)
    QString monthKey;        // "yyyy-MM" or empty for all months
    QDate dateFrom;          // optional start date
    QDate dateTo;            // optional end date
    bool favoritesOnly = false;

    bool isEmpty() const
    {
        return query.trimmed().isEmpty()
               && tagIds.isEmpty()
               && moodTagId <= 0
               && monthKey.trimmed().isEmpty()
               && !dateFrom.isValid()
               && !dateTo.isValid()
               && !favoritesOnly;
    }
};

} // namespace diary
