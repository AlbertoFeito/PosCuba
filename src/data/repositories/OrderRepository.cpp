#include "OrderRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *kSelect =
    "SELECT o.id, o.sale_id, s.number, o.number, o.order_day, o.service, o.status, o.note, o.created_at, "
    "o.delivered_at, CAST((julianday('now','localtime') - julianday(o.created_at)) * 1440 AS INTEGER) "
    "FROM orders o JOIN sales s ON s.id = o.sale_id ";

Order readRow(const QSqlQuery &q)
{
    Order o;
    o.id = q.value(0).toInt();
    o.saleId = q.value(1).toInt();
    o.saleNumber = q.value(2).toInt();
    o.number = q.value(3).toInt();
    o.day = q.value(4).toString();
    o.service = q.value(5).toString();
    o.status = q.value(6).toString();
    o.note = q.value(7).toString();
    o.createdAt = q.value(8).toString();
    o.deliveredAt = q.value(9).toString();
    o.minutes = qMax(0, q.value(10).toInt());
    return o;
}
} // namespace

OrderRepository::OrderRepository(QSqlDatabase db)
    : m_db(db)
{
}

bool OrderRepository::create(int saleId, const QString &service, const QString &note, int *orderId, int *number)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO orders (sale_id, order_day, number, service, note, created_at) "
        "SELECT s.id, substr(s.created_at, 1, 10), "
        "(SELECT COALESCE(MAX(number), 0) + 1 FROM orders WHERE order_day = substr(s.created_at, 1, 10)), "
        ":service, :note, s.created_at FROM sales s WHERE s.id = :sale"));
    q.bindValue(QStringLiteral(":service"), service);
    q.bindValue(QStringLiteral(":note"), note.isEmpty() ? QVariant() : QVariant(note));
    q.bindValue(QStringLiteral(":sale"), saleId);
    if (!q.exec() || q.numRowsAffected() != 1) {
        m_lastError = q.lastError().text();
        return false;
    }
    const int id = q.lastInsertId().toInt();
    Order o;
    if (!get(id, &o))
        return false;
    if (orderId)
        *orderId = id;
    if (number)
        *number = o.number;
    return true;
}

void OrderRepository::loadLines(Order &o)
{
    // Un pedido pendiente no incluye lo ya devuelto; uno entregado muestra lo que salio.
    const QString returned = o.status == OrderStatus::pending()
        ? QStringLiteral(" - (SELECT COALESCE(SUM(r.qty_milli), 0) FROM refund_items r WHERE r.sale_item_id = i.id)")
        : QString();
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT i.product_name, SUM(i.qty_milli%1) FROM sale_items i "
                             "WHERE i.sale_id = :s AND i.prepared = 1 GROUP BY i.product_id ORDER BY MIN(i.id)")
                  .arg(returned));
    q.bindValue(QStringLiteral(":s"), o.saleId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return;
    }
    while (q.next()) {
        OrderLine l;
        l.name = q.value(0).toString();
        l.qtyMilli = q.value(1).toLongLong();
        if (l.qtyMilli > 0)
            o.lines.append(l);
    }
}

bool OrderRepository::get(int orderId, Order *out)
{
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect) + QStringLiteral("WHERE o.id = :id"));
    q.bindValue(QStringLiteral(":id"), orderId);
    if (!q.exec() || !q.next()) {
        m_lastError = q.lastError().text();
        return false;
    }
    Order o = readRow(q);
    loadLines(o);
    if (out)
        *out = o;
    return true;
}

QVector<Order> OrderRepository::list(const QString &tail, int limit)
{
    QVector<Order> out;
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect) + tail);
    if (limit > 0)
        q.bindValue(QStringLiteral(":limit"), limit);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(readRow(q));
    for (Order &o : out)
        loadLines(o);
    return out;
}

QVector<Order> OrderRepository::pending()
{
    return list(QStringLiteral("WHERE o.status = 'pending' ORDER BY o.created_at, o.id"), 0);
}

QVector<Order> OrderRepository::deliveredToday(int limit)
{
    return list(QStringLiteral("WHERE o.status = 'delivered' AND date(o.delivered_at) = date('now','localtime') "
                               "ORDER BY o.delivered_at DESC, o.id DESC LIMIT :limit"),
                limit);
}

bool OrderRepository::setDelivered(int orderId, int userId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE orders SET status = 'delivered', delivered_at = datetime('now','localtime'), "
                             "delivered_by = :u WHERE id = :id AND status = 'pending'"));
    q.bindValue(QStringLiteral(":u"), userId);
    q.bindValue(QStringLiteral(":id"), orderId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool OrderRepository::setPending(int orderId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE orders SET status = 'pending', delivered_at = NULL, delivered_by = NULL "
                             "WHERE id = :id AND status = 'delivered'"));
    q.bindValue(QStringLiteral(":id"), orderId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool OrderRepository::setCancelled(int orderId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE orders SET status = 'cancelled' WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), orderId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

QString OrderRepository::statusForSale(int saleId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT status FROM orders WHERE sale_id = :s"));
    q.bindValue(QStringLiteral(":s"), saleId);
    if (q.exec() && q.next())
        return q.value(0).toString();
    return QString();
}

bool OrderRepository::cancelPendingForSale(int saleId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE orders SET status = 'cancelled' WHERE sale_id = :s AND status = 'pending'"));
    q.bindValue(QStringLiteral(":s"), saleId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool OrderRepository::hasPreparedLeft(int saleId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT 1 FROM sale_items i WHERE i.sale_id = :s AND i.prepared = 1 AND i.qty_milli > "
        "(SELECT COALESCE(SUM(r.qty_milli), 0) FROM refund_items r WHERE r.sale_item_id = i.id) LIMIT 1"));
    q.bindValue(QStringLiteral(":s"), saleId);
    return q.exec() && q.next();
}
