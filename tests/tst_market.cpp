#include <QtTest>

#include <QAbstractItemModel>
#include <QFile>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "controllers/MarketController.h"
#include "controllers/ProductController.h"
#include "controllers/RefundController.h"
#include "controllers/SaleController.h"
#include "controllers/TicketController.h"
#include "core/TicketFormatter.h"
#include "core/User.h"
#include "core/services/CashService.h"
#include "core/services/MarketService.h"
#include "core/services/OrderService.h"
#include "core/services/ProductService.h"
#include "core/services/RefundService.h"
#include "core/services/ReportService.h"
#include "core/services/SaleService.h"
#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/SaleRepository.h"
#include "data/repositories/SettingsRepository.h"
#include "printing/TicketPrinter.h"

namespace {
bool exec(const QString &sql)
{
    QSqlQuery q(Database::connection());
    return q.exec(sql);
}
qint64 scalar(const QString &sql)
{
    QSqlQuery q(Database::connection());
    if (q.exec(sql) && q.next())
        return q.value(0).toLongLong();
    return -999;
}
QString text(const QString &sql)
{
    QSqlQuery q(Database::connection());
    if (q.exec(sql) && q.next())
        return q.value(0).toString();
    return QStringLiteral("?");
}
QVariant role(const QAbstractItemModel *m, int row, const char *name)
{
    return m->data(m->index(row, 0), m->roleNames().key(name));
}
CartLine lineOf(const Product &p, qint64 qtyMilli)
{
    CartLine l;
    l.productId = p.id;
    l.name = p.name;
    l.unit = p.unit;
    l.qtyMilli = qtyMilli;
    l.priceCents = p.priceCents;
    l.costCents = p.costCents;
    return l;
}
Payment cashPay(qint64 amount)
{
    Payment p;
    p.method = PaymentMethod::cash();
    p.currency = QStringLiteral("CUP");
    p.amountCents = amount;
    return p;
}
} // namespace

// PosCuba Mercado: pedidos, raciones, mermas, permisos, devoluciones, ediciones y comanda.
class TstMarket : public QObject
{
    Q_OBJECT

    Session m_admin;
    Session m_cashier;
    Product m_pizza;   // elaboracion: 150.00, costo 60.00
    Product m_cola;    // cerrado: 120.00, costo 80.00, stock 10

    CheckoutResult sell(const QVector<CartLine> &lines, const QString &service = ServiceType::here(),
                        const QString &note = QString())
    {
        return SaleService(Database::connection())
            .checkout(lines, 0, {cashPay(10000000)}, m_admin.userId, 0, service, note);
    }

    qint64 stockOf(const Product &p)
    {
        return scalar(QStringLiteral("SELECT stock_milli FROM products WHERE id = %1").arg(p.id));
    }

    RefundResult refundLine(int saleId, const Product &p, qint64 qtyMilli)
    {
        RefundRequest r;
        r.saleId = saleId;
        r.qtyByItem.insert(int(scalar(QStringLiteral("SELECT id FROM sale_items WHERE sale_id = %1 AND product_id = %2")
                                          .arg(saleId).arg(p.id))),
                           qtyMilli);
        r.reason = QStringLiteral("Prueba");
        r.userId = m_admin.userId;
        r.authorizedBy = m_admin.userId;
        return RefundService(Database::connection()).refund(r);
    }

    QString orderStatus(int orderId) { return text(QStringLiteral("SELECT status FROM orders WHERE id = %1").arg(orderId)); }

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void init()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        m_admin.userId = int(scalar(QStringLiteral("SELECT id FROM users LIMIT 1")));
        m_admin.role = QStringLiteral("admin");
        QVERIFY(exec(QStringLiteral("INSERT INTO users (name, pin_hash, pin_salt, role) VALUES ('Caja', 'x', 'y', 'cashier')")));
        m_cashier.userId = int(scalar(QStringLiteral("SELECT id FROM users WHERE name = 'Caja'")));
        m_cashier.role = QStringLiteral("cashier");

