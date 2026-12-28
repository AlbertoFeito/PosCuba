#pragma once

#include <QDate>
#include <QSqlDatabase>
#include <QString>

#include "core/Purchase.h"
#include "core/services/InventoryService.h"
#include "core/services/SupplierService.h"
#include "data/repositories/PurchaseRepository.h"

// Compras a proveedores: entran al stock y quedan en la cuenta del proveedor. No son gastos.
class PurchaseService
{
public:
    explicit PurchaseService(QSqlDatabase db);

    PurchaseRepository &purchases() { return m_purchases; }

    // Importe de una linea, redondeado como en las ventas. false si esta fuera de los limites.
    static bool lineTotal(qint64 qtyMilli, qint64 costCents, qint64 *out);

    // Registra compra, stock, costos, cargo y pago inicial en una sola transaccion.
    bool save(const PurchaseDraft &draft, int userId, Purchase *saved, QString *error,
              const QDate &today = QDate::currentDate());
    // Devuelve el stock y anula el cargo. Los pagos quedan como saldo a favor.
    bool voidPurchase(int id, int userId, QString *error);

private:
    QSqlDatabase m_db;
    PurchaseRepository m_purchases;
    InventoryService m_inventory;
    SupplierService m_suppliers;
};
