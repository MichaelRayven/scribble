#include "DatabaseManager.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace diary {

namespace {

QString nonNull(const QString &s)
{
    return s.isNull() ? QStringLiteral("") : s;
}

QString isoDateTime(const QDateTime &dt)
{
    return dt.isValid() ? dt.toString(Qt::ISODate) : QDateTime::currentDateTime().toString(Qt::ISODate);
}

QDateTime fromIsoDateTime(const QString &str)
{
    QDateTime dt = QDateTime::fromString(str, Qt::ISODate);
    return dt.isValid() ? dt : QDateTime::currentDateTime();
}

} // namespace

DatabaseManager::DatabaseManager(QString connectionName)
    : m_connectionName(std::move(connectionName))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

bool DatabaseManager::open(const QString &dbPath, QString *error)
{
    close();

    if (dbPath != QStringLiteral(":memory:")) {
        QFileInfo fi(dbPath);
        QDir dir = fi.absoluteDir();
        if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
            if (error) {
                *error = QStringLiteral("Не удалось создать каталог для базы данных: %1").arg(dir.absolutePath());
            }
            return false;
        }
    }

    m_dbPath = dbPath;
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_db.setDatabaseName(dbPath);

    if (!m_db.open()) {
        if (error) {
            *error = QStringLiteral("Ошибка открытия SQLite: %1").arg(m_db.lastError().text());
        }
        return false;
    }

    QSqlQuery pragma(m_db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON;"));
    pragma.exec(QStringLiteral("PRAGMA journal_mode = WAL;"));

    return initializeSchema(error);
}

