#pragma once

#include "UserSettings.h"

#include <QDateTime>
#include <QString>

namespace diary {

class User {
public:
    User() = default;
    User(int id,
         QString displayName,
         QDateTime createdAt = QDateTime::currentDateTime());

    int id() const { return m_id; }
    void setId(int id) { m_id = id; }

    QString displayName() const { return m_displayName; }
    void setDisplayName(const QString &displayName) { m_displayName = displayName; }

    QDateTime createdAt() const { return m_createdAt; }
    void setCreatedAt(const QDateTime &dt) { m_createdAt = dt; }

    const UserSettings &settings() const { return m_settings; }
    UserSettings &settings() { return m_settings; }
    void setSettings(const UserSettings &settings) { m_settings = settings; }

private:
    int m_id = 0;
    QString m_displayName = QStringLiteral("Автор");
    QDateTime m_createdAt = QDateTime::currentDateTime();
    UserSettings m_settings;
};

} // namespace diary
