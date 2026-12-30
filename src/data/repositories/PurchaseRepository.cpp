#include "PurchaseRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *const kSelect =
    "SELECT p.id, p.number, p.supplier_id, s.name, COALESCE(p.invoice, ''), p.purchase_date, p.total_cents, "
    "p.status, COALESCE(p.note, ''), COALESCE(u.name, ''), p.created_at, COALESCE(v.name, ''), "
    "COALESCE(p.voided_at, ''), (SELECT COUNT(*) FROM purchase_items i WHERE i.purchase_id = p.id) "
    "FROM purchases p JOIN suppliers s ON s.id = p.supplier_id "
    "LEFT JOIN users u ON u.id = p.user_id LEFT JOIN users v ON v.id = p.voided_by ";

QDate sqlDate(const QString &s) { return QDate::fromString(s, QStringLiteral("yyyy-MM-dd")); }
QVariant nullIfEmpty(const QString &s) { return s.isEmpty() ? QVariant() : QVariant(s); }

Purchase readRow(const QSqlQuery &q)
{
    Purchase p;
    p.id = q.value(0).toInt();
    p.number = q.value(1).toInt();
    p.supplierId = q.value(2).toInt();
    p.supplierName = q.value(3).toString();
    p.invoice = q.value(4).toString();
    p.date = sqlDate(q.value(5).toString());
    p.totalCents = q.value(6).toLongLong();
    p.voided = q.value(7).toString() == QLatin1String("voided");
    p.note = q.value(8).toString();
    p.userName = q.value(9).toString();
    p.createdAt = q.value(10).toString();
    p.voidedByName = q.value(11).toString();
    p.voidedAt = q.value(12).toString();
    p.itemCount = q.value(13).toInt();
    return p;
}

QString escapeLike(QString s)
{
    s.replace(QLatin1Char('\\'), QLatin1String("\\\\"));
    s.replace(QLatin1Char('%'), QLatin1String("\\%"));
    s.replace(QLatin1Char('_'), QLatin1String("\\_"));
    return s;
}
} // namespace

PurchaseRepository::PurchaseRepository(QSqlDatabase db)
    : m_db(db)
{
}

int PurchaseRepository::nextNumber()
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT COALESCE(MAX(number), 0) + 1 FROM purchases")) && q.next())
        return q.value(0).toInt();
    return 1;
}

int PurchaseRepository::insert(const Purchase &p, int userId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO purchases (number, supplier_id, invoice, purchase_date, total_cents, note, user_id) "
        "VALUES (:n, :s, :i, :d, :t, :no, :u)"));
    q.bindValue(QStringLiteral(":n"), p.number);
    q.bindValue(QStringLiteral(":s"), p.supplierId);
    q.bindValue(QStringLiteral(":i"), nullIfEmpty(p.invoice));
    q.bindValue(QStringLiteral(":d"), p.date.toString(QStringLiteral("yyyy-MM-dd")));
    q.bindValue(QStringLiteral(":t"), p.totalCents);
    q.bindValue(QStringLiteral(":no"), nullIfEmpty(p.note));
    q.bindValue(QStringLiteral(":u"), userId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool PurchaseRepository::insertItem(int purchaseId, const PurchaseItem &item)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO purchase_items (purchase_id, product_id, product_name, qty_milli, cost_cents, line_total_cents, "
        "previous_cost_cents, cost_updated) VALUES (:pu, :pr, :n, :q, :c, :t, :pc, :cu)"));
    q.bindValue(QStringLiteral(":pu"), purchaseId);
    q.bindValue(QStringLiteral(":pr"), item.productId);
    q.bindValue(QStringLiteral(":n"), item.name);
    q.bindValue(QStringLiteral(":q"), item.qtyMilli);
    q.bindValue(QStringLiteral(":c"), item.costCents);
    q.bindValue(QStringLiteral(":t"), item.lineTotalCents);
    q.bindValue(QStringLiteral(":pc"), item.previousCostCents);
    q.bindValue(QStringLiteral(":cu"), item.costUpdated ? 1 : 0);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

bool PurchaseRepository::get(int id, Purchase *out)
{
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect) + QStringLiteral("WHERE p.id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec() || !q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}

QVector<PurchaseItem> PurchaseRepository::items(int purchaseId)
{
    QVector<PurchaseItem> out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT i.product_id, i.product_name, p.unit, i.qty_milli, i.cost_cents, i.line_total_cents, "
        "i.previous_cost_cents, i.cost_updated, p.area, p.shelf "
        "FROM purchase_items i JOIN products p ON p.id = i.product_id WHERE i.purchase_id = :p ORDER BY i.id"));
    q.bindValue(QStringLiteral(":p"), purchaseId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next()) {
        PurchaseItem i;
        i.productId = q.value(0).toInt();
        i.name = q.value(1).toString();
        i.unit = q.value(2).toString();
        i.qtyMilli = q.value(3).toLongLong();
        i.costCents = q.value(4).toLongLong();
        i.lineTotalCents = q.value(5).toLongLong();
        i.previousCostCents = q.value(6).toLongLong();
        i.costUpdated = q.value(7).toInt() != 0;
        i.supply = q.value(8).toString() == QLatin1String("kitchen");
        i.area = i.supply ? QStringLiteral("supply") : q.value(9).toString();
        out.append(i);
    }
    return out;
}

