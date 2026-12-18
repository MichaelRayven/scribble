#pragma once

#include "domain/Entry.h"
#include "domain/Tag.h"
#include "domain/User.h"
#include "models/CalendarModel.h"
#include "models/EntryListModel.h"
#include "models/TagListModel.h"
#include "patterns/command/CommandHistory.h"
#include "patterns/formatting/FormattingManager.h"
#include "patterns/strategy/SearchCriteria.h"
#include "patterns/strategy/SearchManager.h"
#include "storage/DatabaseManager.h"
#include "storage/ExportManager.h"

#include <QObject>
#include <QQuickTextDocument>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

namespace diary {

class DiaryController : public QObject {
    Q_OBJECT

    // Models
    Q_PROPERTY(diary::EntryListModel *entryModel READ entryModel CONSTANT)
    Q_PROPERTY(diary::EntryListModel *recentEntriesModel READ recentEntriesModel CONSTANT)
    Q_PROPERTY(diary::EntryListModel *selectedDayEntriesModel READ selectedDayEntriesModel CONSTANT)
    Q_PROPERTY(diary::TagListModel *allTagsModel READ allTagsModel CONSTANT)
    Q_PROPERTY(diary::TagListModel *topicTagsModel READ topicTagsModel CONSTANT)
    Q_PROPERTY(diary::TagListModel *moodTagsModel READ moodTagsModel CONSTANT)
    Q_PROPERTY(diary::CalendarModel *calendarModel READ calendarModel CONSTANT)

    // Author & Storage
    Q_PROPERTY(QString authorName READ authorName WRITE setAuthorName NOTIFY authorChanged)
    Q_PROPERTY(QString databasePath READ databasePath CONSTANT)

    // User settings
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY settingsChanged)
    Q_PROPERTY(double fontScale READ fontScale WRITE setFontScale NOTIFY settingsChanged)
    Q_PROPERTY(bool confirmDelete READ confirmDelete WRITE setConfirmDelete NOTIFY settingsChanged)
    Q_PROPERTY(bool companionEnabled READ companionEnabled WRITE setCompanionEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool sidebarOpen READ sidebarOpen WRITE setSidebarOpen NOTIFY settingsChanged)
    Q_PROPERTY(QString companionName READ companionName WRITE setCompanionName NOTIFY settingsChanged)
    Q_PROPERTY(bool reminderEnabled READ reminderEnabled WRITE setReminderEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString reminderTime READ reminderTime WRITE setReminderTime NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutNewNote READ shortcutNewNote WRITE setShortcutNewNote NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutSearch READ shortcutSearch WRITE setShortcutSearch NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutActivity READ shortcutActivity WRITE setShortcutActivity NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutSave READ shortcutSave WRITE setShortcutSave NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutToggleSidebar READ shortcutToggleSidebar WRITE setShortcutToggleSidebar NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutBold READ shortcutBold WRITE setShortcutBold NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutItalic READ shortcutItalic WRITE setShortcutItalic NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutHeading READ shortcutHeading WRITE setShortcutHeading NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutList READ shortcutList WRITE setShortcutList NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutLink READ shortcutLink WRITE setShortcutLink NOTIFY settingsChanged)
    Q_PROPERTY(QString shortcutImage READ shortcutImage WRITE setShortcutImage NOTIFY settingsChanged)
    Q_PROPERTY(bool shortcutsSuspended READ shortcutsSuspended WRITE setShortcutsSuspended NOTIFY shortcutsSuspendedChanged)

