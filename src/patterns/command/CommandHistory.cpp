#include "CommandHistory.h"

namespace diary {

CommandHistory::CommandHistory(std::size_t maxDepth)
    : m_maxDepth(maxDepth > 0 ? maxDepth : 50)
{
}

bool CommandHistory::execute(std::unique_ptr<ICommand> command, QString *error)
{
    if (!command) {
        return false;
    }
    if (!command->execute(error)) {
        return false;
    }

    m_lastAffectedEntryId = command->affectedEntryId();
    m_undoStack.push_back(std::move(command));
    if (m_undoStack.size() > m_maxDepth) {
        m_undoStack.pop_front();
    }
    m_redoStack.clear();
    return true;
}

bool CommandHistory::undo(QString *error)
{
    if (m_undoStack.empty()) {
        return false;
    }

    auto cmd = std::move(m_undoStack.back());
    m_undoStack.pop_back();

    if (!cmd->undo(error)) {
        m_undoStack.push_back(std::move(cmd));
        return false;
    }

    m_lastAffectedEntryId = cmd->affectedEntryId();
    m_redoStack.push_back(std::move(cmd));
    return true;
}

bool CommandHistory::redo(QString *error)
{
    if (m_redoStack.empty()) {
        return false;
    }

    auto cmd = std::move(m_redoStack.back());
    m_redoStack.pop_back();

    if (!cmd->execute(error)) {
        m_redoStack.push_back(std::move(cmd));
        return false;
    }

    m_lastAffectedEntryId = cmd->affectedEntryId();
    m_undoStack.push_back(std::move(cmd));
    return true;
}

void CommandHistory::clear()
{
    m_undoStack.clear();
    m_redoStack.clear();
    m_lastAffectedEntryId = 0;
}

QString CommandHistory::undoDescription() const
{
    return m_undoStack.empty() ? QString() : m_undoStack.back()->description();
}

QString CommandHistory::redoDescription() const
{
    return m_redoStack.empty() ? QString() : m_redoStack.back()->description();
}

} // namespace diary
