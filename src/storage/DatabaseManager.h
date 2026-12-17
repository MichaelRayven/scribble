#pragma once

#include "domain/Entry.h"
#include "domain/Tag.h"
#include "domain/User.h"
#include "domain/UserSettings.h"
#include "patterns/strategy/ISearchStrategy.h"

#include <QList>
#include <QSqlDatabase>
#include <QString>
#include <optional>

namespace diary {

class DatabaseManager {
public:
    explicit DatabaseManager(QString connectionName = QStringLiteral("personal_diary_conn"));
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool open(const QString &dbPath, QString *error = nullptr);
    void close();
    bool isOpen() const;
    QString databasePath() const { return m_dbPath; }

    // Single local author
    std::optional<User> ensureDefaultAuthor(QString *error = nullptr);
    bool updateAuthorName(int userId, const QString &displayName, QString *error = nullptr);

    // User settings
    UserSettings loadUserSettings(int userId) const;
    bool saveUserSettings(const UserSettings &settings, QString *error = nullptr);

    // Tags (mood & topic)
    QList<Tag> listTags(int userId, std::optional<TagType> filterType = std::nullopt) const;
    std::optional<Tag> findTagById(int tagId) const;
    std::optional<Tag> findTagByName(int userId, const QString &name, TagType type) const;
    int createTag(const Tag &tag, QString *error = nullptr);
    bool updateTag(const Tag &tag, QString *error = nullptr);
    bool deleteTag(int tagId, QString *error = nullptr);
    void seedDefaultTags(int userId);

    // Entries
    QList<Entry> listEntries(int userId) const;
    QList<Entry> searchEntries(int userId, const SqlSearchClause &clause) const;
    std::optional<Entry> findEntryById(int entryId) const;
    int createEntry(const Entry &entry, QString *error = nullptr);
    bool updateEntry(const Entry &entry, QString *error = nullptr);
    bool deleteEntry(int entryId, QString *error = nullptr);
    int restoreEntry(const Entry &entry, QString *error = nullptr);

private:
    bool initializeSchema(QString *error);
    bool replaceEntryTags(int entryId, const QList<int> &tagIds, QString *error);
    QList<Tag> loadTagsForEntry(int entryId) const;

    QString m_connectionName;
    QString m_dbPath;
    QSqlDatabase m_db;
};

} // namespace diary
