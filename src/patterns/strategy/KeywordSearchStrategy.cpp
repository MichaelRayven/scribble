#include "KeywordSearchStrategy.h"

namespace diary {

bool KeywordSearchStrategy::matches(const Entry &entry, const SearchCriteria &criteria) const
{
    const QString needle = criteria.query.trimmed();
    if (needle.isEmpty()) {
        return true;
    }

    // Split by whitespace so multi-word queries match all words in title or content
    const QStringList tokens = needle.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    const QString haystackTitle = entry.title().toLower();
    const QString haystackContent = entry.content().toLower();

    for (const QString &rawToken : tokens) {
        const QString token = rawToken.toLower();
        if (!haystackTitle.contains(token) && !haystackContent.contains(token)) {
            return false;
        }
    }
    return true;
}

SqlSearchClause KeywordSearchStrategy::buildSql(const SearchCriteria &criteria) const
{
    SqlSearchClause clause;
    const QString needle = criteria.query.trimmed();
    if (needle.isEmpty()) {
        return clause;
    }

    const QStringList tokens = needle.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    QStringList ftsTerms;
    for (QString tok : tokens) {
        tok.remove(QLatin1Char('"'));
        tok.remove(QLatin1Char('*'));
        if (!tok.isEmpty()) {
            ftsTerms.append(QStringLiteral("\"%1\"*").arg(tok));
        }
    }
    if (ftsTerms.isEmpty()) {
        return clause;
    }

    clause.joinSql = QStringLiteral("JOIN entries_fts fts ON fts.rowid = e.id");
    clause.whereSql = QStringLiteral("entries_fts MATCH :fts_query");
    clause.bindings.insert(QStringLiteral(":fts_query"), ftsTerms.join(QLatin1Char(' ')));
    return clause;
}

} // namespace diary