void DatabaseManager::close()
{
    if (m_db.isValid()) {
        if (m_db.isOpen()) {
            m_db.close();
        }
        m_db = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool DatabaseManager::isOpen() const
{
    return m_db.isValid() && m_db.isOpen();
}

bool DatabaseManager::initializeSchema(QString *error)
{
    static const QStringList statements = {
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                username TEXT NOT NULL UNIQUE COLLATE NOCASE,
                display_name TEXT NOT NULL,
                password_hash TEXT NOT NULL DEFAULT '',
                avatar_color TEXT NOT NULL DEFAULT '#4F6D7A',
                created_at TEXT NOT NULL
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS user_settings (
                user_id INTEGER PRIMARY KEY REFERENCES users(id) ON DELETE CASCADE,
                theme TEXT NOT NULL DEFAULT 'light',
                font_scale REAL NOT NULL DEFAULT 1.0,
                confirm_delete INTEGER NOT NULL DEFAULT 0,
                default_search_strategy TEXT NOT NULL DEFAULT 'combined',
                companion_enabled INTEGER NOT NULL DEFAULT 1,
                companion_name TEXT NOT NULL DEFAULT 'Морти',
                reminder_enabled INTEGER NOT NULL DEFAULT 0,
                reminder_time TEXT NOT NULL DEFAULT '22:00',
                shortcut_new_note TEXT NOT NULL DEFAULT 'Alt+D',
                shortcut_search TEXT NOT NULL DEFAULT 'Alt+S',
                shortcut_activity TEXT NOT NULL DEFAULT 'Alt+A',
                shortcut_save TEXT NOT NULL DEFAULT 'Ctrl+S',
                shortcut_toggle_sidebar TEXT NOT NULL DEFAULT 'Alt+B',
                shortcut_bold TEXT NOT NULL DEFAULT 'Ctrl+B',
                shortcut_italic TEXT NOT NULL DEFAULT 'Ctrl+I',
                shortcut_heading TEXT NOT NULL DEFAULT 'Ctrl+H',
                shortcut_list TEXT NOT NULL DEFAULT 'Ctrl+Shift+L',
                shortcut_link TEXT NOT NULL DEFAULT 'Ctrl+K',
                shortcut_image TEXT NOT NULL DEFAULT 'Ctrl+Shift+I',
                sidebar_open INTEGER NOT NULL DEFAULT 1
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS tags (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
                name TEXT NOT NULL,
                type TEXT NOT NULL CHECK(type IN ('topic', 'mood')),
                color TEXT NOT NULL,
                emoji TEXT NOT NULL DEFAULT '',
                UNIQUE(user_id, name, type)
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS entries (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
                title TEXT NOT NULL,
                content TEXT NOT NULL,
                entry_datetime TEXT NOT NULL,
                updated_at TEXT NOT NULL,
                mood_tag_id INTEGER REFERENCES tags(id) ON DELETE SET NULL,
                is_favorite INTEGER NOT NULL DEFAULT 0
            )
        )"),
        QStringLiteral(R"(
            CREATE TABLE IF NOT EXISTS entry_tags (
                entry_id INTEGER NOT NULL REFERENCES entries(id) ON DELETE CASCADE,
                tag_id INTEGER NOT NULL REFERENCES tags(id) ON DELETE CASCADE,
                PRIMARY KEY (entry_id, tag_id)
            )
        )"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_entries_user_date ON entries(user_id, entry_datetime DESC)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_entries_user_mood_date ON entries(user_id, mood_tag_id, entry_datetime DESC)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_entry_tags_tag_entry ON entry_tags(tag_id, entry_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tags_user_type ON tags(user_id, type)"),
        QStringLiteral(R"(
            CREATE VIRTUAL TABLE IF NOT EXISTS entries_fts USING fts5(
                title, content,
                content='entries',
                content_rowid='id',
                tokenize='unicode61'
            )
        )"),
        QStringLiteral(R"(
            CREATE TRIGGER IF NOT EXISTS entries_ai AFTER INSERT ON entries BEGIN
                INSERT INTO entries_fts(rowid, title, content) VALUES (new.id, new.title, new.content);
            END
        )"),
        QStringLiteral(R"(
            CREATE TRIGGER IF NOT EXISTS entries_ad AFTER DELETE ON entries BEGIN
                INSERT INTO entries_fts(entries_fts, rowid, title, content) VALUES('delete', old.id, old.title, old.content);
            END
        )"),
        QStringLiteral(R"(
            CREATE TRIGGER IF NOT EXISTS entries_au AFTER UPDATE ON entries BEGIN
                INSERT INTO entries_fts(entries_fts, rowid, title, content) VALUES('delete', old.id, old.title, old.content);
                INSERT INTO entries_fts(rowid, title, content) VALUES (new.id, new.title, new.content);
            END
        )")
    };

    QSqlQuery query(m_db);
    for (const QString &sql : statements) {
        if (!query.exec(sql)) {
            if (error) {
                *error = QStringLiteral("Ошибка инициализации схемы БД: %1").arg(query.lastError().text());
            }
            return false;
        }
    }

    // Safe forward migrations for existing databases
    static const QStringList migrations = {
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN companion_enabled INTEGER NOT NULL DEFAULT 1"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN companion_name TEXT NOT NULL DEFAULT 'Морти'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN reminder_enabled INTEGER NOT NULL DEFAULT 0"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN reminder_time TEXT NOT NULL DEFAULT '22:00'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_new_note TEXT NOT NULL DEFAULT 'Alt+D'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_search TEXT NOT NULL DEFAULT 'Alt+S'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_activity TEXT NOT NULL DEFAULT 'Alt+A'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_save TEXT NOT NULL DEFAULT 'Ctrl+S'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_toggle_sidebar TEXT NOT NULL DEFAULT 'Alt+B'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_bold TEXT NOT NULL DEFAULT 'Ctrl+B'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_italic TEXT NOT NULL DEFAULT 'Ctrl+I'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_heading TEXT NOT NULL DEFAULT 'Ctrl+H'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_list TEXT NOT NULL DEFAULT 'Ctrl+Shift+L'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_link TEXT NOT NULL DEFAULT 'Ctrl+K'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN shortcut_image TEXT NOT NULL DEFAULT 'Ctrl+Shift+I'"),
        QStringLiteral("ALTER TABLE user_settings ADD COLUMN sidebar_open INTEGER NOT NULL DEFAULT 1")
    };
    for (const QString &m : migrations) {
        query.exec(m); // Ignore "duplicate column" errors on already-migrated DBs
    }

    // Ensure FTS5 index is populated for any pre-existing entries
    query.exec(QStringLiteral("INSERT INTO entries_fts(entries_fts) VALUES('rebuild')"));

    return true;
}

std::optional<User> DatabaseManager::ensureDefaultAuthor(QString *error)
{
    if (!isOpen()) {
        if (error) {
            *error = QStringLiteral("База данных не открыта");
        }
        return std::nullopt;
    }

    QSqlQuery query(m_db);
    if (query.exec(QStringLiteral("SELECT id, display_name, created_at FROM users ORDER BY id ASC LIMIT 1"))
        && query.next()) {
        User u(query.value(0).toInt(),
               query.value(1).toString(),
               fromIsoDateTime(query.value(2).toString()));
        u.setSettings(loadUserSettings(u.id()));
        if (listTags(u.id()).isEmpty()) {
            seedDefaultTags(u.id());
        }
        return u;
    }

    m_db.transaction();
    QSqlQuery insert(m_db);
    insert.prepare(QStringLiteral(R"(
        INSERT INTO users (username, display_name, password_hash, avatar_color, created_at)
        VALUES ('local', :display_name, '', '#C67B52', :created_at)
    )"));
    const QDateTime now = QDateTime::currentDateTime();
    insert.bindValue(QStringLiteral(":display_name"), QStringLiteral("Автор"));
    insert.bindValue(QStringLiteral(":created_at"), isoDateTime(now));

    if (!insert.exec()) {
        m_db.rollback();
        if (error) {
            *error = QStringLiteral("Ошибка создания автора: %1").arg(insert.lastError().text());
        }
        return std::nullopt;
    }

    const int newId = insert.lastInsertId().toInt();
    UserSettings settings;
    settings.userId = newId;
    if (!saveUserSettings(settings, error)) {
        m_db.rollback();
        return std::nullopt;
    }

    m_db.commit();
    seedDefaultTags(newId);

    User author(newId, QStringLiteral("Автор"), now);
    author.setSettings(settings);
    return author;
}

bool DatabaseManager::updateAuthorName(int userId, const QString &displayName, QString *error)
{
    const QString cleaned = displayName.trimmed();
    if (!isOpen() || userId <= 0 || cleaned.isEmpty()) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("UPDATE users SET display_name = :display_name WHERE id = :id"));
    query.bindValue(QStringLiteral(":display_name"), cleaned);
    query.bindValue(QStringLiteral(":id"), userId);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка обновления имени автора: %1").arg(query.lastError().text());
        }
        return false;
    }
    return true;
}

