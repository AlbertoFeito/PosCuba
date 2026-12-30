#include "ReportService.h"

#include <QCoreApplication>
#include <QMap>
#include <algorithm>
#include <QSqlQuery>
#include <QVariant>

#include "core/services/InventoryService.h"

namespace {

QString tr(const char *s) { return QCoreApplication::translate("ReportService", s); }

// Limites como texto comparable con created_at ("YYYY-MM-DD HH:MM:SS").
QString lower(const QDate &d) { return d.toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral(" 00:00:00"); }
QString upper(const QDate &d) { return d.addDays(1).toString(QStringLiteral("yyyy-MM-dd")) + QStringLiteral(" 00:00:00"); }

// Costo de cada venta (subconsulta reutilizable).
const char *kSaleCost =
    "(SELECT COALESCE(SUM((i.qty_milli * i.cost_cents + 500) / 1000), 0) FROM sale_items i WHERE i.sale_id = s.id)";

void bindRange(QSqlQuery &q, const QDate &from, const QDate &to)
{
    q.bindValue(QStringLiteral(":from"), lower(from));
    q.bindValue(QStringLiteral(":to"), upper(to));
}

// Perdidas anotadas con un ajuste (roto, vencido, merma). La merma de elaboracion tiene su tabla y sus
// movimientos llevan detail, asi que no entra. Un ajuste hacia arriba con el mismo motivo la corrige.
// Los ajustes de versiones anteriores no guardaban el costo: se usa el actual del producto.
const char *kLosses =
    "SELECT date(m.created_at), "
    "SUM(CASE WHEN m.qty_milli < 0 THEN (-m.qty_milli * COALESCE(m.cost_cents, p.cost_cents) + 500) / 1000 "
    "ELSE -((m.qty_milli * COALESCE(m.cost_cents, p.cost_cents) + 500) / 1000) END) "
    "FROM stock_movements m JOIN products p ON p.id = m.product_id "
    "WHERE m.type = 'adjust' AND m.detail IS NULL AND m.flow IS NULL "
    "AND (CASE WHEN instr(m.note, ':') > 0 THEN substr(m.note, 1, instr(m.note, ':') - 1) ELSE m.note END) "
    "IN (:r1, :r2) AND m.created_at >= :from AND m.created_at < :to GROUP BY date(m.created_at)";

void bindLosses(QSqlQuery &q, const QDate &from, const QDate &to)
{
    const QStringList reasons = InventoryService::lossReasons();
    q.bindValue(QStringLiteral(":r1"), reasons.first());
    q.bindValue(QStringLiteral(":r2"), reasons.last());
    bindRange(q, from, to);
}

} // namespace

ReportService::ReportService(QSqlDatabase db)
    : m_db(db)
{
}

QDate ReportService::periodStart(const QDate &d, ReportGroup group)
{
    switch (group) {
    case ReportGroup::Week: return d.addDays(1 - d.dayOfWeek()); // lunes
    case ReportGroup::Month: return QDate(d.year(), d.month(), 1);
    default: return d;
    }
}

QString ReportService::periodLabel(const QDate &start, ReportGroup group)
{
    static const char *months[] = {QT_TRANSLATE_NOOP("ReportService", "ene"), QT_TRANSLATE_NOOP("ReportService", "feb"),
                                   QT_TRANSLATE_NOOP("ReportService", "mar"), QT_TRANSLATE_NOOP("ReportService", "abr"),
                                   QT_TRANSLATE_NOOP("ReportService", "may"), QT_TRANSLATE_NOOP("ReportService", "jun"),
                                   QT_TRANSLATE_NOOP("ReportService", "jul"), QT_TRANSLATE_NOOP("ReportService", "ago"),
                                   QT_TRANSLATE_NOOP("ReportService", "sep"), QT_TRANSLATE_NOOP("ReportService", "oct"),
                                   QT_TRANSLATE_NOOP("ReportService", "nov"), QT_TRANSLATE_NOOP("ReportService", "dic")};
    switch (group) {
    case ReportGroup::Week:
        return tr("Sem. %1").arg(start.toString(QStringLiteral("dd/MM")));
    case ReportGroup::Month:
        return QStringLiteral("%1 %2").arg(tr(months[start.month() - 1])).arg(start.year());
    default:
        return start.toString(QStringLiteral("dd/MM"));
    }
}

