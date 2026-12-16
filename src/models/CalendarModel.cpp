#include "CalendarModel.h"

#include <QHash>

namespace diary {

namespace {

QString russianMonthNominative(int month)
{
    static const char *names[] = {
        "", "Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
        "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь"
    };
    return (month >= 1 && month <= 12) ? QString::fromUtf8(names[month]) : QString();
}

} // namespace

CalendarModel::CalendarModel(QObject *parent)
    : QAbstractTableModel(parent)
{
    rebuildGrid();
}

int CalendarModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : kRows;
}

int CalendarModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : kCols;
}

QVariant CalendarModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= kRows
        || index.column() < 0 || index.column() >= kCols) {
        return {};
    }

    const CalendarCell &cell = m_cells[static_cast<std::size_t>(index.row() * kCols + index.column())];
    switch (role) {
    case DayNumberRole:
        return cell.date.day();
    case DateIsoRole:
        return cell.date.toString(QStringLiteral("yyyy-MM-dd"));
    case InCurrentMonthRole:
        return cell.inCurrentMonth;
    case IsTodayRole:
        return cell.isToday;
    case IsSelectedRole:
        return cell.date == m_selectedDate;
    case EntryCountRole:
        return cell.entryCount;
    case ActivityLevelRole:
        return cell.activityLevel;
    case MoodColorRole:
        return cell.moodColor;
    case MoodEmojiRole:
        return cell.moodEmoji;
    case FirstTitleRole:
        return cell.firstTitle;
    default:
        return {};
    }
}

QHash<int, QByteArray> CalendarModel::roleNames() const
{
    return {
        {DayNumberRole, "dayNumber"},
        {DateIsoRole, "dateIso"},
        {InCurrentMonthRole, "inCurrentMonth"},
        {IsTodayRole, "isToday"},
        {IsSelectedRole, "isSelected"},
        {EntryCountRole, "entryCount"},
        {ActivityLevelRole, "activityLevel"},
        {MoodColorRole, "moodColor"},
        {MoodEmojiRole, "moodEmoji"},
        {FirstTitleRole, "firstTitle"}
    };
}

QString CalendarModel::monthTitle() const
{
    return QStringLiteral("%1 %2").arg(russianMonthNominative(m_month)).arg(m_year);
}

QString CalendarModel::selectedDateIso() const
{
    return m_selectedDate.toString(QStringLiteral("yyyy-MM-dd"));
}

void CalendarModel::setSelectedDateIso(const QString &dateIso)
{
    const QDate parsed = QDate::fromString(dateIso, QStringLiteral("yyyy-MM-dd"));
    if (!parsed.isValid() || parsed == m_selectedDate) {
        return;
    }
    m_selectedDate = parsed;
    if (m_selectedDate.year() != m_year || m_selectedDate.month() != m_month) {
        m_year = m_selectedDate.year();
        m_month = m_selectedDate.month();
        rebuildGrid();
        emit monthChanged();
    } else {
        emit dataChanged(index(0, 0), index(kRows - 1, kCols - 1), {IsSelectedRole});
    }
    emit selectedDateChanged();
}

void CalendarModel::setMonth(int year, int month)
{
    if (month < 1 || month > 12 || year < 1970 || year > 2100) {
        return;
    }
    if (m_year == year && m_month == month) {
        return;
    }
    m_year = year;
    m_month = month;
    rebuildGrid();
    emit monthChanged();
}

void CalendarModel::previousMonth()
{
    const QDate prev = QDate(m_year, m_month, 1).addMonths(-1);
    setMonth(prev.year(), prev.month());
}

void CalendarModel::nextMonth()
{
    const QDate next = QDate(m_year, m_month, 1).addMonths(1);
    setMonth(next.year(), next.month());
}

void CalendarModel::goToToday()
{
    const QDate today = QDate::currentDate();
    const bool monthDiff = (m_year != today.year() || m_month != today.month());
    m_year = today.year();
    m_month = today.month();
    m_selectedDate = today;
    rebuildGrid();
    if (monthDiff) {
        emit monthChanged();
    }
    emit selectedDateChanged();
}

void CalendarModel::updateEntries(const QList<Entry> &entries)
{
    m_allEntries = entries;
    rebuildGrid();
}

void CalendarModel::rebuildGrid()
{
    beginResetModel();

    struct DayBucket {
        int count = 0;
        QString moodColor;
        QString moodEmoji;
        QString firstTitle;
    };

    QHash<QDate, DayBucket> byDate;
    for (const Entry &e : m_allEntries) {
        const QDate d = e.dateTime().date();
        auto &bucket = byDate[d];
        bucket.count += 1;
        if (bucket.firstTitle.isEmpty()) {
            bucket.firstTitle = e.title();
        }
        if (bucket.moodColor.isEmpty() && e.moodTag().id() > 0) {
            bucket.moodColor = e.moodTag().color();
            bucket.moodEmoji = e.moodTag().emoji();
        }
    }

    const QDate firstOfMonth(m_year, m_month, 1);
    // Qt dayOfWeek: 1 = Monday .. 7 = Sunday
    const int leadingDays = firstOfMonth.dayOfWeek() - 1;
    const QDate startDate = firstOfMonth.addDays(-leadingDays);
    const QDate today = QDate::currentDate();

    m_monthEntryCount = 0;
    m_activeDaysInMonth = 0;

    for (int i = 0; i < kRows * kCols; ++i) {
        const QDate d = startDate.addDays(i);
        CalendarCell cell;
        cell.date = d;
        cell.inCurrentMonth = (d.month() == m_month && d.year() == m_year);
        cell.isToday = (d == today);

        if (byDate.contains(d)) {
            const auto &b = byDate.value(d);
            cell.entryCount = b.count;
            cell.activityLevel = qMin(4, b.count);
            cell.moodColor = b.moodColor;
            cell.moodEmoji = b.moodEmoji;
            cell.firstTitle = b.firstTitle;

            if (cell.inCurrentMonth) {
                m_monthEntryCount += b.count;
                m_activeDaysInMonth += 1;
            }
        }
        m_cells[static_cast<std::size_t>(i)] = cell;
    }

    endResetModel();
    emit dataUpdated();
}

} // namespace diary
