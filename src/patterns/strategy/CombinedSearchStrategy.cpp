#include "CombinedSearchStrategy.h"

#include <QRegularExpression>

namespace diary {

bool CombinedSearchStrategy::matches(const Entry &entry, const SearchCriteria &criteria) const
{
    // Selected tag IDs and date bounds always apply
    for (int tagId : criteria.tagIds) {
        if (!entry.hasTagId(tagId)) {
            return false;
        }
    }
    const QDate entryDate = entry.dateTime().date();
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

    // Tags never contain spaces: split tokens into #tags and plain text words
    const QStringList tokens = q.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    QStringList tagTokens;
    QStringList textTokens;
    for (const QString &tok : tokens) {
        if (tok.startsWith(QLatin1Char('#'))) {
            if (tok.size() > 1) {
                tagTokens.append(tok);
            }
        } else {
            textTokens.append(tok);
        }
    }

    if (!tagTokens.isEmpty() && !textTokens.isEmpty()) {
        SearchCriteria tagCrit;
        tagCrit.query = tagTokens.join(QLatin1Char(' '));
        SearchCriteria textCrit;
        textCrit.query = textTokens.join(QLatin1Char(' '));
        return m_tagStrategy.matches(entry, tagCrit)
               && m_keywordStrategy.matches(entry, textCrit);
    }

    if (!tagTokens.isEmpty()) {
        SearchCriteria tagCrit;
        tagCrit.query = tagTokens.join(QLatin1Char(' '));
        return m_tagStrategy.matches(entry, tagCrit);
    }

    // Plain query without #: match keywords OR tags OR date
    SearchCriteria queryOnly;
    queryOnly.query = q;
    return m_keywordStrategy.matches(entry, queryOnly)
           || m_tagStrategy.matches(entry, queryOnly)
           || m_dateStrategy.matches(entry, queryOnly);
}

} // namespace diary