ReportSummary ReportService::summary(const QDate &from, const QDate &to)
{
    // Ventas por fecha de venta; devoluciones por fecha de devolucion (como en la caja).
    // Una venta anulada no cuenta como venta, pero su importe y su devolucion se compensan.
    ReportSummary s;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(CASE WHEN s.status = 'completed' THEN 1 ELSE 0 END), 0), "
                             "COALESCE(SUM(s.total_cents), 0), COALESCE(SUM(s.discount_cents), 0), "
                             "COALESCE(SUM(%1), 0), COALESCE(SUM(s.change_cents), 0) "
                             "FROM sales s WHERE s.created_at >= :from AND s.created_at < :to")
                  .arg(QString::fromLatin1(kSaleCost)));
    bindRange(q, from, to);
    qint64 change = 0;
    if (q.exec() && q.next()) {
        s.salesCount = q.value(0).toInt();
        s.total = q.value(1).toLongLong();
        s.discount = q.value(2).toLongLong();
        s.cost = q.value(3).toLongLong();
        change = q.value(4).toLongLong();
    }

    q.prepare(QStringLiteral("SELECT p.method, COALESCE(SUM(p.base_cents), 0) FROM payments p "
                             "JOIN sales s ON s.id = p.sale_id "
                             "WHERE s.created_at >= :from AND s.created_at < :to "
                             "GROUP BY p.method"));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            if (q.value(0).toString() == QLatin1String("transfer"))
                s.transfer = q.value(1).toLongLong();
            else
                s.cash = q.value(1).toLongLong();
        }
    }
    s.cash -= change;

    q.prepare(QStringLiteral("SELECT COUNT(*), COALESCE(SUM(total_cents), 0), COALESCE(SUM(cost_cents), 0), "
                             "COALESCE(SUM(CASE WHEN to_account = 0 AND method = 'cash' THEN total_cents END), 0), "
                             "COALESCE(SUM(CASE WHEN to_account = 0 AND method = 'transfer' THEN total_cents END), 0), "
                             "COALESCE(SUM(CASE WHEN to_account = 1 THEN total_cents END), 0) "
                             "FROM refunds WHERE created_at >= :from AND created_at < :to"));
    bindRange(q, from, to);
    if (q.exec() && q.next()) {
        s.refundsCount = q.value(0).toInt();
        s.refunds = q.value(1).toLongLong();
        s.total -= s.refunds;
        s.cost -= q.value(2).toLongLong();
        s.cash -= q.value(3).toLongLong();
        s.transfer -= q.value(4).toLongLong();
        s.credit -= q.value(5).toLongLong();
    }

    // Fiado: vendido a credito y abonos cobrados en el periodo
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(credit_cents), 0) FROM sales "
                             "WHERE created_at >= :from AND created_at < :to"));
    bindRange(q, from, to);
    if (q.exec() && q.next())
        s.credit += q.value(0).toLongLong();
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(amount_cents), 0) FROM customer_entries "
                             "WHERE kind = 'payment' AND created_at >= :from AND created_at < :to"));
    bindRange(q, from, to);
    if (q.exec() && q.next())
        s.creditPayments = q.value(0).toLongLong();

    s.profit = s.total - s.cost;

    // Gastos por su fecha (expense_date = 'yyyy-MM-dd')
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(amount_cents), 0) FROM expenses "
                             "WHERE expense_date >= :from AND expense_date <= :to"));
    q.bindValue(QStringLiteral(":from"), from.toString(QStringLiteral("yyyy-MM-dd")));
    q.bindValue(QStringLiteral(":to"), to.toString(QStringLiteral("yyyy-MM-dd")));
    if (q.exec() && q.next())
        s.expenses = q.value(0).toLongLong();
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(total_cents), 0) FROM waste "
                             "WHERE created_at >= :from AND created_at < :to"));
    bindRange(q, from, to);
    if (q.exec() && q.next())
        s.wasteCost = q.value(0).toLongLong();
    q.prepare(QString::fromLatin1(kLosses));
    bindLosses(q, from, to);
    if (q.exec()) {
        while (q.next())
            s.lossCost += q.value(1).toLongLong();
    }
    s.netProfit = s.profit - s.expenses - s.wasteCost - s.lossCost;
    areaTotals(from, to, &s);
    s.averageTicket = s.salesCount > 0 ? (s.total + s.salesCount / 2) / s.salesCount : 0;
    s.marginPercent = s.total > 0 ? int((s.profit * 100 + s.total / 2) / s.total) : 0;
    return s;
}

