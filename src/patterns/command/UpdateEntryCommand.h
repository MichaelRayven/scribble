#pragma once

#include "ICommand.h"
#include "domain/Entry.h"

namespace diary {

class DatabaseManager;

class UpdateEntryCommand final : public ICommand {
public:
    UpdateEntryCommand(DatabaseManager &db, Entry beforeState, Entry afterState);

    bool execute(QString *error = nullptr) override;
    bool undo(QString *error = nullptr) override;
    QString description() const override;
    int affectedEntryId() const override { return m_after.id(); }

private:
    DatabaseManager &m_db;
    Entry m_before;
    Entry m_after;
};

} // namespace diary
