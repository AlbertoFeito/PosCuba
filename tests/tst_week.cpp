#include <QtTest>

#include <QMap>
#include <QSqlError>
#include <QSqlQuery>

#include <random>

#include "core/Area.h"
#include "core/SaleCalculator.h"
#include "core/services/CashService.h"
#include "core/services/CustomerService.h"
#include "core/services/InventoryService.h"
#include "core/services/MarketService.h"
#include "core/services/OrderService.h"
#include "core/services/ProductService.h"
#include "core/services/PurchaseService.h"
#include "core/services/RefundService.h"
#include "core/services/ReportService.h"
#include "core/services/SaleService.h"
#include "core/services/SupplierService.h"
#include "core/services/SupplyService.h"
#include "data/Database.h"
#include "data/Migrator.h"

// Una semana de trabajo al azar en las dos areas. Cada operacion se anota tambien en unas cuentas
// aparte (muy simples) y al cerrar cada dia todo tiene que coincidir con lo que dice el programa.
class TstWeek : public QObject
{
    Q_OBJECT

    std::mt19937 m_rng;
    int m_admin = 0;
    int m_cashier = 0;
    int m_customer = 0;
    int m_supplier = 0;
    QVector<Product> m_sale;      // vendibles de las dos areas
    QVector<int> m_supplies;
    QMap<int, qint64> m_stock;    // cuentas aparte
    QMap<int, bool> m_seen;       // operaciones que salieron bien al menos una vez
    qint64 m_cash = 0;
    qint64 m_debt = 0;
    qint64 m_owed = 0;            // a proveedores
    qint64 m_total = 0;
    qint64 m_cafe = 0;
    qint64 m_cost = 0;
    qint64 m_waste = 0;
    qint64 m_loss = 0;
    struct Sold { int id; bool open; };
    QVector<Sold> m_sales;

    int pick(int n) { return int(m_rng() % quint32(n)); }
    static qint64 cost(qint64 qty, qint64 unit) { return (qty * unit + 500) / 1000; }
    static qint64 scalar(const QString &sql)
    {
        QSqlQuery q(Database::connection());
        return q.exec(sql) && q.next() ? q.value(0).toLongLong() : -999999;
    }
    static QSqlDatabase db() { return Database::connection(); }
    static Product load(int id)
    {
        Product p;
        ProductRepository(db()).get(id, &p);
        return p;
    }

    void product(const QString &name, const QString &kind, const QString &area, qint64 price, qint64 unitCost,
                 const QString &unit = QStringLiteral("u"))
    {
        Product p;
        p.code = QStringLiteral("K%1").arg(m_sale.size() + m_supplies.size() + 1);
        p.name = name;
        p.kind = kind;
        p.area = area;
        p.priceCents = price;
        p.costCents = unitCost;
        p.unit = unit;
        QString error;
        QVERIFY2(ProductService(db()).save(p, &error), qPrintable(error));
        m_stock[p.id] = 0;
        if (p.isSupply())
            m_supplies << p.id;
        else
            m_sale << load(p.id);
    }

