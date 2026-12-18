#include "controllers/DiaryController.h"
#include "patterns/command/CommandHistory.h"
#include "patterns/command/DeleteEntryCommand.h"
#include "patterns/formatting/FormattingManager.h"
#include "patterns/strategy/DateSearchStrategy.h"
#include "patterns/strategy/KeywordSearchStrategy.h"
#include "patterns/strategy/SearchManager.h"
#include "patterns/strategy/TagSearchStrategy.h"
#include "storage/DatabaseManager.h"
#include "storage/ExportManager.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace diary;

class DiaryTests : public QObject {
    Q_OBJECT

private slots:
    void testPersistenceAcrossRestart();
    void testSearchStrategiesAndFilters();
    void testCommandPatternUndoRedoDelete();
    void testCalendarTableModel();
    void testExportAndImportRoundTrip();
    void testScribbleSettingsAndRecentEntries();
    void testFormattingStrategies();
    void testSqliteFts5AndIndexedSearch();
};

void DiaryTests::testPersistenceAcrossRestart()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("test_diary.sqlite"));

    {
        DiaryController ctrl;
        QVERIFY(ctrl.initialize(dbPath));
        ctrl.setAuthorName(QStringLiteral("Алиса"));
        ctrl.setTheme(QStringLiteral("sepia"));
        ctrl.setFontScale(1.15);
        QCOMPARE(ctrl.sidebarOpen(), true);
        ctrl.setSidebarOpen(false);

        const int e1 = ctrl.createEntry(QStringLiteral("Первая запись"),
                                        QStringLiteral("Личный текст заметки"),
                                        QStringLiteral("2026-12-01"),
                                        QStringLiteral("10:00"),
                                        0, {}, true);
        QVERIFY(e1 > 0);
        QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    }

    // Re-open database in a fresh controller (simulating app restart)
    {
        DiaryController restarted;
        QVERIFY(restarted.initialize(dbPath));
        QCOMPARE(restarted.authorName(), QStringLiteral("Алиса"));
        QCOMPARE(restarted.entryModel()->rowCount(), 1);
        QCOMPARE(restarted.theme(), QStringLiteral("sepia"));
        QVERIFY(qFuzzyCompare(restarted.fontScale(), 1.15));
        QCOMPARE(restarted.sidebarOpen(), false);
    }
}

void DiaryTests::testSearchStrategiesAndFilters()
{
    Tag moodGreat(1, 1, QStringLiteral("Отлично"), TagType::Mood, QStringLiteral("#7BA889"));
    Tag moodCalm(2, 1, QStringLiteral("Спокойно"), TagType::Mood, QStringLiteral("#84A4B5"));
    Tag tagStudy(3, 1, QStringLiteral("учёба"), TagType::Topic, QStringLiteral("#84A4B5"));
    Tag tagThoughts(4, 1, QStringLiteral("мысли"), TagType::Topic, QStringLiteral("#C67B52"));

    Entry e1(1, 1, QStringLiteral("Экзамен по Qt"), QStringLiteral("Сдал на отлично"),
             QDateTime(QDate(2026, 11, 15), QTime(12, 0)));
    e1.setMoodTag(moodGreat);
    e1.setTags({tagStudy});

    Entry e2(2, 1, QStringLiteral("Поездка в горы"), QStringLiteral("Свежий воздух и сосны"),
             QDateTime(QDate(2026, 12, 3), QTime(18, 0)));
    e2.setMoodTag(moodCalm);
    e2.setTags({tagThoughts});

    const QList<Entry> entries = {e1, e2};
    SearchManager sm;

    // 1. Keyword strategy
    sm.setStrategy(std::make_unique<KeywordSearchStrategy>());
    SearchCriteria c;
    c.query = QStringLiteral("сосны");
    auto res = sm.search(entries, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().id(), 2);

    // 2. Tag strategy
    sm.setStrategy(std::make_unique<TagSearchStrategy>());
    c = SearchCriteria{};
    c.query = QStringLiteral("#учёба");
    res = sm.search(entries, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().id(), 1);

    // 3. Date strategy
    sm.setStrategy(std::make_unique<DateSearchStrategy>());
    c = SearchCriteria{};
    c.query = QStringLiteral("03.12.2026");
    res = sm.search(entries, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().id(), 2);

    // 4. Filter by month & mood
    sm.setStrategyById(QStringLiteral("combined"));
    c = SearchCriteria{};
    c.monthKey = QStringLiteral("2026-11");
    c.moodTagId = 1;
    res = sm.search(entries, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().id(), 1);

    // 5. Combined #tag + text search (AND semantics)
    c = SearchCriteria{};
    c.query = QStringLiteral("#учёба Qt");
    res = sm.search(entries, c);
    QCOMPARE(res.size(), 1);
    QCOMPARE(res.first().id(), 1);

    c.query = QStringLiteral("#учёба сосны");
    res = sm.search(entries, c);
    QCOMPARE(res.size(), 0);
}

