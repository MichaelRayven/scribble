#pragma once

#include <QString>

namespace diary {

struct UserSettings {
    int userId = 0;
    QString theme = QStringLiteral("light");      // "light", "dark", "sepia"
    double fontScale = 1.0;                        // 0.85 .. 1.30
    bool confirmDelete = false;                    // instant delete with Undo toast by default
    QString defaultSearchStrategy = QStringLiteral("combined"); // "combined", "keyword", "tag", "date"

    // Scribble v4 Zen settings
    bool companionEnabled = true;
    bool sidebarOpen = true;
    QString companionName = QStringLiteral("Морти");
    bool reminderEnabled = false;
    QString reminderTime = QStringLiteral("22:00");
    QString shortcutNewNote = QStringLiteral("Alt+D");
    QString shortcutSearch = QStringLiteral("Alt+S");
    QString shortcutActivity = QStringLiteral("Alt+A");
    QString shortcutSave = QStringLiteral("Ctrl+S");
    QString shortcutToggleSidebar = QStringLiteral("Alt+B");
    QString shortcutBold = QStringLiteral("Ctrl+B");
    QString shortcutItalic = QStringLiteral("Ctrl+I");
    QString shortcutHeading = QStringLiteral("Ctrl+H");
    QString shortcutList = QStringLiteral("Ctrl+Shift+L");
    QString shortcutLink = QStringLiteral("Ctrl+K");
    QString shortcutImage = QStringLiteral("Ctrl+Shift+I");

    bool operator==(const UserSettings &other) const;
    bool operator!=(const UserSettings &other) const { return !(*this == other); }
};

} // namespace diary
