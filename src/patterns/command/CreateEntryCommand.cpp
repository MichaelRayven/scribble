#include "CreateEntryCommand.h"

#include "storage/DatabaseManager.h"

namespace diary {

CreateEntryCommand::CreateEntryCommand(DatabaseManager &db, Entry entry)
    : m_db(db)
    , m_entry(std::move(entry))
{
}

bool CreateEntryCommand::execute(QString *error)
{
    const int createdId = m_entry.id() > 0
                              ? m_db.restoreEntry(m_entry, error)
                              : m_db.createEntry(m_entry, error);
    if (createdId <= 0) {
        return false;
    }
    m_entry.setId(createdId);
    return true;
}

bool CreateEntryCommand::undo(QString *error)
{
    return m_db.deleteEntry(m_entry.id(), error);
}

QString CreateEntryCommand::description() const
{
    const QString title = m_entry.title().trimmed().isEmpty()
                              ? QStringLiteral("Без названия")
                              : m_entry.title().trimmed();
    return QStringLiteral("Создание записи «%1»").arg(title);
}

} // namespace diary