void ReportService::areaTotals(const QDate &from, const QDate &to, ReportSummary *s)
{
    // Cafeteria = lineas vendidas en esa area (sale_items.shelf). Mercado = el resto, por diferencia,
    // para que las dos sumen exactamente el total (el redondeo queda en el mercado).
    AreaTotals cafe;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT s.discount_cents, SUM(i.line_total_cents), "
        "SUM(CASE WHEN i.shelf = 'cafe' THEN i.line_total_cents ELSE 0 END), "
        "SUM(CASE WHEN i.shelf = 'cafe' THEN (i.qty_milli * i.cost_cents + 500) / 1000 ELSE 0 END), "
        "SUM(CASE WHEN i.prepared = 1 THEN (i.qty_milli * i.cost_cents + 500) / 1000 ELSE 0 END) "
        "FROM sales s JOIN sale_items i ON i.sale_id = s.id "
        "WHERE s.created_at >= :from AND s.created_at < :to GROUP BY s.id"));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const qint64 discount = q.value(0).toLongLong();
            const qint64 lines = q.value(1).toLongLong();
            const qint64 food = q.value(2).toLongLong();
            // Parte proporcional del descuento general de la venta.
            const qint64 share = lines > 0 ? qRound64(double(discount) * double(food) / double(lines)) : 0;
            cafe.total += food - share;
            cafe.cost += q.value(3).toLongLong();
            s->preparedCost += q.value(4).toLongLong();
        }
    }
    q.prepare(QStringLiteral(
        "SELECT r.total_cents, SUM(ri.amount_cents), "
        "SUM(CASE WHEN i.shelf = 'cafe' THEN ri.amount_cents ELSE 0 END), "
        "SUM(CASE WHEN i.shelf = 'cafe' THEN ri.cost_cents ELSE 0 END), "
        "SUM(CASE WHEN i.prepared = 1 THEN ri.cost_cents ELSE 0 END) "
        "FROM refunds r JOIN refund_items ri ON ri.refund_id = r.id JOIN sale_items i ON i.id = ri.sale_item_id "
        "WHERE r.created_at >= :from AND r.created_at < :to GROUP BY r.id"));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const qint64 amount = q.value(1).toLongLong();
            if (amount > 0)
                cafe.total -= qRound64(double(q.value(0).toLongLong()) * double(q.value(2).toLongLong())
                                       / double(amount));
            cafe.cost -= q.value(3).toLongLong();
            s->preparedCost -= q.value(4).toLongLong();
        }
    }
    cafe.profit = cafe.total - cafe.cost;
    s->cafe = cafe;
    s->market.total = s->total - cafe.total;
    s->market.cost = s->cost - cafe.cost;
    s->market.profit = s->market.total - s->market.cost;

    // Control: insumos que salieron (netos de devueltos). No restan ganancia otra vez.
    q.prepare(QStringLiteral(
        "SELECT COALESCE(SUM(CASE WHEN qty_milli < 0 THEN (-qty_milli * cost_cents + 500) / 1000 "
        "ELSE -((qty_milli * cost_cents + 500) / 1000) END), 0) "
        "FROM stock_movements WHERE flow = 'used' AND created_at >= :from AND created_at < :to"));
    bindRange(q, from, to);
    if (q.exec() && q.next())
        s->suppliesUsed = q.value(0).toLongLong();
}