    void sell()
    {
        QVector<CartLine> lines;
        for (int i = 1 + pick(4); i > 0; --i) {
            const Product p = load(m_sale.at(pick(m_sale.size())).id);
            CartLine l;
            l.productId = p.id;
            l.name = p.name;
            l.unit = p.unit;
            l.priceCents = p.priceCents;
            l.costCents = p.costCents;
            l.area = p.area;
            l.prepared = p.isPrepared();
            l.qtyMilli = p.unit == QLatin1String("u") ? 1000 * (1 + pick(4)) : 250 * (1 + pick(9));
            lines << l;
        }
        const qint64 subtotal = SaleCalculator::subtotal(lines);
        const qint64 discount = pick(4) == 0 ? SaleCalculator::percentOf(subtotal, 100 * (1 + pick(20))) : 0;
        const qint64 total = subtotal - discount;
        const qint64 credit = pick(5) == 0 ? total / 3 : 0;
        const qint64 transfer = pick(3) == 0 ? (total - credit) / 2 : 0;
        const qint64 cash = total - credit - transfer;
        const qint64 change = credit > 0 ? 0 : pick(3) * 1000;
        QVector<Payment> pays;
        const auto pay = [&pays](const QString &method, qint64 amount) {
            Payment p;
            p.method = method;
            p.currency = QStringLiteral("CUP");
            p.amountCents = amount;
            pays << p;
        };
        pay(PaymentMethod::cash(), cash + change);
        pay(PaymentMethod::transfer(), transfer);
        pay(PaymentMethod::credit(), credit);

        QMap<int, qint64> need;
        for (const CartLine &l : lines)
            need[l.productId] += l.qtyMilli;
        bool enough = true;
        for (auto it = need.constBegin(); it != need.constEnd(); ++it)
            enough = enough && it.value() <= m_stock.value(it.key());

        const CheckoutResult r = SaleService(db()).checkout(lines, discount, pays, m_cashier, credit > 0 ? m_customer : 0,
                                                            pick(2) ? ServiceType::here() : ServiceType::takeaway(), QString());
        QVERIFY2(r.ok == enough, qPrintable(r.error));   // se vende si y solo si alcanza
        if (!r.ok)
            return;
        m_seen[0] = true;
        QCOMPARE(r.change, change);
        qint64 cafe = 0;
        for (const CartLine &l : lines) {
            m_stock[l.productId] -= l.qtyMilli;
            m_cost += cost(l.qtyMilli, l.costCents);
            if (l.area == Area::cafe())
                cafe += SaleCalculator::lineTotal(l);
        }
        m_cash += cash;
        m_debt += credit;
        m_total += total;
        m_cafe += cafe - (subtotal > 0 ? qRound64(double(discount) * double(cafe) / double(subtotal)) : 0);
        m_sales << Sold{r.saleId, true};
        QCOMPARE(r.hasOrder, scalar(QStringLiteral("SELECT COUNT(*) FROM sale_items WHERE prepared = 1 AND sale_id = %1")
                                        .arg(r.saleId)) > 0);
    }

    void refund()
    {
        if (m_sales.isEmpty())
            return;
        Sold &sold = m_sales[pick(m_sales.size())];
        SaleRefundState st;
        QVERIFY(RefundService(db()).state(sold.id, &st));
        RefundRequest req;
        req.saleId = sold.id;
        req.all = pick(2) == 0;
        req.restock = pick(3) != 0;
        req.method = st.customerId > 0 && pick(2) ? PaymentMethod::credit()
                     : pick(3) == 0 ? PaymentMethod::transfer() : PaymentMethod::cash();
        req.reason = QStringLiteral("Prueba");
        req.userId = m_cashier;
        req.authorizedBy = m_admin;
        for (const RefundableItem &i : st.items) {
            if (!req.all && pick(2) == 0)
                req.qtyByItem.insert(i.saleItemId, qMin<qint64>(i.availableMilli(), 1000));
        }
        const qint64 before = scalar(QStringLiteral("SELECT COALESCE(SUM(total_cents), 0) FROM refunds"));
        const RefundResult r = RefundService(db()).refund(req);
        if (!r.ok) {
            QVERIFY2(!sold.open || !req.all || r.error.contains(QStringLiteral("efectivo")), qPrintable(r.error));
            return;
        }
        m_seen[1] = true;
        QCOMPARE(scalar(QStringLiteral("SELECT COALESCE(SUM(total_cents), 0) FROM refunds")) - before, r.total);
        QCOMPARE(scalar(QStringLiteral("SELECT SUM(amount_cents) FROM refund_items WHERE refund_id = %1").arg(r.refundId)),
                 r.total);
        for (const RefundableItem &i : st.items) {
            const qint64 q = req.all ? i.availableMilli() : req.qtyByItem.value(i.saleItemId);
            if (req.restock && !(i.prepared && st.foodDelivered)) {
                m_stock[i.productId] += q;
                m_cost -= cost(q, i.costCents);   // lo que no vuelve es perdida
            }
        }
        m_cafe -= scalar(QStringLiteral("SELECT COALESCE(SUM(ri.amount_cents), 0) FROM refund_items ri JOIN sale_items i "
                                        "ON i.id = ri.sale_item_id WHERE i.shelf = 'cafe' AND ri.refund_id = %1").arg(r.refundId));
        m_total -= r.total;
        if (req.method == PaymentMethod::cash())
            m_cash -= r.total;
        else if (req.method == PaymentMethod::credit())
            m_debt -= r.total;
        m_seen[8] = m_seen.value(8) || req.method == PaymentMethod::credit();
        if (r.voided) {
            sold.open = false;
            // Al anular se ha devuelto exactamente lo cobrado.
            QCOMPARE(scalar(QStringLiteral("SELECT s.total_cents - (SELECT SUM(total_cents) FROM refunds WHERE sale_id = s.id) "
                                           "FROM sales s WHERE s.id = %1").arg(sold.id)), qint64(0));
        }
    }

