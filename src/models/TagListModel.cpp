#include "TagListModel.h"

namespace diary {

TagListModel::TagListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int TagListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_tags.size();
}

QVariant TagListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tags.size()) {
        return {};
    }
    const Tag &t = m_tags.at(index.row());
    switch (role) {
    case IdRole:
        return t.id();
    case NameRole:
        return t.name();
    case TypeRole:
        return t.typeString();
    case IsMoodRole:
        return t.isMood();
    case ColorRole:
        return t.color();
    case EmojiRole:
        return t.emoji();
    case UsageCountRole:
        return t.usageCount();
    default:
        return {};
    }
}

QHash<int, QByteArray> TagListModel::roleNames() const
{
    return {
        {IdRole, "tagId"},
        {NameRole, "tagName"},
        {TypeRole, "tagType"},
        {IsMoodRole, "isMood"},
        {ColorRole, "tagColor"},
        {EmojiRole, "tagEmoji"},
        {UsageCountRole, "usageCount"}
    };
}

void TagListModel::setTags(const QList<Tag> &tags)
{
    beginResetModel();
    m_tags = tags;
    endResetModel();
    emit countChanged();
}

} // namespace diary
