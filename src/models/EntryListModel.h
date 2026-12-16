#pragma once

#include "domain/Entry.h"

#include <QAbstractListModel>
#include <QList>
#include <QVariantMap>

namespace diary {

class EntryListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        TitleRole,
        ContentRole,
        PreviewRole,
        DateIsoRole,
        TimeStrRole,
        DateFormattedRole,
        DateFullRole,
        MonthKeyRole,
        MoodIdRole,
        MoodNameRole,
        MoodColorRole,
        MoodEmojiRole,
        TagsRole,
        TagIdsRole,
        WordCountRole,
        CharCountRole,
        UpdatedAtFormattedRole,
        IsFavoriteRole
    };

    explicit EntryListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setEntries(const QList<Entry> &entries);
    const QList<Entry> &entries() const { return m_entries; }

    Q_INVOKABLE QVariantMap getById(int entryId) const;
    Q_INVOKABLE QVariantMap getAt(int row) const;
    Q_INVOKABLE int indexOfId(int entryId) const;

signals:
    void countChanged();

private:
    static QVariantMap entryToMap(const Entry &e);
    static QString formatDateShort(const QDateTime &dt);
    static QString formatDateFull(const QDateTime &dt);

    QList<Entry> m_entries;
};

} // namespace diary
