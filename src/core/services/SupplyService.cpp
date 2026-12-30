#include "SupplyService.h"

#include <QCoreApplication>
#include <QSqlQuery>
#include <QVariant>

#include "core/Area.h"
#include "core/Market.h"
#include "core/Money.h"
#include "data/Transaction.h"
#include "data/repositories/UserRepository.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("SupplyService", s); }
void setErr(QString *error, const QString &msg) { if (error) *error = msg; }

QString qtyWithUnit(qint64 milli, const QString &unit)
{
    return Money::formatMilli(qMax<qint64>(0, milli)) + QLatin1Char(' ') + unit;
}

// value/qty redondeado (los productos caben en el double sin perder centavos en importes reales).
qint64 unitCost(double value, qint64 qtyMilli) { return qRound64(value / double(qtyMilli)); }
} // namespace

SupplyService::SupplyService(QSqlDatabase db)
    : m_db(db)
    , m_inventory(db)
    , m_products(db)
{
}

QVector<SupplyRow> SupplyService::supplies()
{
    ProductFilter f;
    f.kind = ProductFilter::Supply;
    f.limit = 100000;
    QVector<SupplyRow> out;
    for (const Product &p : m_inventory.products().find(f)) {
        SupplyRow r;
        r.productId = p.id;
        r.name = p.name;
        r.unit = p.unit;
        r.stockMilli = p.stockMilli;
        r.minStockMilli = p.minStockMilli;
        r.costCents = p.costCents;
        r.usedTodayMilli = usedToday(p.id);
        out.append(r);
    }
    return out;
}

QVector<SupplyActivity> SupplyService::activity()
{
    QVector<SupplyActivity> out;
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral(
            "SELECT m.created_at, u.name, p.name, p.unit, m.qty_milli, m.flow, m.note FROM stock_movements m "
            "JOIN products p ON p.id = m.product_id LEFT JOIN users u ON u.id = m.user_id "
            "WHERE p.area = 'kitchen' AND m.flow IN ('used','moved_in') AND m.created_at >= date('now','localtime') ORDER BY m.id DESC")))
        return out;
    while (q.next()) {
        SupplyActivity a;
        a.createdAt = q.value(0).toString();
        a.userName = q.value(1).toString();
        a.supplyName = q.value(2).toString();
        a.unit = q.value(3).toString();
        a.qtyMilli = q.value(4).toLongLong();
        a.flow = q.value(5).toString();
        a.note = q.value(6).toString();
        out.append(a);
    }
    return out;
}

qint64 SupplyService::usedToday(int supplyId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(-SUM(qty_milli), 0) FROM stock_movements WHERE product_id = :p "
                             "AND flow = 'used' AND created_at >= date('now','localtime')"));
    q.bindValue(QStringLiteral(":p"), supplyId);
    if (q.exec() && q.next())
        return q.value(0).toLongLong();
    return 0;
}

bool SupplyService::checkUser(int userId, QString *error, bool needsMarket)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM users WHERE id = :id AND active = 1"));
    q.bindValue(QStringLiteral(":id"), userId);
    if (userId <= 0 || !q.exec() || !q.next()) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    const QString shelf = UserRepository::shelfOf(m_db, userId);
    if (needsMarket && !shelf.isEmpty()) {
        setErr(error, tr("Tu usuario atiende una sola área: para pasar de una a otra hacen falta las dos."));
        return false;
    }
    if (!shelf.isEmpty() && shelf != Area::cafe()) {
        setErr(error, tr("Tu usuario atiende solo el Mercado."));
        return false;
    }
    return true;
}

bool SupplyService::supplyProduct(int productId, Product *out, QString *error)
{
    if (!m_inventory.products().get(productId, out)) {
        setErr(error, tr("El insumo no existe."));
        return false;
    }
    if (!out->isSupply()) {
        setErr(error, tr("«%1» no es un insumo de elaboración.").arg(out->name));
        return false;
    }
    if (!out->active) {
        setErr(error, tr("«%1» está desactivado.").arg(out->name));
        return false;
    }
    return true;
}

