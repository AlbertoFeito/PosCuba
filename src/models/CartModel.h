#pragma once

#include <QAbstractListModel>
#include <QVector>

#include "core/Sale.h"

class CartModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        ProductIdRole = Qt::UserRole + 1,
        CodeRole,
        NameRole,
        UnitRole,
        QtyTextRole,
        PriceTextRole,
        TotalTextRole,
        StockShortRole,
        PreparedRole,
        AreaRole,
        AtMaxRole,
    };

    explicit CartModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_lines.size(); }
    const QVector<CartLine> &lines() const { return m_lines; }

    // Suma a la linea existente del mismo producto y precio, o agrega una nueva (las de Mercado
    // van antes que las de Cafeteria). Devuelve la fila.
    int add(const CartLine &line);
    bool setQty(int row, qint64 qtyMilli);
    qint64 qtyAt(int row) const;
    // Cantidad del producto en todas sus lineas, sin contar exceptRow.
    qint64 productQty(int productId, int exceptRow = -1) const;
    // Lo que queda hoy de un producto (cambio fuera de la venta).
    void setStock(int productId, qint64 stockMilli);
    bool remove(int row);
    // Quita las unidades que entraron como envase. true si habia alguna.
    bool removeContainers();
    void clear();

signals:
    void countChanged();
    void contentChanged();

private:
    void refreshRows();   // el tope depende de todas las lineas del mismo producto

    QVector<CartLine> m_lines;
};
