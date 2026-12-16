#include "DeleteEntryCommand.h"

#include "storage/DatabaseManager.h"

namespace diary {

DeleteEntryCommand::DeleteEntryCommand(DatabaseManager &db, Entry entrySnapshot)
    : m_db(db)
    , m_snapshot(std::move(entrySnapshot))
{
}

bool DeleteEntryCommand::execute(QString *error)
{
    return m_db.deleteEntry(m_snapshot.id(), error);
}

bool DeleteEntryCommand::undo(QString *error)
{
    const int restoredId = m_db.restoreEntry(m_snapshot, error);
    if (restoredId <= 0) {
        return false;
    }
    m_snapshot.setId(restoredId);
    return true;
}

QString DeleteEntryCommand::description() const
{
    const QString title = m_snapshot.title().trimmed().isEmpty()
                              ? QStringLiteral("Без названия")
                              : m_snapshot.title().trimmed();
    return QStringLiteral("Удаление записи «%1»").arg(title);
}

} // namespace diary
