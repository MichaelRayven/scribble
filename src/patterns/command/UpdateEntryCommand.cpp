#include "UpdateEntryCommand.h"

#include "storage/DatabaseManager.h"

namespace diary {

UpdateEntryCommand::UpdateEntryCommand(DatabaseManager &db, Entry beforeState, Entry afterState)
    : m_db(db)
    , m_before(std::move(beforeState))
    , m_after(std::move(afterState))
{
}

bool UpdateEntryCommand::execute(QString *error)
{
    return m_db.updateEntry(m_after, error);
}

bool UpdateEntryCommand::undo(QString *error)
{
    return m_db.updateEntry(m_before, error);
}

QString UpdateEntryCommand::description() const
{
    const QString title = m_after.title().trimmed().isEmpty()
                              ? QStringLiteral("Без названия")
                              : m_after.title().trimmed();
    return QStringLiteral("Изменение записи «%1»").arg(title);
}

} // namespace diary
