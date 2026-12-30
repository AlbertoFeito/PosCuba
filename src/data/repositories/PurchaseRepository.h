#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Purchase.h"

class PurchaseRepository
{
public:
    explicit PurchaseRepository(QSqlDatabase db);

    int nextNumber();
    int insert(const Purchase &p, int userId);        // id o -1
    bool insertItem(int purchaseId, const PurchaseItem &item);
    bool get(int id, Purchase *out);
    QVector<PurchaseItem> items(int purchaseId);
    // search: numero, proveedor o factura. supplierId 0 = todos. Mas reciente primero.
    // area: solo las que tienen alguna linea de ella (los insumos son de Cafeteria); vacio = todas.
    QVector<Purchase> list(const QString &search, int supplierId, int limit, const QString &area = QString());
    bool markVoided(int id, int userId);
    // Entradas de un producto con costo (sin las compras anuladas), mas reciente primero.
    // Hay otra entrada con costo de este producto, posterior a la compra y no anulada.
    bool hasLaterCost(int productId, int purchaseId);
    QVector<PurchasePrice> priceHistory(int productId);

    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase m_db;
    QString m_lastError;
};