QVector<Purchase> PurchaseRepository::list(const QString &search, int supplierId, int limit, const QString &area)
{
    QVector<Purchase> out;
    const QString text = search.trimmed();
    bool isNumber = false;
    const int number = (text.startsWith(QLatin1Char('#')) ? text.mid(1) : text).toInt(&isNumber);

    QString sql = QString::fromLatin1(kSelect) + QStringLiteral("WHERE 1=1 ");
    if (supplierId > 0)
        sql += QStringLiteral("AND p.supplier_id = :sup ");
    if (!area.isEmpty())
        sql += QStringLiteral("AND EXISTS (SELECT 1 FROM purchase_items i JOIN products pr ON pr.id = i.product_id "
                              "WHERE i.purchase_id = p.id AND pr.shelf = :shelf) ");
    if (!text.isEmpty()) {
        sql += QStringLiteral("AND (s.name LIKE :s1 ESCAPE '\\' OR p.invoice LIKE :s2 ESCAPE '\\'");
        if (isNumber)
            sql += QStringLiteral(" OR p.number = :num");
        sql += QStringLiteral(") ");
    }
    sql += QStringLiteral("ORDER BY p.purchase_date DESC, p.number DESC LIMIT :limit");

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (supplierId > 0)
        q.bindValue(QStringLiteral(":sup"), supplierId);
    if (!area.isEmpty())
        q.bindValue(QStringLiteral(":shelf"), area);
    if (!text.isEmpty()) {
        const QString like = QStringLiteral("%") + escapeLike(text) + QStringLiteral("%");
        q.bindValue(QStringLiteral(":s1"), like);
        q.bindValue(QStringLiteral(":s2"), like);
        if (isNumber)
            q.bindValue(QStringLiteral(":num"), number);
    }
    q.bindValue(QStringLiteral(":limit"), limit);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(readRow(q));
    return out;
}

bool PurchaseRepository::markVoided(int id, int userId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE purchases SET status = 'voided', voided_by = :u, "
                             "voided_at = datetime('now','localtime') WHERE id = :id AND status = 'completed'"));
    q.bindValue(QStringLiteral(":u"), userId);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool PurchaseRepository::hasLaterCost(int productId, int purchaseId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT 1 FROM stock_movements m LEFT JOIN purchases p ON p.id = m.purchase_id "
        "WHERE m.product_id = :pr AND m.type = 'purchase' AND m.cost_cents IS NOT NULL "
        "AND (p.id IS NULL OR p.status = 'completed') "
        "AND m.id > (SELECT MAX(x.id) FROM stock_movements x WHERE x.purchase_id = :pu AND x.product_id = :pr2 "
        "AND x.type = 'purchase') LIMIT 1"));
    q.bindValue(QStringLiteral(":pr"), productId);
    q.bindValue(QStringLiteral(":pu"), purchaseId);
    q.bindValue(QStringLiteral(":pr2"), productId);
    return q.exec() && q.next();
}

QVector<PurchasePrice> PurchaseRepository::priceHistory(int productId)
{
    QVector<PurchasePrice> out;
    QSqlQuery q(m_db);
    // La fecha de una compra es la de la factura; la de una entrada rapida, la del movimiento.
    q.prepare(QStringLiteral(
        "SELECT COALESCE(p.purchase_date, substr(m.created_at, 1, 10)) AS day, COALESCE(s.name, ''), "
        "m.qty_milli, m.cost_cents "
        "FROM stock_movements m LEFT JOIN purchases p ON p.id = m.purchase_id "
        "LEFT JOIN suppliers s ON s.id = p.supplier_id "
        "WHERE m.product_id = :p AND m.type = 'purchase' AND m.cost_cents IS NOT NULL "
        "AND (p.id IS NULL OR p.status = 'completed') ORDER BY day, m.id"));
    q.bindValue(QStringLiteral(":p"), productId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    qint64 previous = -1;
    while (q.next()) {
        PurchasePrice h;
        h.date = sqlDate(q.value(0).toString());
        h.supplierName = q.value(1).toString();
        h.qtyMilli = q.value(2).toLongLong();
        h.costCents = q.value(3).toLongLong();
        h.previousCostCents = previous;
        previous = h.costCents;
        out.prepend(h);
    }
    return out;
}
