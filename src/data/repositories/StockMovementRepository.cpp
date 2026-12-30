#include "StockMovementRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

StockMovementRepository::StockMovementRepository(QSqlDatabase db)
    : m_db(db)
{
}

int StockMovementRepository::insert(const StockMovement &m)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO stock_movements (product_id, type, qty_milli, cost_cents, sale_id, purchase_id, user_id, "
        "note, stock_after_milli, detail, flow) VALUES (:p, :t, :q, :c, :s, :pu, :u, :n, :after, :d, :f)"));
    q.bindValue(QStringLiteral(":p"), m.productId);
    q.bindValue(QStringLiteral(":t"), m.type);
    q.bindValue(QStringLiteral(":q"), m.qtyMilli);
    q.bindValue(QStringLiteral(":c"), m.costCents >= 0 ? QVariant(m.costCents) : QVariant());
    q.bindValue(QStringLiteral(":s"), m.saleId > 0 ? QVariant(m.saleId) : QVariant());
    q.bindValue(QStringLiteral(":pu"), m.purchaseId > 0 ? QVariant(m.purchaseId) : QVariant());
    q.bindValue(QStringLiteral(":u"), m.userId);
    q.bindValue(QStringLiteral(":n"), m.note.isEmpty() ? QVariant() : QVariant(m.note));
    q.bindValue(QStringLiteral(":after"), m.stockAfterMilli);
    q.bindValue(QStringLiteral(":d"), m.detail.isEmpty() ? QVariant() : QVariant(m.detail));
    q.bindValue(QStringLiteral(":f"), m.flow.isEmpty() ? QVariant() : QVariant(m.flow));
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool StockMovementRepository::link(int first, int second)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE stock_movements SET moved_with = CASE id WHEN :a THEN :b ELSE :a2 END "
                             "WHERE id IN (:a3, :b2)"));
    q.bindValue(QStringLiteral(":a"), first);
    q.bindValue(QStringLiteral(":b"), second);
    q.bindValue(QStringLiteral(":a2"), first);
    q.bindValue(QStringLiteral(":a3"), first);
    q.bindValue(QStringLiteral(":b2"), second);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 2;
}

qint64 StockMovementRepository::largestEntry(int productId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT COALESCE(MAX(qty_milli), 0) FROM stock_movements WHERE product_id = :p AND type = 'purchase'"));
    q.bindValue(QStringLiteral(":p"), productId);
    return q.exec() && q.next() ? q.value(0).toLongLong() : 0;
}

QVector<StockMovement> StockMovementRepository::list(int productId, int limit, const QString &area,
                                                    const QString &shelf)
{
    QVector<StockMovement> out;
    QString sql = QStringLiteral(
        "SELECT m.id, m.product_id, p.name, p.unit, m.type, m.qty_milli, m.cost_cents, "
        "m.stock_after_milli, m.sale_id, m.user_id, u.name, m.note, m.created_at, m.detail, m.flow, "
        "p.shelf, p.area, COALESCE(o.shelf, ''), COALESCE(o.area, '') "
        "FROM stock_movements m "
        "JOIN products p ON p.id = m.product_id "
        "LEFT JOIN stock_movements w ON w.id = m.moved_with "
        "LEFT JOIN products o ON o.id = w.product_id "
        "LEFT JOIN users u ON u.id = m.user_id ");
    sql += QStringLiteral("WHERE 1=1 ");
    if (productId > 0)
        sql += QStringLiteral("AND m.product_id = :p ");
    if (!area.isEmpty())
        sql += QStringLiteral("AND p.area = :area ");
    if (!shelf.isEmpty())
        sql += QStringLiteral("AND p.shelf = :shelf ");
    // En lo de venta no entran los elaborados (raciones y mermas se ven en Elaboracion).
    if (area == QLatin1String("sale"))
        sql += QStringLiteral("AND p.kind = 'closed' ");
    sql += QStringLiteral("ORDER BY m.id DESC LIMIT :limit");

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (productId > 0)
        q.bindValue(QStringLiteral(":p"), productId);
    if (!area.isEmpty())
        q.bindValue(QStringLiteral(":area"), area);
    if (!shelf.isEmpty())
        q.bindValue(QStringLiteral(":shelf"), shelf);
    q.bindValue(QStringLiteral(":limit"), limit);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next()) {
        StockMovement m;
        m.id = q.value(0).toInt();
        m.productId = q.value(1).toInt();
        m.productName = q.value(2).toString();
        m.unit = q.value(3).toString();
        m.type = q.value(4).toString();
        m.qtyMilli = q.value(5).toLongLong();
        m.costCents = q.value(6).isNull() ? -1 : q.value(6).toLongLong();
        m.stockAfterMilli = q.value(7).toLongLong();
        m.saleId = q.value(8).toInt();
        m.userId = q.value(9).toInt();
        m.userName = q.value(10).toString();
        m.note = q.value(11).toString();
        m.createdAt = q.value(12).toString();
        m.detail = q.value(13).toString();
        m.flow = q.value(14).toString();
        m.shelf = q.value(15).toString();
        m.supply = q.value(16).toString() == QLatin1String("kitchen");
        m.peerShelf = q.value(17).toString();
        m.peerSupply = q.value(18).toString() == QLatin1String("kitchen");
        out.append(m);
    }
    return out;
}
