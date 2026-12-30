#include "MarketService.h"

#include <QCoreApplication>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "core/Area.h"
#include "core/Money.h"
#include "data/Transaction.h"
#include "data/repositories/UserRepository.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("MarketService", s); }
void setErr(QString *error, const QString &msg) { if (error) *error = msg; }

const char *kPortionSelect =
    "SELECT p.id, p.name, c.name, p.stock_milli, p.min_stock_milli, p.cost_cents, "
    "(SELECT COALESCE(SUM(qty_milli), 0) FROM stock_movements m WHERE m.product_id = p.id "
    " AND m.detail = 'portions' AND date(m.created_at) = date('now','localtime')), "
    "(SELECT COALESCE(-SUM(qty_milli), 0) FROM stock_movements m WHERE m.product_id = p.id "
    " AND m.type IN ('sale','void') AND date(m.created_at) = date('now','localtime')), "
    "(SELECT COALESCE(-SUM(qty_milli), 0) FROM stock_movements m WHERE m.product_id = p.id "
    " AND m.detail = 'waste' AND date(m.created_at) = date('now','localtime')) "
    "FROM products p LEFT JOIN categories c ON c.id = p.category_id WHERE p.kind = 'prepared' ";

QVector<PortionRow> readPortions(QSqlDatabase db, const QString &where)
{
    QVector<PortionRow> out;
    QSqlQuery q(db);
    if (!q.exec(QString::fromLatin1(kPortionSelect) + where + QStringLiteral(" ORDER BY p.name COLLATE NOCASE")))
        return out;
    while (q.next()) {
        PortionRow r;
        r.productId = q.value(0).toInt();
        r.name = q.value(1).toString();
        r.categoryName = q.value(2).toString();
        r.stockMilli = q.value(3).toLongLong();
        r.minStockMilli = q.value(4).toLongLong();
        r.costCents = q.value(5).toLongLong();
        r.producedMilli = q.value(6).toLongLong();
        r.soldMilli = qMax<qint64>(0, q.value(7).toLongLong());
        r.wastedMilli = q.value(8).toLongLong();
        out.append(r);
    }
    return out;
}
} // namespace

MarketService::MarketService(QSqlDatabase db)
    : m_db(db)
    , m_inventory(db)
    , m_cash(db)
{
}

QVector<MenuItem> MarketService::menu(bool withPrepared, const QString &area)
{
    QVector<MenuItem> out;
    QString sql = QStringLiteral(
        "SELECT p.id, p.name, p.price_cents, p.kind, p.stock_milli, p.min_stock_milli, "
        "COALESCE(p.category_id, 0), c.name FROM products p LEFT JOIN categories c ON c.id = p.category_id "
        "WHERE p.active = 1 AND p.in_menu = 1 AND p.area = 'sale' AND p.shelf = :shelf ");
    if (!withPrepared)
        sql += QStringLiteral("AND p.kind = 'closed' ");
    // Los agotados, al final de su categoria.
    sql += QStringLiteral("ORDER BY c.name IS NULL, c.name COLLATE NOCASE, p.stock_milli <= 0, p.name COLLATE NOCASE");
    QSqlQuery q(m_db);
    q.prepare(sql);
    q.bindValue(QStringLiteral(":shelf"), area);
    if (!q.exec())
        return out;
    while (q.next()) {
        MenuItem m;
        m.productId = q.value(0).toInt();
        m.name = q.value(1).toString();
        m.priceCents = q.value(2).toLongLong();
        m.prepared = q.value(3).toString() == ProductKind::prepared();
        m.stockMilli = q.value(4).toLongLong();
        m.minStockMilli = q.value(5).toLongLong();
        m.categoryId = q.value(6).toInt();
        m.categoryName = q.value(7).toString();
        out.append(m);
    }
    return out;
}

QVector<PortionRow> MarketService::portions()
{
    return readPortions(m_db, QStringLiteral("AND p.active = 1"));
}

QVector<PortionRow> MarketService::leftovers()
{
    return readPortions(m_db, QStringLiteral("AND p.stock_milli > 0"));
}

