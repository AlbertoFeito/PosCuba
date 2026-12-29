#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Market.h"

// Pedidos de elaboracion. Las escrituras de una venta van dentro de su transaccion.
class OrderRepository
{
public:
    explicit OrderRepository(QSqlDatabase db);

    // Pedido de una venta: el numero sigue al ultimo del dia de la venta.
    bool create(int saleId, const QString &service, const QString &note, int *orderId, int *number);
    bool get(int orderId, Order *out);
    QVector<Order> pending();                   // en orden de llegada
    QVector<Order> deliveredToday(int limit);   // los mas recientes primero
    bool setDelivered(int orderId, int userId);
    bool setPending(int orderId);
    bool setCancelled(int orderId);
    QString statusForSale(int saleId);          // vacio si la venta no tiene pedido
    bool cancelPendingForSale(int saleId);
    // Lineas de elaboracion que aun no se devolvieron (por producto).
    bool hasPreparedLeft(int saleId);

    QString lastError() const { return m_lastError; }

private:
    QVector<Order> list(const QString &tail, int limit);
    void loadLines(Order &o);

    QSqlDatabase m_db;
    QString m_lastError;
};
