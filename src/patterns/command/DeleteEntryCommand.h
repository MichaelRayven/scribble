#pragma once

#include "ICommand.h"
#include "domain/Entry.h"

namespace diary {

class DatabaseManager;

class DeleteEntryCommand final : public ICommand {
public:
    DeleteEntryCommand(DatabaseManager &db, Entry entrySnapshot);

    bool execute(QString *error = nullptr) override;
    bool undo(QString *error = nullptr) override;
    QString description() const override;
    int affectedEntryId() const override { return m_snapshot.id(); }

private:
    DatabaseManager &m_db;
    Entry m_snapshot;
};

} // namespace diary
