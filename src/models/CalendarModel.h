#pragma once

#include "domain/Entry.h"

#include <QAbstractTableModel>
#include <QDate>
#include <QList>
#include <QString>
#include <array>

namespace diary {

struct CalendarCell {
    QDate date;
    bool inCurrentMonth = false;
    bool isToday = false;
    int entryCount = 0;
    int activityLevel = 0; // 0 = none, 1 = 1 entry, 2 = 2 entries, 3 = 3 entries, 4 = 4+ entries
    QString moodColor;
    QString moodEmoji;
    QString firstTitle;
};

class CalendarModel : public QAbstractTableModel {
    Q_OBJECT
    Q_PROPERTY(int year READ year NOTIFY monthChanged)
    Q_PROPERTY(int month READ month NOTIFY monthChanged)
    Q_PROPERTY(QString monthTitle READ monthTitle NOTIFY monthChanged)
    Q_PROPERTY(QString selectedDateIso READ selectedDateIso WRITE setSelectedDateIso NOTIFY selectedDateChanged)
    Q_PROPERTY(int monthEntryCount READ monthEntryCount NOTIFY dataUpdated)
    Q_PROPERTY(int activeDaysInMonth READ activeDaysInMonth NOTIFY dataUpdated)

public:
    enum Roles {
        DayNumberRole = Qt::UserRole + 1,
        DateIsoRole,
        InCurrentMonthRole,
        IsTodayRole,
        IsSelectedRole,
        EntryCountRole,
        ActivityLevelRole,
        MoodColorRole,
        MoodEmojiRole,
        FirstTitleRole
    };

    static constexpr int kRows = 6;
    static constexpr int kCols = 7;

    explicit CalendarModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    int year() const { return m_year; }
    int month() const { return m_month; }
    QString monthTitle() const;

    QString selectedDateIso() const;
    void setSelectedDateIso(const QString &dateIso);
    QDate selectedDate() const { return m_selectedDate; }

    int monthEntryCount() const { return m_monthEntryCount; }
    int activeDaysInMonth() const { return m_activeDaysInMonth; }

    void setMonth(int year, int month);
    void previousMonth();
    void nextMonth();
    void goToToday();
    void updateEntries(const QList<Entry> &entries);

signals:
    void monthChanged();
    void selectedDateChanged();
    void dataUpdated();

private:
    void rebuildGrid();

    int m_year = QDate::currentDate().year();
    int m_month = QDate::currentDate().month();
    QDate m_selectedDate = QDate::currentDate();
    QList<Entry> m_allEntries;
    std::array<CalendarCell, kRows * kCols> m_cells;
    int m_monthEntryCount = 0;
    int m_activeDaysInMonth = 0;
};

} // namespace diary
