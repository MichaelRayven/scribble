#pragma once

#include "ICommand.h"

#include <QString>
#include <deque>
#include <memory>

namespace diary {

class CommandHistory {
public:
    explicit CommandHistory(std::size_t maxDepth = 50);

    bool execute(std::unique_ptr<ICommand> command, QString *error = nullptr);
    bool undo(QString *error = nullptr);
    bool redo(QString *error = nullptr);
    void clear();

    bool canUndo() const { return !m_undoStack.empty(); }
    bool canRedo() const { return !m_redoStack.empty(); }

    QString undoDescription() const;
    QString redoDescription() const;

    int lastAffectedEntryId() const { return m_lastAffectedEntryId; }
    std::size_t undoCount() const { return m_undoStack.size(); }
    std::size_t redoCount() const { return m_redoStack.size(); }

private:
    std::size_t m_maxDepth;
    std::deque<std::unique_ptr<ICommand>> m_undoStack;
    std::deque<std::unique_ptr<ICommand>> m_redoStack;
    int m_lastAffectedEntryId = 0;
};

} // namespace diary
