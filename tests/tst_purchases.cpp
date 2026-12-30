#include <QtTest>

#include <QSignalSpy>
#include <QSqlQuery>

#include "controllers/PurchaseController.h"
#include "core/services/CashService.h"
#include "core/services/InventoryService.h"
#include "core/services/ProductService.h"
#include "core/services/PurchaseService.h"
#include "core/services/ReportService.h"
#include "core/services/SupplierService.h"
#include "data/Database.h"
#include "data/Migrator.h"

namespace {
qint64 scalar(const QString &sql)
{
    QSqlQuery q(Database::connection());
    if (q.exec(sql) && q.next())
        return q.value(0).toLongLong();
    return -999;
}

bool exec(const QString &sql)
{
    QSqlQuery q(Database::connection());
    return q.exec(sql);
}

QVariantMap item(int productId, const QString &qty, const QString &cost, bool updateCost = true)
{
    return {{QStringLiteral("productId"), productId}, {QStringLiteral("qty"), qty},
            {QStringLiteral("cost"), cost}, {QStringLiteral("updateCost"), updateCost}};
}
} // namespace

// Proveedores, compras, cuentas por pagar, caja, anulaciones e historial de precios.
class TstPurchases : public QObject
{
    Q_OBJECT

    int m_user = 0;
    int m_supplier = 0;
    Product m_cola;   // costo 80.00, stock 10
    Product m_pan;    // costo 5.00, stock 0

    static QString cup() { return QStringLiteral("CUP"); }

    PurchaseDraft draft(qint64 qty = 10000, qint64 cost = 9000, qint64 paid = 0,
                        const QString &method = QString()) const
    {
        PurchaseDraft d;
        d.supplierId = m_supplier;
        d.date = QDate::currentDate();
        d.invoice = QStringLiteral("F-7");
        d.lines = {{m_cola.id, qty, cost, true}};
        d.paidCents = paid;
        d.method = method;
        return d;
    }

    Purchase buy(const PurchaseDraft &d)
    {
        PurchaseService s(Database::connection());
        Purchase p;
        QString error;
        if (!s.save(d, m_user, &p, &error))
            qWarning("%s", qPrintable(error));
        return p;
    }

    QString saveError(const PurchaseDraft &d)
    {
        PurchaseService s(Database::connection());
        QString error;
        return s.save(d, m_user, nullptr, &error) ? QString() : error;
    }

    static qint64 balance(int id) { return SupplierService(Database::connection()).suppliers().balance(id); }
    qint64 cost(int productId) const
    {
        return scalar(QStringLiteral("SELECT cost_cents FROM products WHERE id = %1").arg(productId));
    }
    qint64 stock(int productId) const
    {
        return scalar(QStringLiteral("SELECT stock_milli FROM products WHERE id = %1").arg(productId));
    }

    void openCash(qint64 opening = 100000)
    {
        QString error;
        QVERIFY2(CashService(Database::connection()).open(opening, m_user, nullptr, &error), qPrintable(error));
    }

    static qint64 expectedCash()
    {
        CashService cash(Database::connection());
        CashSession s;
        return cash.current(&s) ? cash.summary(s).expected.first().expectedCents : -1;
    }

