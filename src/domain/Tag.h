#pragma once

#include <QString>

namespace diary {

enum class TagType {
    Topic = 0,
    Mood = 1
};

class Tag {
public:
    Tag() = default;
    Tag(int id,
        int userId,
        QString name,
        TagType type,
        QString color,
        QString emoji = {});

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    int userId() const { return m_userId; }
    void setUserId(int userId) { m_userId = userId; }

    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }

    TagType type() const { return m_type; }
    void setType(TagType type) { m_type = type; }
    bool isMood() const { return m_type == TagType::Mood; }
    bool isTopic() const { return m_type == TagType::Topic; }

    QString typeString() const;
    static TagType typeFromString(const QString &value);

    QString color() const { return m_color; }
    void setColor(const QString &color) { m_color = color; }

    QString emoji() const { return m_emoji; }
    void setEmoji(const QString &emoji) { m_emoji = emoji; }

    int usageCount() const { return m_usageCount; }
    void setUsageCount(int count) { m_usageCount = count; }

    bool operator==(const Tag &other) const;

private:
    int m_id = 0;
    int m_userId = 0;
    QString m_name;
    TagType m_type = TagType::Topic;
    QString m_color = QStringLiteral("#5B8C85");
    QString m_emoji;
    int m_usageCount = 0;
};

} // namespace diary
