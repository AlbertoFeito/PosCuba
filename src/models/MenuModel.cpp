#include "MenuModel.h"

#include "core/Money.h"

MenuModel::MenuModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MenuModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant MenuModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return QVariant();
    const MenuItem &m = m_items.at(index.row());
    switch (role) {
    case ProductIdRole: return m.productId;
    case Qt::DisplayRole:
    case NameRole: return m.name;
    case PriceTextRole: return Money::formatCents(m.priceCents);
    case PreparedRole: return m.prepared;
    case PortionsTextRole:
        if (!m.prepared)
            return QString();
        return (m.stockMilli < 0 ? QStringLiteral("-") : QString()) + Money::formatMilli(qAbs(m.stockMilli));
    case StockTextRole:
        return (m.stockMilli < 0 ? QStringLiteral("-") : QString()) + Money::formatMilli(qAbs(m.stockMilli));
    case SoldOutRole: return m.stockMilli <= 0;
    case LowRole: return m.minStockMilli > 0 && m.stockMilli <= m.minStockMilli;
    case CategoryIdRole:
    case ColorIndexRole: return m.categoryId;
    case CategoryNameRole: return m.categoryName;
    default: return QVariant();
    }
}

QHash<int, QByteArray> MenuModel::roleNames() const
{
    return {
        {ProductIdRole, "productId"},
        {NameRole, "name"},
        {PriceTextRole, "priceText"},
        {PreparedRole, "prepared"},
        {PortionsTextRole, "portionsText"},
        {SoldOutRole, "soldOut"},
        {LowRole, "low"},
        {CategoryIdRole, "categoryId"},
        {CategoryNameRole, "categoryName"},
        {ColorIndexRole, "colorIndex"},
        {StockTextRole, "stockText"},
    };
}

void MenuModel::setItems(const QVector<MenuItem> &items)
{
    bool sameRows = items.size() == m_items.size();
    for (int i = 0; sameRows && i < items.size(); ++i)
        sameRows = items.at(i).productId == m_items.at(i).productId;
    if (sameRows) {
        m_items = items;
        if (!m_items.isEmpty())
            emit dataChanged(index(0), index(m_items.size() - 1));
        return;
    }
    const int old = m_items.size();
    beginResetModel();
    m_items = items;
    endResetModel();
    if (old != m_items.size())
        emit countChanged();
}