    Session admin() const
    {
        Session s;
        s.userId = m_user;
        s.role = QStringLiteral("admin");
        return s;
    }

private slots:
    void init()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        m_user = int(scalar(QStringLiteral("SELECT id FROM users LIMIT 1")));
        ProductService ps(Database::connection());
        m_cola = Product();
        m_cola.code = QStringLiteral("1");
        m_cola.name = QStringLiteral("Cola");
        m_cola.priceCents = 12000;
        m_cola.costCents = 8000;
        QVERIFY(ps.save(m_cola, &error));
        m_pan = Product();
        m_pan.code = QStringLiteral("2");
        m_pan.barcode = QStringLiteral("750100");
        m_pan.name = QStringLiteral("Pan");
        m_pan.priceCents = 1000;
        m_pan.costCents = 500;
        QVERIFY(ps.save(m_pan, &error));
        InventoryService inv(Database::connection());
        QVERIFY(inv.registerPurchase(m_cola.id, 10000, -1, false, QString(), m_user, &error));
        SupplierService sup(Database::connection());
        Supplier s;
        s.name = QStringLiteral("Mayorista Sur");
        QVERIFY2(sup.save(s, &error), qPrintable(error));
        m_supplier = s.id;
    }

    void cleanupTestCase() { Database::close(); }

    void creditPurchase()
    {
        PurchaseDraft d = draft();
        d.lines.append({m_pan.id, 1500, 333, false});
        const Purchase p = buy(d);
        QCOMPARE(p.number, 1);
        QCOMPARE(p.totalCents, qint64(90000 + 500));   // 1.5 * 3.33 redondeado
        QCOMPARE(stock(m_cola.id), qint64(20000));
        QCOMPARE(stock(m_pan.id), qint64(1500));
        QCOMPARE(cost(m_cola.id), qint64(9000));
        QCOMPARE(cost(m_pan.id), qint64(500));         // sin actualizar costo
        QCOMPARE(balance(m_supplier), p.totalCents);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE type = 'purchase' "
                                       "AND purchase_id = %1 AND note = 'Compra #1 · Mayorista Sur'").arg(p.id)),
                 qint64(2));
        QCOMPARE(buy(draft()).number, 2);
    }

    void initialPayment_data()
    {
        QTest::addColumn<QString>("method");
        QTest::addColumn<qint64>("paid");
        for (const char *m : {"till", "transfer", "other"}) {
            QTest::addRow("%s parcial", m) << QString::fromLatin1(m) << qint64(30000);
            QTest::addRow("%s total", m) << QString::fromLatin1(m) << qint64(90000);
        }
    }

    void initialPayment()
    {
        QFETCH(QString, method);
        QFETCH(qint64, paid);
        openCash();
        const Purchase p = buy(draft(10000, 9000, paid, method));
        QVERIFY(p.id > 0);
        QCOMPARE(balance(m_supplier), 90000 - paid);
        const bool till = method == QLatin1String("till");
        QCOMPARE(expectedCash(), till ? 100000 - paid : qint64(100000));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM cash_movements")), qint64(till ? 1 : 0));
        if (till) {
            QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM cash_movements "
                                           "WHERE reason = 'Pago a proveedor · Mayorista Sur'")), qint64(1));
        }
    }

    void tillPaymentNeedsCashAndRollsBackEverything()
    {
        const PurchaseDraft d = draft(10000, 9000, 30000, QStringLiteral("till"));
        QVERIFY(saveError(d).contains(QStringLiteral("caja")));       // sin caja
        openCash(20000);
        QVERIFY(saveError(d).contains(QStringLiteral("efectivo")));   // no alcanza
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM purchases")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM purchase_items")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM supplier_entries")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements")), qint64(1));
        QCOMPARE(stock(m_cola.id), qint64(10000));
        QCOMPARE(cost(m_cola.id), qint64(8000));
        QCOMPARE(expectedCash(), qint64(20000));
    }

    void databaseFailureRollsBack()
    {
        openCash();
        QVERIFY(exec(QStringLiteral("CREATE TRIGGER fallo BEFORE INSERT ON supplier_entries "
                                    "WHEN NEW.kind = 'payment' BEGIN SELECT RAISE(ABORT, 'fallo'); END")));
        QVERIFY(!saveError(draft(10000, 9000, 30000, QStringLiteral("till"))).isEmpty());
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM purchases")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM supplier_entries")), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM cash_movements")), qint64(0));
        QCOMPARE(stock(m_cola.id), qint64(10000));
        QCOMPARE(cost(m_cola.id), qint64(8000));
    }

    void validation()
    {
        PurchaseDraft d = draft();
        d.supplierId = 0;
        QVERIFY(!saveError(d).isEmpty());
        d = draft();
        d.lines.clear();
        QVERIFY(!saveError(d).isEmpty());
        QVERIFY(!saveError(draft(0)).isEmpty());
        QVERIFY(!saveError(draft(1000, -1)).isEmpty());
        QVERIFY(!saveError(draft(1000, 0)).isEmpty());                      // total cero
        QVERIFY(!saveError(draft(PurchaseLimits::maxQtyMilli, PurchaseLimits::maxCents)).isEmpty());
        QVERIFY(!saveError(draft(1000, 100, 101, QStringLiteral("other"))).isEmpty());   // mas que el total
        QVERIFY(!saveError(draft(1000, 100, 100, QStringLiteral("cheque"))).isEmpty());
        d = draft();
        d.date = QDate::currentDate().addDays(1);
        QVERIFY(!saveError(d).isEmpty());
        d.date = QDate();
        QVERIFY(!saveError(d).isEmpty());
        d = draft();
        d.lines = {{999, 1000, 100, false}};
        QVERIFY(!saveError(d).isEmpty());
        d = draft();
        d.lines.append(d.lines.first());
        QVERIFY(saveError(d).contains(QStringLiteral("repetido")));
        QString error;
        SupplierService sup(Database::connection());
        Supplier dup;
        dup.name = QStringLiteral("  mayorista   SUR ");
        QVERIFY(!sup.save(dup, &error));
        QVERIFY(sup.setActive(m_supplier, false, &error));
        QVERIFY(saveError(draft()).contains(QStringLiteral("desactivado")));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM purchases")), qint64(0));
    }

    void voidRestoresStockAndCost()
    {
        const Purchase p = buy(draft());
        PurchaseService s(Database::connection());
        QString error;
        QVERIFY2(s.voidPurchase(p.id, m_user, &error), qPrintable(error));
        QCOMPARE(stock(m_cola.id), qint64(10000));
        QCOMPARE(cost(m_cola.id), qint64(8000));
        QCOMPARE(balance(m_supplier), qint64(0));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE type = 'adjust' "
                                       "AND qty_milli = -10000 AND note = 'Anulación de compra #1'")), qint64(1));
        QVERIFY(!s.voidPurchase(p.id, m_user, &error));   // no dos veces

        // Si el costo cambio despues, no se toca
        const Purchase other = buy(draft());
        QVERIFY(exec(QStringLiteral("UPDATE products SET cost_cents = 9500 WHERE id = %1").arg(m_cola.id)));
        QVERIFY(s.voidPurchase(other.id, m_user, &error));
        QCOMPARE(cost(m_cola.id), qint64(9500));
    }

    void voidKeepsCostOfLaterPurchase()
    {
        const Purchase first = buy(draft());
        const Purchase second = buy(draft());   // mismo costo: sigue vigente al anular la primera
        PurchaseService s(Database::connection());
        QString error;
        QVERIFY2(s.voidPurchase(first.id, m_user, &error), qPrintable(error));
        QCOMPARE(cost(m_cola.id), qint64(9000));
        QVERIFY2(s.voidPurchase(second.id, m_user, &error), qPrintable(error));
        QCOMPARE(balance(m_supplier), qint64(0));
    }

    void voidWithoutStockNamesAllProducts()
    {
        PurchaseDraft d = draft();
        d.lines.append({m_pan.id, 2000, 500, false});
        const Purchase p = buy(d);
        QVERIFY(exec(QStringLiteral("UPDATE products SET stock_milli = 1000")));
        PurchaseService s(Database::connection());
        QString error;
        QVERIFY(!s.voidPurchase(p.id, m_user, &error));
        QVERIFY(error.contains(QStringLiteral("Cola")));
        QVERIFY(error.contains(QStringLiteral("Pan")));
        QCOMPARE(stock(m_cola.id), qint64(1000));
        QCOMPARE(balance(m_supplier), p.totalCents);
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM purchases WHERE status = 'voided'")), qint64(0));
    }

    void voidingAPaidPurchaseLeavesCredit()
    {
        const Purchase p = buy(draft(10000, 9000, 90000, QStringLiteral("transfer")));
        PurchaseService s(Database::connection());
        QString error;
        QVERIFY(s.voidPurchase(p.id, m_user, &error));
        QCOMPARE(balance(m_supplier), qint64(-90000));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM supplier_entries WHERE kind = 'payment'")), qint64(1));

        SupplierService sup(Database::connection());
        QVERIFY(!sup.registerPayment(m_supplier, 100, QStringLiteral("other"), QString(), m_user, &error));
        // No se paga mas de lo que queda debiendo tras descontar el saldo a favor
        QVERIFY(!saveError(draft(20000, 9000, 180000, QStringLiteral("other"))).isEmpty());
        QVERIFY(buy(draft(20000, 9000, 90000, QStringLiteral("other"))).id > 0);
        QCOMPARE(balance(m_supplier), qint64(0));
    }

    void paymentsAndRemoval()
    {
        buy(draft());
        SupplierService sup(Database::connection());
        QString error;
        const QString till = QStringLiteral("till");
        QVERIFY(!sup.registerPayment(m_supplier, 100, till, QString(), m_user, &error));   // sin caja
        openCash();
        QVERIFY(!sup.registerPayment(m_supplier, 0, till, QString(), m_user, &error));
        QVERIFY(!sup.registerPayment(m_supplier, 90001, till, QString(), m_user, &error));
        QVERIFY2(sup.registerPayment(m_supplier, 20000, till, QString(), m_user, &error), qPrintable(error));
        const int first = int(scalar(QStringLiteral("SELECT MAX(id) FROM supplier_entries")));
        QCOMPARE(expectedCash(), qint64(80000));
        QVERIFY2(sup.removePayment(first, &error), qPrintable(error));
        QCOMPARE(expectedCash(), qint64(100000));
        QCOMPARE(balance(m_supplier), qint64(90000));

        QVERIFY(sup.registerPayment(m_supplier, 20000, till, QString(), m_user, &error));
        const int kept = int(scalar(QStringLiteral("SELECT MAX(id) FROM supplier_entries")));
        QVERIFY(sup.registerPayment(m_supplier, 10000, QStringLiteral("transfer"), QString(), m_user, &error));
        const int outside = int(scalar(QStringLiteral("SELECT MAX(id) FROM supplier_entries")));
        QVERIFY(CashService(Database::connection()).close({{cup(), 80000}}, m_user, nullptr, &error));
        QVERIFY(!sup.removePayment(kept, &error));
        QVERIFY(error.contains(QStringLiteral("cerró")));
        openCash();                                       // otra caja tampoco sirve
        QVERIFY(!sup.removePayment(kept, &error));
        QVERIFY(sup.removePayment(outside, &error));
        QCOMPARE(balance(m_supplier), qint64(70000));
        const int charge = int(scalar(QStringLiteral("SELECT id FROM supplier_entries WHERE kind = 'charge'")));
        QVERIFY(!sup.removePayment(charge, &error));
    }

    void supplierWithDebtCannotBeDeactivated()
    {
        buy(draft());
        SupplierService sup(Database::connection());
        QString error;
        QVERIFY(!sup.setActive(m_supplier, false, &error));
        int creditors = 0;
        QCOMPARE(sup.suppliers().payables(&creditors), qint64(90000));
        QCOMPARE(creditors, 1);
        QVERIFY(sup.registerPayment(m_supplier, 90000, QStringLiteral("other"), QString(), m_user, &error));
        QVERIFY(sup.setActive(m_supplier, false, &error));
    }

    void priceHistory()
    {
        InventoryService inv(Database::connection());
        QString error;
        QVERIFY(inv.registerPurchase(m_cola.id, 1000, 8000, false, QString(), m_user, &error));
        PurchaseService s(Database::connection());
        const Purchase voided = buy(draft(1000, 20000));
        QVERIFY(s.voidPurchase(voided.id, m_user, &error));
        buy(draft(2000, 9000));
        const QVector<PurchasePrice> h = s.purchases().priceHistory(m_cola.id);
        QCOMPARE(h.size(), 2);                                   // sin la anulada ni la entrada sin costo
        QCOMPARE(h.at(0).supplierName, QStringLiteral("Mayorista Sur"));
        QCOMPARE(h.at(0).costCents, qint64(9000));
        QCOMPARE(h.at(0).previousCostCents, qint64(8000));
        QCOMPARE(h.at(1).supplierName, QString());
        QCOMPARE(h.at(1).previousCostCents, qint64(-1));

        const Session session = admin();
        PurchaseController c(Database::connection(), &session);
        const QVariantList rows = c.priceHistory(m_cola.id);
        QCOMPARE(rows.first().toMap().value(QStringLiteral("changeText")).toString(), QStringLiteral("+12.5 %"));
        QVERIFY(rows.first().toMap().value(QStringLiteral("increased")).toBool());
        QCOMPARE(rows.last().toMap().value(QStringLiteral("changeText")).toString(), QString());
    }

    void netProfitDoesNotChange()
    {
        openCash();
        const QDate today = QDate::currentDate();
        ReportService rep(Database::connection());
        const ReportSummary before = rep.summary(today, today);
        const Purchase p = buy(draft(10000, 9000, 50000, QStringLiteral("till")));
        QVERIFY(p.id > 0);
        const ReportSummary after = rep.summary(today, today);
        QCOMPARE(after.expenses, before.expenses);
        QCOMPARE(after.netProfit, before.netProfit);
    }

    void controllerContract()
    {
        openCash();
        const Session session = admin();
        PurchaseController c(Database::connection(), &session);
        QSignalSpy stockSpy(&c, &PurchaseController::stockChanged);
        QSignalSpy cashSpy(&c, &PurchaseController::cashChanged);

        const QVariantMap totals = c.lineTotals({item(m_cola.id, "2", "90"), item(m_pan.id, "x", "1")});
        QVERIFY(!totals.value("valid").toBool());
        QCOMPARE(totals.value("total").toDouble(), 18000.0);
        QCOMPARE(totals.value("lines").toList().first().toMap().value("totalText").toString(), QString("180.00"));
        QCOMPARE(c.searchProducts("750100").first().toMap().value("name").toString(), QString("Pan"));

        const QVariantMap saved = c.savePurchase({{"supplierId", m_supplier},
                                                  {"date", QDate::currentDate().toString("dd/MM/yyyy")},
                                                  {"items", QVariantList{item(m_cola.id, "2", "90")}},
                                                  {"paid", "80"}, {"method", "till"}});
        QVERIFY2(saved.value("ok").toBool(), qPrintable(saved.value("error").toString()));
        QCOMPARE(saved.value("pendingText").toString(), QString("100.00"));
        QCOMPARE(stockSpy.count(), 1);
        QCOMPARE(cashSpy.count(), 1);
        QCOMPARE(c.payablesText(), QString("100.00"));
        QCOMPARE(c.purchases().size(), 1);
        c.setPurchaseSearch("#1");
        QCOMPARE(c.purchases().size(), 1);
        c.setPurchaseSearch("nada");
        QCOMPARE(c.purchases().size(), 0);

        const QVariantMap detail = c.purchase(saved.value("id").toInt());
        const QVariantMap line = detail.value("items").toList().first().toMap();
        QCOMPARE(line.value("previousCostText").toString(), QString("80.00"));
        QVERIFY(line.value("costChanged").toBool());

        const QVariantList entries = c.supplierEntries(m_supplier);
        QCOMPARE(entries.size(), 2);
        QCOMPARE(entries.first().toMap().value("amountText").toString(), QString("−80.00"));
        QVERIFY(entries.first().toMap().value("removable").toBool());
        QVERIFY(!entries.last().toMap().value("removable").toBool());
        QVERIFY(c.removePayment(entries.first().toMap().value("id").toInt()).value("ok").toBool());
        QCOMPARE(cashSpy.count(), 2);
        QVERIFY(c.voidPurchase(saved.value("id").toInt()).value("ok").toBool());
        QCOMPARE(stockSpy.count(), 2);
    }

    void cashierIsRejected()
    {
        buy(draft());
        Session session = admin();
        session.role = QStringLiteral("cashier");
        PurchaseController c(Database::connection(), &session);
        QVERIFY(c.suppliers().isEmpty());
        QVERIFY(c.purchases().isEmpty());
        QVERIFY(c.searchProducts("Cola").isEmpty());
        QVERIFY(c.supplierEntries(m_supplier).isEmpty());
        QVERIFY(!c.saveSupplier({{"name", "Otro"}}).value("ok").toBool());
        QVERIFY(!c.registerPayment(m_supplier, "1", "other", QString()).value("ok").toBool());
        QVERIFY(!c.voidPurchase(1).value("ok").toBool());
        QVERIFY(!c.purchase(1).value("ok").toBool());
        QVERIFY(!c.exportPayables("es").value("ok").toBool());
    }

    void migrateFromVersion6WithData()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        const QStringList scripts = {"001_init", "002_inventory", "003_cash", "004_users", "005_refunds",
                                     "006_credit_expenses"};
        for (const QString &name : scripts) {
            QFile f(QStringLiteral(":/sql/%1.sql").arg(name));
            QVERIFY(f.open(QIODevice::ReadOnly));
            for (const QString &s : Migrator::splitStatements(QString::fromUtf8(f.readAll())))
                QVERIFY2(exec(s), qPrintable(s));
        }
        QVERIFY(exec(QStringLiteral("PRAGMA user_version = 6")));
        QVERIFY(exec(QStringLiteral("INSERT INTO products (id, code, name, cost_cents, stock_milli) "
                                    "VALUES (1, '9', 'Viejo', 300, 4000)")));
        QVERIFY(exec(QStringLiteral("INSERT INTO stock_movements (product_id, type, qty_milli, cost_cents, user_id) "
                                    "SELECT 1, 'purchase', 4000, 300, id FROM users LIMIT 1")));

        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
        QCOMPARE(Migrator::currentVersion(Database::connection()), Migrator::latestVersion());
        QCOMPARE(stock(1), qint64(4000));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM stock_movements WHERE purchase_id IS NULL")), qint64(1));
        const QVector<PurchasePrice> h = PurchaseService(Database::connection()).purchases().priceHistory(1);
        QCOMPARE(h.size(), 1);
        QCOMPARE(h.first().costCents, qint64(300));
        QCOMPARE(scalar(QStringLiteral("SELECT COUNT(*) FROM suppliers")), qint64(0));
    }
};

QTEST_GUILESS_MAIN(TstPurchases)
#include "tst_purchases.moc"
