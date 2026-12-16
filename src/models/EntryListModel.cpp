#include "EntryListModel.h"

#include <QLocale>

namespace diary {

namespace {

QString russianMonthGenitive(int month)
{
    static const char *names[] = {
        "", "января", "февраля", "марта", "апреля", "мая", "июня",
        "июля", "августа", "сентября", "октября", "ноября", "декабря"
    };
    return (month >= 1 && month <= 12) ? QString::fromUtf8(names[month]) : QString();
}

QString russianMonthShort(int month)
{
    static const char *names[] = {
        "", "янв", "фев", "мар", "апр", "май", "июн",
        "июл", "авг", "сен", "окт", "ноя", "дек"
    };
    return (month >= 1 && month <= 12) ? QString::fromUtf8(names[month]) : QString();
}

} // namespace

EntryListModel::EntryListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int EntryListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant EntryListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
        return {};
    }

    const Entry &e = m_entries.at(index.row());
    switch (role) {
    case IdRole:
        return e.id();
    case TitleRole:
        return e.title();
    case ContentRole:
        return e.content();
    case PreviewRole:
        return e.preview(150);
    case DateIsoRole:
        return e.dateTime().date().toString(QStringLiteral("yyyy-MM-dd"));
    case TimeStrRole:
        return e.dateTime().time().toString(QStringLiteral("HH:mm"));
    case DateFormattedRole:
        return formatDateShort(e.dateTime());
    case DateFullRole:
        return formatDateFull(e.dateTime());
    case MonthKeyRole:
        return e.monthKey();
    case MoodIdRole:
        return e.moodTagId();
    case MoodNameRole:
        return e.moodTag().name();
    case MoodColorRole:
        return e.moodTag().color();
    case MoodEmojiRole:
        return e.moodTag().emoji();
    case TagsRole: {
        QVariantList list;
        list.reserve(e.tags().size());
        for (const Tag &t : e.tags()) {
            list.append(QVariantMap{
                {QStringLiteral("id"), t.id()},
                {QStringLiteral("name"), t.name()},
                {QStringLiteral("color"), t.color()},
                {QStringLiteral("emoji"), t.emoji()}
            });
        }
        return list;
    }
    case TagIdsRole: {
        QVariantList list;
        for (const Tag &t : e.tags()) {
            list.append(t.id());
        }
        return list;
    }
    case WordCountRole:
        return e.wordCount();
    case CharCountRole:
        return e.content().size();
    case UpdatedAtFormattedRole:
        return formatDateFull(e.updatedAt());
    case IsFavoriteRole:
        return e.isFavorite();
    default:
        return {};
    }
}

QHash<int, QByteArray> EntryListModel::roleNames() const
{
    return {
        {IdRole, "entryId"},
        {TitleRole, "title"},
        {ContentRole, "content"},
        {PreviewRole, "preview"},
        {DateIsoRole, "dateIso"},
        {TimeStrRole, "timeStr"},
        {DateFormattedRole, "dateFormatted"},
        {DateFullRole, "dateFull"},
        {MonthKeyRole, "monthKey"},
        {MoodIdRole, "moodId"},
        {MoodNameRole, "moodName"},
        {MoodColorRole, "moodColor"},
        {MoodEmojiRole, "moodEmoji"},
        {TagsRole, "tags"},
        {TagIdsRole, "tagIds"},
        {WordCountRole, "wordCount"},
        {CharCountRole, "charCount"},
        {UpdatedAtFormattedRole, "updatedAtFormatted"},
        {IsFavoriteRole, "isFavorite"}
    };
}

void EntryListModel::setEntries(const QList<Entry> &entries)
{
    beginResetModel();
    m_entries = entries;
    endResetModel();
    emit countChanged();
}

QVariantMap EntryListModel::entryToMap(const Entry &e)
{
    QVariantList tags;
    QVariantList tagIds;
    for (const Tag &t : e.tags()) {
        tags.append(QVariantMap{
            {QStringLiteral("id"), t.id()},
            {QStringLiteral("name"), t.name()},
            {QStringLiteral("color"), t.color()},
            {QStringLiteral("emoji"), t.emoji()}
        });
        tagIds.append(t.id());
    }
    return {
        {QStringLiteral("entryId"), e.id()},
        {QStringLiteral("title"), e.title()},
        {QStringLiteral("content"), e.content()},
        {QStringLiteral("preview"), e.preview(150)},
        {QStringLiteral("dateIso"), e.dateTime().date().toString(QStringLiteral("yyyy-MM-dd"))},
        {QStringLiteral("timeStr"), e.dateTime().time().toString(QStringLiteral("HH:mm"))},
        {QStringLiteral("dateFormatted"), formatDateShort(e.dateTime())},
        {QStringLiteral("dateFull"), formatDateFull(e.dateTime())},
        {QStringLiteral("monthKey"), e.monthKey()},
        {QStringLiteral("moodId"), e.moodTagId()},
        {QStringLiteral("moodName"), e.moodTag().name()},
        {QStringLiteral("moodColor"), e.moodTag().color()},
        {QStringLiteral("moodEmoji"), e.moodTag().emoji()},
        {QStringLiteral("tags"), tags},
        {QStringLiteral("tagIds"), tagIds},
        {QStringLiteral("wordCount"), e.wordCount()},
        {QStringLiteral("charCount"), e.content().size()},
        {QStringLiteral("updatedAtFormatted"), formatDateFull(e.updatedAt())},
        {QStringLiteral("isFavorite"), e.isFavorite()}
    };
}

QString EntryListModel::formatDateShort(const QDateTime &dt)
{
    const QDate d = dt.date();
    return QStringLiteral("%1 %2 %3").arg(d.day()).arg(russianMonthShort(d.month())).arg(d.year());
}

QString EntryListModel::formatDateFull(const QDateTime &dt)
{
    const QDate d = dt.date();
    return QStringLiteral("%1 %2 %3, %4")
        .arg(d.day())
        .arg(russianMonthGenitive(d.month()))
        .arg(d.year())
        .arg(dt.time().toString(QStringLiteral("HH:mm")));
}

QVariantMap EntryListModel::getById(int entryId) const
{
    for (const Entry &e : m_entries) {
        if (e.id() == entryId) {
            return entryToMap(e);
        }
    }
    return {};
}

QVariantMap EntryListModel::getAt(int row) const
{
    if (row < 0 || row >= m_entries.size()) {
        return {};
    }
    return entryToMap(m_entries.at(row));
}

int EntryListModel::indexOfId(int entryId) const
{
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).id() == entryId) {
            return i;
        }
    }
    return -1;
}

} // namespace diary
