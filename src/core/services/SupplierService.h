#pragma once

#include <QSqlDatabase>
#include <QString>

#include "core/Purchase.h"
#include "core/services/CashService.h"
#include "data/repositories/CashRepository.h"
#include "data/repositories/SupplierRepository.h"

// Proveedores y su cuenta (lo que les debemos).
class SupplierService
{
public:
    explicit SupplierService(QSqlDatabase db);

    SupplierRepository &suppliers() { return m_suppliers; }

    static QString validate(const Supplier &s);
    // Crea o actualiza (id > 0). No toca el saldo.
    bool save(Supplier &s, QString *error);
    // No se desactiva un proveedor al que debemos dinero.
    bool setActive(int id, bool active, QString *error);

    // Pago a un proveedor, en una transaccion. method: SupplierPayMethod. Con till sale de la caja abierta.
    bool registerPayment(int supplierId, qint64 amount, const QString &method, const QString &note, int userId,
                         QString *error);
    // Igual, sin abrir transaccion (la compra con pago inicial la tiene abierta).
    bool applyPayment(int supplierId, qint64 amount, const QString &method, const QString &note, int purchaseId,
                      int userId, QString *error);
    // Un pago de caja solo se borra mientras su caja siga abierta (se borra tambien el retiro).
    bool removePayment(int entryId, QString *error);
    bool canRemove(const SupplierEntry &e);

private:
    QSqlDatabase m_db;
    SupplierRepository m_suppliers;
    CashRepository m_cashRepo;
    CashService m_cash;
};
