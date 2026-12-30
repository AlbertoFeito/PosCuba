#pragma once

#include <QAbstractListModel>
#include <QVector>

#include "core/Market.h"

// Botones del menu (productos con "en el menu").
class MenuModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        ProductIdRole = Qt::UserRole + 1,
        NameRole,
        PriceTextRole,
        PreparedRole,
        PortionsTextRole,
        SoldOutRole,
        LowRole,
        CategoryIdRole,
        CategoryNameRole,
        ColorIndexRole,
        StockTextRole,
    };

    explicit MenuModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Con las mismas filas solo avisa dataChanged (la vista no pierde el desplazamiento).
    void setItems(const QVector<MenuItem> &items);
    int count() const { return m_items.size(); }

signals:
    void countChanged();

private:
    QVector<MenuItem> m_items;
};