QVector<PortionActivity> MarketService::activity()
{
    QVector<PortionActivity> out;
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral(
            "SELECT m.created_at, u.name, p.name, m.qty_milli, m.detail, m.note FROM stock_movements m "
            "JOIN products p ON p.id = m.product_id LEFT JOIN users u ON u.id = m.user_id "
            "WHERE m.detail IS NOT NULL AND m.created_at >= date('now','localtime') ORDER BY m.id DESC")))
        return out;
    while (q.next()) {
        PortionActivity a;
        a.createdAt = q.value(0).toString();
        a.userName = q.value(1).toString();
        a.productName = q.value(2).toString();
        a.qtyMilli = qAbs(q.value(3).toLongLong());
        a.kind = q.value(4).toString();
        a.note = q.value(5).toString();
        out.append(a);
    }
    return out;
}

bool MarketService::checkUser(int userId, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM users WHERE id = :id AND active = 1"));
    q.bindValue(QStringLiteral(":id"), userId);
    if (userId <= 0 || !q.exec() || !q.next()) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    if (!UserRepository::canUse(m_db, userId, Area::cafe())) {
        setErr(error, tr("Tu usuario atiende solo el Mercado."));
        return false;
    }
    return true;
}

bool MarketService::preparedProduct(int productId, Product *out, QString *error)
{
    if (!m_inventory.products().get(productId, out)) {
        setErr(error, tr("El producto no existe."));
        return false;
    }
    if (!out->isPrepared()) {
        setErr(error, tr("«%1» no es un producto de elaboración.").arg(out->name));
        return false;
    }
    return true;
}

bool MarketService::addPortions(int productId, qint64 qtyMilli, const QString &note, int userId, QString *error)
{
    if (qtyMilli <= 0 || qtyMilli > 1000000000LL) {
        setErr(error, tr("Cantidad de raciones no válida."));
        return false;
    }
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    Product p;
    if (!checkUser(userId, error) || !preparedProduct(productId, &p, error))
        return false;
    if (!p.active) {
        setErr(error, tr("«%1» está desactivado.").arg(p.name));
        return false;
    }
    StockChange c;
    c.productId = productId;
    c.deltaMilli = qtyMilli;
    c.type = MovementType::adjust();
    c.detail = MovementDetail::portions();
    c.userId = userId;
    c.note = note.simplified().left(200);
    if (!m_inventory.applyChange(c, true, nullptr, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    return true;
}

bool MarketService::registerWaste(const QVector<WasteItem> &items, int userId, int *count, QString *error)
{
    if (count)
        *count = 0;
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    if (!checkUser(userId, error))
        return false;
    CashSession session;
    const bool open = m_cash.current(&session);

    int done = 0;
    for (const WasteItem &w : items) {
        if (w.qtyMilli == 0)
            continue;
        Product p;
        if (!preparedProduct(w.productId, &p, error))
            return false;
        if (w.qtyMilli < 0) {
            setErr(error, tr("«%1»: la cantidad no puede ser negativa.").arg(p.name));
            return false;
        }
        if (w.qtyMilli > p.stockMilli) {
            setErr(error, tr("«%1»: solo quedan %2 raciones.")
                              .arg(p.name, Money::formatMilli(qMax<qint64>(0, p.stockMilli))));
            return false;
        }
        const QString reason = w.reason.simplified().left(200);
        StockChange c;
        c.productId = p.id;
        c.deltaMilli = -w.qtyMilli;
        c.type = MovementType::adjust();
        c.detail = MovementDetail::waste();
        c.costCents = p.costCents;
        c.userId = userId;
        c.note = reason;
        if (!m_inventory.applyChange(c, false, nullptr, error))
            return false;

        QSqlQuery q(m_db);
        q.prepare(QStringLiteral(
            "INSERT INTO waste (product_id, product_name, qty_milli, cost_cents, total_cents, reason, "
            "session_id, user_id) VALUES (:p, :n, :q, :c, :t, :r, :s, :u)"));
        q.bindValue(QStringLiteral(":p"), p.id);
        q.bindValue(QStringLiteral(":n"), p.name);
        q.bindValue(QStringLiteral(":q"), w.qtyMilli);
        q.bindValue(QStringLiteral(":c"), p.costCents);
        q.bindValue(QStringLiteral(":t"), (w.qtyMilli * p.costCents + 500) / 1000);
        q.bindValue(QStringLiteral(":r"), reason.isEmpty() ? QVariant() : QVariant(reason));
        q.bindValue(QStringLiteral(":s"), open ? QVariant(session.id) : QVariant());
        q.bindValue(QStringLiteral(":u"), userId);
        if (!q.exec()) {
            setErr(error, tr("No se pudo guardar la merma: %1").arg(q.lastError().text()));
            return false;
        }
        ++done;
    }
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    if (count)
        *count = done;
    return true;
}
