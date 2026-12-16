#include "Tag.h"

namespace diary {

Tag::Tag(int id,
         int userId,
         QString name,
         TagType type,
         QString color,
         QString emoji)
    : m_id(id)
    , m_userId(userId)
    , m_name(std::move(name))
    , m_type(type)
    , m_color(std::move(color))
    , m_emoji(std::move(emoji))
{
}

QString Tag::typeString() const
{
    return m_type == TagType::Mood ? QStringLiteral("mood") : QStringLiteral("topic");
}

TagType Tag::typeFromString(const QString &value)
{
    return value.compare(QStringLiteral("mood"), Qt::CaseInsensitive) == 0
               ? TagType::Mood
               : TagType::Topic;
}

bool Tag::operator==(const Tag &other) const
{
    return m_id == other.m_id
           && m_userId == other.m_userId
           && m_name == other.m_name
           && m_type == other.m_type
           && m_color == other.m_color
           && m_emoji == other.m_emoji;
}

} // namespace diary
