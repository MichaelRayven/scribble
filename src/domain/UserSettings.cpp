#include "UserSettings.h"

#include <QtMath>

namespace diary {

bool UserSettings::operator==(const UserSettings &other) const
{
    return userId == other.userId
           && theme == other.theme
           && qFuzzyCompare(fontScale, other.fontScale)
           && confirmDelete == other.confirmDelete
           && defaultSearchStrategy == other.defaultSearchStrategy
           && companionEnabled == other.companionEnabled
           && sidebarOpen == other.sidebarOpen
           && companionName == other.companionName
           && reminderEnabled == other.reminderEnabled
           && reminderTime == other.reminderTime
           && shortcutNewNote == other.shortcutNewNote
           && shortcutSearch == other.shortcutSearch
           && shortcutActivity == other.shortcutActivity
           && shortcutSave == other.shortcutSave
           && shortcutToggleSidebar == other.shortcutToggleSidebar
           && shortcutBold == other.shortcutBold
           && shortcutItalic == other.shortcutItalic
           && shortcutHeading == other.shortcutHeading
           && shortcutList == other.shortcutList
           && shortcutLink == other.shortcutLink
           && shortcutImage == other.shortcutImage;
}

} // namespace diary
