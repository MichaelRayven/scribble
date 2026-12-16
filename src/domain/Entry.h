#pragma once

#include "Tag.h"

#include <QDateTime>
#include <QList>
#include <QString>

namespace diary {

class Entry {
public:
    Entry() = default;
    Entry(int id,
          int userId,
          QString title,
          QString content,
          QDateTime dateTime,
          int moodTagId = 0,
          bool isFavorite = false,
          QDateTime updatedAt = QDateTime::currentDateTime());

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    int userId() const { return m_userId; }
    void setUserId(int userId) { m_userId = userId; }

    QString title() const { return m_title; }
    void setTitle(const QString &title) { m_title = title; }

    QString content() const { return m_content; }
    void setContent(const QString &content) { m_content = content; }

    QDateTime dateTime() const { return m_dateTime; }
    void setDateTime(const QDateTime &dt) { m_dateTime = dt; }

    QDateTime updatedAt() const { return m_updatedAt; }
    void setUpdatedAt(const QDateTime &dt) { m_updatedAt = dt; }

    int moodTagId() const { return m_moodTagId; }
    void setMoodTagId(int moodId) { m_moodTagId = moodId; }

    const Tag &moodTag() const { return m_moodTag; }
    void setMoodTag(const Tag &moodTag);

    const QList<Tag> &tags() const { return m_tags; }
    void setTags(const QList<Tag> &tags) { m_tags = tags; }

    QList<int> tagIds() const;
    bool hasTagId(int tagId) const;
    bool hasTagName(const QString &name) const;

    bool isFavorite() const { return m_isFavorite; }
    void setFavorite(bool favorite) { m_isFavorite = favorite; }

    QString preview(int maxLength = 140) const;
    int wordCount() const;
    QString monthKey() const; // "YYYY-MM"

private:
    int m_id = 0;
    int m_userId = 0;
    QString m_title;
    QString m_content;
    QDateTime m_dateTime = QDateTime::currentDateTime();
    QDateTime m_updatedAt = QDateTime::currentDateTime();
    int m_moodTagId = 0;
    Tag m_moodTag;
    QList<Tag> m_tags;
    bool m_isFavorite = false;
};

} // namespace diary
