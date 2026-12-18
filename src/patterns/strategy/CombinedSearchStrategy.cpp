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

SqlSearchClause CombinedSearchStrategy::buildSql(const SearchCriteria &criteria) const
{
    SqlSearchClause clause;
    const QString q = criteria.query.trimmed();
    if (q.isEmpty()) {
        return clause;
    }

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

    QStringList joins;
    QStringList wheres;

    if (!tagTokens.isEmpty() && !textTokens.isEmpty()) {
        // Explicit #tag AND plain text words
        SearchCriteria tagCrit;
        tagCrit.query = tagTokens.join(QLatin1Char(' '));
        const SqlSearchClause tc = m_tagStrategy.buildSql(tagCrit);
        if (!tc.joinSql.isEmpty()) joins.append(tc.joinSql);
        if (!tc.whereSql.isEmpty()) wheres.append(QStringLiteral("(") + tc.whereSql + QStringLiteral(")"));
        for (auto it = tc.bindings.cbegin(); it != tc.bindings.cend(); ++it) {
            clause.bindings.insert(it.key(), it.value());
        }

        SearchCriteria textCrit;
        textCrit.query = textTokens.join(QLatin1Char(' '));
        const SqlSearchClause kc = m_keywordStrategy.buildSql(textCrit);
        if (!kc.joinSql.isEmpty()) joins.append(kc.joinSql);
        if (!kc.whereSql.isEmpty()) wheres.append(QStringLiteral("(") + kc.whereSql + QStringLiteral(")"));
        for (auto it = kc.bindings.cbegin(); it != kc.bindings.cend(); ++it) {
            clause.bindings.insert(it.key(), it.value());
        }
    } else if (!tagTokens.isEmpty()) {
        // Explicit #tag filter only
        SearchCriteria tagCrit;
        tagCrit.query = tagTokens.join(QLatin1Char(' '));
        const SqlSearchClause tc = m_tagStrategy.buildSql(tagCrit);
        if (!tc.joinSql.isEmpty()) joins.append(tc.joinSql);
        if (!tc.whereSql.isEmpty()) wheres.append(QStringLiteral("(") + tc.whereSql + QStringLiteral(")"));
        for (auto it = tc.bindings.cbegin(); it != tc.bindings.cend(); ++it) {
            clause.bindings.insert(it.key(), it.value());
        }
    } else if (!textTokens.isEmpty()) {
        // Plain query without '#': match full-text (FTS5) OR tag names
        SearchCriteria textCrit;
        textCrit.query = textTokens.join(QLatin1Char(' '));
        const SqlSearchClause kc = m_keywordStrategy.buildSql(textCrit);
        const SqlSearchClause tc = m_tagStrategy.buildSql(textCrit);

        QStringList orParts;
        if (!kc.whereSql.isEmpty()) {
            orParts.append(QStringLiteral("e.id IN (SELECT rowid FROM entries_fts WHERE %1)").arg(kc.whereSql));
            for (auto it = kc.bindings.cbegin(); it != kc.bindings.cend(); ++it) {
                clause.bindings.insert(it.key(), it.value());
            }
        }
        if (!tc.whereSql.isEmpty()) {
            orParts.append(QStringLiteral("(") + tc.whereSql + QStringLiteral(")"));
            for (auto it = tc.bindings.cbegin(); it != tc.bindings.cend(); ++it) {
                clause.bindings.insert(it.key(), it.value());
            }
        }
        if (!orParts.isEmpty()) {
            wheres.append(QStringLiteral("(") + orParts.join(QStringLiteral(" OR ")) + QStringLiteral(")"));
        }
    }

    clause.joinSql = joins.join(QLatin1Char(' '));
    clause.whereSql = wheres.join(QStringLiteral(" AND "));
    return clause;
}

} // namespace diary
