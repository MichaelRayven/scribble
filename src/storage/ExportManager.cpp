#include "ExportManager.h"

#include "DatabaseManager.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QTextStream>

namespace diary {

bool ExportManager::exportToJson(const User &user,
                                 const QList<Tag> &tags,
                                 const QList<Entry> &entries,
                                 const QString &filePath,
                                 QString *error) const
{
    QJsonObject root;
    root[QStringLiteral("format")] = QStringLiteral("personal-diary-backup");
    root[QStringLiteral("version")] = 1;
    root[QStringLiteral("exportedAt")] = QDateTime::currentDateTime().toString(Qt::ISODate);

    QJsonObject authorObj;
    authorObj[QStringLiteral("displayName")] = user.displayName();
    root[QStringLiteral("author")] = authorObj;

    QJsonArray tagsArr;
    for (const Tag &t : tags) {
        QJsonObject tObj;
        tObj[QStringLiteral("name")] = t.name();
        tObj[QStringLiteral("type")] = t.typeString();
        tObj[QStringLiteral("color")] = t.color();
        tObj[QStringLiteral("emoji")] = t.emoji();
        tagsArr.append(tObj);
    }
    root[QStringLiteral("tags")] = tagsArr;

    QJsonArray entriesArr;
    for (const Entry &e : entries) {
        QJsonObject eObj;
        eObj[QStringLiteral("title")] = e.title();
        eObj[QStringLiteral("content")] = e.content();
        eObj[QStringLiteral("dateTime")] = e.dateTime().toString(Qt::ISODate);
        eObj[QStringLiteral("updatedAt")] = e.updatedAt().toString(Qt::ISODate);
        eObj[QStringLiteral("isFavorite")] = e.isFavorite();

        if (e.moodTag().id() > 0) {
            QJsonObject moodObj;
            moodObj[QStringLiteral("name")] = e.moodTag().name();
            moodObj[QStringLiteral("color")] = e.moodTag().color();
            moodObj[QStringLiteral("emoji")] = e.moodTag().emoji();
            eObj[QStringLiteral("mood")] = moodObj;
        }

        QJsonArray entryTagsArr;
        for (const Tag &t : e.tags()) {
            QJsonObject tObj;
            tObj[QStringLiteral("name")] = t.name();
            tObj[QStringLiteral("color")] = t.color();
            tObj[QStringLiteral("emoji")] = t.emoji();
            entryTagsArr.append(tObj);
        }
        eObj[QStringLiteral("tags")] = entryTagsArr;
        entriesArr.append(eObj);
    }
    root[QStringLiteral("entries")] = entriesArr;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QStringLiteral("Не удалось открыть файл для записи: %1").arg(file.errorString());
        }
        return false;
    }

    const QJsonDocument doc(root);
    if (file.write(doc.toJson(QJsonDocument::Indented)) < 0) {
        if (error) {
            *error = QStringLiteral("Ошибка записи JSON: %1").arg(file.errorString());
        }
        return false;
    }
    return true;
}

bool ExportManager::exportToMarkdown(const User &user,
                                     const QList<Entry> &entries,
                                     const QString &filePath,
                                     QString *error) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (error) {
            *error = QStringLiteral("Не удалось открыть файл для записи: %1").arg(file.errorString());
        }
        return false;
    }

    QTextStream out(&file);
    out << "# Личный дневник — " << user.displayName() << "\n\n";
    out << "_Экспортировано: " << QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm"))
        << " | Всего записей: " << entries.size() << "_\n\n";
    out << "---\n\n";

    for (const Entry &e : entries) {
        out << "## " << (e.title().isEmpty() ? QStringLiteral("Без названия") : e.title());
        if (e.isFavorite()) {
            out << " ★";
        }
        out << "\n\n";

        out << "**Дата:** " << e.dateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm"));
        if (e.moodTag().id() > 0) {
            out << "  |  **Настроение:** " << e.moodTag().emoji() << " " << e.moodTag().name();
        }
        out << "\n";

        if (!e.tags().isEmpty()) {
            QStringList tagNames;
            for (const Tag &t : e.tags()) {
                tagNames.append(QStringLiteral("`#%1`").arg(t.name()));
            }
            out << "**Теги:** " << tagNames.join(QStringLiteral(" ")) << "\n";
        }

        out << "\n" << e.content().trimmed() << "\n\n---\n\n";
    }

    return true;
}