    // Search & Filters (Strategy pattern)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filtersChanged)
    Q_PROPERTY(QString searchStrategy READ searchStrategy WRITE setSearchStrategy NOTIFY filtersChanged)
    Q_PROPERTY(QString searchStrategyName READ searchStrategyName NOTIFY filtersChanged)
    Q_PROPERTY(QString searchPlaceholder READ searchPlaceholder NOTIFY filtersChanged)
    Q_PROPERTY(QString selectedMonthFilter READ selectedMonthFilter WRITE setSelectedMonthFilter NOTIFY filtersChanged)
    Q_PROPERTY(int selectedMoodFilterId READ selectedMoodFilterId WRITE setSelectedMoodFilterId NOTIFY filtersChanged)
    Q_PROPERTY(QVariantList selectedTagFilterIds READ selectedTagFilterIds NOTIFY filtersChanged)
    Q_PROPERTY(QString dateFromFilter READ dateFromFilter WRITE setDateFromFilter NOTIFY filtersChanged)
    Q_PROPERTY(QString dateToFilter READ dateToFilter WRITE setDateToFilter NOTIFY filtersChanged)
    Q_PROPERTY(bool favoritesOnly READ favoritesOnly WRITE setFavoritesOnly NOTIFY filtersChanged)
    Q_PROPERTY(bool hasActiveFilters READ hasActiveFilters NOTIFY filtersChanged)
    Q_PROPERTY(QVariantList availableMonths READ availableMonths NOTIFY entriesDataChanged)

    // Command pattern (Undo / Redo)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(QString undoDescription READ undoDescription NOTIFY historyChanged)
    Q_PROPERTY(QString redoDescription READ redoDescription NOTIFY historyChanged)

    // Statistics
    Q_PROPERTY(int totalEntryCount READ totalEntryCount NOTIFY entriesDataChanged)
    Q_PROPERTY(int totalWordCount READ totalWordCount NOTIFY entriesDataChanged)
    Q_PROPERTY(int currentStreakDays READ currentStreakDays NOTIFY entriesDataChanged)
    Q_PROPERTY(int longestStreakDays READ longestStreakDays NOTIFY entriesDataChanged)
    Q_PROPERTY(QVariantList moodStatistics READ moodStatistics NOTIFY entriesDataChanged)
    Q_PROPERTY(QVariantList monthMoodStatistics READ monthMoodStatistics NOTIFY entriesDataChanged)
    Q_PROPERTY(QString calendarMonthPrepositional READ calendarMonthPrepositional NOTIFY entriesDataChanged)
    Q_PROPERTY(QVariantList topTagsStatistics READ topTagsStatistics NOTIFY entriesDataChanged)

public:
    explicit DiaryController(QObject *parent = nullptr);
    ~DiaryController() override = default;

    bool initialize(const QString &dbPath = QString());

    // Models
    EntryListModel *entryModel() { return &m_entryModel; }
    EntryListModel *recentEntriesModel() { return &m_recentEntriesModel; }
    EntryListModel *selectedDayEntriesModel() { return &m_selectedDayEntriesModel; }
    TagListModel *allTagsModel() { return &m_allTagsModel; }
    TagListModel *topicTagsModel() { return &m_topicTagsModel; }
    TagListModel *moodTagsModel() { return &m_moodTagsModel; }
    CalendarModel *calendarModel() { return &m_calendarModel; }

    // Author
    QString authorName() const { return m_author.displayName(); }
    void setAuthorName(const QString &name);
    QString databasePath() const { return m_db.databasePath(); }

    // Settings
    QString theme() const { return m_author.settings().theme; }
    void setTheme(const QString &theme);
    double fontScale() const { return m_author.settings().fontScale; }
    void setFontScale(double scale);
    bool confirmDelete() const { return m_author.settings().confirmDelete; }
    void setConfirmDelete(bool confirm);
    bool companionEnabled() const { return m_author.settings().companionEnabled; }
    void setCompanionEnabled(bool enabled);
    bool sidebarOpen() const { return m_author.settings().sidebarOpen; }
    void setSidebarOpen(bool open);
    QString companionName() const { return m_author.settings().companionName; }
    void setCompanionName(const QString &name);
    bool reminderEnabled() const { return m_author.settings().reminderEnabled; }
    void setReminderEnabled(bool enabled);
    QString reminderTime() const { return m_author.settings().reminderTime; }
    void setReminderTime(const QString &time);
    QString shortcutNewNote() const { return m_author.settings().shortcutNewNote; }
    void setShortcutNewNote(const QString &seq);
    QString shortcutSearch() const { return m_author.settings().shortcutSearch; }
    void setShortcutSearch(const QString &seq);
    QString shortcutActivity() const { return m_author.settings().shortcutActivity; }
    void setShortcutActivity(const QString &seq);
    QString shortcutSave() const { return m_author.settings().shortcutSave; }
    void setShortcutSave(const QString &seq);
    QString shortcutToggleSidebar() const { return m_author.settings().shortcutToggleSidebar; }
    void setShortcutToggleSidebar(const QString &seq);
    QString shortcutBold() const { return m_author.settings().shortcutBold; }
    void setShortcutBold(const QString &seq);
    QString shortcutItalic() const { return m_author.settings().shortcutItalic; }
    void setShortcutItalic(const QString &seq);
    QString shortcutHeading() const { return m_author.settings().shortcutHeading; }
    void setShortcutHeading(const QString &seq);
    QString shortcutList() const { return m_author.settings().shortcutList; }
    void setShortcutList(const QString &seq);
    QString shortcutLink() const { return m_author.settings().shortcutLink; }
    void setShortcutLink(const QString &seq);
    QString shortcutImage() const { return m_author.settings().shortcutImage; }
    void setShortcutImage(const QString &seq);
    Q_INVOKABLE void resetShortcutsToDefault();
    Q_INVOKABLE bool isShortcutConflicting(const QString &seq) const;
    Q_INVOKABLE QString shortcutConflictForAction(const QString &actionKey, const QString &seq) const;
    Q_INVOKABLE QString actionForShortcut(const QString &seq) const;