bool SupplyService::checkQty(qint64 qtyMilli, QString *error)
{
    if (qtyMilli <= 0 || qtyMilli > SupplyLimits::maxQtyMilli) {
        setErr(error, tr("Cantidad no válida (mayor que cero)."));
        return false;
    }
    return true;
}

bool SupplyService::takeOut(int supplyId, qint64 qtyMilli, const QString &note, int userId, QString *error)
{
    if (!checkQty(qtyMilli, error))
        return false;
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    Product p;
    if (!checkUser(userId, error) || !supplyProduct(supplyId, &p, error))
        return false;
    if (qtyMilli > p.stockMilli) {
        setErr(error, tr("«%1»: solo quedan %2.").arg(p.name, qtyWithUnit(p.stockMilli, p.unit)));
        return false;
    }
    StockChange c;
    c.productId = p.id;
    c.deltaMilli = -qtyMilli;
    c.type = MovementType::adjust();
    c.flow = MovementFlow::used();
    c.costCents = p.costCents;
    c.userId = userId;
    c.note = note.simplified().left(SupplyLimits::maxNote);
    if (!m_inventory.applyChange(c, false, nullptr, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    return true;
}

bool SupplyService::giveBack(int supplyId, qint64 qtyMilli, const QString &note, int userId, QString *error)
{
    if (!checkQty(qtyMilli, error))
        return false;
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    Product p;
    if (!checkUser(userId, error) || !supplyProduct(supplyId, &p, error))
        return false;
    const qint64 used = usedToday(p.id);
    if (qtyMilli > used) {
        setErr(error, used > 0 ? tr("«%1»: hoy solo salieron %2.").arg(p.name, qtyWithUnit(used, p.unit))
                               : tr("«%1»: hoy no ha salido nada para la cocina.").arg(p.name));
        return false;
    }
    // Vuelve al costo promedio de lo que sigue fuera: devolverlo todo deja el control en cero.
    qint64 cost = p.costCents;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(-SUM(qty_milli * cost_cents), 0) FROM stock_movements "
                             "WHERE product_id = :p AND flow = 'used' AND created_at >= date('now','localtime')"));
    q.bindValue(QStringLiteral(":p"), p.id);
    if (q.exec() && q.next())
        cost = qMax<qint64>(0, unitCost(q.value(0).toDouble(), used));

    StockChange c;
    c.productId = p.id;
    c.deltaMilli = qtyMilli;
    c.type = MovementType::adjust();
    c.flow = MovementFlow::used();
    c.costCents = cost;
    c.userId = userId;
    c.note = note.simplified().left(SupplyLimits::maxNote);
    if (!m_inventory.applyChange(c, true, nullptr, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    return true;
}

bool SupplyService::moveToSupply(const MoveRequest &r, int userId, int *supplyId, QString *error)
{
    const qint64 in = r.inMilli > 0 ? r.inMilli : r.outMilli;
    if (!checkQty(r.outMilli, error) || !checkQty(in, error))
        return false;
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    if (!checkUser(userId, error, true))
        return false;
    Product source;
    if (!m_inventory.products().get(r.productId, &source)) {
        setErr(error, tr("El producto no existe."));
        return false;
    }
    if (!source.isClosed() || !source.active || source.area != Area::market()) {
        setErr(error, tr("Solo se pasan a elaboración productos del mercado activos."));
        return false;
    }
    if (r.outMilli > source.stockMilli) {
        setErr(error, tr("«%1»: solo quedan %2.").arg(source.name, qtyWithUnit(source.stockMilli, source.unit)));
        return false;
    }

    Product supply;
    if (r.supplyId > 0) {
        if (!supplyProduct(r.supplyId, &supply, error))
            return false;
    } else {
        supply.kind = ProductKind::supply();
        supply.code = m_inventory.products().nextNumericCode();
        supply.name = r.newName;
        supply.unit = r.newUnit;
        supply.minStockMilli = r.newMinMilli;
        if (!m_products.save(supply, error))
            return false;
    }

    const QString note = r.note.simplified().left(SupplyLimits::maxNote);
    if (!applyMove(source, supply, r.outMilli, in, note, tr("A elaboración: %1").arg(supply.name),
                   tr("Del mercado: %1 %2 de %3").arg(Money::formatMilli(r.outMilli), source.unit, source.name),
                   userId, error))
        return false;
    if (!m_inventory.products().setSupplyId(source.id, supply.id)) {
        setErr(error, tr("No se pudo registrar el traslado."));
        return false;
    }
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    if (supplyId)
        *supplyId = supply.id;
    return true;
}

bool SupplyService::applyMove(const Product &source, const Product &target, qint64 outMilli, qint64 inMilli,
                              const QString &note, const QString &outNote, const QString &inNote, int userId,
                              QString *error)
{
    // Promedio ponderado con lo que habia (un stock negativo no pesa): el valor total se conserva.
    const qint64 previous = qMax<qint64>(0, target.stockMilli);
    const double moved = double(outMilli) * double(source.costCents);
    const qint64 newCost = unitCost(double(previous) * double(target.costCents) + moved, previous + inMilli);

    int outId = 0;
    int inId = 0;
    StockChange c;
    c.productId = source.id;
    c.deltaMilli = -outMilli;
    c.type = MovementType::adjust();
    c.flow = MovementFlow::movedOut();
    c.costCents = source.costCents;
    c.userId = userId;
    c.note = note.isEmpty() ? outNote : note;
    if (!m_inventory.applyChange(c, false, nullptr, error, &outId))
        return false;

    c.productId = target.id;
    c.deltaMilli = inMilli;
    c.flow = MovementFlow::movedIn();
    c.costCents = unitCost(moved, inMilli);
    c.note = note.isEmpty() ? inNote : note;
    if (!m_inventory.applyChange(c, true, nullptr, error, &inId))
        return false;

    if (!m_inventory.movements().link(outId, inId) || !m_inventory.products().setCost(target.id, newCost)) {
        setErr(error, tr("No se pudo registrar el traslado."));
        return false;
    }
    return true;
}

bool SupplyService::transfer(const TransferRequest &r, int userId, int *targetId, QString *error)
{
    if (!checkQty(r.qtyMilli, error))
        return false;
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    if (!checkUser(userId, error, true))
        return false;
    Product source;
    if (!m_inventory.products().get(r.productId, &source) || !source.isClosed() || !source.active) {
        setErr(error, tr("Solo se trasladan productos cerrados activos."));
        return false;
    }
    if (r.qtyMilli > source.stockMilli) {
        setErr(error, tr("«%1»: solo quedan %2.").arg(source.name, qtyWithUnit(source.stockMilli, source.unit)));
        return false;
    }
    const QString area = Area::other(source.area);
    int twinId = source.twinId;
    if (twinId == 0) {
        User user;
        if (!UserRepository(m_db).get(userId, &user) || user.role != Role::admin()) {
            setErr(error, tr("«%1» todavía no existe en %2: pide a un administrador que lo cree.")
                              .arg(source.name, Area::name(area)));
            return false;
        }
        if (r.newPriceCents < 0) {
            setErr(error, tr("Indica el precio de venta en %1.").arg(Area::name(area)));
            return false;
        }
        if (!m_products.createTwin(source.id, r.newName, r.newPriceCents, r.newMinMilli, &twinId, error))
            return false;
    }
    Product target;
    if (!m_inventory.products().get(twinId, &target) || !target.isClosed()) {
        setErr(error, tr("El producto no existe."));
        return false;
    }
    if (!target.active) {
        setErr(error, tr("«%1» está desactivado en %2: actívalo primero.").arg(target.name, Area::name(area)));
        return false;
    }
    if (target.unit != source.unit) {
        setErr(error, tr("«%1» no tiene la misma unidad en las dos áreas (%2 y %3).")
                          .arg(source.name, source.unit, target.unit));
        return false;
    }
    const QString qty = qtyWithUnit(r.qtyMilli, source.unit);
    if (!applyMove(source, target, r.qtyMilli, r.qtyMilli, r.note.simplified().left(SupplyLimits::maxNote),
                   tr("A %1: %2").arg(Area::name(area), qty),
                   source.area == Area::market() ? tr("Del Mercado: %1").arg(qty) : tr("De Cafetería: %1").arg(qty),
                   userId, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la operación."));
        return false;
    }
    if (targetId)
        *targetId = target.id;
    return true;
}