UserSettings DatabaseManager::loadUserSettings(int userId) const
{
    UserSettings settings;
    settings.userId = userId;
    if (!isOpen() || userId <= 0) {
        return settings;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        SELECT theme, font_scale, confirm_delete, default_search_strategy,
               companion_enabled, companion_name, reminder_enabled, reminder_time,
               shortcut_new_note, shortcut_search, shortcut_activity,
               shortcut_save, shortcut_toggle_sidebar,
               shortcut_bold, shortcut_italic, shortcut_heading,
               shortcut_list, shortcut_link, shortcut_image, sidebar_open
        FROM user_settings
        WHERE user_id = :user_id
    )"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (query.exec() && query.next()) {
        settings.theme = query.value(0).toString();
        settings.fontScale = query.value(1).toDouble();
        settings.confirmDelete = query.value(2).toInt() != 0;
        settings.defaultSearchStrategy = query.value(3).toString();
        settings.companionEnabled = query.value(4).toInt() != 0;
        if (!query.value(5).toString().trimmed().isEmpty())
            settings.companionName = query.value(5).toString();
        settings.reminderEnabled = query.value(6).toInt() != 0;
        if (!query.value(7).toString().trimmed().isEmpty())
            settings.reminderTime = query.value(7).toString();
        if (!query.value(8).toString().trimmed().isEmpty())
            settings.shortcutNewNote = query.value(8).toString();
        if (!query.value(9).toString().trimmed().isEmpty())
            settings.shortcutSearch = query.value(9).toString();
        if (!query.value(10).toString().trimmed().isEmpty())
            settings.shortcutActivity = query.value(10).toString();
        if (!query.value(11).toString().trimmed().isEmpty())
            settings.shortcutSave = query.value(11).toString();
        if (!query.value(12).toString().trimmed().isEmpty())
            settings.shortcutToggleSidebar = query.value(12).toString();
        if (!query.value(13).toString().trimmed().isEmpty())
            settings.shortcutBold = query.value(13).toString();
        if (!query.value(14).toString().trimmed().isEmpty())
            settings.shortcutItalic = query.value(14).toString();
        if (!query.value(15).toString().trimmed().isEmpty())
            settings.shortcutHeading = query.value(15).toString();
        if (!query.value(16).toString().trimmed().isEmpty())
            settings.shortcutList = query.value(16).toString();
        if (!query.value(17).toString().trimmed().isEmpty())
            settings.shortcutLink = query.value(17).toString();
        if (!query.value(18).toString().trimmed().isEmpty())
            settings.shortcutImage = query.value(18).toString();
        settings.sidebarOpen = query.value(19).toInt() != 0;
    }
    return settings;
}

