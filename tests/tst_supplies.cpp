#include <QtTest>

#include <QFile>
#include <QSqlQuery>
#include <QStandardPaths>

#include "controllers/InventoryController.h"
#include "controllers/ProductController.h"
#include "controllers/SaleController.h"
#include "controllers/SupplyController.h"
#include "core/HelpCatalog.h"
#include "core/services/CashService.h"
#include "core/services/InventoryService.h"
#include "core/services/MarketService.h"
#include "core/services/PricingService.h"
#include "core/services/ProductImportService.h"
#include "core/services/ProductService.h"
#include "core/services/PurchaseService.h"
#include "core/services/RefundService.h"
#include "core/services/ReportService.h"
#include "core/services/SaleService.h"
#include "core/services/SupplierService.h"
#include "core/services/SupplyService.h"
#include "data/Database.h"
#include "data/Migrator.h"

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
qint64 column(const char *name, int productId)
{
    return scalar(QStringLiteral("SELECT %1 FROM products WHERE id = %2").arg(QLatin1String(name)).arg(productId));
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
bool ok(const QVariantMap &r) { return r.value(QStringLiteral("ok")).toBool(); }
} // namespace

// Insumos de elaboracion: aparte de lo que se vende, con salidas anotadas y sin descuento doble.
class TstSupplies : public QObject
{
    Q_OBJECT

    Session m_admin;
    Session m_cashier;
    Product m_pizza;    // elaboracion: 150.00, costo 60.00, 20 raciones
    Product m_bread;    // "Pan" de venta: 50.00, costo 30.00, stock 10
    Product m_flour;    // insumo "Pan": costo 20.00, stock 0

    CheckoutResult sell(const QVector<CartLine> &lines, qint64 discount = 0)
    {
        return SaleService(Database::connection())
            .checkout(lines, discount, {cashPay(10000000)}, m_admin.userId, 0, ServiceType::here(), QString());
    }

    void stock(int productId, qint64 qtyMilli, qint64 cost = -1)
    {
        QString error;
        QVERIFY2(InventoryService(Database::connection())
                     .registerPurchase(productId, qtyMilli, cost, cost >= 0, QString(), m_admin.userId, &error),
                 qPrintable(error));
    }

    Product make(const QString &code, const QString &name, const QString &kind, qint64 price, qint64 cost)
    {
        Product p;
        p.code = code;
        p.name = name;
        p.kind = kind;
        p.priceCents = price;
        p.costCents = cost;
        QString error;
        if (!ProductService(Database::connection()).save(p, &error))
            qWarning() << error;
        return p;
    }

    Product reload(const Product &p)
    {
        Product out;
        ProductRepository(Database::connection()).get(p.id, &out);
        return out;
    }

    static void runScripts(const QStringList &names)
    {
        for (const QString &name : names) {
            QFile f(QStringLiteral(":/sql/%1.sql").arg(name));
            QVERIFY(f.open(QIODevice::ReadOnly));
            for (const QString &s : Migrator::splitStatements(QString::fromUtf8(f.readAll())))
                QVERIFY2(exec(s), qPrintable(s));
        }
    }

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

