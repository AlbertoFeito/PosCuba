#include <QtTest>

#include <QAbstractItemModel>
#include <QFile>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "app/AppController.h"
#include "controllers/AreaController.h"
#include "controllers/CatalogController.h"
#include "controllers/InventoryController.h"
#include "controllers/MarketController.h"
#include "controllers/ProductController.h"
#include "controllers/PurchaseController.h"
#include "controllers/RefundController.h"
#include "controllers/ReportController.h"
#include "controllers/SaleController.h"
#include "controllers/SupplyController.h"
#include "core/Paths.h"
#include "core/TicketFormatter.h"
#include "core/services/CashService.h"
#include "core/services/InventoryService.h"
#include "core/services/MarketService.h"
#include "core/services/OrderService.h"
#include "core/services/ProductImportService.h"
#include "core/services/ProductService.h"
#include "core/services/RefundService.h"
#include "core/services/ReportService.h"
#include "core/services/SaleService.h"
#include "core/services/SupplierService.h"
#include "core/services/SupplyService.h"
#include "core/services/UserService.h"
#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/SaleRepository.h"
#include "data/repositories/SettingsRepository.h"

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
qint64 column(const char *name, int id)
{
    return scalar(QStringLiteral("SELECT %1 FROM products WHERE id = %2").arg(QLatin1String(name)).arg(id));
}
QVariant role(const QAbstractItemModel *m, int row, const char *name)
{
    return m->data(m->index(row, 0), m->roleNames().key(name));
}
QStringList column(const QAbstractItemModel *m, const char *name)
{
    QStringList out;
    for (int i = 0; i < m->rowCount(); ++i)
        out << role(m, i, name).toString();
    return out;
}
bool ok(const QVariantMap &r) { return r.value(QStringLiteral("ok")).toBool(); }
QString err(const QVariantMap &r) { return r.value(QStringLiteral("error")).toString(); }
const QString kMarket = QStringLiteral("market");
const QString kCafe = QStringLiteral("cafe");
const QString kCash = QStringLiteral("cash");
} // namespace

// Dos areas completas: Mercado y Cafeteria.
class TstAreas : public QObject
{
    Q_OBJECT

    Session m_admin;
    Session m_cashier;      // las dos areas
    Session m_onlyMarket;
    Session m_onlyCafe;
    Product m_soda;         // mercado: 100.00, costo 60.00, barras 750, stock 10
    Product m_cold;         // su gemelo de cafeteria: 150.00, stock 0
    Product m_rice;         // solo mercado, stock 5
    Product m_pizza;        // elaboracion, 20 raciones

    Product reload(int id)
    {
        Product p;
        ProductRepository(Database::connection()).get(id, &p);
        return p;
    }

    Product make(const QString &code, const QString &name, qint64 price, qint64 cost, const QString &area = kMarket,
                 const QString &kind = QStringLiteral("closed"), const QString &barcode = QString())
    {
        Product p;
        p.code = code;
        p.name = name;
        p.priceCents = price;
        p.costCents = cost;
        p.area = area;
        p.kind = kind;
        p.barcode = barcode;
        QString error;
        if (!ProductService(Database::connection()).save(p, &error))
            qWarning() << error;
        return reload(p.id);
    }

    void stock(int id, qint64 qtyMilli)
    {
        QString error;
        QVERIFY2(InventoryService(Database::connection())
                     .registerPurchase(id, qtyMilli, -1, false, QString(), m_admin.userId, &error),
                 qPrintable(error));
    }

    Session user(const QString &name, const QString &shelf)
    {
        UserService users(Database::connection());
        QString error;
        Session s;
        s.userId = users.create(name, Role::cashier(), QStringLiteral("1234"), &error, shelf);
        s.userName = name;
        s.role = Role::cashier();
        s.shelf = shelf;
        return s;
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

    static void open()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
    }

    static QVariantMap pay(SaleController &sale)
    {
        sale.refreshCurrencies();
        return sale.checkout({{kCash, QStringLiteral("100000")}});
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(documentsDir().startsWith(QDir::tempPath()));   // nunca la carpeta real
    }

    void init()
    {
        open();
        QString error;
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        m_admin = Session();
        m_admin.userId = int(scalar(QStringLiteral("SELECT id FROM users LIMIT 1")));
        m_admin.role = Role::admin();
        m_cashier = user(QStringLiteral("Ana"), QString());
        m_onlyMarket = user(QStringLiteral("Meri"), kMarket);
        m_onlyCafe = user(QStringLiteral("Cafe"), kCafe);

        m_soda = make(QStringLiteral("R1"), QStringLiteral("Refresco"), 10000, 6000, kMarket,
                      QStringLiteral("closed"), QStringLiteral("750"));
        stock(m_soda.id, 10000);
        int twin = 0;
        QVERIFY2(ProductService(Database::connection()).createTwin(m_soda.id, QString(), 15000, 0, &twin, &error),
                 qPrintable(error));
        {   // Con gemelo no cambia de tipo.
            Product other;
            QVERIFY(ProductRepository(Database::connection()).get(twin, &other));
            other.kind = ProductKind::prepared();
            QString typeError;
            QVERIFY(!ProductService(Database::connection()).save(other, &typeError));
        }
        m_cold = reload(twin);
        m_soda = reload(m_soda.id);
        m_rice = make(QStringLiteral("A1"), QStringLiteral("Arroz"), 20000, 10000, kMarket,
                      QStringLiteral("closed"), QStringLiteral("111"));
        stock(m_rice.id, 5000);
        m_pizza = make(QStringLiteral("P1"), QStringLiteral("Pizza"), 30000, 12000, kMarket,
                       ProductKind::prepared());
        QVERIFY(MarketService(Database::connection())
                    .addPortions(m_pizza.id, 20000, QString(), m_admin.userId, &error));
        QVERIFY(CashService(Database::connection()).open(100000, m_admin.userId, nullptr, &error));
    }