void DiaryTests::testCommandPatternUndoRedoDelete()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    DiaryController ctrl;
    QVERIFY(ctrl.initialize(tempDir.filePath(QStringLiteral("cmd.sqlite"))));

    const int tagId = ctrl.createTag(QStringLiteral("архитектура"), false, QStringLiteral("#C67B52"), QString());
    QVERIFY(tagId > 0);

    const int id = ctrl.createEntry(QStringLiteral("Важная запись"),
                                    QStringLiteral("Текст, который нельзя терять"),
                                    QStringLiteral("2026-12-04"),
                                    QStringLiteral("11:30"),
                                    0,
                                    QVariantList{tagId},
                                    true);
    QVERIFY(id > 0);
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);

    // Delete via Command pattern
    QVERIFY(ctrl.deleteEntry(id));
    QCOMPARE(ctrl.entryModel()->rowCount(), 0);
    QVERIFY(ctrl.canUndo());

    // Undo deletion restores entry WITH its tags and favorite flag
    QVERIFY(ctrl.undo());
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    const QVariantMap restored = ctrl.entryModel()->getById(id);
    QCOMPARE(restored.value(QStringLiteral("title")).toString(), QStringLiteral("Важная запись"));
    QCOMPARE(restored.value(QStringLiteral("isFavorite")).toBool(), true);
    QCOMPARE(restored.value(QStringLiteral("tagIds")).toList().size(), 1);

    // Redo deletion removes it again
    QVERIFY(ctrl.canRedo());
    QVERIFY(ctrl.redo());
    QCOMPARE(ctrl.entryModel()->rowCount(), 0);
}

void DiaryTests::testCalendarTableModel()
{
    CalendarModel cal;
    cal.setMonth(2026, 12);
    QCOMPARE(cal.rowCount(), 6);
    QCOMPARE(cal.columnCount(), 7);

    Entry e1(1, 1, QStringLiteral("A"), QStringLiteral("Text"), QDateTime(QDate(2026, 12, 4), QTime(9, 0)));
    Entry e2(2, 1, QStringLiteral("B"), QStringLiteral("Text"), QDateTime(QDate(2026, 12, 4), QTime(18, 0)));
    Entry e3(3, 1, QStringLiteral("C"), QStringLiteral("Text"), QDateTime(QDate(2026, 12, 10), QTime(14, 0)));
    cal.updateEntries({e1, e2, e3});

    QCOMPARE(cal.monthEntryCount(), 3);
    QCOMPARE(cal.activeDaysInMonth(), 2);

    // Locate 2026-12-04 in the 6x7 table
    bool foundDec4 = false;
    for (int r = 0; r < cal.rowCount(); ++r) {
        for (int c = 0; c < cal.columnCount(); ++c) {
            const QModelIndex idx = cal.index(r, c);
            if (cal.data(idx, CalendarModel::DateIsoRole).toString() == QStringLiteral("2026-12-04")) {
                QCOMPARE(cal.data(idx, CalendarModel::EntryCountRole).toInt(), 2);
                QCOMPARE(cal.data(idx, CalendarModel::ActivityLevelRole).toInt(), 2);
                foundDec4 = true;
            }
        }
    }
    QVERIFY(foundDec4);
}