bool ExportManager::importFromJson(int userId,
                                   DatabaseManager &db,
                                   const QString &filePath,
                                   bool skipDuplicates,
                                   ImportReport *report,
                                   QString *error) const
{
    if (userId <= 0) {
        if (error) {
            *error = QStringLiteral("Необходимо войти в профиль перед импортом");
        }
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = QStringLiteral("Не удалось открыть файл: %1").arg(file.errorString());
        }
        return false;
    }

    QJsonParseError parseErr;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        if (error) {
            *error = QStringLiteral("Некорректный JSON-файл: %1").arg(parseErr.errorString());
        }
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.contains(QStringLiteral("entries")) || !root.value(QStringLiteral("entries")).isArray()) {
        if (error) {
            *error = QStringLiteral("Файл не содержит массива записей «entries»");
        }
        return false;
    }

    ImportReport localReport;

    auto ensureTag = [&](const QString &name, TagType type, const QString &color, const QString &emoji) -> Tag {
        const QString clean = name.trimmed();
        if (clean.isEmpty()) {
            return {};
        }
        if (auto existing = db.findTagByName(userId, clean, type)) {
            return *existing;
        }
        Tag created(0,
                    userId,
                    clean,
                    type,
                    color.isEmpty() ? QStringLiteral("#5B8C85") : color,
                    emoji);
        const int id = db.createTag(created);
        if (id > 0) {
            created.setId(id);
            ++localReport.tagsCreated;
            return created;
        }
        return {};
    };

    // 1. Import standalone tags
    const QJsonArray tagsArr = root.value(QStringLiteral("tags")).toArray();
    for (const QJsonValue &val : tagsArr) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject tObj = val.toObject();
        ensureTag(tObj.value(QStringLiteral("name")).toString(),
                  Tag::typeFromString(tObj.value(QStringLiteral("type")).toString()),
                  tObj.value(QStringLiteral("color")).toString(),
                  tObj.value(QStringLiteral("emoji")).toString());
    }

    // 2. Build duplicate signature set for current user
    QSet<QString> existingKeys;
    if (skipDuplicates) {
        for (const Entry &existing : db.listEntries(userId)) {
            existingKeys.insert(existing.title().trimmed().toLower() + QLatin1Char('|')
                                + existing.dateTime().toString(Qt::ISODate));
        }
    }

    // 3. Import entries
    const QJsonArray entriesArr = root.value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &val : entriesArr) {
        if (!val.isObject()) {
            continue;
        }
        const QJsonObject eObj = val.toObject();
        const QString title = eObj.value(QStringLiteral("title")).toString().trimmed();
        const QString content = eObj.value(QStringLiteral("content")).toString();
        QDateTime dt = QDateTime::fromString(eObj.value(QStringLiteral("dateTime")).toString(), Qt::ISODate);
        if (!dt.isValid()) {
            dt = QDateTime::currentDateTime();
        }
        QDateTime updated = QDateTime::fromString(eObj.value(QStringLiteral("updatedAt")).toString(), Qt::ISODate);
        if (!updated.isValid()) {
            updated = dt;
        }

        const QString sig = title.toLower() + QLatin1Char('|') + dt.toString(Qt::ISODate);
        if (skipDuplicates && existingKeys.contains(sig)) {
            ++localReport.entriesSkipped;
            continue;
        }

        Entry entry(0,
                    userId,
                    title.isEmpty() ? QStringLiteral("Импортированная запись") : title,
                    content,
                    dt,
                    0,
                    eObj.value(QStringLiteral("isFavorite")).toBool(false),
                    updated);

        // Mood
        if (eObj.value(QStringLiteral("mood")).isObject()) {
            const QJsonObject mObj = eObj.value(QStringLiteral("mood")).toObject();
            Tag mood = ensureTag(mObj.value(QStringLiteral("name")).toString(),
                                 TagType::Mood,
                                 mObj.value(QStringLiteral("color")).toString(QStringLiteral("#4EA8DE")),
                                 mObj.value(QStringLiteral("emoji")).toString(QStringLiteral("🙂")));
            if (mood.id() > 0) {
                entry.setMoodTag(mood);
            }
        } else if (eObj.value(QStringLiteral("mood")).isString()) {
            Tag mood = ensureTag(eObj.value(QStringLiteral("mood")).toString(),
                                 TagType::Mood,
                                 QStringLiteral("#4EA8DE"),
                                 QStringLiteral("🙂"));
            if (mood.id() > 0) {
                entry.setMoodTag(mood);
            }
        }

        // Topic tags
        QList<Tag> entryTags;
        const QJsonArray eTags = eObj.value(QStringLiteral("tags")).toArray();
        for (const QJsonValue &tv : eTags) {
            if (tv.isObject()) {
                const QJsonObject to = tv.toObject();
                Tag t = ensureTag(to.value(QStringLiteral("name")).toString(),
                                  TagType::Topic,
                                  to.value(QStringLiteral("color")).toString(QStringLiteral("#5B8C85")),
                                  to.value(QStringLiteral("emoji")).toString());
                if (t.id() > 0) {
                    entryTags.append(t);
                }
            } else if (tv.isString()) {
                Tag t = ensureTag(tv.toString(),
                                  TagType::Topic,
                                  QStringLiteral("#5B8C85"),
                                  QString());
                if (t.id() > 0) {
                    entryTags.append(t);
                }
            }
        }
        entry.setTags(entryTags);

        if (db.createEntry(entry, error) > 0) {
            ++localReport.entriesImported;
            existingKeys.insert(sig);
        }
    }

    if (report) {
        *report = localReport;
    }
    return true;
}

} // namespace diary