    void cleanupTestCase() { Database::close(); }

    void twinSharesTheBarcode()
    {
        QCOMPARE(m_cold.area, kCafe);
        QCOMPARE(m_pizza.area, kCafe);
        QCOMPARE(m_cold.barcode, QStringLiteral("750"));
        QCOMPARE(m_soda.barcode, QStringLiteral("750"));
        QCOMPARE(m_cold.twinId, m_soda.id);
        QCOMPARE(m_soda.twinId, m_cold.id);
        QVERIFY(m_cold.code != m_soda.code);
        QVERIFY(m_cold.inMenu);
        QCOMPARE(text(QStringLiteral("SELECT COALESCE(barcode, '-') || '/' || cafe_barcode FROM products WHERE id = %1")
                          .arg(m_cold.id)),
                 QStringLiteral("-/750"));
        // Unico dentro de cada area.
        Product p;
        p.code = QStringLiteral("Z");
        p.name = QStringLiteral("Otro");
        p.barcode = QStringLiteral("750");
        QString error;
        QVERIFY(!ProductService(Database::connection()).save(p, &error));
        // Creado a mano con el mismo codigo de barras: se enlaza solo.
        const Product water = make(QStringLiteral("W1"), QStringLiteral("Agua"), 5000, 2000, kMarket,
                                   QStringLiteral("closed"), QStringLiteral("900"));
        const Product coldWater = make(QStringLiteral("W2"), QStringLiteral("Agua fria"), 7000, 2000, kCafe,
                                       QStringLiteral("closed"), QStringLiteral("900"));
        QCOMPARE(coldWater.twinId, water.id);
        QCOMPARE(reload(water.id).twinId, coldWater.id);
        // Un producto no cambia de area.
        p = m_rice;
        p.area = kCafe;
        QVERIFY(!ProductService(Database::connection()).save(p, &error));
    }