    void kitchen()
    {
        QString error;
        const Product p = m_sale.at(pick(m_sale.size()));
        if (p.isPrepared()) {
            if (pick(3) > 0) {
                const qint64 q = 1000 * (1 + pick(25));
                QVERIFY2(MarketService(db()).addPortions(p.id, q, QString(), m_cashier, &error), qPrintable(error));
                m_stock[p.id] += q;
            } else {
                WasteItem w;
                w.productId = p.id;
                w.qtyMilli = 1000 * (1 + pick(3));
                const bool ok = MarketService(db()).registerWaste({w}, m_cashier, nullptr, &error);
                QCOMPARE(ok, w.qtyMilli <= m_stock.value(p.id));
                if (ok) {
                    m_seen[2] = true;
                    m_stock[p.id] -= w.qtyMilli;
                    m_waste += cost(w.qtyMilli, load(p.id).costCents);
                }
            }
        }
        const QVector<Order> pending = OrderService(db()).orders().pending();
        if (!pending.isEmpty() && pick(2)) {
            const Order o = pending.at(pick(pending.size()));
            QVERIFY(!o.lines.isEmpty());   // nunca un pedido pendiente sin nada que elaborar
            QVERIFY2(OrderService(db()).deliver(o.id, m_cashier, &error), qPrintable(error));
            m_seen[3] = true;
            if (pick(6) == 0)
                QVERIFY2(OrderService(db()).undeliver(o.id, m_cashier, &error), qPrintable(error));
        }
        const int supply = m_supplies.at(pick(m_supplies.size()));
        const qint64 q = 500 * (1 + pick(6));
        SupplyService s(db());
        if (pick(4) > 0) {
            const bool ok = s.takeOut(supply, q, QString(), m_cashier, &error);
            QCOMPARE(ok, q <= m_stock.value(supply));
            if (ok)
                m_stock[supply] -= q;
        } else {
            const bool ok = s.giveBack(supply, q, QString(), m_cashier, &error);
            QCOMPARE(ok, q <= -scalar(QStringLiteral("SELECT COALESCE(SUM(qty_milli), 0) FROM stock_movements WHERE flow = 'used' "
                                                     "AND product_id = %1").arg(supply)) + (ok ? q : 0));
            if (ok)
                m_stock[supply] += q;
        }
    }

    void move()
    {
        QString error;
        const Product p = load(m_sale.at(pick(m_sale.size())).id);
        if (p.isPrepared())
            return;
        const qint64 q = 1000 * (1 + pick(5));
        SupplyService s(db());
        if (p.area == Area::market() && pick(2)) {
            MoveRequest r;
            r.productId = p.id;
            r.supplyId = m_supplies.at(pick(m_supplies.size()));
            r.outMilli = q;
            r.inMilli = q * 2;
            const bool ok = s.moveToSupply(r, m_cashier, nullptr, &error);
            QCOMPARE(ok, q <= m_stock.value(p.id));
            if (ok) {
                m_seen[4] = true;
                m_stock[p.id] -= r.outMilli;
                m_stock[r.supplyId] += r.inMilli;
            }
        } else if (p.twinId > 0) {
            TransferRequest r;
            r.productId = p.id;
            r.qtyMilli = q;
            const bool ok = s.transfer(r, m_cashier, nullptr, &error);
            QCOMPARE(ok, q <= m_stock.value(p.id));
            if (ok) {
                m_seen[5] = true;
                m_stock[p.id] -= q;
                m_stock[p.twinId] += q;
            }
        }
    }