void DiaryTests::testExportAndImportRoundTrip()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString db1Path = tempDir.filePath(QStringLiteral("io1.sqlite"));
    const QString db2Path = tempDir.filePath(QStringLiteral("io2.sqlite"));
    const QString jsonPath = tempDir.filePath(QStringLiteral("backup.json"));
    const QString mdPath = tempDir.filePath(QStringLiteral("diary.md"));

    {
        DiaryController ctrl;
        QVERIFY(ctrl.initialize(db1Path));
        QVERIFY(ctrl.createEntry(QStringLiteral("Запись 1"), QStringLiteral("Текст 1"),
                                 QStringLiteral("2026-12-10"), QStringLiteral("10:00"), 0, {}, false) > 0);
        QVERIFY(ctrl.createEntry(QStringLiteral("Запись 2"), QStringLiteral("Текст 2"),
                                 QStringLiteral("2026-12-11"), QStringLiteral("11:00"), 0, {}, true) > 0);

        QVERIFY(ctrl.exportDiaryToJson(jsonPath));
        QVERIFY(QFile::exists(jsonPath));
        QVERIFY(ctrl.exportDiaryToMarkdown(mdPath));
        QVERIFY(QFile::exists(mdPath));
    }

    // Import into a clean local diary DB
    {
        DiaryController target;
        QVERIFY(target.initialize(db2Path));
        QCOMPARE(target.totalEntryCount(), 0);

        QVERIFY(target.importDiaryFromJson(jsonPath, true));
        QCOMPARE(target.totalEntryCount(), 2);

        // Re-importing with skipDuplicates=true should not duplicate entries
        QVERIFY(target.importDiaryFromJson(jsonPath, true));
        QCOMPARE(target.totalEntryCount(), 2);
    }
}

void DiaryTests::testScribbleSettingsAndRecentEntries()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("scribble_v4.sqlite"));

    {
        DiaryController ctrl;
        QVERIFY(ctrl.initialize(dbPath));
        for (int i = 1; i <= 5; ++i) {
            QVERIFY(ctrl.createEntry(QStringLiteral("Заметка %1").arg(i),
                                     QStringLiteral("Текст %1").arg(i),
                                     QStringLiteral("2026-12-0%1").arg(i),
                                     QStringLiteral("12:00"), 0, {}, false) > 0);
        }

        // Recent entries capped at 3
        QCOMPARE(ctrl.recentEntriesModel()->rowCount(), 3);
        // 5 Scribble moods seeded and exposed in monthMoodStatistics
        QCOMPARE(ctrl.moodTagsModel()->rowCount(), 5);
        QCOMPARE(ctrl.monthMoodStatistics().size(), 5);

        // Persist Scribble v4 settings
        ctrl.setCompanionEnabled(false);
        ctrl.setCompanionName(QStringLiteral("Барсик"));
        ctrl.setReminderEnabled(true);
        ctrl.setReminderTime(QStringLiteral("21:30"));
        ctrl.setShortcutNewNote(QStringLiteral("Ctrl+N"));
    }

    // Restart and verify persistence + resetShortcutsToDefault
    {
        DiaryController restarted;
        QVERIFY(restarted.initialize(dbPath));
        QCOMPARE(restarted.companionEnabled(), false);
        QCOMPARE(restarted.companionName(), QStringLiteral("Барсик"));
        QCOMPARE(restarted.reminderEnabled(), true);
        QCOMPARE(restarted.reminderTime(), QStringLiteral("21:30"));
        QCOMPARE(restarted.shortcutNewNote(), QStringLiteral("Ctrl+N"));

        restarted.resetShortcutsToDefault();
        QCOMPARE(restarted.shortcutNewNote(), QStringLiteral("Alt+D"));
        QCOMPARE(restarted.shortcutSave(), QStringLiteral("Ctrl+S"));
    }
}