        ProductService ps(Database::connection());
        m_pizza = Product();
        m_pizza.code = QStringLiteral("P1");
        m_pizza.name = QStringLiteral("Pizza");
        m_pizza.kind = ProductKind::prepared();
        m_pizza.unit = QStringLiteral("lb");
        m_pizza.inMenu = true;
        m_pizza.priceCents = 15000;
        m_pizza.costCents = 6000;
        QVERIFY2(ps.save(m_pizza, &error), qPrintable(error));
        QCOMPARE(m_pizza.unit, QStringLiteral("u"));   // elaboracion: siempre unidades
        m_cola = Product();
        m_cola.code = QStringLiteral("C1");
        m_cola.name = QStringLiteral("Cola");
        m_cola.inMenu = true;
        m_cola.priceCents = 12000;
        m_cola.costCents = 8000;
        QVERIFY2(ps.save(m_cola, &error), qPrintable(error));
        QVERIFY(InventoryService(Database::connection())
                    .registerPurchase(m_cola.id, 10000, -1, false, QString(), m_admin.userId, &error));
        QVERIFY2(MarketService(Database::connection())
                     .addPortions(m_pizza.id, 20000, QString(), m_cashier.userId, &error),
                 qPrintable(error));
        QVERIFY(CashService(Database::connection()).open(100000, m_admin.userId, nullptr, &error));
    }

    void cleanupTestCase() { Database::close(); }

    void dailyNumberingRestarts()
    {
        const CheckoutResult a = sell({lineOf(m_pizza, 1000)});
        const CheckoutResult b = sell({lineOf(m_pizza, 1000)}, ServiceType::takeaway());
        QVERIFY2(a.ok && b.ok, qPrintable(a.error + b.error));
        QCOMPARE(a.orderNumber, 1);
        QCOMPARE(b.orderNumber, 2);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM orders o JOIN sales s ON s.id = o.sale_id "
                                       "WHERE o.created_at = s.created_at AND o.order_day = date(s.created_at)")),
                 qint64(2));
        QVERIFY(exec(QStringLiteral("UPDATE orders SET order_day = '2000-01-01'")));   // como si fueran de ayer
        const CheckoutResult c = sell({lineOf(m_pizza, 1000)});
        QVERIFY(c.ok);
        QCOMPARE(c.orderNumber, 1);
    }

    void mixedSaleAndClosedOnly()
    {
        const CheckoutResult closed = sell({lineOf(m_cola, 1000)}, ServiceType::takeaway(), QStringLiteral("x"));
        QVERIFY(closed.ok);
        QVERIFY(!closed.hasOrder);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM orders")), qint64(0));

        CartLine lying = lineOf(m_pizza, 2000);
        lying.prepared = false;   // lo decide la base, no el llamador
        const CheckoutResult mixed = sell({lying, lineOf(m_cola, 1000)}, ServiceType::takeaway(),
                                          QString(100, QLatin1Char('a')));
        QVERIFY2(mixed.ok, qPrintable(mixed.error));
        QVERIFY(mixed.hasOrder);
        QCOMPARE(scalar(QStringLiteral("SELECT SUM(prepared) FROM sale_items WHERE sale_id = %1").arg(mixed.saleId)),
                 qint64(1));
        OrderService orders(Database::connection());
        const QVector<Order> pending = orders.orders().pending();
        QCOMPARE(pending.size(), 1);
        QCOMPARE(pending.first().service, ServiceType::takeaway());
        QCOMPARE(pending.first().note.size(), 80);
        QCOMPARE(pending.first().lines.size(), 1);
        QCOMPARE(pending.first().lines.first().qtyMilli, qint64(2000));
        QCOMPARE(stockOf(m_pizza), qint64(18000));

        QString error;
        QVERIFY(orders.deliver(mixed.orderId, m_cashier.userId, &error));
        QVERIFY(!orders.deliver(mixed.orderId, m_cashier.userId, &error));
        QCOMPARE(orders.orders().deliveredToday(50).size(), 1);
        QVERIFY(orders.undeliver(mixed.orderId, m_cashier.userId, &error));
        QCOMPARE(orders.orders().pending().size(), 1);
    }

    void insufficientPortionsWarns()
    {
        SaleService sales(Database::connection());
        const CheckoutResult r = sales.checkout({lineOf(m_pizza, 25000)}, 0, {cashPay(1000000)}, m_admin.userId);
        QVERIFY(!r.ok);
        QCOMPARE(r.stockIssues.size(), 1);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM orders")), qint64(0));
    }

    void portionsAndWaste()
    {
        QVERIFY(sell({lineOf(m_pizza, 3000)}).ok);
        MarketService market(Database::connection());
        QString error;
        int count = -1;
        // No mas de lo que hay: no se registra nada (ni la primera linea).
        QVERIFY(!market.registerWaste({{m_pizza.id, 2000, QString()}, {m_pizza.id, 16000, QString()}},
                                      m_cashier.userId, &count, &error));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM waste")), qint64(0));
        QCOMPARE(stockOf(m_pizza), qint64(17000));
        QVERIFY2(market.registerWaste({{m_cola.id, 0, QString()}, {m_pizza.id, 2000, QStringLiteral("Quemada")}},
                                      m_cashier.userId, &count, &error),
                 qPrintable(error));
        QCOMPARE(count, 1);
        QCOMPARE(scalar(QStringLiteral("SELECT total_cents FROM waste WHERE session_id IS NOT NULL AND user_id = %1")
                            .arg(m_cashier.userId)),
                 qint64(12000));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE type = 'adjust' AND detail = 'waste'")),
                 qint64(1));

        const PortionRow row = market.portions().first();
        QCOMPARE(row.stockMilli, qint64(15000));
        QCOMPARE(row.producedMilli, qint64(20000));
        QCOMPARE(row.soldMilli, qint64(3000));
        QCOMPARE(row.wastedMilli, qint64(2000));
        QCOMPARE(market.activity().size(), 2);
        QCOMPARE(market.activity().first().kind, MovementDetail::waste());

        QVERIFY(!market.registerWaste({{m_cola.id, 1000, QString()}}, m_cashier.userId, &count, &error));
        QVERIFY(!market.addPortions(m_cola.id, 1000, QString(), m_cashier.userId, &error));
        QVERIFY(!market.addPortions(m_pizza.id, 1000, QString(), 9999, &error));

        const QDate today = QDate::currentDate();
        ReportService reports(Database::connection());
        const ReportSummary s = reports.summary(today, today);
        QCOMPARE(s.wasteCost, qint64(12000));
        QCOMPARE(s.netProfit, s.profit - s.expenses - 12000);
        QCOMPARE(reports.byPeriod(today, today, ReportGroup::Day).first().waste, qint64(12000));
    }

    void cashierSeesNoCosts()
    {
        MarketController cashier(Database::connection(), &m_cashier);
        cashier.refresh();
        QCOMPARE(cashier.portions().size(), 1);
        QVERIFY(cashier.portions().first().toMap().value(QStringLiteral("costText")).toString().isEmpty());
        QVERIFY(cashier.addPortions(m_pizza.id, QStringLiteral("5"), QString()).value(QStringLiteral("ok")).toBool());
        QVERIFY(!cashier.saveSettings({{QStringLiteral("kitchenTicket"), false}}).value(QStringLiteral("ok")).toBool());

        MarketController admin(Database::connection(), &m_admin);
        admin.refresh();
        QCOMPARE(admin.portions().first().toMap().value(QStringLiteral("costText")).toString(), QStringLiteral("60.00"));
    }

    void menuAndContainer()
    {
        MarketController ctrl(Database::connection(), &m_admin);
        ctrl.refresh();
        QAbstractItemModel *menu = ctrl.menu();
        // Cada pestana con lo suyo: mercado y cafeteria.
        QCOMPARE(menu->rowCount(), 1);
        QCOMPARE(role(menu, 0, "name").toString(), QStringLiteral("Cola"));
        QCOMPARE(role(menu, 0, "portionsText").toString(), QString());
        ctrl.setArea(QStringLiteral("cafe"));
        QCOMPARE(menu->rowCount(), 1);
        QCOMPARE(role(menu, 0, "portionsText").toString(), QStringLiteral("20"));
        QSignalSpy resets(menu, &QAbstractItemModel::modelReset);
        QSignalSpy changes(menu, &QAbstractItemModel::dataChanged);
        QVERIFY(ctrl.addPortions(m_pizza.id, QStringLiteral("1"), QString()).value(QStringLiteral("ok")).toBool());
        QCOMPARE(resets.size(), 0);
        QCOMPARE(changes.size(), 1);

        // Sin raciones desaparece; con una vuelve.
        QSqlQuery(Database::connection()).exec(QStringLiteral("UPDATE products SET stock_milli = 0 WHERE id = %1").arg(m_pizza.id));
        ctrl.refresh();
        QCOMPARE(menu->rowCount(), 0);
        QVERIFY(ctrl.addPortions(m_pizza.id, QStringLiteral("1"), QString()).value(QStringLiteral("ok")).toBool());
        QCOMPARE(menu->rowCount(), 1);

        // El boton se quita y se pone desde la lista, sin recargarla.
        ProductController products(Database::connection(), &m_admin);
        products.setArea(QStringLiteral("cafe"));
        products.reload();
        QSignalSpy listReset(products.products(), &QAbstractItemModel::modelReset);
        QVERIFY(products.setInMenu(m_pizza.id, false).value(QStringLiteral("ok")).toBool());
        QCOMPARE(listReset.size(), 0);
        QVERIFY(!role(products.products(), 0, "inMenu").toBool());
        ctrl.refresh();
        QCOMPARE(menu->rowCount(), 0);
        QVERIFY(products.setInMenu(m_pizza.id, true).value(QStringLiteral("ok")).toBool());
        ctrl.refresh();
        QCOMPARE(menu->rowCount(), 1);
        Session cashier = m_admin;
        cashier.role = Role::cashier();
        ProductController denied(Database::connection(), &cashier);
        QVERIFY(!denied.setInMenu(m_pizza.id, false).value(QStringLiteral("ok")).toBool());

        QCOMPARE(ctrl.containerChoices().size(), 2);   // Sin envase + Cola
        QVERIFY(!ctrl.saveSettings({{QStringLiteral("containerProductId"), m_pizza.id}})
                     .value(QStringLiteral("ok")).toBool());
        QVERIFY(ctrl.saveSettings({{QStringLiteral("containerProductId"), m_cola.id}})
                    .value(QStringLiteral("ok")).toBool());
        QCOMPARE(ctrl.settings().value(QStringLiteral("containerName")).toString(), QStringLiteral("Cola"));
        // Guardar "la misma del ticket" (impresora vacia) tambien tiene que funcionar.
        QVERIFY(ctrl.saveSettings({{QStringLiteral("kitchenPrinter"), QString()}})
                    .value(QStringLiteral("ok")).toBool());
        QVERIFY(ProductService(Database::connection()).setActive(m_cola.id, false, nullptr));
        ctrl.refresh();
        QCOMPARE(ctrl.settings().value(QStringLiteral("containerProductId")).toInt(), 0);
    }

    void refundBeforeDelivery()
    {
        const CheckoutResult r = sell({lineOf(m_pizza, 2000), lineOf(m_cola, 1000)});
        QVERIFY(r.ok);
        QVERIFY(refundLine(r.saleId, m_pizza, 1000).ok);
        QCOMPARE(orderStatus(r.orderId), OrderStatus::pending());
        QCOMPARE(OrderService(Database::connection()).orders().pending().first().lines.first().qtyMilli, qint64(1000));
        QVERIFY(refundLine(r.saleId, m_pizza, 1000).ok);
        QCOMPARE(orderStatus(r.orderId), OrderStatus::cancelled());   // no queda elaboracion
        QCOMPARE(stockOf(m_pizza), qint64(20000));
        QCOMPARE(scalar(QStringLiteral("SELECT status = 'completed' FROM sales")), qint64(1));
    }

    // Lo roto o vencido (ajuste con ese motivo) resta ganancia una sola vez; un conteo no.
    void adjustLosses()
    {
        InventoryService inv(Database::connection());
        MarketService market(Database::connection());
        QString error;
        const QDate today = QDate::currentDate();
        const auto loss = [&today]() { return ReportService(Database::connection()).summary(today, today).lossCost; };
        const QString broken = QStringLiteral("Rotura o vencido");
        const auto count = [&](qint64 qty, const QString &reason, const QString &note = QString()) {
            return inv.adjustToCounted(m_cola.id, qty, reason, note, m_admin.userId, &error);
        };

        QVERIFY(count(9000, QStringLiteral("Conteo físico")));
        QVERIFY(count(8000, QStringLiteral("Consumo interno")));
        QVERIFY(count(7000, QStringLiteral("Otro"), QStringLiteral("Merma")));   // el motivo es Otro
        QCOMPARE(loss(), qint64(0));

        QVERIFY(count(5000, broken, QStringLiteral("se cayó: dos latas")));
        QCOMPARE(loss(), qint64(16000));
        m_cola.costCents = 9000;   // el costo de hoy no cambia lo ya anotado
        QVERIFY2(ProductService(Database::connection()).save(m_cola, &error), qPrintable(error));
        QCOMPARE(loss(), qint64(16000));
        // Ajuste de una version anterior: sin costo guardado, vale el actual.
        QVERIFY(exec(QStringLiteral("UPDATE stock_movements SET cost_cents = NULL WHERE note LIKE 'Rotura%'")));
        QCOMPARE(loss(), qint64(18000));
        QVERIFY(count(6000, broken));   // solo se rompio una: se corrige con el mismo motivo
        QCOMPARE(loss(), qint64(9000));

        // La merma de elaboracion ya cuenta por su lado, aunque el motivo se llame igual.
        WasteItem w;
        w.productId = m_pizza.id;
        w.qtyMilli = 1000;
        w.reason = QStringLiteral("Merma");
        QVERIFY(market.registerWaste({w}, m_admin.userId, nullptr, &error));
        const ReportSummary s = ReportService(Database::connection()).summary(today, today);
        QCOMPARE(s.lossCost, qint64(9000));
        QCOMPARE(s.wasteCost, qint64(6000));
        QCOMPARE(s.netProfit, qint64(-15000));
    }

    void refundAfterDelivery()
    {
        const CheckoutResult r = sell({lineOf(m_pizza, 2000), lineOf(m_cola, 1000)});
        QVERIFY(r.ok);
        OrderService orders(Database::connection());
        QString error;
        QVERIFY(orders.deliver(r.orderId, m_cashier.userId, &error));
        SaleRefundState st;
        QVERIFY(RefundService(Database::connection()).state(r.saleId, &st));
        QVERIFY(st.foodDelivered);

        RefundRequest req;
        req.saleId = r.saleId;
        req.all = true;
        req.reason = QStringLiteral("Prueba");
        req.userId = req.authorizedBy = m_admin.userId;
        QVERIFY(RefundService(Database::connection()).refund(req).ok);
        QCOMPARE(orderStatus(r.orderId), OrderStatus::delivered());
        QCOMPARE(stockOf(m_pizza), qint64(18000));   // la comida ya salio
        QCOMPARE(stockOf(m_cola), qint64(10000));    // lo cerrado vuelve
        // Solo se recupera el costo de lo que volvio; las dos pizzas son perdida.
        QCOMPARE(scalar(QStringLiteral("SELECT cost_cents FROM refunds")), qint64(8000));
        QVERIFY(!orders.undeliver(r.orderId, m_cashier.userId, &error));
    }

    void kindChangeNeedsZeroStock()
    {
        ProductService ps(Database::connection());
        QString error;
        Product p;
        QVERIFY(ps.products().get(m_cola.id, &p));
        p.kind = ProductKind::prepared();
        QVERIFY(!ps.save(p, &error));   // no cambia de area
        QVERIFY(!error.isEmpty());
        // Dentro de la cafeteria (cerrado -> elaborado) solo sin existencias.
        QVERIFY(exec(QStringLiteral("UPDATE products SET shelf = 'cafe' WHERE id = %1").arg(p.id)));
        p.area = QStringLiteral("cafe");
        QVERIFY(!ps.save(p, &error));
        QVERIFY(exec(QStringLiteral("UPDATE products SET stock_milli = 0 WHERE id = %1").arg(p.id)));
        QVERIFY2(ps.save(p, &error), qPrintable(error));
    }

    void editions()
    {
        SaleController shop(Database::connection(), &m_admin);
        shop.setMarketEdition(false);
        QVERIFY(shop.addByCode(QStringLiteral("P1")).value(QStringLiteral("notFound")).toBool());
        QVERIFY(!shop.addProduct(m_pizza.id).value(QStringLiteral("ok")).toBool());
        shop.setSearchText(QStringLiteral("Pizza"));
        QCOMPARE(shop.searchResults()->rowCount(), 0);
        ProductController products(Database::connection(), &m_admin);
        products.setMarketEdition(false);
        products.reload();
        QCOMPARE(products.products()->rowCount(), 1);

        MarketController shopMarket(Database::connection(), &m_admin);
        shopMarket.setMarketEdition(false);
        shopMarket.refresh();
        QCOMPARE(shopMarket.menu()->rowCount(), 1);
        QVERIFY(shopMarket.leftovers().isEmpty());
        QVERIFY(!shopMarket.hasLeftovers());

        SaleController market(Database::connection(), &m_admin);
        market.setMarketEdition(true);
        market.setArea(QStringLiteral("cafe"));
        QVERIFY(!market.hasPrepared());
        QVERIFY(market.addByCode(QStringLiteral("P1")).value(QStringLiteral("ok")).toBool());
        QVERIFY(market.hasPrepared());
        QCOMPARE(role(market.cart(), 0, "prepared").toBool(), true);
        market.setService(ServiceType::takeaway());
        market.setOrderNote(QStringLiteral("sin cebolla"));
        market.refreshCurrencies();
        const QVariantMap r = market.checkout({{QStringLiteral("cash"), QStringLiteral("150")}});
        QVERIFY2(r.value(QStringLiteral("ok")).toBool(), qPrintable(r.value(QStringLiteral("error")).toString()));
        QCOMPARE(r.value(QStringLiteral("orderNumber")).toInt(), 1);
        QCOMPARE(market.service(), ServiceType::here());
        QVERIFY(market.orderNote().isEmpty());

        market.setArea(QStringLiteral("market"));
        market.addByCode(QStringLiteral("C1"));
        market.setService(ServiceType::takeaway());
        market.removeLine(0);
        QCOMPARE(market.service(), ServiceType::here());
    }

    // El envase puesto con el boton sale de la cuenta cuando ya no queda comida.
    void containerLeavesWithTheFood()
    {
        SaleController sale(Database::connection(), &m_admin);
        sale.setMarketEdition(true);
        QSignalSpy removed(&sale, &SaleController::containerRemoved);
        const auto okOf = [](const QVariantMap &r) { return r.value(QStringLiteral("ok")).toBool(); };
        // La pizza es de la cafeteria; el envase y la cola, del mercado (van primero en la cuenta).
        const auto pizza = [&]() {
            sale.setArea(QStringLiteral("cafe"));
            return okOf(sale.addProduct(m_pizza.id));
        };
        const auto cola = [&](const QString &q = QStringLiteral("1")) {
            sale.setArea(QStringLiteral("market"));
            return okOf(sale.addProduct(m_cola.id, q));
        };
        const auto rowOf = [&sale](const char *name) {
            for (int i = 0; i < sale.cart()->rowCount(); ++i) {
                if (role(sale.cart(), i, "name").toString() == QLatin1String(name))
                    return i;
            }
            return -1;
        };
        const auto qty = [&](const char *name) { return role(sale.cart(), rowOf(name), "qtyText").toString(); };

        // Sin comida no hay boton.
        QVERIFY(!okOf(sale.addContainer(m_cola.id)));

        // Solo envase (dos veces y con +): sale entero.
        QVERIFY(pizza());
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        QVERIFY(okOf(sale.changeQty(rowOf("Cola"), 1)));
        QCOMPARE(qty("Cola"), QStringLiteral("3"));
        sale.removeLine(rowOf("Pizza"));
        QCOMPARE(sale.cart()->rowCount(), 0);
        QCOMPARE(removed.size(), 1);

        // Mezclado: la unidad vendida a mano se queda.
        QVERIFY(pizza());
        QVERIFY(cola());
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        sale.removeLine(rowOf("Pizza"));
        QCOMPARE(sale.cart()->rowCount(), 1);
        QCOMPARE(qty("Cola"), QStringLiteral("1"));
        QCOMPARE(removed.size(), 2);

        // Al bajar la cantidad se descuenta primero el envase; lo de mano queda.
        sale.clearCart();
        QVERIFY(!okOf(sale.addContainer(m_cola.id)));
        QVERIFY(pizza());
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        QVERIFY(cola(QStringLiteral("2")));
        QVERIFY(okOf(sale.setQty(rowOf("Cola"), QStringLiteral("2"))));
        sale.removeLine(rowOf("Pizza"));
        QCOMPARE(qty("Cola"), QStringLiteral("2"));
        QCOMPARE(removed.size(), 2);   // ya no quedaba envase

        // Volver a "aqui" no toca el envase; vaciar la cuenta olvida lo contado.
        sale.clearCart();
        QVERIFY(pizza());
        sale.setService(ServiceType::takeaway());
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        sale.setService(ServiceType::here());
        QCOMPARE(sale.cart()->rowCount(), 2);
        sale.clearCart();
        QVERIFY(cola());
        QVERIFY(pizza());
        sale.removeLine(rowOf("Pizza"));
        QCOMPARE(qty("Cola"), QStringLiteral("1"));
        QCOMPARE(removed.size(), 2);

        // Cobrar tambien lo olvida.
        QVERIFY(pizza());
        QVERIFY(okOf(sale.addContainer(m_cola.id)));
        sale.refreshCurrencies();
        QVERIFY(okOf(sale.checkout({{QStringLiteral("cash"), QStringLiteral("1000")}})));
        QVERIFY(cola());
        QVERIFY(pizza());
        sale.removeLine(rowOf("Pizza"));
        QCOMPARE(qty("Cola"), QStringLiteral("1"));
        QCOMPARE(removed.size(), 2);
    }

    void kitchenTicketAndPrinting()
    {
        const CheckoutResult r = sell({lineOf(m_pizza, 2000), lineOf(m_cola, 1000)}, ServiceType::takeaway(),
                                      QStringLiteral("bien tostada"));
        QVERIFY(r.ok);
        SaleDetail d;
        QVERIFY(SaleRepository(Database::connection()).load(r.saleId, &d));

        const QStringList kitchen = TicketFormatter::formatKitchen(d, 32);
        const QString all = kitchen.join(QLatin1Char('\n'));
        QVERIFY(kitchen.first() == TicketFormatter::large(QStringLiteral("PEDIDO 1")));
        QVERIFY(all.contains(QStringLiteral("PARA LLEVAR")));
        QVERIFY(all.contains(QStringLiteral("2 x Pizza")));
        QVERIFY(all.contains(QStringLiteral("bien tostada")));
        QVERIFY(!all.contains(QStringLiteral("Cola")));
        QVERIFY(!all.contains(QStringLiteral("150.00")));

        const QStringList ticket = TicketFormatter::format(d, TicketInfo(), 32);
        QVERIFY(ticket.contains(TicketFormatter::large(QStringLiteral("PEDIDO 1"))));
        QVERIFY(ticket.contains(TicketFormatter::large(QStringLiteral("PARA LLEVAR"))));
        for (const QString &l : TicketFormatter::plain(ticket, 32))
            QVERIFY(!l.contains(QChar(TicketFormatter::LargeMark)) && l.size() <= 32);

        QTemporaryDir dir;
        QString error;
        for (int paper : {58, 80}) {
            const QString path = dir.filePath(QStringLiteral("comanda%1.pdf").arg(paper));
            QVERIFY2(TicketPrinter::exportPdf(kitchen, paper, path, &error), qPrintable(error));
            QVERIFY(QFile(path).size() > 500);
            if (!qEnvironmentVariableIsEmpty("POS_KEEP_PDF")) {
                const QString keep = QString::fromLocal8Bit(qgetenv("POS_KEEP_PDF"));
                QFile::copy(path, keep + QStringLiteral("/comanda%1.pdf").arg(paper));
                TicketPrinter::exportPdf(ticket, paper, keep + QStringLiteral("/pedido%1.pdf").arg(paper), &error);
            }
        }

        TicketController ctrl(Database::connection(), &m_cashier);
        ctrl.reloadSettings();
        // Fecha imposible: la prueba no puede pisar una comanda real de la carpeta de tickets.
        QVERIFY(exec(QStringLiteral("UPDATE orders SET order_day = '2000-01-01'")));
        const QVariantMap out = ctrl.emitKitchen(r.orderId);
        QVERIFY2(out.value(QStringLiteral("ok")).toBool(), qPrintable(out.value(QStringLiteral("error")).toString()));
        QVERIFY(out.value(QStringLiteral("path")).toString().endsWith(QStringLiteral("comanda_2000-01-01_1.pdf")));
        QFile::remove(out.value(QStringLiteral("path")).toString());
        QVERIFY(ctrl.previewText(r.saleId).contains(QStringLiteral("PEDIDO 1")));
        QVERIFY(!ctrl.previewText(r.saleId).contains(QChar(TicketFormatter::LargeMark)));
    }

    void migratesFromVersion7()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        const QStringList scripts = {"001_init", "002_inventory", "003_cash", "004_users", "005_refunds",
                                     "006_credit_expenses", "007_suppliers_purchases"};
        for (const QString &name : scripts) {
            QFile f(QStringLiteral(":/sql/%1.sql").arg(name));
            QVERIFY(f.open(QIODevice::ReadOnly));
            for (const QString &s : Migrator::splitStatements(QString::fromUtf8(f.readAll())))
                QVERIFY2(exec(s), qPrintable(s));
        }
        QVERIFY(exec(QStringLiteral("PRAGMA user_version = 7")));
        QVERIFY(exec(QStringLiteral("INSERT INTO products (id, code, name, price_cents, stock_milli) "
                                    "VALUES (1, '9', 'Viejo', 500, 4000)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO cash_sessions (id, opened_by, opening_cents) VALUES (1, 1, 0)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO sales (id, number, session_id, user_id, subtotal_cents, total_cents) "
                                    "VALUES (1, 1, 1, 1, 500, 500)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO sale_items (sale_id, product_id, product_name, qty_milli, price_cents, "
                                    "cost_cents, line_total_cents) VALUES (1, 1, 'Viejo', 1000, 500, 300, 500)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO stock_movements (product_id, type, qty_milli, user_id) "
                                    "VALUES (1, 'sale', -1000, 1)")));

        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        QCOMPARE(Migrator::currentVersion(Database::connection()), Migrator::latestVersion());
        QCOMPARE(text(QStringLiteral("SELECT kind || in_menu || stock_milli FROM products")), QStringLiteral("closed04000"));
        QCOMPARE(scalar(QStringLiteral("SELECT prepared FROM sale_items")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE detail IS NULL")), qint64(1));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM orders") ), qint64(0));
        QCOMPARE(SettingsRepository(Database::connection()).value(QStringLiteral("theme")), QStringLiteral("dark"));
    }
};

QTEST_MAIN(TstMarket)
#include "tst_market.moc"
