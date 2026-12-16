#pragma once

#include "domain/Entry.h"
#include "domain/Tag.h"
#include "domain/User.h"

#include <QList>
#include <QString>

namespace diary {

class DatabaseManager;

struct ImportReport {
    int entriesImported = 0;
    int entriesSkipped = 0;
    int tagsCreated = 0;
};

class ExportManager {
public:
    bool exportToJson(const User &user,
                      const QList<Tag> &tags,
                      const QList<Entry> &entries,
                      const QString &filePath,
                      QString *error = nullptr) const;

    bool exportToMarkdown(const User &user,
                          const QList<Entry> &entries,
                          const QString &filePath,
                          QString *error = nullptr) const;

    bool importFromJson(int userId,
                        DatabaseManager &db,
                        const QString &filePath,
                        bool skipDuplicates,
                        ImportReport *report = nullptr,
                        QString *error = nullptr) const;
};

} // namespace diary
