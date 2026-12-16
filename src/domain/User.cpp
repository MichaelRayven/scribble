#include "User.h"

namespace diary {

User::User(int id, QString displayName, QDateTime createdAt)
    : m_id(id)
    , m_displayName(std::move(displayName))
    , m_createdAt(std::move(createdAt))
{
    m_settings.userId = m_id;
}

} // namespace diary
