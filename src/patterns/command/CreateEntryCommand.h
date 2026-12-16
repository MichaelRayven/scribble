#pragma once

#include "ICommand.h"
#include "domain/Entry.h"

namespace diary {

class DatabaseManager;

class CreateEntryCommand final : public ICommand {
public:
    CreateEntryCommand(DatabaseManager &db, Entry entry);

    bool execute(QString *error = nullptr) override;
    bool undo(QString *error = nullptr) override;
    QString description() const override;
    int affectedEntryId() const override { return m_entry.id(); }

private:
    DatabaseManager &m_db;
    Entry m_entry;
};

} // namespace diary