        m_pizza = make(QStringLiteral("P1"), QStringLiteral("Pizza"), ProductKind::prepared(), 15000, 6000);
        m_bread = make(QStringLiteral("B1"), QStringLiteral("Pan"), ProductKind::closed(), 5000, 3000);
        m_flour = make(QStringLiteral("I1"), QStringLiteral("Pan"), ProductKind::supply(), 0, 2000);
        QVERIFY(m_pizza.id && m_bread.id && m_flour.id);
        stock(m_bread.id, 10000);
        QVERIFY(MarketService(Database::connection())
                    .addPortions(m_pizza.id, 20000, QString(), m_admin.userId, &error));
        QVERIFY(CashService(Database::connection()).open(100000, m_admin.userId, nullptr, &error));
    }

    void cleanupTestCase() { Database::close(); }

    void supplyIsNeverSold()
    {
        stock(m_flour.id, 5000);
        const Product flour = reload(m_flour);
        QCOMPARE(flour.priceCents, qint64(0));
        QVERIFY(!flour.inMenu);
        QVERIFY(flour.barcode.isEmpty());

        const CheckoutResult r = sell({lineOf(m_bread, 1000), lineOf(flour, 1000)});
        QVERIFY(!r.ok);
        QVERIFY(r.error.contains(QStringLiteral("insumo")));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM sales")), qint64(0));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(5000));

        for (bool market : {true, false}) {
            SaleController sale(Database::connection(), &m_admin);
            sale.setMarketEdition(market);
            QVERIFY(sale.addByCode(QStringLiteral("I1")).value(QStringLiteral("notFound")).toBool());
            QVERIFY(!ok(sale.addProduct(m_flour.id)));
            sale.setSearchText(QStringLiteral("Pan"));
            QCOMPARE(sale.searchResults()->rowCount(), 1);   // solo el pan de venta
        }

        // Cambio de precios en lote: los insumos no entran.
        PriceChangeRequest req;
        req.basisPoints = 1000;
        for (const PriceChange &c : PricingService(Database::connection()).preview(req).changes)
            QVERIFY(c.productId != m_flour.id);

        // Importar no convierte ni cambia un insumo.
        ProductImportService import(Database::connection());
        const QString csv = QStringLiteral("%1;%2;%3\nI1;Pan;99\n")
                                .arg(ProductImportService::columnName(ImportColumn::Code),
                                     ProductImportService::columnName(ImportColumn::Name),
                                     ProductImportService::columnName(ImportColumn::Price));
        const ImportPlan plan = import.plan(csv, false);
        QVERIFY2(plan.usable(), qPrintable(plan.error));
        QCOMPARE(plan.errorCount, 1);
        QVERIFY(plan.rows.first().error.contains(QStringLiteral("insumo")));
    }

    void classChangeRules()
    {
        ProductService ps(Database::connection());
        QString error;
        // Un cerrado del mercado no pasa a insumo: no cambia de area.
        Product market = reload(m_bread);
        market.kind = ProductKind::supply();
        QVERIFY(!ps.save(market, &error));
        QVERIFY(exec(QStringLiteral("UPDATE products SET shelf = 'cafe' WHERE id = %1").arg(m_bread.id)));
        Product p = reload(m_bread);
        p.kind = ProductKind::supply();
        QVERIFY(!ps.save(p, &error));   // con existencia
        QVERIFY(sell({lineOf(m_bread, 10000)}).ok);
        QVERIFY(!ps.save(p, &error));   // con ventas
        QVERIFY(error.contains(QStringLiteral("ventas")));
    }

    void takeOutAndGiveBack()
    {
        SupplyService supplies(Database::connection());
        QString error;
        stock(m_flour.id, 10000);
        QVERIFY(!supplies.takeOut(m_flour.id, 11000, QString(), m_cashier.userId, &error));
        QVERIFY(!supplies.takeOut(m_bread.id, 1000, QString(), m_cashier.userId, &error));   // no es insumo
        QVERIFY(!supplies.takeOut(m_flour.id, 0, QString(), m_cashier.userId, &error));
        QVERIFY2(supplies.takeOut(m_flour.id, 6000, QStringLiteral("masa"), m_cashier.userId, &error),
                 qPrintable(error));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(4000));
        QCOMPARE(supplies.usedToday(m_flour.id), qint64(6000));
        QVERIFY(!supplies.giveBack(m_flour.id, 7000, QString(), m_cashier.userId, &error));
        QVERIFY2(supplies.giveBack(m_flour.id, 2000, QString(), m_cashier.userId, &error), qPrintable(error));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(6000));
        QCOMPARE(supplies.usedToday(m_flour.id), qint64(4000));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE flow = 'used' AND user_id = %1")
                            .arg(m_cashier.userId)),
                 qint64(2));
        QCOMPARE(supplies.activity().size(), 2);
    }

    void moveToElaborationKeepsValue()
    {
        SupplyService supplies(Database::connection());
        QString error;
        stock(m_flour.id, 5000);   // 5 x 20.00
        MoveRequest r;
        r.productId = m_bread.id;
        r.supplyId = m_flour.id;
        r.outMilli = 5000;         // 5 x 30.00
        int id = 0;
        QVERIFY2(supplies.moveToSupply(r, m_cashier.userId, &id, &error), qPrintable(error));
        QCOMPARE(id, m_flour.id);
        QCOMPARE(column("stock_milli", m_bread.id), qint64(5000));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(10000));
        QCOMPARE(column("cost_cents", m_flour.id), qint64(2500));   // (100 + 150) / 10
        QCOMPARE(column("supply_id", m_bread.id), qint64(m_flour.id));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE flow IN ('moved_out','moved_in') "
                                       "AND moved_with IS NOT NULL")),
                 qint64(2));

        // Otra unidad: 1 paquete = 5 lb, el valor se conserva.
        MoveRequest n;
        n.productId = m_bread.id;
        n.newName = QStringLiteral("Pan rallado");
        n.newUnit = QStringLiteral("lb");
        n.outMilli = 1000;
        n.inMilli = 5000;
        QVERIFY2(supplies.moveToSupply(n, m_admin.userId, &id, &error), qPrintable(error));
        QCOMPARE(column("stock_milli", id), qint64(5000));
        QCOMPARE(column("cost_cents", id), qint64(600));   // 30.00 / 5
        n.outMilli = 100000;
        QVERIFY(!supplies.moveToSupply(n, m_admin.userId, &id, &error));
    }

    void mixedPurchaseAndVoid()
    {
        Supplier s;
        s.name = QStringLiteral("Proveedor");
        QString error;
        QVERIFY2(SupplierService(Database::connection()).save(s, &error), qPrintable(error));
        PurchaseDraft d;
        d.supplierId = s.id;
        d.date = QDate::currentDate();
        d.lines = {{m_bread.id, 2000, 3000, true}, {m_flour.id, 8000, 2500, true}};
        Purchase p;
        PurchaseService purchases(Database::connection());
        QVERIFY2(purchases.save(d, m_admin.userId, &p, &error), qPrintable(error));
        QCOMPARE(column("stock_milli", m_bread.id), qint64(12000));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(8000));
        QCOMPARE(column("cost_cents", m_flour.id), qint64(2500));

        // "Pan" de venta y "Pan" insumo: existencias separadas.
        QVERIFY(sell({lineOf(m_bread, 2000)}).ok);
        QCOMPARE(column("stock_milli", m_bread.id), qint64(10000));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(8000));

        QVERIFY2(purchases.voidPurchase(p.id, m_admin.userId, &error), qPrintable(error));
        QCOMPARE(column("stock_milli", m_bread.id), qint64(8000));
        QCOMPARE(column("stock_milli", m_flour.id), qint64(0));
    }

    void areasAddUpToTheCent()
    {
        const CheckoutResult a = sell({lineOf(m_pizza, 1000), lineOf(m_bread, 3000)}, 1001);
        const CheckoutResult b = sell({lineOf(m_pizza, 2000), lineOf(m_bread, 1000)}, 333);
        QVERIFY2(a.ok && b.ok, qPrintable(a.error + b.error));
        RefundRequest r;
        r.saleId = b.saleId;
        r.qtyByItem.insert(int(scalar(QStringLiteral("SELECT id FROM sale_items WHERE sale_id = %1 AND prepared = 1")
                                          .arg(b.saleId))),
                           1000);
        r.reason = QStringLiteral("Prueba");
        r.userId = r.authorizedBy = m_admin.userId;
        QVERIFY(RefundService(Database::connection()).refund(r).ok);

        const QDate today = QDate::currentDate();
        ReportService reports(Database::connection());
        const ReportSummary s = reports.summary(today, today);
        QCOMPARE(s.market.total + s.cafe.total, s.total);
        QCOMPARE(s.market.cost + s.cafe.cost, s.cost);
        QCOMPARE(s.market.profit + s.cafe.profit, s.profit);
        QVERIFY(s.cafe.total > 0 && s.market.total > 0);
        QCOMPARE(s.cafe.cost, qint64(12000));   // 3 pizzas menos 1 devuelta
        QCOMPARE(reports.topProducts(today, today, TopOrder::Quantity, 10, TopArea::Cafe).size(), 1);
        QCOMPARE(reports.topProducts(today, today, TopOrder::Quantity, 10, TopArea::Market).first().productId,
                 m_bread.id);
    }

    void suppliesDoNotChangeProfit()
    {
        QVERIFY(sell({lineOf(m_pizza, 2000)}).ok);
        const QDate today = QDate::currentDate();
        ReportService reports(Database::connection());
        const ReportSummary before = reports.summary(today, today);
        stock(m_flour.id, 10000);
        SupplyService supplies(Database::connection());
        QString error;
        QVERIFY(supplies.takeOut(m_flour.id, 7000, QString(), m_cashier.userId, &error));
        QVERIFY(supplies.giveBack(m_flour.id, 1000, QString(), m_cashier.userId, &error));
        const ReportSummary after = reports.summary(today, today);
        QCOMPARE(after.profit, before.profit);
        QCOMPARE(after.netProfit, before.netProfit);
        QCOMPARE(after.suppliesUsed, qint64(12000));   // 6 x 20.00
    }

    void inactiveSuppliesOnlyForAdmin()
    {
        SupplyController admin(Database::connection(), &m_admin);
        QVERIFY(admin.inactiveSupplies().isEmpty());
        ProductController products(Database::connection(), &m_admin);
        products.setMarketEdition(true);
        QVERIFY(ok(products.setActive(m_flour.id, false)));
        const QVariantList off = admin.inactiveSupplies();
        QCOMPARE(off.size(), 1);
        QCOMPARE(off.first().toMap().value(QStringLiteral("id")).toInt(), m_flour.id);
        QVERIFY(SupplyController(Database::connection(), &m_cashier).inactiveSupplies().isEmpty());
        QVERIFY(ok(products.setActive(m_flour.id, true)));
        QVERIFY(admin.inactiveSupplies().isEmpty());
    }

    void cashierSeesQuantitiesNotCosts()
    {
        stock(m_flour.id, 10000);
        SupplyController cashier(Database::connection(), &m_cashier);
        cashier.refresh();
        QCOMPARE(cashier.supplies().size(), 1);
        const QVariantMap row = cashier.supplies().first().toMap();
        QVERIFY(row.value(QStringLiteral("costText")).toString().isEmpty());
        QCOMPARE(row.value(QStringLiteral("stockText")).toString(), QStringLiteral("10"));
        QVERIFY(ok(cashier.takeOut(m_flour.id, QStringLiteral("1"), QString())));
        QVERIFY(ok(cashier.giveBack(m_flour.id, QStringLiteral("1"), QString())));
        const QVariantList found = cashier.searchSaleProducts(QStringLiteral("Pan"));
        QCOMPARE(found.size(), 1);
        QVERIFY(!found.first().toMap().contains(QStringLiteral("costText")));
        QVERIFY(!ok(cashier.moveToSupply(m_bread.id, QVariantMap{{QStringLiteral("name"), QStringLiteral("Nuevo")}},
                                         QStringLiteral("1"), QString(), QString())));
        QVERIFY(ok(cashier.moveToSupply(m_bread.id, m_flour.id, QStringLiteral("1"), QString(), QString())));
        QVERIFY(cashier.supplyChoices(m_bread.id).first().toMap().value(QStringLiteral("remembered")).toBool());

        ProductController products(Database::connection(), &m_cashier);
        products.setMarketEdition(true);
        QVERIFY(!ok(products.save({{QStringLiteral("kind"), ProductKind::supply()},
                                   {QStringLiteral("code"), QStringLiteral("Z1")},
                                   {QStringLiteral("name"), QStringLiteral("Zeta")}})));

        SupplyController admin(Database::connection(), &m_admin);
        admin.refresh();
        QVERIFY(!admin.supplies().first().toMap().value(QStringLiteral("costText")).toString().isEmpty());
    }

    void storeHasNoSupplies()
    {
        ProductController products(Database::connection(), &m_admin);
        products.setMarketEdition(false);
        products.reload();
        QCOMPARE(products.products()->rowCount(), 1);   // solo el pan de venta
        QVERIFY(products.get(m_flour.id).isEmpty());
        QVERIFY(!ok(products.setActive(m_flour.id, false)));
        SupplyController shop(Database::connection(), &m_admin);
        shop.setMarketEdition(false);
        shop.refresh();
        QVERIFY(shop.supplies().isEmpty());
        QVERIFY(!ok(shop.takeOut(m_flour.id, QStringLiteral("1"), QString())));
    }

    // "Todos los productos": solo lo cerrado de venta; la Tienda no nombra la elaboracion.
    void movementsByEdition()
    {
        SupplyService supplies(Database::connection());
        MoveRequest n;
        n.productId = m_bread.id;
        n.supplyId = m_flour.id;
        n.outMilli = 2000;
        int id = 0;
        QString error;
        QVERIFY2(supplies.moveToSupply(n, m_admin.userId, &id, &error), qPrintable(error));
        QVERIFY(ok({{QStringLiteral("ok"), sell({lineOf(m_pizza, 1000), lineOf(m_bread, 1000)}).ok}}));

        for (const bool market : {true, false}) {
            InventoryController inv(Database::connection(), &m_admin);
            inv.setMarketEdition(market);
            inv.setShowAllMovements(true);
            inv.reload();
            QAbstractItemModel *m = inv.movements();
            const auto value = [m](int row, const char *name) {
                return m->data(m->index(row, 0), m->roleNames().key(name)).toString();
            };
            QCOMPARE(m->rowCount(), 3);   // entrada, traslado y venta del pan; nada de pizza ni insumos
            int moves = 0;
            for (int i = 0; i < m->rowCount(); ++i) {
                QCOMPARE(value(i, "productName"), QStringLiteral("Pan"));
                if (value(i, "qtyText") != QStringLiteral("-2"))
                    continue;
                ++moves;
                QCOMPARE(value(i, "typeText"), market ? QStringLiteral("A elaborar") : QStringLiteral("Traslado"));
                QCOMPARE(value(i, "note").isEmpty(), !market);
            }
            QCOMPARE(moves, 1);
        }
    }

    void helpByRoleAndEdition()
    {
        const QVector<HelpSection> all = HelpCatalog::load();
        for (const QVector<HelpSection> &edition : {all, HelpCatalog::withoutMarket(all)}) {
            for (const QString &role : {QStringLiteral("admin"), QStringLiteral("cashier"), QString()}) {
                const QVector<HelpSection> visible = HelpCatalog::forRole(edition, role);
                QStringList ids;
                for (const HelpSection &s : visible)
                    ids << s.id;
                QVERIFY(!ids.isEmpty());
                for (const HelpSection &s : visible) {
                    QVERIFY2(!s.markdown.contains(QStringLiteral("<!--")), qPrintable(s.id));
                    for (const QString &target : HelpCatalog::links(s.markdown))
                        QVERIFY2(ids.contains(target), qPrintable(s.id + QStringLiteral(" -> ") + target));
                }
                if (role == QLatin1String("cashier")) {
                    for (const char *hidden : {"productos", "inventario", "compras", "reportes", "usuarios"})
                        QVERIFY2(!ids.contains(QLatin1String(hidden)), hidden);
                    QVERIFY(ids.contains(QStringLiteral("venta")));
                }
                if (role.isEmpty())
                    QCOMPARE(ids.size(), 2);
            }
        }
    }

    void migratesWithData_data()
    {
        QTest::addColumn<int>("version");
        QTest::newRow("v7") << 7;
        QTest::newRow("v8") << 8;
    }

    void migratesWithData()
    {
        QFETCH(int, version);
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        runScripts({"001_init", "002_inventory", "003_cash", "004_users", "005_refunds", "006_credit_expenses",
                    "007_suppliers_purchases"});
        if (version == 8)
            runScripts({"008_market"});
        QVERIFY(exec(QStringLiteral("PRAGMA user_version = %1").arg(version)));
        QVERIFY(exec(QStringLiteral("INSERT INTO products (id, code, name, price_cents, stock_milli) "
                                    "VALUES (1, '9', 'Viejo', 500, 4000)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO stock_movements (product_id, type, qty_milli, user_id) "
                                    "VALUES (1, 'sale', -1000, 1)")));
        if (version == 8)
            QVERIFY(exec(QStringLiteral("UPDATE products SET kind = 'prepared', in_menu = 1")));

        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        QCOMPARE(Migrator::currentVersion(Database::connection()), Migrator::latestVersion());
        QCOMPARE(Migrator::latestVersion(), 10);
        Product p;
        QVERIFY(ProductRepository(Database::connection()).get(1, &p));
        QCOMPARE(p.kind, version == 8 ? ProductKind::prepared() : ProductKind::closed());
        QCOMPARE(p.stockMilli, qint64(4000));
        QCOMPARE(p.supplyId, 0);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE flow IS NULL")), qint64(1));
    }
};

QTEST_MAIN(TstSupplies)
#include "tst_supplies.moc"
