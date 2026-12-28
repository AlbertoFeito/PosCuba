#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Purchase.h"

class SupplierRepository
{
public:
    explicit SupplierRepository(QSqlDatabase db);

    // search: nombre o telefono. onlyOwed: les debemos.
    QVector<Supplier> list(const QString &search, bool includeInactive, bool onlyOwed);
    bool get(int id, Supplier *out);
    bool nameExists(const QString &name, int exceptId);
    int insert(const Supplier &s);    // id o -1
    bool update(const Supplier &s);
    bool setActive(int id, bool active);
    qint64 balance(int supplierId);

    bool insertEntry(int supplierId, const QString &kind, qint64 amountCents, int purchaseId, int cashMovementId,
                     const QString &method, const QString &note, int userId);
    QVector<SupplierEntry> entries(int supplierId);   // con saldo acumulado, mas reciente primero
    bool getEntry(int id, SupplierEntry *out);        // sin saldo acumulado
    bool removeEntry(int id);

    // Cuentas por pagar: suma de saldos positivos y cantidad de proveedores a los que debemos.
    qint64 payables(int *creditors);

    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase m_db;
    QString m_lastError;
};