void DiaryTests::testFormattingStrategies()
{
    FormattingManager fm;

    // Bold wrap & toggle unwrap
    QVERIFY(fm.setStrategyById(QStringLiteral("bold")));
    FormatContext ctx;
    ctx.fullText = QStringLiteral("Привет мир");
    ctx.selectionStart = 7;
    ctx.selectionEnd = 10;
    FormatResult r = fm.format(ctx);
    QCOMPARE(r.insertion, QStringLiteral("**мир**"));

    ctx.fullText = QStringLiteral("Привет **мир**");
    ctx.selectionStart = 7;
    ctx.selectionEnd = 14;
    r = fm.format(ctx);
    QCOMPARE(r.insertion, QStringLiteral("мир"));

    // Image strategy converts file:// URL to local path with basename as alt
    QVERIFY(fm.setStrategyById(QStringLiteral("image")));
    FormatContext imgCtx;
    imgCtx.fullText = QStringLiteral("Фото дня:");
    imgCtx.cursorPosition = imgCtx.fullText.size();
    imgCtx.extraArg = QStringLiteral("file:///home/user/sunset_park.png");
    r = fm.format(imgCtx);
    QCOMPARE(r.insertion, QStringLiteral("\n![sunset_park](/home/user/sunset_park.png)"));
}

void DiaryTests::testSqliteFts5AndIndexedSearch()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());
    const QString dbPath = tempDir.filePath(QStringLiteral("fts5_search.sqlite"));

    DiaryController ctrl;
    QVERIFY(ctrl.initialize(dbPath));

    const int moodGreatId = ctrl.moodTagsModel()->data(ctrl.moodTagsModel()->index(0, 0), TagListModel::IdRole).toInt();
    const int tagArchId = ctrl.createTag(QStringLiteral("архитектура"), false, QStringLiteral("#C67B52"), QString());
    const int tagCoffeeId = ctrl.createTag(QStringLiteral("кофе"), false, QStringLiteral("#7BA889"), QString());
    const int tagStudyId = ctrl.createTag(QStringLiteral("проект"), false, QStringLiteral("#7B96A8"), QString());
    QVERIFY(tagArchId > 0);
    QVERIFY(tagCoffeeId > 0);
    QVERIFY(tagStudyId > 0);

    const int e1 = ctrl.createEntry(QStringLiteral("Архитектура Qt 6"),
                                    QStringLiteral("Разбор индексов SQLite и полнотекстового поиска FTS5"),
                                    QStringLiteral("2026-12-10"), QStringLiteral("10:00"),
                                    moodGreatId, {tagArchId}, false);
    const int e2 = ctrl.createEntry(QStringLiteral("Утренний фильтр-кофе"),
                                    QStringLiteral("Спокойный план на неделю"),
                                    QStringLiteral("2026-12-15"), QStringLiteral("09:00"),
                                    0, {tagCoffeeId, tagStudyId}, false);
    QVERIFY(e1 > 0 && e2 > 0);

    // 1. Cyrillic case-insensitive FTS5 prefix search via SQLite
    ctrl.setSearchQuery(QStringLiteral("полнотекст"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e1);

    // 1b. Plain query without '#' also matches tag names (even if absent from title/body)
    ctrl.setSearchQuery(QStringLiteral("проект"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e2);

    ctrl.setSearchQuery(QStringLiteral("Проек"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e2);

    // 2. #tag search via SQLite
    ctrl.setSearchQuery(QStringLiteral("#кофе"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e2);

    // 3. Combined #tag + text (FTS5 + covering index)
    ctrl.setSearchQuery(QStringLiteral("#архитектура fts5"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e1);

    ctrl.setSearchQuery(QStringLiteral("#архитектура фильтр"));
    QCOMPARE(ctrl.entryModel()->rowCount(), 0);

    // 4. Date range + mood filter via idx_entries_user_mood_date
    ctrl.clearFilters();
    ctrl.setDateFromFilter(QStringLiteral("2026-12-09"));
    ctrl.setDateToFilter(QStringLiteral("2026-12-12"));
    ctrl.setSelectedMoodFilterId(moodGreatId);
    QCOMPARE(ctrl.entryModel()->rowCount(), 1);
    QCOMPARE(ctrl.entryModel()->getAt(0).value(QStringLiteral("entryId")).toInt(), e1);
}

QTEST_MAIN(DiaryTests)
#include "tst_diary.moc"