bool DatabaseManager::saveUserSettings(const UserSettings &settings, QString *error)
{
    if (!isOpen() || settings.userId <= 0) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        INSERT INTO user_settings (
            user_id, theme, font_scale, confirm_delete, default_search_strategy,
            companion_enabled, companion_name, reminder_enabled, reminder_time,
            shortcut_new_note, shortcut_search, shortcut_activity,
            shortcut_save, shortcut_toggle_sidebar,
            shortcut_bold, shortcut_italic, shortcut_heading,
            shortcut_list, shortcut_link, shortcut_image, sidebar_open
        )
        VALUES (
            :user_id, :theme, :font_scale, :confirm_delete, :strategy,
            :companion_enabled, :companion_name, :reminder_enabled, :reminder_time,
            :sc_new_note, :sc_search, :sc_activity, :sc_save, :sc_toggle_sidebar,
            :sc_bold, :sc_italic, :sc_heading, :sc_list, :sc_link, :sc_image, :sidebar_open
        )
        ON CONFLICT(user_id) DO UPDATE SET
            theme = excluded.theme,
            font_scale = excluded.font_scale,
            confirm_delete = excluded.confirm_delete,
            default_search_strategy = excluded.default_search_strategy,
            companion_enabled = excluded.companion_enabled,
            companion_name = excluded.companion_name,
            reminder_enabled = excluded.reminder_enabled,
            reminder_time = excluded.reminder_time,
            shortcut_new_note = excluded.shortcut_new_note,
            shortcut_search = excluded.shortcut_search,
            shortcut_activity = excluded.shortcut_activity,
            shortcut_save = excluded.shortcut_save,
            shortcut_toggle_sidebar = excluded.shortcut_toggle_sidebar,
            shortcut_bold = excluded.shortcut_bold,
            shortcut_italic = excluded.shortcut_italic,
            shortcut_heading = excluded.shortcut_heading,
            shortcut_list = excluded.shortcut_list,
            shortcut_link = excluded.shortcut_link,
            shortcut_image = excluded.shortcut_image,
            sidebar_open = excluded.sidebar_open
    )"));
    query.bindValue(QStringLiteral(":user_id"), settings.userId);
    query.bindValue(QStringLiteral(":theme"), settings.theme);
    query.bindValue(QStringLiteral(":font_scale"), settings.fontScale);
    query.bindValue(QStringLiteral(":confirm_delete"), settings.confirmDelete ? 1 : 0);
    query.bindValue(QStringLiteral(":strategy"), settings.defaultSearchStrategy);
    query.bindValue(QStringLiteral(":companion_enabled"), settings.companionEnabled ? 1 : 0);
    query.bindValue(QStringLiteral(":companion_name"), nonNull(settings.companionName));
    query.bindValue(QStringLiteral(":reminder_enabled"), settings.reminderEnabled ? 1 : 0);
    query.bindValue(QStringLiteral(":reminder_time"), nonNull(settings.reminderTime));
    query.bindValue(QStringLiteral(":sc_new_note"), nonNull(settings.shortcutNewNote));
    query.bindValue(QStringLiteral(":sc_search"), nonNull(settings.shortcutSearch));
    query.bindValue(QStringLiteral(":sc_activity"), nonNull(settings.shortcutActivity));
    query.bindValue(QStringLiteral(":sc_save"), nonNull(settings.shortcutSave));
    query.bindValue(QStringLiteral(":sc_toggle_sidebar"), nonNull(settings.shortcutToggleSidebar));
    query.bindValue(QStringLiteral(":sc_bold"), nonNull(settings.shortcutBold));
    query.bindValue(QStringLiteral(":sc_italic"), nonNull(settings.shortcutItalic));
    query.bindValue(QStringLiteral(":sc_heading"), nonNull(settings.shortcutHeading));
    query.bindValue(QStringLiteral(":sc_list"), nonNull(settings.shortcutList));
    query.bindValue(QStringLiteral(":sc_link"), nonNull(settings.shortcutLink));
    query.bindValue(QStringLiteral(":sc_image"), nonNull(settings.shortcutImage));
    query.bindValue(QStringLiteral(":sidebar_open"), settings.sidebarOpen ? 1 : 0);

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка сохранения настроек: %1").arg(query.lastError().text());
        }
        return false;
    }
    return true;
}

QList<Tag> DatabaseManager::listTags(int userId, std::optional<TagType> filterType) const
{
    QList<Tag> result;
    if (!isOpen() || userId <= 0) {
        return result;
    }

    QString sql = QStringLiteral(R"(
        SELECT t.id, t.user_id, t.name, t.type, t.color, t.emoji,
               CASE
                   WHEN t.type = 'mood' THEN (SELECT COUNT(*) FROM entries e WHERE e.mood_tag_id = t.id)
                   ELSE (SELECT COUNT(*) FROM entry_tags et WHERE et.tag_id = t.id)
               END AS usage_count
        FROM tags t
        WHERE t.user_id = :user_id
    )");

    if (filterType.has_value()) {
        sql += QStringLiteral(" AND t.type = :type");
    }
    sql += QStringLiteral(" ORDER BY t.type DESC, usage_count DESC, t.name COLLATE NOCASE ASC");

    QSqlQuery query(m_db);
    query.prepare(sql);
    query.bindValue(QStringLiteral(":user_id"), userId);
    if (filterType.has_value()) {
        query.bindValue(QStringLiteral(":type"),
                        *filterType == TagType::Mood ? QStringLiteral("mood") : QStringLiteral("topic"));
    }

    if (!query.exec()) {
        return result;
    }

    while (query.next()) {
        Tag t(query.value(0).toInt(),
              query.value(1).toInt(),
              query.value(2).toString(),
              Tag::typeFromString(query.value(3).toString()),
              query.value(4).toString(),
              query.value(5).toString());
        t.setUsageCount(query.value(6).toInt());
        result.append(t);
    }
    return result;
}

