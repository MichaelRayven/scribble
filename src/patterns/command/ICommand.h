#pragma once

#include <QString>

namespace diary {

class ICommand {
public:
    virtual ~ICommand() = default;

    virtual bool execute(QString *error = nullptr) = 0;
    virtual bool undo(QString *error = nullptr) = 0;
    virtual QString description() const = 0;
    virtual int affectedEntryId() const { return 0; }
};

} // namespace diary