    void buy()
    {
        QString error;
        PurchaseService service(db());
        if (pick(5) == 0 && scalar(QStringLiteral("SELECT COUNT(*) FROM purchases")) > 0) {
            const int id = int(scalar(QStringLiteral("SELECT MAX(id) FROM purchases")));
            Purchase p;
            service.purchases().get(id, &p);
            const QVector<PurchaseItem> items = service.purchases().items(id);
            if (service.voidPurchase(id, m_admin, &error)) {
                m_seen[6] = true;
                m_owed -= p.totalCents;
                for (const PurchaseItem &i : items)
                    m_stock[i.productId] -= i.qtyMilli;
            }
            return;
        }
        PurchaseDraft d;
        d.supplierId = m_supplier;
        d.date = QDate::currentDate();
        d.method = PaymentMethod::transfer();
        qint64 total = 0;
        for (int id : m_stock.keys()) {
            const Product p = load(id);
            if (p.isPrepared() || pick(3) > 0)
                continue;
            PurchaseLine l;
            l.productId = id;
            l.qtyMilli = 1000 * (6 + pick(30));
            l.costCents = p.costCents + pick(300);
            l.updateCost = pick(2) == 0;
            d.lines << l;
            total += cost(l.qtyMilli, l.costCents);
        }
        if (d.lines.isEmpty())
            return;
        d.paidCents = pick(2) ? qBound<qint64>(0, m_owed + total, total / 2) : 0;   // con saldo a favor se paga menos
        QVERIFY2(service.save(d, m_admin, nullptr, &error), qPrintable(error));
        m_owed += total - d.paidCents;
        for (const PurchaseLine &l : d.lines)
            m_stock[l.productId] += l.qtyMilli;
    }

    void money()
    {
        QString error;
        CashService cash(db());
        if (m_debt > 0 && pick(2)) {
            const qint64 pay = qMin<qint64>(m_debt, 5000 + pick(20000));
            QVERIFY2(CustomerService(db()).registerPayment(m_customer, pay, PaymentMethod::cash(), QString(), m_cashier, &error),
                     qPrintable(error));
            m_seen[7] = true;
            m_debt -= pay;
            m_cash += pay;
        } else {
            const qint64 amount = (pick(2) ? 1 : -1) * (1000 + pick(9000));
            if (cash.addMovement(amount, QStringLiteral("Prueba"), m_admin, &error))
                m_cash += amount;
        }
        const Product p = load(m_sale.at(pick(m_sale.size())).id);
        const qint64 counted = qMax<qint64>(0, p.stockMilli - 1000 * pick(3));
        if (counted != p.stockMilli) {
            const QString reason = InventoryService::adjustReasons().at(pick(InventoryService::adjustReasons().size()));
            QVERIFY(InventoryService(db()).adjustToCounted(p.id, counted, reason, pick(2) ? QStringLiteral("nota") : QString(),
                                                           m_admin, &error));
            if (InventoryService::lossReasons().contains(reason)) {
                m_seen[9] = true;
                m_loss += cost(p.stockMilli - counted, p.costCents);
            }
            m_stock[p.id] = counted;
        }
    }

    void check()
    {
        for (auto it = m_stock.constBegin(); it != m_stock.constEnd(); ++it) {
            const QString id = QString::number(it.key());
            QCOMPARE(load(it.key()).stockMilli, it.value());
            QVERIFY(it.value() >= 0);
            QCOMPARE(scalar(QStringLiteral("SELECT COALESCE(SUM(qty_milli), 0) FROM stock_movements WHERE product_id = ") + id),
                     it.value());
            QCOMPARE(scalar(QStringLiteral("SELECT COALESCE((SELECT stock_after_milli FROM stock_movements WHERE product_id = %1 "
                                           "ORDER BY id DESC LIMIT 1), 0)").arg(id)), it.value());
        }
        CashSession session;
        QVERIFY(CashService(db()).current(&session));
        QCOMPARE(CashService(db()).summary(session).expected.first().expectedCents, m_cash);

        const QDate today = QDate::currentDate();
        const ReportSummary s = ReportService(db()).summary(today.addDays(-1), today);
        QCOMPARE(s.total, m_total);
        QCOMPARE(s.cost, m_cost);
        QCOMPARE(s.profit, m_total - m_cost);
        QCOMPARE(s.wasteCost, m_waste);
        QCOMPARE(s.netProfit, m_total - m_cost - m_waste - m_loss);
        QCOMPARE(s.lossCost, m_loss);
        QCOMPARE(s.cafe.total, m_cafe);
        QCOMPARE(s.market.total + s.cafe.total, s.total);
        QCOMPARE(s.market.profit + s.cafe.profit, s.profit);
        QCOMPARE(s.cash + s.transfer + s.credit, s.total);
        qint64 periodTotal = 0;
        qint64 periodProfit = 0;
        qint64 periodLoss = 0;
        for (const PeriodRow &r : ReportService(db()).byPeriod(today.addDays(-1), today, ReportGroup::Day)) {
            periodTotal += r.total;
            periodProfit += r.profit;
            periodLoss += r.waste;
        }
        QCOMPARE(periodTotal, s.total);
        QCOMPARE(periodProfit, s.profit);
        QCOMPARE(periodLoss, m_waste + m_loss);

        Customer c;
        QVERIFY(CustomerService(db()).customers().get(m_customer, &c));
        QCOMPARE(c.balanceCents, m_debt);
        Supplier v;
        QVERIFY(SupplierService(db()).suppliers().get(m_supplier, &v));
        QCOMPARE(v.balanceCents, m_owed);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM pragma_foreign_key_check")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM sale_items i JOIN products p ON p.id = i.product_id "
                                       "WHERE i.shelf <> p.shelf OR p.area = 'kitchen'")), qint64(0));
    }

