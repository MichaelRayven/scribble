#pragma once

#include "domain/Tag.h"

#include <QAbstractListModel>
#include <QList>

namespace diary {

class TagListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)

public:
    enum Roles {
        IdRole = Qt::UserRole + 1,
        NameRole,
        TypeRole,
        IsMoodRole,
        ColorRole,
        EmojiRole,
        UsageCountRole
    };

    explicit TagListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setTags(const QList<Tag> &tags);
    const QList<Tag> &tags() const { return m_tags; }

signals:
    void countChanged();

private:
    QList<Tag> m_tags;
};

} // namespace diary