QVector<PeriodRow> ReportService::byPeriod(const QDate &from, const QDate &to, ReportGroup group)
{
    // Periodos vacios del rango
    QMap<QDate, PeriodRow> rows;
    for (QDate d = periodStart(from, group); d <= to;) {
        PeriodRow r;
        r.start = d;
        r.label = periodLabel(d, group);
        rows.insert(d, r);
        d = group == ReportGroup::Day ? d.addDays(1) : (group == ReportGroup::Week ? d.addDays(7) : d.addMonths(1));
    }

    // Una fila por dia; la agrupacion por semana/mes se hace aqui (mismo calculo que periodStart).
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT date(s.created_at), SUM(CASE WHEN s.status = 'completed' THEN 1 ELSE 0 END), "
                             "SUM(s.total_cents), SUM(%1), SUM(s.discount_cents) "
                             "FROM sales s WHERE s.created_at >= :from AND s.created_at < :to "
                             "GROUP BY date(s.created_at)")
                  .arg(QString::fromLatin1(kSaleCost)));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const QDate day = QDate::fromString(q.value(0).toString(), QStringLiteral("yyyy-MM-dd"));
            if (!day.isValid())
                continue;
            PeriodRow &r = rows[periodStart(day, group)];
            r.salesCount += q.value(1).toInt();
            r.total += q.value(2).toLongLong();
            r.cost += q.value(3).toLongLong();
            r.discount += q.value(4).toLongLong();
        }
    }

    // Devoluciones del periodo (por su fecha)
    q.prepare(QStringLiteral("SELECT date(created_at), SUM(total_cents), SUM(cost_cents) FROM refunds "
                             "WHERE created_at >= :from AND created_at < :to GROUP BY date(created_at)"));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const QDate day = QDate::fromString(q.value(0).toString(), QStringLiteral("yyyy-MM-dd"));
            if (!day.isValid())
                continue;
            PeriodRow &r = rows[periodStart(day, group)];
            r.refunds += q.value(1).toLongLong();
            r.total -= q.value(1).toLongLong();
            r.cost -= q.value(2).toLongLong();
        }
    }

    // Gastos del periodo
    q.prepare(QStringLiteral("SELECT expense_date, SUM(amount_cents) FROM expenses "
                             "WHERE expense_date >= :from AND expense_date <= :to GROUP BY expense_date"));
    q.bindValue(QStringLiteral(":from"), from.toString(QStringLiteral("yyyy-MM-dd")));
    q.bindValue(QStringLiteral(":to"), to.toString(QStringLiteral("yyyy-MM-dd")));
    if (q.exec()) {
        while (q.next()) {
            const QDate day = QDate::fromString(q.value(0).toString(), QStringLiteral("yyyy-MM-dd"));
            if (day.isValid())
                rows[periodStart(day, group)].expenses += q.value(1).toLongLong();
        }
    }

    // Merma del periodo
    q.prepare(QStringLiteral("SELECT date(created_at), SUM(total_cents) FROM waste "
                             "WHERE created_at >= :from AND created_at < :to GROUP BY date(created_at)"));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const QDate day = QDate::fromString(q.value(0).toString(), QStringLiteral("yyyy-MM-dd"));
            if (day.isValid())
                rows[periodStart(day, group)].waste += q.value(1).toLongLong();
        }
    }
    q.prepare(QString::fromLatin1(kLosses));
    bindLosses(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            const QDate day = QDate::fromString(q.value(0).toString(), QStringLiteral("yyyy-MM-dd"));
            if (day.isValid())
                rows[periodStart(day, group)].waste += q.value(1).toLongLong();
        }
    }

    QVector<PeriodRow> out;
    out.reserve(rows.size());
    for (PeriodRow r : rows) {
        r.profit = r.total - r.cost;
        out.append(r);
    }
    return out;
}

