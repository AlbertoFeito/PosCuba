#include "CartModel.h"

#include "core/Area.h"
#include "core/Money.h"
#include "core/SaleCalculator.h"

CartModel::CartModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int CartModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_lines.size();
}

QVariant CartModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_lines.size())
        return QVariant();
    const CartLine &l = m_lines.at(index.row());
    switch (role) {
    case ProductIdRole: return l.productId;
    case CodeRole: return l.code;
    case Qt::DisplayRole:
    case NameRole: return l.name;
    case UnitRole: return l.unit;
    case QtyTextRole: return Money::formatMilli(l.qtyMilli);
    case PriceTextRole: return Money::formatCents(l.priceCents);
    case TotalTextRole: return Money::formatCents(SaleCalculator::lineTotal(l));
    case StockShortRole: return productQty(l.productId) > l.stockMilli;
    case AtMaxRole: return productQty(l.productId) + 1000 > l.stockMilli;   // no cabe otra unidad
    case AreaRole: return l.area;
    case PreparedRole: return l.prepared;
    default: return QVariant();
    }
}

QHash<int, QByteArray> CartModel::roleNames() const
{
    return {
        {ProductIdRole, "productId"},
        {CodeRole, "code"},
        {NameRole, "name"},
        {UnitRole, "unit"},
        {QtyTextRole, "qtyText"},
        {PriceTextRole, "priceText"},
        {TotalTextRole, "totalText"},
        {StockShortRole, "stockShort"},
        {PreparedRole, "prepared"},
        {AreaRole, "area"},
        {AtMaxRole, "atMax"},
    };
}

int CartModel::add(const CartLine &line)
{
    for (int i = 0; i < m_lines.size(); ++i) {
        CartLine &l = m_lines[i];
        if (l.productId == line.productId && l.priceCents == line.priceCents) {
            l.qtyMilli = qMin(l.qtyMilli + line.qtyMilli, SaleCalculator::MaxQtyMilli);
            l.containerMilli = qMin(l.containerMilli + line.containerMilli, l.qtyMilli);
            l.stockMilli = line.stockMilli;
            refreshRows();
            emit contentChanged();
            return i;
        }
    }
    int row = m_lines.size();
    if (line.area != Area::cafe()) {
        for (int i = 0; i < m_lines.size(); ++i) {
            if (m_lines.at(i).area == Area::cafe()) {
                row = i;
                break;
            }
        }
    }
    beginInsertRows(QModelIndex(), row, row);
    m_lines.insert(row, line);
    endInsertRows();
    refreshRows();
    emit countChanged();
    emit contentChanged();
    return row;
}

bool CartModel::setQty(int row, qint64 qtyMilli)
{
    if (row < 0 || row >= m_lines.size() || qtyMilli <= 0 || qtyMilli > SaleCalculator::MaxQtyMilli)
        return false;
    CartLine &l = m_lines[row];
    // Una linea que es toda envase lo sigue siendo al cambiar la cantidad; si tambien tiene
    // unidades vendidas a mano, al bajar se descuenta primero el envase.
    if (l.containerMilli == l.qtyMilli)
        l.containerMilli = qtyMilli;
    else
        l.containerMilli = qMax<qint64>(0, l.containerMilli - qMax<qint64>(0, l.qtyMilli - qtyMilli));
    l.qtyMilli = qtyMilli;
    refreshRows();
    emit contentChanged();
    return true;
}

qint64 CartModel::qtyAt(int row) const
{
    return (row >= 0 && row < m_lines.size()) ? m_lines.at(row).qtyMilli : 0;
}

qint64 CartModel::productQty(int productId, int exceptRow) const
{
    qint64 total = 0;
    for (int i = 0; i < m_lines.size(); ++i) {
        if (i != exceptRow && m_lines.at(i).productId == productId)
            total += m_lines.at(i).qtyMilli;
    }
    return total;
}

void CartModel::setStock(int productId, qint64 stockMilli)
{
    bool changed = false;
    for (CartLine &l : m_lines) {
        if (l.productId == productId && l.stockMilli != stockMilli) {
            l.stockMilli = stockMilli;
            changed = true;
        }
    }
    if (changed)
        refreshRows();
}

void CartModel::refreshRows()
{
    if (!m_lines.isEmpty())
        emit dataChanged(index(0), index(m_lines.size() - 1));
}

bool CartModel::removeContainers()
{
    bool removed = false;
    for (int i = m_lines.size() - 1; i >= 0; --i) {
        const qint64 extra = m_lines.at(i).containerMilli;
        if (extra <= 0)
            continue;
        removed = true;
        m_lines[i].containerMilli = 0;
        if (extra >= m_lines.at(i).qtyMilli)
            remove(i);
        else
            setQty(i, m_lines.at(i).qtyMilli - extra);
    }
    return removed;
}

bool CartModel::remove(int row)
{
    if (row < 0 || row >= m_lines.size())
        return false;
    beginRemoveRows(QModelIndex(), row, row);
    m_lines.removeAt(row);
    endRemoveRows();
    refreshRows();
    emit countChanged();
    emit contentChanged();
    return true;
}

void CartModel::clear()
{
    if (m_lines.isEmpty())
        return;
    beginResetModel();
    m_lines.clear();
    endResetModel();
    emit countChanged();
    emit contentChanged();
}
