#include "DiaryController.h"

#include "patterns/command/CreateEntryCommand.h"
#include "patterns/command/DeleteEntryCommand.h"
#include "patterns/command/UpdateEntryCommand.h"

#include <QClipboard>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrl>
#include <algorithm>

namespace diary {

namespace {

QString monthLabelRu(const QString &monthKey)
{
    static const char *names[] = {
        "", "Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
        "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"
    };
    const QStringList parts = monthKey.split(QLatin1Char('-'));
    if (parts.size() != 2) {
        return monthKey;
    }
    const int year = parts.at(0).toInt();
    const int month = parts.at(1).toInt();
    if (month < 1 || month > 12) {
        return monthKey;
    }
    return QStringLiteral("%1 %2").arg(QString::fromUtf8(names[month])).arg(year);
}

QString monthGenitiveRu(int month)
{
    static const char *names[] = {
        "", "января", "февраля", "марта", "апреля", "мая", "июня",
        "июля", "августа", "сентября", "октября", "ноября", "декабря"
    };
    return (month >= 1 && month <= 12) ? QString::fromUtf8(names[month]) : QString();
}

QString monthPrepositionalRu(int month)
{
    static const char *names[] = {
        "", "январе", "феврале", "марте", "апреле", "мае", "июне",
        "июле", "августе", "сентябре", "октябре", "ноябре", "декабре"
    };
    return (month >= 1 && month <= 12) ? QString::fromUtf8(names[month]) : QString();
}

} // namespace

DiaryController::DiaryController(QObject *parent)
    : QObject(parent)
{
    m_reminderTimer.setInterval(10000); // Check every 10 seconds
    connect(&m_reminderTimer, &QTimer::timeout, this, &DiaryController::checkReminder);
}

bool DiaryController::initialize(const QString &dbPath)
{
    QString resolvedPath = dbPath;
    if (resolvedPath.isEmpty()) {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        resolvedPath = QDir(dataDir).filePath(QStringLiteral("personal_diary.sqlite"));
    }

    QString error;
    if (!m_db.open(resolvedPath, &error)) {
        emit notification(error, true);
        return false;
    }

    auto authorOpt = m_db.ensureDefaultAuthor(&error);
    if (!authorOpt.has_value()) {
        emit notification(error, true);
        return false;
    }

    m_author = *authorOpt;
    m_history.clear();
    m_criteria = SearchCriteria{};
    m_searchManager.setStrategyById(m_author.settings().defaultSearchStrategy);
    m_calendarModel.goToToday();

    loadData();
    m_reminderTimer.start();
    emit authorChanged();
    emit settingsChanged();
    emit filtersChanged();
    emit historyChanged();
    return true;
}

void DiaryController::setAuthorName(const QString &name)
{
    const QString cleaned = name.trimmed();
    if (cleaned.isEmpty() || cleaned == m_author.displayName()) {
        return;
    }
    QString error;
    if (!m_db.updateAuthorName(m_author.id(), cleaned, &error)) {
        emit notification(error, true);
        return;
    }
    m_author.setDisplayName(cleaned);
    emit authorChanged();
}

void DiaryController::loadData()
{
    if (m_author.id() <= 0) {
        return;
    }

    const int uid = m_author.id();
    m_allTags = m_db.listTags(uid);
    QList<Tag> topics;
    QList<Tag> moods;
    for (const Tag &t : m_allTags) {
        if (t.isMood()) {
            moods.append(t);
        } else {
            topics.append(t);
        }
    }
    m_allTagsModel.setTags(m_allTags);
    m_topicTagsModel.setTags(topics);
    m_moodTagsModel.setTags(moods);

    m_allEntries = m_db.listEntries(uid);
    m_recentEntriesModel.setEntries(m_allEntries.mid(0, 3));
    m_calendarModel.updateEntries(m_allEntries);
    recomputeStatistics();
    recomputeMonthMoodStatistics();
    applySearchAndFilters();
    updateSelectedDayEntries();
    emit entriesDataChanged();
}

void DiaryController::applySearchAndFilters()
{
    const QString trimmed = m_criteria.query.trimmed();
    if (trimmed.isEmpty()) {
        if (m_criteria.dateFrom.isValid() || m_criteria.dateTo.isValid()) {
            m_searchManager.setStrategyById(QStringLiteral("date"));
        } else {
            m_searchManager.setStrategyById(QStringLiteral("combined"));
        }
    } else {
        const QStringList tokens = trimmed.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        bool hasTags = false;
        bool hasWords = false;
        for (const QString &tok : tokens) {
            if (tok.startsWith(QLatin1Char('#'))) {
                hasTags = true;
            } else {
                hasWords = true;
            }
        }
        if (hasTags && !hasWords) {
            m_searchManager.setStrategyById(QStringLiteral("tag"));
        } else {
            // Both "#tag + text" (AND) and plain words without '#' (FTS5 text OR tag name)
            m_searchManager.setStrategyById(QStringLiteral("combined"));
        }
    }

    if (m_author.id() <= 0) {
        m_entryModel.setEntries({});
        return;
    }

    const SqlSearchClause sqlClause = m_searchManager.buildSql(m_criteria);
    const QList<Entry> filtered = m_db.searchEntries(m_author.id(), sqlClause);
    m_entryModel.setEntries(filtered);
}

void DiaryController::updateSelectedDayEntries()
{
    const QDate target = m_calendarModel.selectedDate();
    QList<Entry> dayEntries;
    for (const Entry &e : m_allEntries) {
        if (e.dateTime().date() == target) {
            dayEntries.append(e);
        }
    }
    m_selectedDayEntriesModel.setEntries(dayEntries);
}

void DiaryController::recomputeStatistics()
{
    m_totalWordCount = 0;
    QMap<QString, int> monthCounts;
    QSet<QDate> activeDates;
    QHash<int, int> moodCounts;
    QHash<int, int> topicCounts;

    for (const Entry &e : m_allEntries) {
        m_totalWordCount += e.wordCount();
        monthCounts[e.monthKey()] += 1;
        activeDates.insert(e.dateTime().date());
        if (e.moodTagId() > 0) {
            moodCounts[e.moodTagId()] += 1;
        }
        for (const Tag &t : e.tags()) {
            topicCounts[t.id()] += 1;
        }
    }

    // Available months (descending order)
    m_availableMonths.clear();
    QStringList keys = monthCounts.keys();
    std::sort(keys.begin(), keys.end(), std::greater<QString>());
    for (const QString &key : keys) {
        m_availableMonths.append(QVariantMap{
            {QStringLiteral("key"), key},
            {QStringLiteral("label"), monthLabelRu(key)},
            {QStringLiteral("count"), monthCounts.value(key)}
        });
    }

    // Current & longest streak
    QList<QDate> sortedDates(activeDates.begin(), activeDates.end());
    std::sort(sortedDates.begin(), sortedDates.end());

    m_longestStreakDays = 0;
    int run = 0;
    QDate prev;
    for (const QDate &d : sortedDates) {
        if (prev.isValid() && prev.daysTo(d) == 1) {
            ++run;
        } else {
            run = 1;
        }
        if (run > m_longestStreakDays) {
            m_longestStreakDays = run;
        }
        prev = d;
    }

    m_currentStreakDays = 0;
    QDate cursor = QDate::currentDate();
    if (!activeDates.contains(cursor)) {
        cursor = cursor.addDays(-1);
    }
    while (activeDates.contains(cursor)) {
        ++m_currentStreakDays;
        cursor = cursor.addDays(-1);
    }

    // Mood distribution
    m_moodStatistics.clear();
    int totalWithMood = 0;
    for (auto it = moodCounts.cbegin(); it != moodCounts.cend(); ++it) {
        totalWithMood += it.value();
    }
    QList<Tag> moods = m_moodTagsModel.tags();
    std::sort(moods.begin(), moods.end(), [&](const Tag &a, const Tag &b) {
        return moodCounts.value(a.id()) > moodCounts.value(b.id());
    });
    for (const Tag &m : moods) {
        const int c = moodCounts.value(m.id(), 0);
        if (c == 0) {
            continue;
        }
        m_moodStatistics.append(QVariantMap{
            {QStringLiteral("id"), m.id()},
            {QStringLiteral("name"), m.name()},
            {QStringLiteral("emoji"), m.emoji()},
            {QStringLiteral("color"), m.color()},
            {QStringLiteral("count"), c},
            {QStringLiteral("ratio"), totalWithMood > 0 ? static_cast<double>(c) / totalWithMood : 0.0}
        });
    }

    // Top topic tags
    m_topTagsStatistics.clear();
    int maxTopicCount = 0;
    for (auto it = topicCounts.cbegin(); it != topicCounts.cend(); ++it) {
        maxTopicCount = qMax(maxTopicCount, it.value());
    }
    QList<Tag> topics = m_topicTagsModel.tags();
    std::sort(topics.begin(), topics.end(), [&](const Tag &a, const Tag &b) {
        return topicCounts.value(a.id()) > topicCounts.value(b.id());
    });
    int limit = 0;
    for (const Tag &t : topics) {
        const int c = topicCounts.value(t.id(), 0);
        if (c == 0 || limit >= 6) {
            continue;
        }
        m_topTagsStatistics.append(QVariantMap{
            {QStringLiteral("id"), t.id()},
            {QStringLiteral("name"), t.name()},
            {QStringLiteral("emoji"), t.emoji()},
            {QStringLiteral("color"), t.color()},
            {QStringLiteral("count"), c},
            {QStringLiteral("ratio"), maxTopicCount > 0 ? static_cast<double>(c) / maxTopicCount : 0.0}
        });
        ++limit;
    }
}

void DiaryController::recomputeMonthMoodStatistics()
{
    m_monthMoodStatistics.clear();
    const int targetYear = m_calendarModel.year();
    const int targetMonth = m_calendarModel.month();

    QHash<int, int> counts;
    int maxCount = 0;
    for (const Entry &e : m_allEntries) {
        const QDate d = e.dateTime().date();
        if (d.year() == targetYear && d.month() == targetMonth && e.moodTagId() > 0) {
            counts[e.moodTagId()] += 1;
            maxCount = qMax(maxCount, counts[e.moodTagId()]);
        }
    }

    const QList<Tag> moods = m_moodTagsModel.tags();
    for (const Tag &m : moods) {
        const int c = counts.value(m.id(), 0);
        m_monthMoodStatistics.append(QVariantMap{
            {QStringLiteral("id"), m.id()},
            {QStringLiteral("name"), m.name()},
            {QStringLiteral("color"), m.color()},
            {QStringLiteral("count"), c},
            {QStringLiteral("ratio"), maxCount > 0 ? static_cast<double>(c) / maxCount : 0.0}
        });
    }
}

QString DiaryController::calendarMonthPrepositional() const
{
    return monthPrepositionalRu(m_calendarModel.month());
}

void DiaryController::persistSettings()
{
    if (m_author.id() <= 0) {
        return;
    }
    m_author.settings().userId = m_author.id();
    m_db.saveUserSettings(m_author.settings());
}

void DiaryController::setTheme(const QString &theme)
{
    if (theme != QStringLiteral("light")
        && theme != QStringLiteral("dark")
        && theme != QStringLiteral("sepia")) {
        return;
    }
    if (m_author.settings().theme == theme) {
        return;
    }
    m_author.settings().theme = theme;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setFontScale(double scale)
{
    const double clamped = qBound(0.85, scale, 1.30);
    if (qFuzzyCompare(m_author.settings().fontScale, clamped)) {
        return;
    }
    m_author.settings().fontScale = clamped;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setConfirmDelete(bool confirm)
{
    if (m_author.settings().confirmDelete == confirm) {
        return;
    }
    m_author.settings().confirmDelete = confirm;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setCompanionEnabled(bool enabled)
{
    if (m_author.settings().companionEnabled == enabled) {
        return;
    }
    m_author.settings().companionEnabled = enabled;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setSidebarOpen(bool open)
{
    if (m_author.settings().sidebarOpen == open) {
        return;
    }
    m_author.settings().sidebarOpen = open;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setCompanionName(const QString &name)
{
    const QString cleaned = name.trimmed().isEmpty() ? QStringLiteral("Морти") : name.trimmed();
    if (m_author.settings().companionName == cleaned) {
        return;
    }
    m_author.settings().companionName = cleaned;
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setReminderEnabled(bool enabled)
{
    if (m_author.settings().reminderEnabled == enabled) {
        return;
    }
    m_author.settings().reminderEnabled = enabled;
    persistSettings();
    emit settingsChanged();
    if (enabled) {
        checkReminder();
    }
}

void DiaryController::setReminderTime(const QString &time)
{
    const QTime parsed = QTime::fromString(time.trimmed(), QStringLiteral("HH:mm"));
    const QString cleaned = parsed.isValid() ? parsed.toString(QStringLiteral("HH:mm")) : QStringLiteral("22:00");
    if (m_author.settings().reminderTime == cleaned) {
        return;
    }
    m_author.settings().reminderTime = cleaned;
    m_lastReminderTime.clear(); // Allow firing at the newly chosen time today
    persistSettings();
    emit settingsChanged();
    checkReminder();
}

void DiaryController::checkReminder()
{
    const auto &s = m_author.settings();
    if (!s.reminderEnabled || s.reminderTime.trimmed().isEmpty()) {
        return;
    }

    const QDate today = QDate::currentDate();
    const QString nowHm = QTime::currentTime().toString(QStringLiteral("HH:mm"));
    if (nowHm != s.reminderTime.trimmed()) {
        return;
    }
    if (m_lastReminderDate == today && m_lastReminderTime == nowHm) {
        return;
    }

    m_lastReminderDate = today;
    m_lastReminderTime = nowHm;

    const QString title = QStringLiteral("Scribble — Напоминание");
    const QString companion = s.companionName.trimmed().isEmpty() ? QStringLiteral("Морти") : s.companionName.trimmed();
    const QString body = s.companionEnabled
                             ? QStringLiteral("%1 ждёт вашу сегодняшнюю заметку в дневнике").arg(companion)
                             : QStringLiteral("Время записать пару строк о сегодняшнем дне");

    sendDesktopNotification(title, body);
    emit reminderTriggered(title, body);
}

void DiaryController::sendDesktopNotification(const QString &title, const QString &body) const
{
#ifdef Q_OS_LINUX
    QProcess::startDetached(
        QStringLiteral("notify-send"),
        {QStringLiteral("-a"), QStringLiteral("Scribble"),
         QStringLiteral("-i"), QStringLiteral("scribble"),
         title, body});
#elif defined(Q_OS_WIN)
    auto escapePs = [](QString s) {
        s.replace(QLatin1Char('\''), QStringLiteral("''"));
        return s;
    };
    const QString script = QStringLiteral(
        "Add-Type -AssemblyName System.Windows.Forms;"
        "$n = New-Object System.Windows.Forms.NotifyIcon;"
        "$n.Icon = [System.Drawing.SystemIcons]::Information;"
        "$n.BalloonTipTitle = '%1';"
        "$n.BalloonTipText = '%2';"
        "$n.Visible = $true;"
        "$n.ShowBalloonTip(6000);"
        "Start-Sleep -Seconds 7;"
        "$n.Dispose()")
        .arg(escapePs(title), escapePs(body));

    QProcess::startDetached(
        QStringLiteral("powershell.exe"),
        {QStringLiteral("-NoProfile"),
         QStringLiteral("-NonInteractive"),
         QStringLiteral("-WindowStyle"), QStringLiteral("Hidden"),
         QStringLiteral("-Command"), script});
#else
    Q_UNUSED(title)
    Q_UNUSED(body)
#endif
}

void DiaryController::setShortcutNewNote(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutNewNote == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutNewNote = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutSearch(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutSearch == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutSearch = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutActivity(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutActivity == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutActivity = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutSave(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutSave == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutSave = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutToggleSidebar(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutToggleSidebar == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutToggleSidebar = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutBold(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutBold == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutBold = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutItalic(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutItalic == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutItalic = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutHeading(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutHeading == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutHeading = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutList(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutList == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutList = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutLink(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutLink == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutLink = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::setShortcutImage(const QString &seq)
{
    if (seq.trimmed().isEmpty() || m_author.settings().shortcutImage == seq.trimmed()) {
        return;
    }
    m_author.settings().shortcutImage = seq.trimmed();
    persistSettings();
    emit settingsChanged();
}

void DiaryController::resetShortcutsToDefault()
{
    auto &s = m_author.settings();
    s.shortcutNewNote = QStringLiteral("Alt+D");
    s.shortcutSearch = QStringLiteral("Alt+S");
    s.shortcutActivity = QStringLiteral("Alt+A");
    s.shortcutSave = QStringLiteral("Ctrl+S");
    s.shortcutToggleSidebar = QStringLiteral("Alt+B");
    s.shortcutBold = QStringLiteral("Ctrl+B");
    s.shortcutItalic = QStringLiteral("Ctrl+I");
    s.shortcutHeading = QStringLiteral("Ctrl+H");
    s.shortcutList = QStringLiteral("Ctrl+Shift+L");
    s.shortcutLink = QStringLiteral("Ctrl+K");
    s.shortcutImage = QStringLiteral("Ctrl+Shift+I");
    persistSettings();
    emit settingsChanged();
}

bool DiaryController::isShortcutConflicting(const QString &seq) const
{
    const QString norm = seq.trimmed().toLower();
    if (norm.isEmpty()) {
        return false;
    }
    const auto &s = m_author.settings();
    const QStringList all = {
        s.shortcutNewNote, s.shortcutSearch, s.shortcutActivity,
        s.shortcutSave, s.shortcutToggleSidebar,
        s.shortcutBold, s.shortcutItalic, s.shortcutHeading,
        s.shortcutList, s.shortcutLink, s.shortcutImage
    };
    int count = 0;
    for (const QString &item : all) {
        if (item.trimmed().toLower() == norm) {
            ++count;
        }
    }
    return count > 1;
}

QString DiaryController::shortcutConflictForAction(const QString &actionKey, const QString &seq) const
{
    const QString norm = seq.trimmed().toLower();
    if (norm.isEmpty()) {
        return QString();
    }
    const auto &s = m_author.settings();
    struct EntryItem { const char *key; const char *label; QString val; };
    const EntryItem items[] = {
        {"newNote",       "Новая заметка",              s.shortcutNewNote},
        {"search",        "Поиск по заметкам",          s.shortcutSearch},
        {"activity",      "Ваша активность",            s.shortcutActivity},
        {"save",          "Сохранить заметку",          s.shortcutSave},
        {"toggleSidebar", "Свернуть / открыть боковую панель", s.shortcutToggleSidebar},
        {"bold",          "Жирный текст",               s.shortcutBold},
        {"italic",        "Курсив",                     s.shortcutItalic},
        {"heading",       "Заголовок",                  s.shortcutHeading},
        {"list",          "Маркированный список",       s.shortcutList},
        {"link",          "Ссылка",                     s.shortcutLink},
        {"image",         "Вставить изображение",       s.shortcutImage}
    };
    for (const auto &it : items) {
        if (actionKey != QLatin1String(it.key) && it.val.trimmed().toLower() == norm) {
            return QString::fromUtf8(it.label);
        }
    }
    return QString();
}

QString DiaryController::actionForShortcut(const QString &seq) const
{
    const QString norm = seq.trimmed().toLower();
    if (norm.isEmpty() || isShortcutConflicting(seq)) {
        return QString();
    }
    const auto &s = m_author.settings();
    if (s.shortcutNewNote.trimmed().toLower() == norm) return QStringLiteral("newNote");
    if (s.shortcutSearch.trimmed().toLower() == norm) return QStringLiteral("search");
    if (s.shortcutActivity.trimmed().toLower() == norm) return QStringLiteral("activity");
    if (s.shortcutSave.trimmed().toLower() == norm) return QStringLiteral("save");
    if (s.shortcutToggleSidebar.trimmed().toLower() == norm) return QStringLiteral("toggleSidebar");
    if (s.shortcutBold.trimmed().toLower() == norm) return QStringLiteral("bold");
    if (s.shortcutItalic.trimmed().toLower() == norm) return QStringLiteral("italic");
    if (s.shortcutHeading.trimmed().toLower() == norm) return QStringLiteral("heading");
    if (s.shortcutList.trimmed().toLower() == norm) return QStringLiteral("list");
    if (s.shortcutLink.trimmed().toLower() == norm) return QStringLiteral("link");
    if (s.shortcutImage.trimmed().toLower() == norm) return QStringLiteral("image");
    return QString();
}

void DiaryController::setShortcutsSuspended(bool suspended)
{
    if (m_shortcutsSuspended == suspended) {
        return;
    }
    m_shortcutsSuspended = suspended;
    emit shortcutsSuspendedChanged();
}

void DiaryController::triggerShortcutAction(const QString &actionKey)
{
    emit shortcutTriggered(actionKey);
}

void DiaryController::setSearchQuery(const QString &query)
{
    if (m_criteria.query == query) {
        return;
    }
    m_criteria.query = query;
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::setSearchStrategy(const QString &strategyId)
{
    if (m_searchManager.activeStrategyId() == strategyId) {
        return;
    }
    if (!m_searchManager.setStrategyById(strategyId)) {
        return;
    }
    m_author.settings().defaultSearchStrategy = strategyId;
    persistSettings();
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::setSelectedMonthFilter(const QString &monthKey)
{
    if (m_criteria.monthKey == monthKey) {
        return;
    }
    m_criteria.monthKey = monthKey;
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::setSelectedMoodFilterId(int moodId)
{
    if (m_criteria.moodTagId == moodId) {
        return;
    }
    m_criteria.moodTagId = moodId;
    applySearchAndFilters();
    emit filtersChanged();
}

QVariantList DiaryController::selectedTagFilterIds() const
{
    QVariantList list;
    for (int id : m_criteria.tagIds) {
        list.append(id);
    }
    return list;
}

QString DiaryController::dateFromFilter() const
{
    return m_criteria.dateFrom.isValid() ? m_criteria.dateFrom.toString(QStringLiteral("yyyy-MM-dd")) : QString();
}

void DiaryController::setDateFromFilter(const QString &dateIso)
{
    const QDate parsed = dateIso.trimmed().isEmpty()
                             ? QDate()
                             : QDate::fromString(dateIso.trimmed(), QStringLiteral("yyyy-MM-dd"));
    if (m_criteria.dateFrom == parsed) {
        return;
    }
    m_criteria.dateFrom = parsed;
    applySearchAndFilters();
    emit filtersChanged();
}

QString DiaryController::dateToFilter() const
{
    return m_criteria.dateTo.isValid() ? m_criteria.dateTo.toString(QStringLiteral("yyyy-MM-dd")) : QString();
}

void DiaryController::setDateToFilter(const QString &dateIso)
{
    const QDate parsed = dateIso.trimmed().isEmpty()
                             ? QDate()
                             : QDate::fromString(dateIso.trimmed(), QStringLiteral("yyyy-MM-dd"));
    if (m_criteria.dateTo == parsed) {
        return;
    }
    m_criteria.dateTo = parsed;
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::setFavoritesOnly(bool fav)
{
    if (m_criteria.favoritesOnly == fav) {
        return;
    }
    m_criteria.favoritesOnly = fav;
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::toggleTagFilter(int tagId)
{
    if (tagId <= 0) {
        return;
    }
    if (m_criteria.tagIds.contains(tagId)) {
        m_criteria.tagIds.removeAll(tagId);
    } else {
        m_criteria.tagIds.append(tagId);
    }
    applySearchAndFilters();
    emit filtersChanged();
}

bool DiaryController::isTagFilterSelected(int tagId) const
{
    return m_criteria.tagIds.contains(tagId);
}

void DiaryController::clearFilters()
{
    m_criteria = SearchCriteria{};
    applySearchAndFilters();
    emit filtersChanged();
}

void DiaryController::filterByExactDate(const QString &dateIso)
{
    const QDate parsed = QDate::fromString(dateIso, QStringLiteral("yyyy-MM-dd"));
    if (!parsed.isValid()) {
        return;
    }
    m_criteria = SearchCriteria{};
    m_criteria.dateFrom = parsed;
    m_criteria.dateTo = parsed;
    m_searchManager.setStrategyById(QStringLiteral("date"));
    applySearchAndFilters();
    emit filtersChanged();
}

Entry DiaryController::buildEntryFromFields(int entryId,
                                            const QString &title,
                                            const QString &content,
                                            const QString &dateIso,
                                            const QString &timeStr,
                                            int moodTagId,
                                            const QVariantList &tagIds,
                                            bool isFavorite) const
{
    QDate date = QDate::fromString(dateIso.trimmed(), QStringLiteral("yyyy-MM-dd"));
    if (!date.isValid()) {
        date = QDate::currentDate();
    }
    QTime time = QTime::fromString(timeStr.trimmed(), QStringLiteral("HH:mm"));
    if (!time.isValid()) {
        time = QTime::currentTime();
    }

    Entry entry(entryId,
                m_author.id(),
                title.trimmed().isEmpty() ? QStringLiteral("Запись от %1").arg(date.toString(QStringLiteral("dd.MM.yyyy")))
                                          : title.trimmed(),
                content,
                QDateTime(date, time),
                moodTagId,
                isFavorite,
                QDateTime::currentDateTime());

    if (moodTagId > 0) {
        if (auto mood = m_db.findTagById(moodTagId)) {
            entry.setMoodTag(*mood);
        }
    }

    QList<Tag> tags;
    QSet<int> seen;
    for (const QVariant &v : tagIds) {
        const int tid = v.toInt();
        if (tid > 0 && !seen.contains(tid)) {
            seen.insert(tid);
            if (auto tag = m_db.findTagById(tid)) {
                tags.append(*tag);
            }
        }
    }
    entry.setTags(tags);
    return entry;
}

int DiaryController::createEntry(const QString &title,
                                 const QString &content,
                                 const QString &dateIso,
                                 const QString &timeStr,
                                 int moodTagId,
                                 const QVariantList &tagIds,
                                 bool isFavorite)
{
    if (m_author.id() <= 0) {
        return -1;
    }

    Entry entry = buildEntryFromFields(0, title, content, dateIso, timeStr, moodTagId, tagIds, isFavorite);

    QString error;
    auto cmd = std::make_unique<CreateEntryCommand>(m_db, entry);
    if (!m_history.execute(std::move(cmd), &error)) {
        emit notification(error, true);
        return -1;
    }

    const int createdId = m_history.lastAffectedEntryId();
    loadData();
    emit historyChanged();
    emit entrySaved(createdId);
    emit notification(QStringLiteral("Запись «%1» сохранена").arg(entry.title()), false);
    return createdId;
}

bool DiaryController::updateEntry(int entryId,
                                  const QString &title,
                                  const QString &content,
                                  const QString &dateIso,
                                  const QString &timeStr,
                                  int moodTagId,
                                  const QVariantList &tagIds,
                                  bool isFavorite)
{
    if (m_author.id() <= 0 || entryId <= 0) {
        return false;
    }

    auto existing = m_db.findEntryById(entryId);
    if (!existing.has_value() || existing->userId() != m_author.id()) {
        emit notification(QStringLiteral("Запись не найдена"), true);
        return false;
    }

    Entry updated = buildEntryFromFields(entryId, title, content, dateIso, timeStr, moodTagId, tagIds, isFavorite);

    QString error;
    auto cmd = std::make_unique<UpdateEntryCommand>(m_db, *existing, updated);
    if (!m_history.execute(std::move(cmd), &error)) {
        emit notification(error, true);
        return false;
    }

    loadData();
    emit historyChanged();
    emit entrySaved(entryId);
    emit notification(QStringLiteral("Изменения сохранены"), false);
    return true;
}

bool DiaryController::deleteEntry(int entryId)
{
    if (m_author.id() <= 0 || entryId <= 0) {
        return false;
    }

    auto existing = m_db.findEntryById(entryId);
    if (!existing.has_value() || existing->userId() != m_author.id()) {
        emit notification(QStringLiteral("Запись не найдена"), true);
        return false;
    }

    const QString deletedTitle = existing->title();
    QString error;
    auto cmd = std::make_unique<DeleteEntryCommand>(m_db, *existing);
    if (!m_history.execute(std::move(cmd), &error)) {
        emit notification(error, true);
        return false;
    }

    loadData();
    emit historyChanged();
    emit entryDeleted(deletedTitle);
    return true;
}

bool DiaryController::toggleFavorite(int entryId)
{
    if (m_author.id() <= 0 || entryId <= 0) {
        return false;
    }
    auto existing = m_db.findEntryById(entryId);
    if (!existing.has_value() || existing->userId() != m_author.id()) {
        return false;
    }
    Entry updated = *existing;
    updated.setFavorite(!existing->isFavorite());

    QString error;
    auto cmd = std::make_unique<UpdateEntryCommand>(m_db, *existing, updated);
    if (!m_history.execute(std::move(cmd), &error)) {
        emit notification(error, true);
        return false;
    }

    loadData();
    emit historyChanged();
    return true;
}

bool DiaryController::undo()
{
    if (!m_history.canUndo()) {
        return false;
    }
    const QString desc = m_history.undoDescription();
    QString error;
    if (!m_history.undo(&error)) {
        emit notification(error.isEmpty() ? QStringLiteral("Не удалось отменить действие") : error, true);
        return false;
    }
    loadData();
    emit historyChanged();
    emit notification(QStringLiteral("Отменено: %1").arg(desc), false);
    return true;
}

bool DiaryController::redo()
{
    if (!m_history.canRedo()) {
        return false;
    }
    const QString desc = m_history.redoDescription();
    QString error;
    if (!m_history.redo(&error)) {
        emit notification(error.isEmpty() ? QStringLiteral("Не удалось повторить действие") : error, true);
        return false;
    }
    loadData();
    emit historyChanged();
    emit notification(QStringLiteral("Повторено: %1").arg(desc), false);
    return true;
}

int DiaryController::createTag(const QString &name, bool isMood, const QString &color, const QString &emoji)
{
    if (m_author.id() <= 0) {
        return -1;
    }
    Tag tag(0,
            m_author.id(),
            name.trimmed(),
            isMood ? TagType::Mood : TagType::Topic,
            color.isEmpty() ? QStringLiteral("#C67B52") : color,
            emoji.trimmed());

    QString error;
    const int id = m_db.createTag(tag, &error);
    if (id <= 0) {
        emit notification(error, true);
        return -1;
    }

    loadData();
    emit notification(QStringLiteral("Метка «%1» добавлена").arg(tag.name()), false);
    return id;
}

bool DiaryController::updateTag(int tagId, const QString &name, const QString &color, const QString &emoji)
{
    if (m_author.id() <= 0 || tagId <= 0) {
        return false;
    }
    auto existing = m_db.findTagById(tagId);
    if (!existing.has_value() || existing->userId() != m_author.id()) {
        return false;
    }

    Tag updated = *existing;
    updated.setName(name.trimmed());
    updated.setColor(color);
    updated.setEmoji(emoji.trimmed());

    QString error;
    if (!m_db.updateTag(updated, &error)) {
        emit notification(error, true);
        return false;
    }

    loadData();
    emit notification(QStringLiteral("Метка «%1» обновлена").arg(updated.name()), false);
    return true;
}

bool DiaryController::deleteTag(int tagId)
{
    if (m_author.id() <= 0 || tagId <= 0) {
        return false;
    }
    QString error;
    if (!m_db.deleteTag(tagId, &error)) {
        emit notification(error.isEmpty() ? QStringLiteral("Не удалось удалить метку") : error, true);
        return false;
    }
    m_criteria.tagIds.removeAll(tagId);
    if (m_criteria.moodTagId == tagId) {
        m_criteria.moodTagId = 0;
    }
    loadData();
    emit filtersChanged();
    emit notification(QStringLiteral("Метка удалена"), false);
    return true;
}

void DiaryController::previousCalendarMonth()
{
    m_calendarModel.previousMonth();
    recomputeMonthMoodStatistics();
    emit entriesDataChanged();
}

void DiaryController::nextCalendarMonth()
{
    m_calendarModel.nextMonth();
    recomputeMonthMoodStatistics();
    emit entriesDataChanged();
}

void DiaryController::goToTodayCalendar()
{
    m_calendarModel.goToToday();
    recomputeMonthMoodStatistics();
    updateSelectedDayEntries();
    emit entriesDataChanged();
}

void DiaryController::selectCalendarDate(const QString &dateIso)
{
    m_calendarModel.setSelectedDateIso(dateIso);
    updateSelectedDayEntries();
}

QString DiaryController::normalizePath(const QString &urlOrPath) const
{
    const QUrl url(urlOrPath);
    if (url.isValid() && url.isLocalFile()) {
        return url.toLocalFile();
    }
    return urlOrPath;
}

bool DiaryController::exportDiaryToJson(const QString &fileUrlOrPath)
{
    if (m_author.id() <= 0) {
        return false;
    }
    QString path = normalizePath(fileUrlOrPath);
    if (!path.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".json");
    }

    QString error;
    if (!m_exportManager.exportToJson(m_author, m_allTags, m_allEntries, path, &error)) {
        emit notification(error, true);
        return false;
    }
    emit notification(QStringLiteral("Дневник экспортирован в JSON (%1 записей)").arg(m_allEntries.size()), false);
    return true;
}

bool DiaryController::exportDiaryToMarkdown(const QString &fileUrlOrPath)
{
    if (m_author.id() <= 0) {
        return false;
    }
    QString path = normalizePath(fileUrlOrPath);
    if (!path.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)) {
        path += QStringLiteral(".md");
    }

    QString error;
    if (!m_exportManager.exportToMarkdown(m_author, m_allEntries, path, &error)) {
        emit notification(error, true);
        return false;
    }
    emit notification(QStringLiteral("Дневник экспортирован в Markdown (%1 записей)").arg(m_allEntries.size()), false);
    return true;
}

bool DiaryController::importDiaryFromJson(const QString &fileUrlOrPath, bool skipDuplicates)
{
    if (m_author.id() <= 0) {
        return false;
    }
    const QString path = normalizePath(fileUrlOrPath);

    ImportReport report;
    QString error;
    if (!m_exportManager.importFromJson(m_author.id(), m_db, path, skipDuplicates, &report, &error)) {
        emit notification(error, true);
        return false;
    }

    loadData();
    emit notification(QStringLiteral("Импорт завершён: добавлено %1 записей, пропущено %2, новых меток %3")
                          .arg(report.entriesImported)
                          .arg(report.entriesSkipped)
                          .arg(report.tagsCreated),
                      false);
    return true;
}

QString DiaryController::todayIso() const
{
    return QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"));
}

QString DiaryController::currentTimeStr() const
{
    return QTime::currentTime().toString(QStringLiteral("HH:mm"));
}

QString DiaryController::formatDateHeader(const QString &dateIso, const QString &timeStr) const
{
    const QDate d = QDate::fromString(dateIso, QStringLiteral("yyyy-MM-dd"));
    if (!d.isValid()) {
        return QString();
    }
    const QString t = timeStr.trimmed().isEmpty() ? currentTimeStr() : timeStr.trimmed();
    return QStringLiteral("%1 %2 · %3").arg(d.day()).arg(monthGenitiveRu(d.month())).arg(t);
}

QString DiaryController::formatDateGenitive(const QString &dateIso) const
{
    const QDate d = QDate::fromString(dateIso, QStringLiteral("yyyy-MM-dd"));
    if (!d.isValid()) {
        return dateIso;
    }
    return QStringLiteral("%1 %2 %3").arg(d.day()).arg(monthGenitiveRu(d.month())).arg(d.year());
}

void DiaryController::copyToClipboard(const QString &text) const
{
    if (auto *cb = QGuiApplication::clipboard()) {
        cb->setText(text);
    }
}

QVariantMap DiaryController::getEntryById(int entryId) const
{
    for (const Entry &e : m_allEntries) {
        if (e.id() == entryId) {
            EntryListModel tmp;
            tmp.setEntries({e});
            return tmp.getAt(0);
        }
    }
    return {};
}

QString DiaryController::randomPrompt() const
{
    static QString lastPrompt;

    // Allow overriding prompts via local prompts.json next to the DB, else fallback to bundled resource
    QFile file;
    const QString customPath = QDir(QFileInfo(m_db.databasePath()).absolutePath()).filePath(QStringLiteral("prompts.json"));
    if (QFile::exists(customPath)) {
        file.setFileName(customPath);
    } else {
        file.setFileName(QStringLiteral(":/qt/qml/PersonalDiary/resources/prompts.json"));
    }

    QStringList pool;
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject()) {
            const QJsonObject root = doc.object();
            auto appendCategory = [&](const QString &key) {
                const QJsonArray arr = root.value(key).toArray();
                for (const QJsonValue &v : arr) {
                    const QString s = v.toString().trimmed();
                    if (!s.isEmpty()) {
                        pool.append(s);
                    }
                }
            };

            appendCategory(QStringLiteral("general"));

            const int hour = QTime::currentTime().hour();
            if (hour >= 5 && hour < 12) {
                appendCategory(QStringLiteral("morning"));
            } else if (hour >= 12 && hour < 18) {
                appendCategory(QStringLiteral("day"));
            } else {
                appendCategory(QStringLiteral("evening"));
            }

            const QString author = m_author.displayName().trimmed();
            const bool hasAuthor = !author.isEmpty();
            if (hasAuthor) {
                appendCategory(QStringLiteral("author"));
            }

            if (m_author.settings().companionEnabled) {
                appendCategory(QStringLiteral("companion"));
                if (hasAuthor) {
                    appendCategory(QStringLiteral("author_companion"));
                }
            }
        }
    }

    if (pool.isEmpty()) {
        return QStringLiteral("Начните писать о том, что сегодня на душе...");
    }

    const QString author = m_author.displayName().trimmed().isEmpty()
                               ? QStringLiteral("Автор")
                               : m_author.displayName().trimmed();
    const QString companion = m_author.settings().companionName.trimmed().isEmpty()
                                  ? QStringLiteral("Морти")
                                  : m_author.settings().companionName.trimmed();

    QString chosen;
    for (int attempt = 0; attempt < 4; ++attempt) {
        chosen = pool.at(QRandomGenerator::global()->bounded(pool.size()));
        chosen.replace(QStringLiteral("{author}"), author);
        chosen.replace(QStringLiteral("{companion}"), companion);
        if (chosen != lastPrompt || pool.size() == 1) {
            break;
        }
    }
    lastPrompt = chosen;
    return chosen;
}

QVariantMap DiaryController::formatText(const QString &kind,
                                        const QString &fullText,
                                        int cursorPosition,
                                        int selectionStart,
                                        int selectionEnd,
                                        const QString &extraArg)
{
    if (!m_formattingManager.setStrategyById(kind)) {
        return {};
    }

    FormatContext ctx;
    ctx.fullText = fullText;
    ctx.cursorPosition = cursorPosition;
    ctx.selectionStart = selectionStart;
    ctx.selectionEnd = selectionEnd;
    ctx.extraArg = extraArg;

    const FormatResult res = m_formattingManager.format(ctx);
    return {
        {QStringLiteral("insertion"), res.insertion},
        {QStringLiteral("replaceStart"), res.replaceStart},
        {QStringLiteral("replaceEnd"), res.replaceEnd},
        {QStringLiteral("selectStart"), res.selectStart},
        {QStringLiteral("selectEnd"), res.selectEnd}
    };
}

QVariantMap DiaryController::applyFormatToDocument(QQuickTextDocument *quickDoc,
                                                   const QString &kind,
                                                   int cursorPosition,
                                                   int selectionStart,
                                                   int selectionEnd,
                                                   const QString &extraArg)
{
    if (!quickDoc || !quickDoc->textDocument()) {
        return {};
    }
    if (!m_formattingManager.setStrategyById(kind)) {
        return {};
    }

    QTextDocument *doc = quickDoc->textDocument();
    FormatContext ctx;
    ctx.fullText = doc->toPlainText();
    ctx.cursorPosition = cursorPosition;
    ctx.selectionStart = selectionStart;
    ctx.selectionEnd = selectionEnd;
    ctx.extraArg = extraArg;

    const FormatResult res = m_formattingManager.format(ctx);

    // Atomic edit block so Ctrl+Z undoes the entire formatting operation in one step
    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    cursor.setPosition(qBound(0, res.replaceStart, ctx.fullText.size()));
    cursor.setPosition(qBound(0, res.replaceEnd, ctx.fullText.size()), QTextCursor::KeepAnchor);
    cursor.insertText(res.insertion);
    cursor.endEditBlock();

    return {
        {QStringLiteral("selectStart"), res.selectStart},
        {QStringLiteral("selectEnd"), res.selectEnd}
    };
}

} // namespace diary