QVector<ProductRow> ReportService::topProducts(const QDate &from, const QDate &to, TopOrder order, int limit,
                                                TopArea area)
{
    QMap<int, ProductRow> byId;
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(
        "SELECT i.product_id, MAX(i.product_name), COALESCE(p.unit, 'u'), SUM(i.qty_milli), "
        "SUM(i.line_total_cents), SUM((i.qty_milli * i.cost_cents + 500) / 1000), MAX(i.shelf = 'cafe') "
        "FROM sale_items i JOIN sales s ON s.id = i.sale_id LEFT JOIN products p ON p.id = i.product_id "
        "WHERE s.created_at >= :from AND s.created_at < :to %1GROUP BY i.product_id")
                  .arg(area == TopArea::Cafe ? QStringLiteral("AND i.shelf = 'cafe' ")
                       : area == TopArea::Market ? QStringLiteral("AND i.shelf = 'market' ") : QString()));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            ProductRow &r = byId[q.value(0).toInt()];
            r.productId = q.value(0).toInt();
            r.name = q.value(1).toString();
            r.unit = q.value(2).toString();
            r.qtyMilli = q.value(3).toLongLong();
            r.revenue = q.value(4).toLongLong();
            r.cost = q.value(5).toLongLong();
            r.cafe = q.value(6).toBool();
        }
    }
    // Lo devuelto en el periodo se resta (importe de linea proporcional, antes del descuento general).
    q.prepare(QString::fromLatin1(
        "SELECT ri.product_id, SUM(ri.qty_milli), "
        "SUM(CAST(ROUND(1.0 * i.line_total_cents * ri.qty_milli / i.qty_milli) AS INTEGER)), SUM(ri.cost_cents) "
        "FROM refund_items ri JOIN refunds r ON r.id = ri.refund_id JOIN sale_items i ON i.id = ri.sale_item_id "
        "WHERE r.created_at >= :from AND r.created_at < :to %1GROUP BY ri.product_id")
                  .arg(area == TopArea::Cafe ? QStringLiteral("AND i.shelf = 'cafe' ")
                       : area == TopArea::Market ? QStringLiteral("AND i.shelf = 'market' ") : QString()));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            auto it = byId.find(q.value(0).toInt());
            if (it == byId.end())
                continue;   // vendido antes del periodo: no aparece en la lista
            it->qtyMilli -= q.value(1).toLongLong();
            it->revenue -= q.value(2).toLongLong();
            it->cost -= q.value(3).toLongLong();
        }
    }

    QVector<ProductRow> out;
    for (ProductRow r : byId) {
        if (r.qtyMilli <= 0 && r.revenue <= 0)
            continue;   // todo devuelto
        r.profit = r.revenue - r.cost;
        out.append(r);
    }
    std::stable_sort(out.begin(), out.end(), [order](const ProductRow &a, const ProductRow &b) {
        qint64 va = a.qtyMilli, vb = b.qtyMilli;
        if (order == TopOrder::Revenue) {
            va = a.revenue;
            vb = b.revenue;
        } else if (order == TopOrder::Profit) {
            va = a.profit;
            vb = b.profit;
        }
        if (va != vb)
            return va > vb;
        return a.name.localeAwareCompare(b.name) < 0;
    });
    if (limit >= 0 && out.size() > limit)
        out.resize(limit);
    return out;
}

QVector<SaleReportRow> ReportService::sales(const QDate &from, const QDate &to)
{
    QVector<SaleReportRow> out;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT s.number, s.created_at, u.name, s.subtotal_cents, s.discount_cents, s.total_cents, %1, "
        "(SELECT COALESCE(SUM(base_cents), 0) FROM payments WHERE sale_id = s.id AND method = 'cash') - s.change_cents, "
        "(SELECT COALESCE(SUM(base_cents), 0) FROM payments WHERE sale_id = s.id AND method = 'transfer'), "
        "(SELECT COALESCE(SUM(total_cents), 0) FROM refunds WHERE sale_id = s.id), s.status, s.credit_cents, "
        "COALESCE(c.name, ''), "
        "EXISTS (SELECT 1 FROM sale_items WHERE sale_id = s.id AND shelf = 'market'), "
        "EXISTS (SELECT 1 FROM sale_items WHERE sale_id = s.id AND shelf = 'cafe') "
        "FROM sales s LEFT JOIN users u ON u.id = s.user_id LEFT JOIN customers c ON c.id = s.customer_id "
        "WHERE s.created_at >= :from AND s.created_at < :to ORDER BY s.id")
                  .arg(QString::fromLatin1(kSaleCost)));
    bindRange(q, from, to);
    if (q.exec()) {
        while (q.next()) {
            SaleReportRow r;
            r.number = q.value(0).toInt();
            r.createdAt = q.value(1).toString();
            r.userName = q.value(2).toString();
            r.subtotal = q.value(3).toLongLong();
            r.discount = q.value(4).toLongLong();
            r.total = q.value(5).toLongLong();
            r.cost = q.value(6).toLongLong();
            r.cash = q.value(7).toLongLong();
            r.transfer = q.value(8).toLongLong();
            r.refunded = q.value(9).toLongLong();
            r.voided = q.value(10).toString() == QLatin1String("voided");
            r.credit = q.value(11).toLongLong();
            r.customerName = q.value(12).toString();
            r.hasMarket = q.value(13).toBool();
            r.hasCafe = q.value(14).toBool();
            out.append(r);
        }
    }
    return out;
}