std::optional<Tag> DatabaseManager::findTagById(int tagId) const
{
    if (!isOpen() || tagId <= 0) {
        return std::nullopt;
    }
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("SELECT id, user_id, name, type, color, emoji FROM tags WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), tagId);
    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }
    return Tag(query.value(0).toInt(),
               query.value(1).toInt(),
               query.value(2).toString(),
               Tag::typeFromString(query.value(3).toString()),
               query.value(4).toString(),
               query.value(5).toString());
}

std::optional<Tag> DatabaseManager::findTagByName(int userId, const QString &name, TagType type) const
{
    if (!isOpen() || userId <= 0 || name.trimmed().isEmpty()) {
        return std::nullopt;
    }
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        SELECT id, user_id, name, type, color, emoji
        FROM tags
        WHERE user_id = :user_id AND lower(name) = lower(:name) AND type = :type
    )"));
    query.bindValue(QStringLiteral(":user_id"), userId);
    query.bindValue(QStringLiteral(":name"), name.trimmed());
    query.bindValue(QStringLiteral(":type"),
                    type == TagType::Mood ? QStringLiteral("mood") : QStringLiteral("topic"));
    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }
    return Tag(query.value(0).toInt(),
               query.value(1).toInt(),
               query.value(2).toString(),
               Tag::typeFromString(query.value(3).toString()),
               query.value(4).toString(),
               query.value(5).toString());
}

int DatabaseManager::createTag(const Tag &tag, QString *error)
{
    if (!isOpen() || tag.userId() <= 0) {
        if (error) {
            *error = QStringLiteral("Невозможно создать метку без активного пользователя");
        }
        return -1;
    }

    const QString cleanName = tag.name().trimmed();
    if (cleanName.isEmpty()) {
        if (error) {
            *error = QStringLiteral("Название метки не может быть пустым");
        }
        return -1;
    }

    if (cleanName.size() > 24) {
        if (error) {
            *error = QStringLiteral("Название тега не должно превышать 24 символа");
        }
        return -1;
    }
    if (tag.type() == TagType::Topic && cleanName.contains(QLatin1Char(' '))) {
        if (error) {
            *error = QStringLiteral("Название тега не должно содержать пробелы");
        }
        return -1;
    }

    if (findTagByName(tag.userId(), cleanName, tag.type()).has_value()) {
        if (error) {
            *error = QStringLiteral("Метка «%1» уже существует").arg(cleanName);
        }
        return -1;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        INSERT INTO tags (user_id, name, type, color, emoji)
        VALUES (:user_id, :name, :type, :color, :emoji)
    )"));
    query.bindValue(QStringLiteral(":user_id"), tag.userId());
    query.bindValue(QStringLiteral(":name"), nonNull(cleanName));
    query.bindValue(QStringLiteral(":type"), nonNull(tag.typeString()));
    query.bindValue(QStringLiteral(":color"),
                    tag.color().isEmpty() ? QStringLiteral("#5B8C85") : tag.color());
    query.bindValue(QStringLiteral(":emoji"), nonNull(tag.emoji().trimmed()));

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка создания метки: %1").arg(query.lastError().text());
        }
        return -1;
    }
    return query.lastInsertId().toInt();
}

bool DatabaseManager::updateTag(const Tag &tag, QString *error)
{
    if (!isOpen() || tag.id() <= 0) {
        return false;
    }

    const QString cleanName = tag.name().trimmed();
    if (cleanName.isEmpty()) {
        if (error) {
            *error = QStringLiteral("Название метки не может быть пустым");
        }
        return false;
    }

    if (cleanName.size() > 24) {
        if (error) {
            *error = QStringLiteral("Название тега не должно превышать 24 символа");
        }
        return false;
    }
    if (tag.type() == TagType::Topic && cleanName.contains(QLatin1Char(' '))) {
        if (error) {
            *error = QStringLiteral("Название тега не должно содержать пробелы");
        }
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        UPDATE tags
        SET name = :name, color = :color, emoji = :emoji
        WHERE id = :id AND user_id = :user_id
    )"));
    query.bindValue(QStringLiteral(":name"), nonNull(cleanName));
    query.bindValue(QStringLiteral(":color"), nonNull(tag.color()));
    query.bindValue(QStringLiteral(":emoji"), nonNull(tag.emoji().trimmed()));
    query.bindValue(QStringLiteral(":id"), tag.id());
    query.bindValue(QStringLiteral(":user_id"), tag.userId());

    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка обновления метки: %1").arg(query.lastError().text());
        }
        return false;
    }
    return query.numRowsAffected() > 0;
}