    void scannerFollowsTheArea()
    {
        stock(m_cold.id, 3000);
        SaleController sale(Database::connection(), &m_cashier);
        QVERIFY(ok(sale.addByCode(QStringLiteral("750"))));
        QCOMPARE(role(sale.cart(), 0, "productId").toInt(), m_soda.id);
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addByCode(QStringLiteral("750"))));
        QVERIFY(ok(sale.addByCode(QStringLiteral("R1"))));   // codigo del mercado: su gemelo de aqui
        QCOMPARE(sale.cart()->rowCount(), 2);
        QCOMPARE(role(sale.cart(), 1, "productId").toInt(), m_cold.id);
        QCOMPARE(role(sale.cart(), 1, "qtyText").toString(), QStringLiteral("2"));
        QVERIFY(!sale.hasPrepared());   // el refresco frio no lleva pedido

        QVariantMap r = sale.addByCode(QStringLiteral("A1"));
        QCOMPARE(err(r), QStringLiteral("Arroz es de Mercado. Cambia de área para venderlo."));
        QCOMPARE(r.value(QStringLiteral("otherArea")).toString(), kMarket);
        QVERIFY(!r.value(QStringLiteral("notFound")).toBool());
        QVERIFY(!ok(sale.addProduct(m_rice.id)));
        sale.setSearchText(QStringLiteral("Arroz"));
        QCOMPARE(sale.searchResults()->rowCount(), 0);
        sale.setSearchText(QStringLiteral("750"));
        QCOMPARE(column(sale.searchResults(), "productId"), QStringList{QString::number(m_cold.id)});

        SaleController limited(Database::connection(), &m_onlyCafe);
        limited.setArea(kCafe);
        r = limited.addByCode(QStringLiteral("A1"));
        QCOMPARE(err(r), QStringLiteral("Arroz es de Mercado."));
        QVERIFY(r.value(QStringLiteral("otherArea")).toString().isEmpty());
        limited.setArea(kMarket);   // aunque la pantalla estuviera alli, no agrega
        QVERIFY(!ok(limited.addByCode(QStringLiteral("A1"))));
        QVERIFY(!ok(limited.addProduct(m_rice.id)));
        CartLine l;
        l.productId = m_rice.id;
        l.name = m_rice.name;
        l.qtyMilli = 1000;
        l.priceCents = m_rice.priceCents;
        Payment p;
        p.method = kCash;
        p.currency = QStringLiteral("CUP");
        p.amountCents = 100000;
        const CheckoutResult res = SaleService(Database::connection()).checkout({l}, 0, {p}, m_onlyCafe.userId);
        QVERIFY(!res.ok);
        QVERIFY(res.error.contains(QStringLiteral("Mercado")));
    }

    void stockLimitsEveryPath()
    {
        SaleController sale(Database::connection(), &m_cashier);
        const QString only = QStringLiteral("Solo quedan 5 u de Arroz.");
        QCOMPARE(err(sale.addByCode(QStringLiteral("6*A1"))), only);
        QCOMPARE(err(sale.addProduct(m_rice.id, QStringLiteral("5.5"))), only);
        QCOMPARE(sale.cart()->rowCount(), 0);
        QVERIFY(ok(sale.addByCode(QStringLiteral("4*A1"))));
        QVERIFY(!role(sale.cart(), 0, "atMax").toBool());
        QCOMPARE(err(sale.addProduct(m_rice.id, QStringLiteral("2"))), only);
        QCOMPARE(err(sale.setQty(0, QStringLiteral("6"))), only);
        QVERIFY(ok(sale.changeQty(0, 1)));
        QVERIFY(role(sale.cart(), 0, "atMax").toBool());
        QCOMPARE(err(sale.changeQty(0, 1)), only);
        QCOMPARE(err(sale.addByCode(QStringLiteral("111"))), only);
        QCOMPARE(sale.qtyTextAt(0), QStringLiteral("5"));

        // Agotado.
        sale.setArea(kCafe);
        QCOMPARE(err(sale.addByCode(QStringLiteral("750"))), QStringLiteral("Refresco está agotado."));
        QCOMPARE(err(sale.addProduct(m_cold.id)), QStringLiteral("Refresco está agotado."));
        sale.setSearchText(QStringLiteral("Refresco"));
        QCOMPARE(sale.searchResults()->rowCount(), 0);   // no sale en la lista, pero se explica
        QCOMPARE(sale.soldOutMessage(), QStringLiteral("Refresco está agotado."));
        // Con algo disponible en la lista tambien se avisa: Enter no lo anade a ciegas.
        stock(make(QStringLiteral("R2"), QStringLiteral("Refresco grande"), 1000, 500, kCafe).id, 5000);
        sale.setSearchText(QStringLiteral("refre"));
        QCOMPARE(sale.searchResults()->rowCount(), 1);
        QCOMPARE(sale.soldOutMessage(), QStringLiteral("Refresco está agotado."));
        sale.setSearchText(QStringLiteral("grande"));
        QCOMPARE(sale.soldOutMessage(), QString());
        sale.setSearchText(QStringLiteral("nada de esto"));
        QCOMPARE(sale.soldOutMessage(), QString());

        // Envase.
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addProduct(m_pizza.id)));
        const Product box = make(QStringLiteral("E1"), QStringLiteral("Caja"), 1000, 500);
        QCOMPARE(err(sale.addContainer(box.id)), QStringLiteral("Caja está agotado."));

        // Las existencias bajan con la cuenta abierta.
        QString error;
        QVERIFY(InventoryService(Database::connection())
                    .adjustToCounted(m_rice.id, 2000, QStringLiteral("Conteo"), QString(), m_admin.userId, &error));
        sale.refreshResults();
        QVERIFY(role(sale.cart(), 0, "stockShort").toBool());
        QVERIFY(ok(sale.changeQty(0, -1)));   // bajar siempre se puede
        const QVariantMap r = pay(sale);
        QVERIFY(!ok(r));
        QVERIFY(err(r).contains(QStringLiteral("Arroz: hay 2, se venden 4")));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM sales")), qint64(0));
        QCOMPARE(column("stock_milli", m_pizza.id), qint64(20000));
        QVERIFY(ok(sale.setQty(0, QStringLiteral("2"))));
        QVERIFY2(ok(pay(sale)), "cobro");
        QCOMPARE(column("stock_milli", m_rice.id), qint64(0));
    }

    void cartSubtotalsAndTicket()
    {
        stock(m_cold.id, 3000);
        SaleController sale(Database::connection(), &m_cashier);
        sale.setArea(kCafe);
        QCOMPARE(sale.addProduct(m_cold.id).value(QStringLiteral("row")).toInt(), 0);
        sale.setArea(kMarket);
        QCOMPARE(sale.addProduct(m_rice.id).value(QStringLiteral("row")).toInt(), 0);   // Mercado primero
        QCOMPARE(sale.addProduct(m_soda.id).value(QStringLiteral("row")).toInt(), 1);
        sale.setArea(kCafe);
        QCOMPARE(sale.addProduct(m_pizza.id).value(QStringLiteral("row")).toInt(), 3);
        QCOMPARE(column(sale.cart(), "area"), QStringList({kMarket, kMarket, kCafe, kCafe}));
        QVERIFY(sale.hasMarket() && sale.hasCafe());
        QCOMPARE(sale.marketSubtotalText(), QStringLiteral("300.00"));
        QCOMPARE(sale.cafeSubtotalText(), QStringLiteral("450.00"));
        QVERIFY(ok(sale.setDiscount(QStringLiteral("10"), true)));
        QCOMPARE(sale.marketSubtotalText(), QStringLiteral("300.00"));
        const QVariantMap r = pay(sale);
        QVERIFY2(ok(r), qPrintable(err(r)));
        const int saleId = r.value(QStringLiteral("saleId")).toInt();
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM sale_items WHERE shelf = 'cafe'")), qint64(2));

        SaleDetail d;
        QVERIFY(SaleRepository(Database::connection()).load(saleId, &d));
        TicketInfo info;
        const QStringList lines = TicketFormatter::format(d, info, 32);
        const int market = lines.indexOf(TicketFormatter::center(QStringLiteral("MERCADO"), 32));
        const int cafe = lines.indexOf(TicketFormatter::center(QStringLiteral("CAFETERÍA"), 32));
        QVERIFY(market > 0 && cafe > market);
        QVERIFY(lines.contains(TicketFormatter::justify(QStringLiteral("Subtotal mercado:"), QStringLiteral("300.00"), 32)));
        QVERIFY(lines.contains(TicketFormatter::justify(QStringLiteral("Subtotal cafetería:"), QStringLiteral("450.00"), 32)));
        QCOMPARE(lines.filter(QStringLiteral("TOTAL CUP")).size(), 1);
        const QStringList kitchen = TicketFormatter::formatKitchen(d, 32);
        QVERIFY(kitchen.join(QLatin1Char('\n')).contains(QStringLiteral("Pizza")));
        QVERIFY(!kitchen.join(QLatin1Char('\n')).contains(QStringLiteral("Refresco")));

        // Solo mercado: como siempre.
        sale.setArea(kMarket);
        QVERIFY(ok(sale.addProduct(m_soda.id)));
        const QVariantMap m = pay(sale);
        QVERIFY(ok(m));
        QVERIFY(SaleRepository(Database::connection()).load(m.value(QStringLiteral("saleId")).toInt(), &d));
        QVERIFY(TicketFormatter::format(d, info, 32).filter(QStringLiteral("MERCADO")).isEmpty());
        // El refresco frio solo, sin pedido y con su encabezado sin subtotal.
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addProduct(m_cold.id)));
        const QVariantMap c = pay(sale);
        QVERIFY(ok(c));
        QVERIFY(!c.value(QStringLiteral("hasOrder")).toBool());
        QVERIFY(SaleRepository(Database::connection()).load(c.value(QStringLiteral("saleId")).toInt(), &d));
        QCOMPARE(TicketFormatter::format(d, info, 32).filter(QStringLiteral("CAFETER")).size(), 1);
        QVERIFY(TicketFormatter::format(d, info, 32).filter(QStringLiteral("Subtotal")).isEmpty());
    }

    void transfersKeepTheValue()
    {
        SupplyService service(Database::connection());
        QString error;
        const auto value = [this]() {
            return scalar(QStringLiteral("SELECT SUM(stock_milli * cost_cents) FROM products WHERE id IN (%1, %2)")
                              .arg(m_soda.id).arg(m_cold.id));
        };
        const qint64 before = value();
        TransferRequest t;
        t.productId = m_soda.id;
        t.qtyMilli = 4000;
        int target = 0;
        QVERIFY(!service.transfer(t, m_onlyMarket.userId, &target, &error));   // hacen falta las dos
        QVERIFY(!service.transfer(t, m_onlyCafe.userId, &target, &error));
        QVERIFY2(service.transfer(t, m_cashier.userId, &target, &error), qPrintable(error));
        QCOMPARE(target, m_cold.id);
        QCOMPARE(column("stock_milli", m_soda.id), qint64(6000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(4000));
        QCOMPARE(value(), before);
        t.productId = m_cold.id;
        t.qtyMilli = 5000;
        QVERIFY(!service.transfer(t, m_cashier.userId, &target, &error));   // mas de lo que hay
        t.qtyMilli = 1000;
        QVERIFY2(service.transfer(t, m_cashier.userId, &target, &error), qPrintable(error));
        QCOMPARE(column("stock_milli", m_soda.id), qint64(7000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(3000));
        QCOMPARE(value(), before);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE flow IN ('moved_in','moved_out') "
                                       "AND moved_with IS NOT NULL AND user_id = %1").arg(m_cashier.userId)),
                 qint64(4));
        QVERIFY(service.activity().isEmpty());   // los insumos no muestran traslados de venta

        // Sin gemelo: solo el administrador, que lo crea ahi mismo.
        SupplyController cashier(Database::connection(), &m_cashier);
        QVERIFY(cashier.canTransfer());
        QVERIFY(!cashier.twinOf(m_rice.id).value(QStringLiteral("canTransfer")).toBool());
        const QVariantMap create{{QStringLiteral("price"), QStringLiteral("250")},
                                 {QStringLiteral("minQty"), QStringLiteral("2")}};
        QVERIFY(!ok(cashier.transfer(m_rice.id, QStringLiteral("1"), QString(), create)));
        SupplyController admin(Database::connection(), &m_admin);
        QVERIFY(!ok(admin.transfer(m_rice.id, QStringLiteral("1"))));   // falta el precio
        const QVariantMap r = admin.transfer(m_rice.id, QStringLiteral("2"), QString(), create);
        QVERIFY2(ok(r), qPrintable(err(r)));
        const Product cafeRice = reload(r.value(QStringLiteral("targetId")).toInt());
        QCOMPARE(cafeRice.area, kCafe);
        QCOMPARE(cafeRice.barcode, QStringLiteral("111"));
        QCOMPARE(cafeRice.stockMilli, qint64(2000));
        QCOMPARE(cafeRice.minStockMilli, qint64(2000));
        QCOMPARE(cafeRice.costCents, qint64(10000));
        QCOMPARE(reload(m_rice.id).twinId, cafeRice.id);
        QCOMPARE(cashier.transferChoices(kCafe, QStringLiteral("Arroz")).size(), 1);
        QVERIFY(!SupplyController(Database::connection(), &m_onlyMarket).canTransfer());

        // Movimientos: cada area ve lo suyo, con el lado contrario en el tipo.
        InventoryController inv(Database::connection(), &m_admin);
        inv.setShowAllMovements(true);
        inv.reload();
        QVERIFY(column(inv.movements(), "typeText").contains(QStringLiteral("A Cafetería")));
        QVERIFY(column(inv.movements(), "typeText").contains(QStringLiteral("De Cafetería")));
        inv.setArea(kCafe);
        QVERIFY(column(inv.movements(), "typeText").contains(QStringLiteral("A Mercado")));
        QVERIFY(column(inv.movements(), "typeText").contains(QStringLiteral("Del mercado")));
    }

    void mixedPurchaseAndVoid()
    {
        Supplier s;
        s.name = QStringLiteral("Proveedor");
        QString error;
        QVERIFY(SupplierService(Database::connection()).save(s, &error));
        PurchaseController ctrl(Database::connection(), &m_admin);
        const auto ids = [](const QVariantList &l) {
            QStringList out;
            for (const QVariant &v : l)
                out << v.toMap().value(QStringLiteral("id")).toString() + v.toMap().value(QStringLiteral("createIn")).toString();
            return out;
        };
        QCOMPARE(ids(ctrl.searchProducts(QStringLiteral("750"), kMarket)), QStringList{QString::number(m_soda.id)});
        QCOMPARE(ids(ctrl.searchProducts(QStringLiteral("750"), kCafe)), QStringList{QString::number(m_cold.id)});
        QCOMPARE(ids(ctrl.searchProducts(QStringLiteral("Arroz"), kCafe)),
                 QStringList{QString::number(m_rice.id) + kCafe});
        const auto line = [](int id) {
            return QVariantMap{{QStringLiteral("productId"), id}, {QStringLiteral("qty"), QStringLiteral("24")},
                               {QStringLiteral("cost"), QStringLiteral("70")}, {QStringLiteral("updateCost"), true}};
        };
        const QVariantMap r = ctrl.savePurchase({{QStringLiteral("supplierId"), s.id},
            {QStringLiteral("date"), QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))},
            {QStringLiteral("items"), QVariantList{line(m_soda.id), line(m_cold.id)}}});
        QVERIFY2(ok(r), qPrintable(err(r)));
        QCOMPARE(column("stock_milli", m_soda.id), qint64(34000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(24000));
        const QVariantList items = ctrl.purchase(r.value(QStringLiteral("id")).toInt()).value(QStringLiteral("items")).toList();
        QCOMPARE(items.at(0).toMap().value(QStringLiteral("area")).toString(), kMarket);
        QCOMPARE(items.at(1).toMap().value(QStringLiteral("area")).toString(), kCafe);
        QCOMPARE(ctrl.purchases().size(), 1);
        ctrl.setArea(kCafe);
        QCOMPARE(ctrl.purchases().size(), 1);
        QVERIFY(ok(ctrl.voidPurchase(r.value(QStringLiteral("id")).toInt())));
        QCOMPARE(column("stock_milli", m_soda.id), qint64(10000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(0));

        QVERIFY(ok(ctrl.savePurchase({{QStringLiteral("supplierId"), s.id},
            {QStringLiteral("date"), QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))},
            {QStringLiteral("items"), QVariantList{line(m_rice.id)}}})));
        QCOMPARE(ctrl.purchases().size(), 1);   // la anulada tocaba la cafeteria; la de arroz no
        ctrl.setShowAllAreas(true);
        QCOMPARE(ctrl.purchases().size(), 2);

        const QVariantMap twin = ctrl.createTwin(m_rice.id, kCafe, QStringLiteral("300"));
        QVERIFY2(ok(twin), qPrintable(err(twin)));
        QCOMPARE(reload(m_rice.id).twinId, twin.value(QStringLiteral("id")).toInt());
        QVERIFY(!ok(ctrl.createTwin(m_rice.id, kCafe, QStringLiteral("300"))));
    }

    // Compra con destino Insumos, sola y mezclada con Mercado y Cafeteria, y su anulacion.
    void supplyPurchaseAndVoid()
    {
        Supplier s;
        s.name = QStringLiteral("Proveedor");
        QString error;
        QVERIFY(SupplierService(Database::connection()).save(s, &error));
        const Product flour = make(QStringLiteral("I1"), QStringLiteral("Harina"), 0, 100, kCafe, ProductKind::supply());
        PurchaseController ctrl(Database::connection(), &m_admin);
        const QVariantList found = ctrl.searchProducts(QStringLiteral("Harina"), QStringLiteral("supply"));
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().toMap().value(QStringLiteral("area")).toString(), QStringLiteral("supply"));
        QVERIFY(found.first().toMap().value(QStringLiteral("createIn")).toString().isEmpty());
        QVERIFY(ctrl.searchProducts(QStringLiteral("Harina"), kMarket).isEmpty());

        const auto line = [](int id, const char *qty, const char *cost) {
            return QVariantMap{{QStringLiteral("productId"), id}, {QStringLiteral("qty"), QLatin1String(qty)},
                               {QStringLiteral("cost"), QLatin1String(cost)}, {QStringLiteral("updateCost"), true}};
        };
        const auto buy = [&ctrl, &s](const QVariantList &items) {
            return ctrl.savePurchase({{QStringLiteral("supplierId"), s.id},
                {QStringLiteral("date"), QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy"))},
                {QStringLiteral("items"), items}});
        };
        const auto notForSale = [this, &flour]() {
            SaleController sale(Database::connection(), &m_cashier);
            for (const QString &area : {kMarket, kCafe}) {
                sale.setArea(area);
                QVERIFY(!ok(sale.addByCode(QStringLiteral("I1"))));
                QVERIFY(!ok(sale.addProduct(flour.id)));
                sale.setSearchText(QStringLiteral("Harina"));
                QCOMPARE(sale.searchResults()->rowCount(), 0);
            }
        };

        // Sola.
        const QVariantMap alone = buy({line(flour.id, "10", "2")});
        QVERIFY2(ok(alone), qPrintable(err(alone)));
        const int aloneId = alone.value(QStringLiteral("id")).toInt();
        QCOMPARE(column("stock_milli", flour.id), qint64(10000));
        QCOMPARE(column("cost_cents", flour.id), qint64(200));
        const QVariantList items = ctrl.purchase(aloneId).value(QStringLiteral("items")).toList();
        QCOMPARE(items.size(), 1);
        QCOMPARE(items.first().toMap().value(QStringLiteral("area")).toString(), QStringLiteral("supply"));
        QCOMPARE(scalar(QStringLiteral("SELECT qty_milli FROM purchase_items WHERE product_id = %1").arg(flour.id)),
                 qint64(10000));
        notForSale();
        QVERIFY(ok(ctrl.voidPurchase(aloneId)));
        QCOMPARE(column("stock_milli", flour.id), qint64(0));

        // Mezclada con las otras dos areas.
        const QVariantMap mixed = buy({line(m_soda.id, "24", "70"), line(m_cold.id, "12", "80"),
                                       line(flour.id, "5", "3")});
        QVERIFY2(ok(mixed), qPrintable(err(mixed)));
        const int mixedId = mixed.value(QStringLiteral("id")).toInt();
        QCOMPARE(column("stock_milli", m_soda.id), qint64(34000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(12000));
        QCOMPARE(column("stock_milli", flour.id), qint64(5000));
        QCOMPARE(column("cost_cents", flour.id), qint64(300));
        QStringList areas;
        for (const QVariant &v : ctrl.purchase(mixedId).value(QStringLiteral("items")).toList())
            areas << v.toMap().value(QStringLiteral("area")).toString();
        QCOMPARE(areas, QStringList({kMarket, kCafe, QStringLiteral("supply")}));
        notForSale();
        QVERIFY(ok(ctrl.voidPurchase(mixedId)));
        QCOMPARE(column("stock_milli", m_soda.id), qint64(10000));
        QCOMPARE(column("stock_milli", m_cold.id), qint64(0));
        QCOMPARE(column("stock_milli", flour.id), qint64(0));
    }

    // Devolucion agrupada por area, etiquetas en mas vendidos, columna Area y aviso de la Tienda.
    void areaLabelsInRefundsAndReports()
    {
        stock(m_cold.id, 5000);
        SaleController sale(Database::connection(), &m_cashier);
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addProduct(m_cold.id)));
        sale.setArea(kMarket);
        QVERIFY(ok(sale.addProduct(m_rice.id)));
        const QVariantMap r = pay(sale);
        QVERIFY(ok(r));
        RefundController refunds(Database::connection(), &m_admin, nullptr);
        const QVariantMap loaded = refunds.load(r.value(QStringLiteral("saleId")).toInt());
        QVERIFY(loaded.value(QStringLiteral("hasCafe")).toBool());
        QStringList areas;
        for (const QVariant &v : loaded.value(QStringLiteral("items")).toList())
            areas << v.toMap().value(QStringLiteral("area")).toString();
        QCOMPARE(areas, QStringList({kMarket, kCafe}));

        for (const bool market : {true, false}) {
            ReportController reports(Database::connection(), &m_admin);
            reports.setMarketEdition(market);
            reports.setPreset(QStringLiteral("today"));
            QStringList tags;
            for (const QVariant &v : reports.products())
                tags << v.toMap().value(QStringLiteral("area")).toString();
            tags.sort();
            QCOMPARE(tags, market ? QStringList({kCafe, kMarket}) : QStringList({QString()}));
            const QString note = reports.summary().value(QStringLiteral("cafeNoteText")).toString();
            QCOMPARE(note, market ? QString()
                                  : QStringLiteral("Los totales incluyen 150.00 vendidos en la Cafetería; "
                                                   "la lista de productos muestra solo el Mercado."));
            for (const QVariantMap &out : {reports.exportProducts(), reports.exportSales()}) {
                QVERIFY2(ok(out), qPrintable(err(out)));
                QFile f(out.value(QStringLiteral("path")).toString());
                QVERIFY(f.open(QIODevice::ReadOnly));
                const QStringList lines = QString::fromUtf8(f.readAll()).split(QStringLiteral("\r\n"));
                QCOMPARE(lines.first().endsWith(QStringLiteral(";Área")), market);
                if (market)
                    QVERIFY(lines.at(1).endsWith(QStringLiteral("Cafetería"))
                            || lines.at(1).endsWith(QStringLiteral("Mercado")));
            }
            if (market) {
                reports.setTopArea(kCafe);
                QVERIFY(reports.products().first().toMap().value(QStringLiteral("area")).toString().isEmpty());
            }
        }
    }

    void reportsAddUpByArea()
    {
        stock(m_cold.id, 5000);
        SaleController sale(Database::connection(), &m_cashier);
        QVERIFY(ok(sale.addProduct(m_rice.id, QStringLiteral("3"))));
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addProduct(m_cold.id, QStringLiteral("2"))));
        QVERIFY(ok(sale.addProduct(m_pizza.id)));
        QVERIFY(ok(sale.setDiscount(QStringLiteral("10.01"), false)));
        const QVariantMap r = pay(sale);
        QVERIFY(ok(r));
        RefundRequest refund;
        refund.saleId = r.value(QStringLiteral("saleId")).toInt();
        refund.qtyByItem.insert(int(scalar(QStringLiteral("SELECT id FROM sale_items WHERE product_id = %1").arg(m_cold.id))), 1000);
        refund.reason = QStringLiteral("Prueba");
        refund.userId = refund.authorizedBy = m_admin.userId;
        QVERIFY(RefundService(Database::connection()).refund(refund).ok);

        const QDate today = QDate::currentDate();
        ReportService reports(Database::connection());
        const ReportSummary s = reports.summary(today, today);
        QCOMPARE(s.market.total + s.cafe.total, s.total);
        QCOMPARE(s.market.cost + s.cafe.cost, s.cost);
        QCOMPARE(s.market.profit + s.cafe.profit, s.profit);
        QCOMPARE(s.cafe.cost, qint64(6000 + 12000));   // refresco frio (1) + pizza
        QCOMPARE(s.preparedCost, qint64(12000));       // el control de insumos: solo lo elaborado
        QCOMPARE(reports.topProducts(today, today, TopOrder::Quantity, 10, TopArea::Cafe).size(), 2);
        QCOMPARE(reports.topProducts(today, today, TopOrder::Quantity, 10, TopArea::Market).size(), 1);
    }

    void limitedUser()
    {
        QString error;
        OrderService orders(Database::connection());
        SaleController sale(Database::connection(), &m_cashier);
        sale.setArea(kCafe);
        QVERIFY(ok(sale.addProduct(m_pizza.id)));
        const int orderId = pay(sale).value(QStringLiteral("orderId")).toInt();

        Session session;
        AreaController areas(&session);
        QCOMPARE(areas.area(), kMarket);
        session = m_onlyCafe;
        areas.sessionChanged();
        QCOMPARE(areas.area(), kCafe);
        QVERIFY(!areas.canSwitch());
        areas.toggle();
        QCOMPARE(areas.area(), kCafe);
        session = m_onlyMarket;
        areas.sessionChanged();
        QCOMPARE(areas.area(), kMarket);
        areas.toggle();
        QCOMPARE(areas.area(), kMarket);
        session = m_cashier;
        areas.sessionChanged();
        QVERIFY(areas.canSwitch());
        areas.toggle();
        QCOMPARE(areas.areaName(), QStringLiteral("Cafetería"));
        areas.sessionChanged();   // el mismo usuario: se recuerda
        QCOMPARE(areas.area(), kCafe);
        session = m_admin;
        areas.sessionChanged();
        QCOMPARE(areas.area(), kMarket);

        MarketController market(Database::connection(), &m_onlyMarket);
        market.refresh();
        QCOMPARE(market.pendingCount(), 0);
        QVERIFY(market.portions().isEmpty());
        QVERIFY(market.leftovers().isEmpty());
        QVERIFY(!ok(market.deliver(orderId)));
        QVERIFY(!ok(market.addPortions(m_pizza.id, QStringLiteral("1"), QString())));
        SupplyController supplies(Database::connection(), &m_onlyMarket);
        const Product flour = make(QStringLiteral("I1"), QStringLiteral("Harina"), 0, 100, kCafe, ProductKind::supply());
        stock(flour.id, 3000);
        supplies.refresh();
        QVERIFY(supplies.supplies().isEmpty());
        QVERIFY(!ok(supplies.takeOut(flour.id, QStringLiteral("1"), QString())));
        QVERIFY(!ok(supplies.moveToSupply(m_rice.id, flour.id, QStringLiteral("1"), QString(), QString())));
        QVERIFY(!ok(SupplyController(Database::connection(), &m_onlyCafe)
                        .moveToSupply(m_rice.id, flour.id, QStringLiteral("1"), QString(), QString())));
        QVERIFY(orders.deliver(orderId, m_onlyCafe.userId, &error));

        // Un administrador nunca queda limitado.
        UserService users(Database::connection());
        QVERIFY(users.update(m_onlyMarket.userId, QStringLiteral("Meri"), Role::admin(), &error, kMarket));
        QVERIFY(UserRepository::shelfOf(Database::connection(), m_onlyMarket.userId).isEmpty());
        QVERIFY(users.update(m_onlyCafe.userId, QStringLiteral("Cafe 2"), Role::cashier(), &error));
        QCOMPARE(UserRepository::shelfOf(Database::connection(), m_onlyCafe.userId), kCafe);   // se conserva
    }

    void shopRejectsCafeCashier()
    {
        Database::close();
        for (const bool market : {false, true}) {
            AppController app;
            app.setMarketEdition(market);
            app.initialize(QStringLiteral(":memory:"));
            QString error;
            const int id = app.userService()->create(QStringLiteral("Barra %1").arg(int(market)), Role::cashier(),
                                                     QStringLiteral("1234"), &error, kCafe);
            QVERIFY2(id > 0, qPrintable(error));
            const QVariantMap r = app.login(id, QStringLiteral("1234"));
            QCOMPARE(ok(r), market);
            QCOMPARE(app.loggedIn(), market);
            if (!market)
                QVERIFY(err(r).contains(QStringLiteral("solo la Cafetería")));
            Database::close();
        }
    }

    void productsAndImportByArea()
    {
        ProductController products(Database::connection(), &m_admin);
        products.reload();
        QCOMPARE(products.products()->rowCount(), 2);   // refresco y arroz
        products.setArea(kCafe);
        QCOMPARE(products.products()->rowCount(), 2);   // refresco frio y pizza
        const QVariantMap saved = products.save({{QStringLiteral("code"), QStringLiteral("N1")},
                                                 {QStringLiteral("name"), QStringLiteral("Jugo")},
                                                 {QStringLiteral("price"), QStringLiteral("50")},
                                                 {QStringLiteral("unit"), QStringLiteral("u")}});
        QVERIFY2(ok(saved), qPrintable(err(saved)));
        QCOMPARE(reload(saved.value(QStringLiteral("id")).toInt()).area, kCafe);
        QCOMPARE(products.get(m_soda.id).value(QStringLiteral("twin")).toMap()
                     .value(QStringLiteral("priceText")).toString(), QStringLiteral("150.00"));

        ProductImportService import(Database::connection());
        import.setArea(kCafe);
        const QString csv = QStringLiteral("%1;%2;%3\nA1;Arroz;99\nC9;Malta;80\n")
                                .arg(ProductImportService::columnName(ImportColumn::Code),
                                     ProductImportService::columnName(ImportColumn::Name),
                                     ProductImportService::columnName(ImportColumn::Price));
        const ImportPlan plan = import.plan(csv, false);
        QCOMPARE(plan.errorCount, 1);
        QVERIFY(plan.rows.first().error.contains(QStringLiteral("Mercado")));
        QVERIFY(import.apply(csv, false, m_admin.userId).ok);
        QCOMPARE(text(QStringLiteral("SELECT shelf FROM products WHERE code = 'C9'")), kCafe);
        int count = 0;
        QString error;
        QTemporaryDir dir;
        QVERIFY(import.exportTo(dir.filePath(QStringLiteral("c.csv")), CsvWriter::Spanish, false, &count, &error));
        QCOMPARE(count, 4);   // refresco frio, pizza, jugo y malta
    }

    void categoriesByArea()
    {
        ProductService ps(Database::connection());
        QString error;
        const int drinks = ps.ensureCategory(QStringLiteral("Bebidas"), &error);
        const int food = ps.ensureCategory(QStringLiteral("Comidas"), &error);
        ps.ensureCategory(QStringLiteral("Nueva"), &error);
        QVERIFY(exec(QStringLiteral("UPDATE products SET category_id = %1 WHERE id = %2").arg(drinks).arg(m_soda.id)));
        QVERIFY(exec(QStringLiteral("UPDATE products SET category_id = %1 WHERE id = %2").arg(food).arg(m_pizza.id)));
        ProductController products(Database::connection(), &m_admin);
        products.reloadCategories();
        QCOMPARE(column(products.categoryFilterModel(), "name").mid(1), QStringList{QStringLiteral("Bebidas")});
        QCOMPARE(column(products.categoryModel(), "name").mid(1),
                 QStringList({QStringLiteral("Bebidas"), QStringLiteral("Nueva")}));
    }

    // La Tienda: ni rastro de la cafeteria.
    void shopSeesOnlyTheMarket()
    {
        stock(m_cold.id, 1000);
        SupplyService service(Database::connection());
        QString error;
        TransferRequest t;
        t.productId = m_soda.id;
        t.qtyMilli = 1000;
        QVERIFY(service.transfer(t, m_admin.userId, nullptr, &error));
        const QString id = QString::number(m_cold.id);

        ProductController products(Database::connection(), &m_admin);
        products.setMarketEdition(false);
        products.setArea(kCafe);   // sin efecto
        products.reload();
        QCOMPARE(products.products()->rowCount(), 2);
        QVERIFY(!column(products.products(), "productId").contains(id));
        QVERIFY(products.get(m_cold.id).isEmpty());
        QVERIFY(products.get(m_soda.id).value(QStringLiteral("twin")).toMap().isEmpty());

        SaleController sale(Database::connection(), &m_admin);
        sale.setMarketEdition(false);
        QVERIFY(!ok(sale.addProduct(m_cold.id)));
        QVERIFY(sale.addByCode(m_cold.code).value(QStringLiteral("notFound")).toBool());
        sale.setSearchText(QStringLiteral("750"));
        QCOMPARE(sale.searchResults()->rowCount(), 1);

        MarketController market(Database::connection(), &m_admin);
        market.setMarketEdition(false);
        market.refresh();
        QVERIFY(!column(market.menu(), "productId").contains(id));

        InventoryController inv(Database::connection(), &m_admin);
        inv.setMarketEdition(false);
        inv.setShowAllMovements(true);
        inv.reload();
        for (int i = 0; i < inv.movements()->rowCount(); ++i) {
            QVERIFY(!role(inv.movements(), i, "typeText").toString().contains(QStringLiteral("Cafeter")));
            if (role(inv.movements(), i, "typeText").toString() == QStringLiteral("Traslado"))
                QVERIFY(role(inv.movements(), i, "note").toString().isEmpty());
        }
        QCOMPARE(inv.movements()->rowCount(), 3);   // dos entradas y el traslado

        ProductImportService import(Database::connection());
        import.setExportKind(ProductFilter::Closed);
        import.setArea(kMarket);
        const ImportPlan plan = import.plan(QStringLiteral("%1;%2\n%3;9\n")
                                                .arg(ProductImportService::columnName(ImportColumn::Code),
                                                     ProductImportService::columnName(ImportColumn::Price), m_cold.code),
                                            false);
        QCOMPARE(plan.errorCount, 1);
        QVERIFY(!plan.rows.first().error.contains(QStringLiteral("Cafeter")));

        QCOMPARE(ProductRepository(Database::connection()).countLowStock(kMarket), 0);
    }

    void migratesWithData_data()
    {
        QTest::addColumn<int>("version");
        QTest::newRow("v7") << 7;
        QTest::newRow("v8") << 8;
        QTest::newRow("v9") << 9;
    }

    void migratesWithData()
    {
        QFETCH(int, version);
        open();
        runScripts({"001_init", "002_inventory", "003_cash", "004_users", "005_refunds", "006_credit_expenses",
                    "007_suppliers_purchases"});
        if (version >= 8)
            runScripts({"008_market"});
        if (version >= 9)
            runScripts({"009_supplies"});
        QVERIFY(exec(QStringLiteral("PRAGMA user_version = %1").arg(version)));
        QVERIFY(exec(QStringLiteral("INSERT INTO products (id, code, barcode, name, price_cents, stock_milli) "
                                    "VALUES (1, '1', '555', 'Malta', 500, 4000), (2, '2', '666', 'Malta', 700, 2000)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO cash_sessions (id, opened_by, opening_cents) VALUES (1, 1, 0)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO sales (id, number, session_id, user_id, subtotal_cents, total_cents) "
                                    "VALUES (1, 1, 1, 1, 1200, 1200)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO sale_items (sale_id, product_id, product_name, qty_milli, price_cents, "
                                    "cost_cents, line_total_cents) VALUES (1, 1, 'Malta', 1000, 500, 300, 500), "
                                    "(1, 2, 'Malta', 1000, 700, 300, 700)")));
        if (version >= 8) {
            QVERIFY(exec(QStringLiteral("UPDATE products SET kind = 'prepared', in_menu = 1 WHERE id = 2")));
            QVERIFY(exec(QStringLiteral("UPDATE sale_items SET prepared = 1 WHERE product_id = 2")));
        }
        if (version >= 9)
            QVERIFY(exec(QStringLiteral("INSERT INTO products (id, code, name, price_cents, area) "
                                        "VALUES (3, '3', 'Harina', 0, 'kitchen')")));

        QString error;
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        QCOMPARE(Migrator::currentVersion(Database::connection()), 10);
        const bool prepared = version >= 8;
        QCOMPARE(reload(1).area, kMarket);
        QCOMPARE(reload(1).barcode, QStringLiteral("555"));
        QCOMPARE(reload(2).area, prepared ? kCafe : kMarket);
        QCOMPARE(reload(2).barcode, QStringLiteral("666"));
        QCOMPARE(text(QStringLiteral("SELECT COALESCE(barcode, '-') || '/' || COALESCE(cafe_barcode, '-') "
                                     "FROM products WHERE id = 2")),
                 prepared ? QStringLiteral("-/666") : QStringLiteral("666/-"));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM sale_items WHERE shelf = 'cafe'")), qint64(prepared ? 1 : 0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM users WHERE shelf IS NOT NULL")), qint64(0));
        if (version >= 9)
            QCOMPARE(reload(3).area, kCafe);
        if (prepared) {   // el mismo codigo de barras ya se puede usar en el mercado
            const Product again = make(QStringLiteral("9"), QStringLiteral("Malta lata"), 800, 300, kMarket,
                                       QStringLiteral("closed"), QStringLiteral("666"));
            QVERIFY(again.id > 0);
        }
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM pragma_foreign_key_check")), qint64(0));
    }
};

QTEST_MAIN(TstAreas)
#include "tst_areas.moc"