    bool shortcutsSuspended() const { return m_shortcutsSuspended; }
    void setShortcutsSuspended(bool suspended);
    void triggerShortcutAction(const QString &actionKey);

    // Search & filter getters/setters
    QString searchQuery() const { return m_criteria.query; }
    void setSearchQuery(const QString &query);

    QString searchStrategy() const { return m_searchManager.activeStrategyId(); }
    void setSearchStrategy(const QString &strategyId);
    QString searchStrategyName() const { return m_searchManager.activeStrategyName(); }
    QString searchPlaceholder() const { return m_searchManager.activeStrategyPlaceholder(); }

    QString selectedMonthFilter() const { return m_criteria.monthKey; }
    void setSelectedMonthFilter(const QString &monthKey);

    int selectedMoodFilterId() const { return m_criteria.moodTagId; }
    void setSelectedMoodFilterId(int moodId);

    QVariantList selectedTagFilterIds() const;

    QString dateFromFilter() const;
    void setDateFromFilter(const QString &dateIso);

    QString dateToFilter() const;
    void setDateToFilter(const QString &dateIso);

    bool favoritesOnly() const { return m_criteria.favoritesOnly; }
    void setFavoritesOnly(bool fav);

    bool hasActiveFilters() const { return !m_criteria.isEmpty(); }
    QVariantList availableMonths() const { return m_availableMonths; }

    // History
    bool canUndo() const { return m_history.canUndo(); }
    bool canRedo() const { return m_history.canRedo(); }
    QString undoDescription() const { return m_history.undoDescription(); }
    QString redoDescription() const { return m_history.redoDescription(); }

    // Stats
    int totalEntryCount() const { return m_allEntries.size(); }
    int totalWordCount() const { return m_totalWordCount; }
    int currentStreakDays() const { return m_currentStreakDays; }
    int longestStreakDays() const { return m_longestStreakDays; }
    QVariantList moodStatistics() const { return m_moodStatistics; }
    QVariantList monthMoodStatistics() const { return m_monthMoodStatistics; }
    QString calendarMonthPrepositional() const;
    QVariantList topTagsStatistics() const { return m_topTagsStatistics; }

    // Entry actions (via Command pattern)
    Q_INVOKABLE int createEntry(const QString &title,
                                const QString &content,
                                const QString &dateIso,
                                const QString &timeStr,
                                int moodTagId,
                                const QVariantList &tagIds,
                                bool isFavorite);
    Q_INVOKABLE bool updateEntry(int entryId,
                                 const QString &title,
                                 const QString &content,
                                 const QString &dateIso,
                                 const QString &timeStr,
                                 int moodTagId,
                                 const QVariantList &tagIds,
                                 bool isFavorite);
    Q_INVOKABLE bool deleteEntry(int entryId);
    Q_INVOKABLE bool toggleFavorite(int entryId);
    Q_INVOKABLE bool undo();
    Q_INVOKABLE bool redo();