bool DatabaseManager::deleteTag(int tagId, QString *error)
{
    if (!isOpen() || tagId <= 0) {
        return false;
    }
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM tags WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), tagId);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка удаления метки: %1").arg(query.lastError().text());
        }
        return false;
    }
    return query.numRowsAffected() > 0;
}

void DatabaseManager::seedDefaultTags(int userId)
{
    struct SeedTag {
        const char *name;
        TagType type;
        const char *color;
        const char *emoji;
    };

    static const SeedTag defaults[] = {
        {"Отлично",     TagType::Mood,  "#7BA889", ""},
        {"Спокойно",    TagType::Mood,  "#84A4B5", ""},
        {"Нейтрально",  TagType::Mood,  "#C4B8A8", ""},
        {"Усталость",   TagType::Mood,  "#B8997E", ""},
        {"Тревожно",    TagType::Mood,  "#C98982", ""},

        {"мысли",       TagType::Topic, "#C67B52", ""},
        {"учёба",       TagType::Topic, "#84A4B5", ""},
        {"работа",      TagType::Topic, "#7BA889", ""},
        {"идеи",        TagType::Topic, "#B8997E", ""},
        {"книги",       TagType::Topic, "#9E5750", ""},
        {"здоровье",    TagType::Topic, "#467054", ""},
        {"семья",       TagType::Topic, "#C67B52", ""}
    };

    for (const auto &item : defaults) {
        Tag t(0,
              userId,
              QString::fromUtf8(item.name),
              item.type,
              QString::fromLatin1(item.color),
              QString::fromUtf8(item.emoji));
        createTag(t);
    }
}

QList<Tag> DatabaseManager::loadTagsForEntry(int entryId) const
{
    QList<Tag> tags;
    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        SELECT t.id, t.user_id, t.name, t.type, t.color, t.emoji
        FROM tags t
        INNER JOIN entry_tags et ON et.tag_id = t.id
        WHERE et.entry_id = :entry_id
        ORDER BY t.name COLLATE NOCASE ASC
    )"));
    query.bindValue(QStringLiteral(":entry_id"), entryId);
    if (query.exec()) {
        while (query.next()) {
            tags.append(Tag(query.value(0).toInt(),
                            query.value(1).toInt(),
                            query.value(2).toString(),
                            Tag::typeFromString(query.value(3).toString()),
                            query.value(4).toString(),
                            query.value(5).toString()));
        }
    }
    return tags;
}

QList<Entry> DatabaseManager::listEntries(int userId) const
{
    QList<Entry> result;
    if (!isOpen() || userId <= 0) {
        return result;
    }

    QHash<int, Tag> tagMap;
    for (const Tag &t : listTags(userId)) {
        tagMap.insert(t.id(), t);
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        SELECT id, user_id, title, content, entry_datetime, updated_at, mood_tag_id, is_favorite
        FROM entries
        WHERE user_id = :user_id
        ORDER BY entry_datetime DESC, id DESC
    )"));
    query.bindValue(QStringLiteral(":user_id"), userId);

    if (!query.exec()) {
        return result;
    }

    while (query.next()) {
        const int entryId = query.value(0).toInt();
        const int moodId = query.value(6).isNull() ? 0 : query.value(6).toInt();
        Entry entry(entryId,
                    query.value(1).toInt(),
                    query.value(2).toString(),
                    query.value(3).toString(),
                    fromIsoDateTime(query.value(4).toString()),
                    moodId,
                    query.value(7).toInt() != 0,
                    fromIsoDateTime(query.value(5).toString()));
        if (moodId > 0 && tagMap.contains(moodId)) {
            entry.setMoodTag(tagMap.value(moodId));
        }
        entry.setTags(loadTagsForEntry(entryId));
        result.append(entry);
    }
    return result;
}

