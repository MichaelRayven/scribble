cmake_minimum_required(VERSION 3.16)

project(PersonalDiary VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 QuickEffects Svg Sql Test)

qt_standard_project_setup(REQUIRES 6.5)

# Core C++ business logic, patterns, storage, models, and controller
add_library(personal_diary_core STATIC
    src/domain/UserSettings.h
    src/domain/UserSettings.cpp
    src/domain/User.h
    src/domain/User.cpp
    src/domain/Tag.h
    src/domain/Tag.cpp
    src/domain/Entry.h
    src/domain/Entry.cpp

    src/storage/DatabaseManager.h
    src/storage/DatabaseManager.cpp
    src/storage/ExportManager.h
    src/storage/ExportManager.cpp

    src/patterns/strategy/SearchCriteria.h
    src/patterns/strategy/ISearchStrategy.h
    src/patterns/strategy/KeywordSearchStrategy.h
    src/patterns/strategy/KeywordSearchStrategy.cpp
    src/patterns/strategy/TagSearchStrategy.h
    src/patterns/strategy/TagSearchStrategy.cpp
    src/patterns/strategy/DateSearchStrategy.h
    src/patterns/strategy/DateSearchStrategy.cpp
    src/patterns/strategy/CombinedSearchStrategy.h
    src/patterns/strategy/CombinedSearchStrategy.cpp
    src/patterns/strategy/SearchManager.h
    src/patterns/strategy/SearchManager.cpp

    src/patterns/command/ICommand.h
    src/patterns/command/DeleteEntryCommand.h
    src/patterns/command/DeleteEntryCommand.cpp
    src/patterns/command/CreateEntryCommand.h
    src/patterns/command/CreateEntryCommand.cpp
    src/patterns/command/UpdateEntryCommand.h
    src/patterns/command/UpdateEntryCommand.cpp
    src/patterns/command/CommandHistory.h
    src/patterns/command/CommandHistory.cpp

    src/patterns/formatting/IFormattingStrategy.h
    src/patterns/formatting/FormattingStrategies.h
    src/patterns/formatting/FormattingStrategies.cpp
    src/patterns/formatting/FormattingManager.h
    src/patterns/formatting/FormattingManager.cpp

    src/models/EntryListModel.h
    src/models/EntryListModel.cpp
    src/models/TagListModel.h
    src/models/TagListModel.cpp
    src/models/CalendarModel.h
    src/models/CalendarModel.cpp

    src/controllers/DiaryController.h
    src/controllers/DiaryController.cpp
)

target_include_directories(personal_diary_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(personal_diary_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Sql
)

# Desktop Qt Quick Application (Scribble v4 Zen)
qt_add_executable(personal-diary
    src/main.cpp
    src/utils/SvgIconProvider.h
    src/utils/SvgIconProvider.cpp
    src/utils/ShortcutEventFilter.h
    src/utils/ShortcutEventFilter.cpp
)

set_source_files_properties(qml/theme/Theme.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

qt_add_qml_module(personal-diary
    URI PersonalDiary
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/theme/Theme.qml
        qml/components/SvgIcon.qml
        qml/components/ScribbleButton.qml
        qml/components/ScribbleTooltip.qml
        qml/components/ScribbleToggle.qml
        qml/components/TagChip.qml
        qml/components/MoodBadge.qml
        qml/components/MoodPopover.qml
        qml/components/DateRangePopover.qml
        qml/components/EntryMenu.qml
        qml/components/FormattingDock.qml
        qml/components/MortyWidget.qml
        qml/components/Sidebar.qml
        qml/components/EntryCard.qml
        qml/components/UndoToast.qml
        qml/components/StatusBanner.qml
        qml/components/UnsavedChangesModal.qml
        qml/components/FileInfoModal.qml
        qml/components/SettingsModal.qml
        qml/components/ExportImportModal.qml
        qml/screens/EditorScreen.qml
        qml/screens/SearchScreen.qml
        qml/screens/ActivityScreen.qml
    RESOURCES
        resources/prompts.json
        resources/icons/app_icon.svg
        resources/fonts/Inter-Variable.ttf
        resources/fonts/Lora-Variable.ttf
        resources/fonts/Lora-Italic-Variable.ttf
        resources/icons/sidebar-toggle.svg
        resources/icons/diary.svg
        resources/icons/search.svg
        resources/icons/calendar.svg
        resources/icons/settings.svg
        resources/icons/more-horizontal.svg
        resources/icons/info.svg
        resources/icons/copy.svg
        resources/icons/trash.svg
        resources/icons/mood-smile.svg
        resources/icons/chevron-down.svg
        resources/icons/chevron-left.svg
        resources/icons/chevron-right.svg
        resources/icons/undo.svg
        resources/icons/redo.svg
        resources/icons/rotate-ccw.svg
        resources/icons/list-bullet.svg
        resources/icons/link.svg
        resources/icons/image.svg
        resources/icons/arrow-left.svg
        resources/icons/edit.svg
        resources/icons/check.svg
        resources/icons/close.svg
        resources/icons/plus.svg
        resources/icons/user.svg
        resources/icons/download.svg
        resources/icons/upload.svg
        resources/mascot/cat_sleepy.svg
        resources/mascot/cat_calm.svg
        resources/mascot/cat_happy.svg
        resources/mascot/cat_glowing.svg
)

target_link_libraries(personal-diary PRIVATE
    personal_diary_core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickEffects
    Qt6::Svg
)

set_target_properties(personal-diary PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

# Unit tests
enable_testing()

add_executable(tst_diary
    tests/tst_diary.cpp
)

target_link_libraries(tst_diary PRIVATE
    personal_diary_core
    Qt6::Test
)

add_test(NAME tst_diary COMMAND tst_diary)