    // Tag actions
    Q_INVOKABLE int createTag(const QString &name, bool isMood, const QString &color, const QString &emoji);
    Q_INVOKABLE bool updateTag(int tagId, const QString &name, const QString &color, const QString &emoji);
    Q_INVOKABLE bool deleteTag(int tagId);

    // Filter helpers
    Q_INVOKABLE void toggleTagFilter(int tagId);
    Q_INVOKABLE bool isTagFilterSelected(int tagId) const;
    Q_INVOKABLE void clearFilters();
    Q_INVOKABLE void filterByExactDate(const QString &dateIso);

    // Calendar helpers
    Q_INVOKABLE void previousCalendarMonth();
    Q_INVOKABLE void nextCalendarMonth();
    Q_INVOKABLE void goToTodayCalendar();
    Q_INVOKABLE void selectCalendarDate(const QString &dateIso);

    // Import / Export
    Q_INVOKABLE bool exportDiaryToJson(const QString &fileUrlOrPath);
    Q_INVOKABLE bool exportDiaryToMarkdown(const QString &fileUrlOrPath);
    Q_INVOKABLE bool importDiaryFromJson(const QString &fileUrlOrPath, bool skipDuplicates = true);

    // Utilities
    Q_INVOKABLE QString todayIso() const;
    Q_INVOKABLE QString currentTimeStr() const;
    Q_INVOKABLE QString formatDateHeader(const QString &dateIso, const QString &timeStr) const;
    Q_INVOKABLE QString formatDateGenitive(const QString &dateIso) const;
    Q_INVOKABLE void copyToClipboard(const QString &text) const;
    Q_INVOKABLE QVariantMap getEntryById(int entryId) const;
    Q_INVOKABLE QString randomPrompt() const;
    Q_INVOKABLE QVariantMap formatText(const QString &kind,
                                       const QString &fullText,
                                       int cursorPosition,
                                       int selectionStart,
                                       int selectionEnd,
                                       const QString &extraArg = QString());
    Q_INVOKABLE QVariantMap applyFormatToDocument(QQuickTextDocument *quickDoc,
                                                  const QString &kind,
                                                  int cursorPosition,
                                                  int selectionStart,
                                                  int selectionEnd,
                                                  const QString &extraArg = QString());

signals:
    void authorChanged();
    void settingsChanged();
    void filtersChanged();
    void entriesDataChanged();
    void historyChanged();
    void notification(const QString &message, bool isError);
    void entryDeleted(const QString &title);
    void entrySaved(int entryId);
    void shortcutsSuspendedChanged();
    void shortcutTriggered(const QString &actionKey);
    void reminderTriggered(const QString &title, const QString &message);

private:
    void checkReminder();
    void sendDesktopNotification(const QString &title, const QString &body) const;
    void loadData();
    void applySearchAndFilters();
    void updateSelectedDayEntries();
    void recomputeStatistics();
    void recomputeMonthMoodStatistics();
    void persistSettings();
    QString normalizePath(const QString &urlOrPath) const;
    Entry buildEntryFromFields(int entryId,
                               const QString &title,
                               const QString &content,
                               const QString &dateIso,
                               const QString &timeStr,
                               int moodTagId,
                               const QVariantList &tagIds,
                               bool isFavorite) const;

    DatabaseManager m_db;
    ExportManager m_exportManager;
    SearchManager m_searchManager;
    SearchCriteria m_criteria;
    CommandHistory m_history;
    FormattingManager m_formattingManager;

    EntryListModel m_entryModel;
    EntryListModel m_recentEntriesModel;
    EntryListModel m_selectedDayEntriesModel;
    TagListModel m_allTagsModel;
    TagListModel m_topicTagsModel;
    TagListModel m_moodTagsModel;
    CalendarModel m_calendarModel;

    User m_author;
    QList<Entry> m_allEntries;
    QList<Tag> m_allTags;

    QVariantList m_availableMonths;
    QVariantList m_moodStatistics;
    QVariantList m_monthMoodStatistics;
    QVariantList m_topTagsStatistics;
    int m_totalWordCount = 0;
    int m_currentStreakDays = 0;
    int m_longestStreakDays = 0;
    bool m_shortcutsSuspended = false;

    QTimer m_reminderTimer;
    QDate m_lastReminderDate;
    QString m_lastReminderTime;
};

} // namespace diary