QList<Entry> DatabaseManager::searchEntries(int userId, const SqlSearchClause &clause) const
{
    QList<Entry> result;
    if (!isOpen() || userId <= 0) {
        return result;
    }

    QHash<int, Tag> moodById;
    for (const Tag &t : listTags(userId, TagType::Mood)) {
        moodById.insert(t.id(), t);
    }

    QString sql = QStringLiteral(R"(
        SELECT DISTINCT e.id, e.user_id, e.title, e.content, e.entry_datetime, e.updated_at, e.mood_tag_id, e.is_favorite
        FROM entries e
    )");
    if (!clause.joinSql.trimmed().isEmpty()) {
        sql += QLatin1Char(' ') + clause.joinSql + QLatin1Char('\n');
    }
    sql += QStringLiteral(" WHERE e.user_id = :user_id ");
    if (!clause.whereSql.trimmed().isEmpty()) {
        sql += QStringLiteral(" AND (") + clause.whereSql + QStringLiteral(") ");
    }
    sql += QStringLiteral(" ORDER BY e.entry_datetime DESC, e.id DESC ");

    QSqlQuery query(m_db);
    query.prepare(sql);
    query.bindValue(QStringLiteral(":user_id"), userId);
    for (auto it = clause.bindings.cbegin(); it != clause.bindings.cend(); ++it) {
        query.bindValue(it.key(), it.value());
    }

    if (!query.exec()) {
        return result;
    }

    while (query.next()) {
        const int moodId = query.value(6).isNull() ? 0 : query.value(6).toInt();
        Entry e(query.value(0).toInt(),
                query.value(1).toInt(),
                query.value(2).toString(),
                query.value(3).toString(),
                fromIsoDateTime(query.value(4).toString()),
                moodId,
                query.value(7).toInt() != 0,
                fromIsoDateTime(query.value(5).toString()));
        if (moodId > 0 && moodById.contains(moodId)) {
            e.setMoodTag(moodById.value(moodId));
        }
        e.setTags(loadTagsForEntry(e.id()));
        result.append(e);
    }
    return result;
}

std::optional<Entry> DatabaseManager::findEntryById(int entryId) const
{
    if (!isOpen() || entryId <= 0) {
        return std::nullopt;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        SELECT id, user_id, title, content, entry_datetime, updated_at, mood_tag_id, is_favorite
        FROM entries
        WHERE id = :id
    )"));
    query.bindValue(QStringLiteral(":id"), entryId);

    if (!query.exec() || !query.next()) {
        return std::nullopt;
    }

    const int moodId = query.value(6).isNull() ? 0 : query.value(6).toInt();
    Entry entry(query.value(0).toInt(),
                query.value(1).toInt(),
                query.value(2).toString(),
                query.value(3).toString(),
                fromIsoDateTime(query.value(4).toString()),
                moodId,
                query.value(7).toInt() != 0,
                fromIsoDateTime(query.value(5).toString()));
    if (moodId > 0) {
        if (auto mood = findTagById(moodId)) {
            entry.setMoodTag(*mood);
        }
    }
    entry.setTags(loadTagsForEntry(entry.id()));
    return entry;
}

bool DatabaseManager::replaceEntryTags(int entryId, const QList<int> &tagIds, QString *error)
{
    QSqlQuery del(m_db);
    del.prepare(QStringLiteral("DELETE FROM entry_tags WHERE entry_id = :entry_id"));
    del.bindValue(QStringLiteral(":entry_id"), entryId);
    if (!del.exec()) {
        if (error) {
            *error = del.lastError().text();
        }
        return false;
    }

    QSqlQuery ins(m_db);
    ins.prepare(QStringLiteral("INSERT OR IGNORE INTO entry_tags (entry_id, tag_id) VALUES (:entry_id, :tag_id)"));
    for (int tagId : tagIds) {
        if (tagId <= 0) {
            continue;
        }
        // Only link tags that still exist (important when undoing after a tag deletion)
        if (!findTagById(tagId).has_value()) {
            continue;
        }
        ins.bindValue(QStringLiteral(":entry_id"), entryId);
        ins.bindValue(QStringLiteral(":tag_id"), tagId);
        if (!ins.exec()) {
            if (error) {
                *error = ins.lastError().text();
            }
            return false;
        }
    }
    return true;
}

int DatabaseManager::createEntry(const Entry &entry, QString *error)
{
    if (!isOpen() || entry.userId() <= 0) {
        if (error) {
            *error = QStringLiteral("Нет активного пользователя для создания записи");
        }
        return -1;
    }

    m_db.transaction();

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        INSERT INTO entries (user_id, title, content, entry_datetime, updated_at, mood_tag_id, is_favorite)
        VALUES (:user_id, :title, :content, :entry_datetime, :updated_at, :mood_tag_id, :is_favorite)
    )"));
    query.bindValue(QStringLiteral(":user_id"), entry.userId());
    query.bindValue(QStringLiteral(":title"), nonNull(entry.title().trimmed()));
    query.bindValue(QStringLiteral(":content"), nonNull(entry.content()));
    query.bindValue(QStringLiteral(":entry_datetime"), isoDateTime(entry.dateTime()));
    query.bindValue(QStringLiteral(":updated_at"), isoDateTime(QDateTime::currentDateTime()));
    if (entry.moodTagId() > 0 && findTagById(entry.moodTagId()).has_value()) {
        query.bindValue(QStringLiteral(":mood_tag_id"), entry.moodTagId());
    } else {
        query.bindValue(QStringLiteral(":mood_tag_id"), QVariant(QMetaType(QMetaType::Int)));
    }
    query.bindValue(QStringLiteral(":is_favorite"), entry.isFavorite() ? 1 : 0);

    if (!query.exec()) {
        m_db.rollback();
        if (error) {
            *error = QStringLiteral("Ошибка сохранения записи: %1").arg(query.lastError().text());
        }
        return -1;
    }

    const int newId = query.lastInsertId().toInt();
    if (!replaceEntryTags(newId, entry.tagIds(), error)) {
        m_db.rollback();
        return -1;
    }

    m_db.commit();
    return newId;
}

