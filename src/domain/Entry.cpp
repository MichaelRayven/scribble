#include "Entry.h"

#include <QRegularExpression>

namespace diary {

Entry::Entry(int id,
             int userId,
             QString title,
             QString content,
             QDateTime dateTime,
             int moodTagId,
             bool isFavorite,
             QDateTime updatedAt)
    : m_id(id)
    , m_userId(userId)
    , m_title(std::move(title))
    , m_content(std::move(content))
    , m_dateTime(std::move(dateTime))
    , m_updatedAt(std::move(updatedAt))
    , m_moodTagId(moodTagId)
    , m_isFavorite(isFavorite)
{
}

void Entry::setMoodTag(const Tag &moodTag)
{
    m_moodTag = moodTag;
    m_moodTagId = moodTag.id();
}

QList<int> Entry::tagIds() const
{
    QList<int> ids;
    ids.reserve(m_tags.size());
    for (const Tag &t : m_tags) {
        ids.append(t.id());
    }
    return ids;
}

bool Entry::hasTagId(int tagId) const
{
    if (m_moodTagId == tagId && tagId > 0) {
        return true;
    }
    for (const Tag &t : m_tags) {
        if (t.id() == tagId) {
            return true;
        }
    }
    return false;
}

bool Entry::hasTagName(const QString &name) const
{
    const QString needle = name.trimmed().toLower();
    if (needle.isEmpty()) {
        return false;
    }
    if (m_moodTag.id() > 0 && m_moodTag.name().toLower().contains(needle)) {
        return true;
    }
    for (const Tag &t : m_tags) {
        if (t.name().toLower().contains(needle)) {
            return true;
        }
    }
    return false;
}

QString Entry::preview(int maxLength) const
{
    QString normalized = m_content;
    normalized.replace(QRegularExpression(QStringLiteral("\\s+")), QStringLiteral(" "));
    normalized = normalized.trimmed();
    if (normalized.size() <= maxLength) {
        return normalized;
    }
    return normalized.left(maxLength).trimmed() + QStringLiteral("...");
}

int Entry::wordCount() const
{
    const QString trimmed = m_content.trimmed();
    if (trimmed.isEmpty()) {
        return 0;
    }
    return trimmed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts).size();
}

QString Entry::monthKey() const
{
    return m_dateTime.date().toString(QStringLiteral("yyyy-MM"));
}

} // namespace diary
