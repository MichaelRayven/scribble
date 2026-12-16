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

} // namespace diary
