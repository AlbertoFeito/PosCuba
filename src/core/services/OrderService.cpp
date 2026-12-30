#include "OrderService.h"

#include <QCoreApplication>

#include "core/Area.h"
#include "data/Transaction.h"
#include "data/repositories/UserRepository.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("OrderService", s); }
void setErr(QString *error, const QString &msg) { if (error) *error = msg; }
} // namespace

OrderService::OrderService(QSqlDatabase db)
    : m_db(db)
    , m_orders(db)
{
}

bool OrderService::deliver(int orderId, int userId, QString *error)
{
    if (userId <= 0) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    if (!UserRepository::canUse(m_db, userId, Area::cafe())) {
        setErr(error, tr("Tu usuario atiende solo el Mercado."));
        return false;
    }
    if (!m_orders.setDelivered(orderId, userId)) {
        setErr(error, tr("El pedido ya no está pendiente."));
        return false;
    }
    return true;
}

bool OrderService::undeliver(int orderId, int userId, QString *error)
{
    if (userId <= 0) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    if (!UserRepository::canUse(m_db, userId, Area::cafe())) {
        setErr(error, tr("Tu usuario atiende solo el Mercado."));
        return false;
    }
    Transaction tx(m_db);
    Order o;
    if (!tx.isActive() || !m_orders.get(orderId, &o) || o.status != OrderStatus::delivered()) {
        setErr(error, tr("El pedido no está entregado."));
        return false;
    }
    if (!m_orders.hasPreparedLeft(o.saleId)) {
        setErr(error, tr("Ese pedido ya se devolvió: no puede volver a pendiente."));
        return false;
    }
    if (!m_orders.setPending(orderId) || !tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    return true;
}
