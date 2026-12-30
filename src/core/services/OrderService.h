#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Market.h"
#include "data/repositories/OrderRepository.h"

// Pedidos: pendientes -> entregados (se puede deshacer). Lo anula la devolucion.
class OrderService
{
public:
    explicit OrderService(QSqlDatabase db);

    bool deliver(int orderId, int userId, QString *error);
    bool undeliver(int orderId, int userId, QString *error);

    OrderRepository &orders() { return m_orders; }

private:
    QSqlDatabase m_db;
    OrderRepository m_orders;
};