bool DatabaseManager::updateEntry(const Entry &entry, QString *error)
{
    if (!isOpen() || entry.id() <= 0) {
        return false;
    }

    m_db.transaction();

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral(R"(
        UPDATE entries
        SET title = :title,
            content = :content,
            entry_datetime = :entry_datetime,
            updated_at = :updated_at,
            mood_tag_id = :mood_tag_id,
            is_favorite = :is_favorite
        WHERE id = :id AND user_id = :user_id
    )"));
    query.bindValue(QStringLiteral(":title"), nonNull(entry.title().trimmed()));
    query.bindValue(QStringLiteral(":content"), nonNull(entry.content()));
    query.bindValue(QStringLiteral(":entry_datetime"), isoDateTime(entry.dateTime()));
    query.bindValue(QStringLiteral(":updated_at"), isoDateTime(QDateTime::currentDateTime()));
    if (entry.moodTagId() > 0 && findTagById(entry.moodTagId()).has_value()) {
        query.bindValue(QStringLiteral(":mood_tag_id"), entry.moodTagId());
    } else {
        query.bindValue(QStringLiteral(":mood_tag_id"), QVariant(QMetaType(QMetaType::Int)));
    }
    query.bindValue(QStringLiteral(":is_favorite"), entry.isFavorite() ? 1 : 0);
    query.bindValue(QStringLiteral(":id"), entry.id());
    query.bindValue(QStringLiteral(":user_id"), entry.userId());

    if (!query.exec()) {
        m_db.rollback();
        if (error) {
            *error = QStringLiteral("Ошибка обновления записи: %1").arg(query.lastError().text());
        }
        return false;
    }

    if (!replaceEntryTags(entry.id(), entry.tagIds(), error)) {
        m_db.rollback();
        return false;
    }

    m_db.commit();
    return true;
}

bool DatabaseManager::deleteEntry(int entryId, QString *error)
{
    if (!isOpen() || entryId <= 0) {
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare(QStringLiteral("DELETE FROM entries WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), entryId);
    if (!query.exec()) {
        if (error) {
            *error = QStringLiteral("Ошибка удаления записи: %1").arg(query.lastError().text());
        }
        return false;
    }
    return query.numRowsAffected() > 0;
}

int DatabaseManager::restoreEntry(const Entry &entry, QString *error)
{
    if (!isOpen() || entry.userId() <= 0) {
        return -1;
    }

    // Try to re-insert with original ID if it's still free
    if (entry.id() > 0 && !findEntryById(entry.id()).has_value()) {
        m_db.transaction();
        QSqlQuery query(m_db);
        query.prepare(QStringLiteral(R"(
            INSERT INTO entries (id, user_id, title, content, entry_datetime, updated_at, mood_tag_id, is_favorite)
            VALUES (:id, :user_id, :title, :content, :entry_datetime, :updated_at, :mood_tag_id, :is_favorite)
        )"));
        query.bindValue(QStringLiteral(":id"), entry.id());
        query.bindValue(QStringLiteral(":user_id"), entry.userId());
        query.bindValue(QStringLiteral(":title"), entry.title().trimmed());
        query.bindValue(QStringLiteral(":content"), entry.content());
        query.bindValue(QStringLiteral(":entry_datetime"), isoDateTime(entry.dateTime()));
        query.bindValue(QStringLiteral(":updated_at"), isoDateTime(entry.updatedAt()));
        if (entry.moodTagId() > 0 && findTagById(entry.moodTagId()).has_value()) {
            query.bindValue(QStringLiteral(":mood_tag_id"), entry.moodTagId());
        } else {
            query.bindValue(QStringLiteral(":mood_tag_id"), QVariant(QMetaType(QMetaType::Int)));
        }
        query.bindValue(QStringLiteral(":is_favorite"), entry.isFavorite() ? 1 : 0);

        if (query.exec() && replaceEntryTags(entry.id(), entry.tagIds(), error)) {
            m_db.commit();
            return entry.id();
        }
        m_db.rollback();
    }

    return createEntry(entry, error);
}

} // namespace diary