private slots:
    void week_data()
    {
        QTest::addColumn<int>("seed");
        for (int i = 1; i <= 12; ++i)
            QTest::newRow(qPrintable(QStringLiteral("semana %1").arg(i))) << i;
    }

    void week()
    {
        QFETCH(int, seed);
        m_rng.seed(quint32(seed));
        m_sale.clear();
        m_supplies.clear();
        m_stock.clear();
        m_sales.clear();
        m_debt = m_owed = m_total = m_cafe = m_cost = m_waste = m_loss = 0;

        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(Migrator::run(db(), &error), qPrintable(error));
        m_admin = int(scalar(QStringLiteral("SELECT id FROM users LIMIT 1")));
        QVERIFY(QSqlQuery(db()).exec(QStringLiteral(
            "INSERT INTO users (name, pin_hash, pin_salt, role) VALUES ('Caja', 'x', 'y', 'cashier')")));
        m_cashier = int(scalar(QStringLiteral("SELECT id FROM users WHERE name = 'Caja'")));
        Customer c;
        c.name = QStringLiteral("Cliente");
        QVERIFY2(CustomerService(db()).save(c, &error), qPrintable(error));
        m_customer = c.id;
        Supplier v;
        v.name = QStringLiteral("Proveedor");
        QVERIFY2(SupplierService(db()).save(v, &error), qPrintable(error));
        m_supplier = v.id;

        const QString closed = ProductKind::closed();
        const QString prepared = ProductKind::prepared();
        product(QStringLiteral("Refresco"), closed, Area::market(), 12033, 8011);
        product(QStringLiteral("Arroz"), closed, Area::market(), 25099, 18077, QStringLiteral("lb"));
        product(QStringLiteral("Pan"), closed, Area::market(), 5001, 3333);
        product(QStringLiteral("Pizza"), prepared, Area::cafe(), 15055, 6027);
        product(QStringLiteral("Batido"), prepared, Area::cafe(), 9099, 4001);
        product(QStringLiteral("Harina"), ProductKind::supply(), Area::cafe(), 0, 4007, QStringLiteral("kg"));
        product(QStringLiteral("Queso"), ProductKind::supply(), Area::cafe(), 0, 30013, QStringLiteral("lb"));
        if (QTest::currentTestFailed())
            return;
        int twin = 0;
        QVERIFY2(ProductService(db()).createTwin(m_sale.first().id, QString(), 15011, 0, &twin, &error), qPrintable(error));
        m_sale << load(twin);
        m_stock[twin] = 0;

        for (int day = 0; day < 7; ++day) {
            QVERIFY2(CashService(db()).open(100000, m_admin, nullptr, &error), qPrintable(error));
            m_cash = 100000;
            for (int i = 0; i < 60; ++i) {
                const int n = i < 4 ? 80 : pick(100);
                if (n < 45)
                    sell();
                else if (n < 55)
                    refund();
                else if (n < 75)
                    kitchen();
                else if (n < 88)
                    n % 2 == 0 ? buy() : move();
                else
                    money();
                if (QTest::currentTestFailed())
                    return;
            }
            check();
            if (QTest::currentTestFailed())
                return;
            CashSession closedSession;
            QVERIFY2(CashService(db()).close({{QStringLiteral("CUP"), m_cash}}, m_admin, &closedSession, &error), qPrintable(error));
            QCOMPARE(closedSession.expectedCents, closedSession.countedCents);
        }
    }

    // Entre todas las semanas se ha hecho cada operacion; si no, la prueba no estaria probando nada.
    void everythingHappened()
    {
        for (int op = 0; op <= 9; ++op)
            QVERIFY2(m_seen.value(op), qPrintable(QStringLiteral("operación %1 nunca se hizo").arg(op)));
    }

    void cleanupTestCase() { Database::close(); }
};

QTEST_GUILESS_MAIN(TstWeek)
#include "tst_week.moc"
