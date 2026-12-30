#include <QtTest>

#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QSqlQuery>
#include <QStandardPaths>

#include <memory>

#include "app/AppController.h"
#include "app/Formatter.h"
#include "controllers/AreaController.h"
#include "controllers/CashController.h"
#include "controllers/HelpController.h"
#include "controllers/InventoryController.h"
#include "controllers/ProductController.h"
#include "controllers/PurchaseController.h"
#include "controllers/SaleController.h"
#include "controllers/ScanGuard.h"
#include "controllers/SupplyController.h"
#include "core/User.h"
#include "core/services/ProductService.h"
#include "data/Database.h"
#include "data/Migrator.h"

namespace {
// Reloj de las teclas, en milisegundos (como QKeyEvent::timestamp()).
qint64 g_clock = 100000;

// true si algun filtro se trago la pulsacion (no llego al campo).
void press(QQuickWindow *w, int key, const QString &text, qint64 ms, bool autorepeat = false,
           Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    QKeyEvent down(QEvent::KeyPress, key, mods, text, autorepeat);
    down.setTimestamp(ms);
    QCoreApplication::sendEvent(w, &down);
    QKeyEvent up(QEvent::KeyRelease, key, mods, text, autorepeat);
    up.setTimestamp(ms);
    QCoreApplication::sendEvent(w, &up);
}

// Escribe text con step ms entre teclas y, si end != 0, pulsa esa tecla al final.
void type(QQuickWindow *w, const QString &text, int step, int end = Qt::Key_Return)
{
    g_clock += 1000;
    for (const QChar c : text) {
        press(w, c.toUpper().unicode(), QString(c), g_clock);
        g_clock += step;
    }
    if (end)
        press(w, end, end == Qt::Key_Tab ? QStringLiteral("\t") : QStringLiteral("\r"), g_clock);
}
void scan(QQuickWindow *w, const QString &code, int end = Qt::Key_Return) { type(w, code, 5, end); }
void human(QQuickWindow *w, const QString &text, int end = 0) { type(w, text, 90, end); }

// Alimenta el detector con esas separaciones (la ultima es la del Enter).
QString detect(const QString &code, const QVector<int> &gaps)
{
    ScanDetector d;
    qint64 ms = 5000;
    for (int i = 0; i < code.size(); ++i) {
        d.feed(code.at(i), ms);
        ms += gaps.at(i % gaps.size());
    }
    return d.end(ms);
}

QString prop(QObject *o, const char *name) { return o->property(name).toString(); }

bool hasText(QQuickItem *item, const QString &part)
{
    if (item->property("text").toString().contains(part))
        return true;
    for (QQuickItem *child : item->childItems()) {
        if (hasText(child, part))
            return true;
    }
    return false;
}

const char *kQml = R"(
import QtQuick 2.12
import QtQuick.Controls 2.12
import "theme"
import "components"
import "screens"

ApplicationWindow {
    width: 1366; height: 768; visible: true
    property alias dialog: dialog
    property alias safeField: safeField
    property alias searchField: searchField
    property alias button: button
    property alias purchase: purchase
    property alias entry: entry
    property alias adjust: adjust
    property int hits: 0
    property int edited: 0
    property string total: "total " + safeField.text

    AppDialog {
        id: dialog
        title: "Prueba"
        scanSafe: true
        width: 500
        Column {
            AppTextField { id: safeField; onAccepted: hits++; onTextEdited: edited++ }
            AppTextField { id: searchField; scanSafe: false; onAccepted: hits++ }
            AppButton { id: button; text: "Cobrar"; Keys.onReturnPressed: hits++ }
        }
    }
    NewPurchaseDialog { id: purchase }
    PurchaseDialog { id: entry }
    AdjustDialog { id: adjust }
}
)";
} // namespace

class TstScanGuard : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        qputenv("QT_QUICK_BACKEND", "software");   // el CI no tiene OpenGL
        QQuickStyle::setStyle(QStringLiteral("Fusion"));
    }

    void shortCodeIsAScan() { QCOMPARE(detect(QStringLiteral("503"), {5}), QStringLiteral("503")); }
    void ean13IsAScan() { QCOMPARE(detect(QStringLiteral("7501234567890"), {10}), QStringLiteral("7501234567890")); }
    void windowsClockSteps()
    {
        // La hora de Windows avanza a saltos: 0, 16, 16, 0...
        QCOMPARE(detect(QStringLiteral("7501234567890"), {0, 16, 16, 0}), QStringLiteral("7501234567890"));
        QCOMPARE(detect(QStringLiteral("503"), {16, 16, 15}), QStringLiteral("503"));
        QCOMPARE(detect(QStringLiteral("503"), {0, 0, 31}), QStringLiteral("503"));
    }
    void humansAreNotScans()
    {
        for (int gap : {36, 60, 80, 120}) {
            QCOMPARE(detect(QStringLiteral("503"), {gap}), QString());
            QCOMPARE(detect(QStringLiteral("1500"), {gap}), QString());
        }
        // Persona rapida con dos teclas casi juntas.
        QCOMPARE(detect(QStringLiteral("1500"), {70, 3, 70, 60}), QString());
        QCOMPARE(detect(QStringLiteral("1500"), {5, 5, 5, 90}), QString());   // Enter a mano
        QCOMPARE(detect(QStringLiteral("500"), {5, 60, 5}), QString());
    }
    void limits()
    {
        QCOMPARE(detect(QStringLiteral("12"), {5}), QString());          // corto
        QCOMPARE(detect(QStringLiteral("503"), {30}), QString());        // media lenta
        QCOMPARE(detect(QStringLiteral("503"), {25}), QStringLiteral("503"));
        ScanDetector d;                                                  // sin hora no se detecta
        for (const QChar c : QStringLiteral("503"))
            d.feed(c, 0);
        QCOMPARE(d.end(0), QString());
    }
    void pauseStartsAgain()
    {
        // Un parron de la interfaz no cambia la hora de las teclas; una pausa real si.
        ScanDetector d;
        QVERIFY(d.feed(QLatin1Char('1'), 1000));
        QVERIFY(d.feed(QLatin1Char('2'), 1200));    // "12" a mano
        QVERIFY(d.feed(QLatin1Char('5'), 2000));    // empieza la lectura
        QVERIFY(!d.feed(QLatin1Char('0'), 2005));
        QVERIFY(!d.feed(QLatin1Char('3'), 2010));
        QCOMPARE(d.end(2015), QStringLiteral("503"));
        QCOMPARE(d.end(2016), QString());           // ya consumida
    }

    void window()
    {
        openBase();
        Session session;
        session.userId = 1;
        session.role = Role::admin();

        AppController app;
        app.setMarketEdition(true);
        Formatter formatter;
        AreaController area(&session);
        area.setMarketEdition(true);
        ProductController products(Database::connection(), &session);
        products.setMarketEdition(true);
        SaleController sale(Database::connection(), &session);
        CashController cash(Database::connection(), &session);
        PurchaseController purchases(Database::connection(), &session);
        purchases.setMarketEdition(true);
        SupplyController supplies(Database::connection(), &session);
        InventoryController inventory(Database::connection(), &session);
        HelpController help(Database::connection());
        ScanGuard guard;

        add(QStringLiteral("77"), QStringLiteral("Refresco"), QStringLiteral("7501234567890"));
        add(QStringLiteral("503"), QStringLiteral("Galletas"), QString());

        QQmlApplicationEngine engine;
        QQmlContext *ctx = engine.rootContext();
        ctx->setContextProperty(QStringLiteral("app"), &app);
        ctx->setContextProperty(QStringLiteral("fmt"), &formatter);
        ctx->setContextProperty(QStringLiteral("areaCtrl"), &area);
        ctx->setContextProperty(QStringLiteral("productCtrl"), &products);
        ctx->setContextProperty(QStringLiteral("saleCtrl"), &sale);
        ctx->setContextProperty(QStringLiteral("cashCtrl"), &cash);
        ctx->setContextProperty(QStringLiteral("purchaseCtrl"), &purchases);
        ctx->setContextProperty(QStringLiteral("supplyCtrl"), &supplies);
        ctx->setContextProperty(QStringLiteral("inventoryCtrl"), &inventory);
        ctx->setContextProperty(QStringLiteral("help"), &help);
        QQmlComponent component(&engine);
        component.setData(kQml, QUrl(QStringLiteral("qrc:/qml/test.qml")));
        std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto *w = qobject_cast<QQuickWindow *>(root.get());
        QVERIFY(w);
        guard.watch(w);
        w->requestActivate();
        QVERIFY(QTest::qWaitForWindowExposed(w));
        QSignalSpy spy(&guard, &ScanGuard::scanned);

        protectedDialog(w, spy);
        if (!QTest::currentTestFailed())
            purchaseLines(w, spy);
        if (!QTest::currentTestFailed())
            oneClickPerField(w);
        for (const char *name : {"entry", "adjust"}) {
            if (!QTest::currentTestFailed())
                doubtfulQuantity(w, inventory, name);
        }
    }

private:
    static void openBase()
    {
        Database::close();
        QString error;
        QVERIFY2(Database::open(QStringLiteral(":memory:"), &error), qPrintable(error));
        QVERIFY2(Migrator::run(Database::connection(), &error), qPrintable(error));
    }

    static void add(const QString &code, const QString &name, const QString &barcode)
    {
        Product p;
        p.code = code;
        p.name = name;
        p.barcode = barcode;
        p.priceCents = 10000;
        p.costCents = 6000;
        QString error;
        QVERIFY2(ProductService(Database::connection()).save(p, &error), qPrintable(error));
    }

    void protectedDialog(QQuickWindow *w, QSignalSpy &spy)
    {
        QObject *dialog = w->property("dialog").value<QObject *>();
        auto *safe = w->property("safeField").value<QQuickItem *>();
        auto *search = w->property("searchField").value<QQuickItem *>();
        auto *button = w->property("button").value<QQuickItem *>();
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        safe->forceActiveFocus();
        QTRY_COMPARE(w->activeFocusItem(), safe);

        // Escribir a mano es como siempre: queda lo escrito y Enter acepta.
        human(w, QStringLiteral("1250"), Qt::Key_Return);
        QCOMPARE(prop(safe, "text"), QStringLiteral("1250"));
        QCOMPARE(w->property("hits").toInt(), 1);
        QCOMPARE(spy.count(), 0);

        // Lectura con una seleccion: vuelven texto, seleccion, cursor y lo que depende; sin Enter.
        QVERIFY(QMetaObject::invokeMethod(safe, "select", Q_ARG(int, 3), Q_ARG(int, 1)));
        scan(w, QStringLiteral("7501234567890"));
        QCOMPARE(prop(safe, "text"), QStringLiteral("1250"));
        QCOMPARE(safe->property("selectionStart").toInt(), 1);
        QCOMPARE(safe->property("selectionEnd").toInt(), 3);
        QCOMPARE(safe->property("cursorPosition").toInt(), 1);
        QCOMPARE(prop(w, "total"), QStringLiteral("total 1250"));
        QCOMPARE(w->property("hits").toInt(), 1);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("7501234567890"));
        QVERIFY(prop(dialog, "scanNotice").contains(QStringLiteral("7501234567890")));

        // Terminada en Tab: tampoco se mueve el foco.
        scan(w, QStringLiteral("503"), Qt::Key_Tab);
        QCOMPARE(prop(safe, "text"), QStringLiteral("1250"));
        QCOMPARE(w->activeFocusItem(), safe);
        QCOMPARE(spy.count(), 1);
        spy.clear();

        // Sin Enter no se detecta.
        QVERIFY(QMetaObject::invokeMethod(safe, "selectAll"));
        scan(w, QStringLiteral("503"), 0);
        QCOMPARE(prop(safe, "text"), QStringLiteral("503"));
        QCOMPARE(spy.count(), 0);

        // Tecla mantenida (autorrepeticion) seguida de Enter: es una persona.
        QVERIFY(QMetaObject::invokeMethod(safe, "clear"));
        g_clock += 1000;
        press(w, Qt::Key_0, QStringLiteral("0"), g_clock);
        for (int i = 0; i < 6; ++i)
            press(w, Qt::Key_0, QStringLiteral("0"), g_clock += 30, true);
        press(w, Qt::Key_Return, QStringLiteral("\r"), g_clock += 10);
        QCOMPARE(prop(safe, "text"), QStringLiteral("0000000"));
        QCOMPARE(w->property("hits").toInt(), 2);
        QCOMPARE(spy.count(), 0);

        // El foco en un boton: el Enter del lector no lo pulsa.
        button->forceActiveFocus();
        scan(w, QStringLiteral("503"));
        QCOMPARE(w->property("hits").toInt(), 2);
        QCOMPARE(spy.count(), 1);
        spy.clear();

        // Un buscador (scanSafe: false) recibe la lectura y su Enter.
        search->forceActiveFocus();
        scan(w, QStringLiteral("503"));
        QCOMPARE(prop(search, "text"), QStringLiteral("503"));
        QCOMPARE(w->property("hits").toInt(), 3);
        QCOMPARE(spy.count(), 0);
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
    }

    static QVariantList items(QObject *purchase)
    {
        QVariant out;
        QMetaObject::invokeMethod(purchase, "items", Q_RETURN_ARG(QVariant, out));
        if (out.userType() != QMetaType::QVariantList)
            out = out.value<QJSValue>().toVariant();
        return out.toList();
    }
    static QString line(QObject *purchase, int row, const char *key)
    {
        return items(purchase).value(row).toMap().value(QLatin1String(key)).toString();
    }

    void purchaseLines(QQuickWindow *w, QSignalSpy &spy)
    {
        QObject *purchase = w->property("purchase").value<QObject *>();
        QVERIFY(QMetaObject::invokeMethod(purchase, "openNew"));
        QTRY_VERIFY(purchase->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(purchase, "focusProductSearch"));

        // Escanear en el buscador, escribir la cantidad y escanear 503 estando en Cantidad.
        scan(w, QStringLiteral("7501234567890"));
        QCOMPARE(items(purchase).size(), 1);
        human(w, QStringLiteral("12"));
        QCOMPARE(line(purchase, 0, "qty"), QStringLiteral("12"));
        QQuickItem *qty = w->activeFocusItem();
        scan(w, QStringLiteral("503"));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(items(purchase).size(), 2);
        QCOMPARE(line(purchase, 0, "qty"), QStringLiteral("12"));
        QCOMPARE(prop(qty, "text"), QStringLiteral("12"));
        QCOMPARE(line(purchase, 1, "qty"), QStringLiteral("1"));
        QCOMPARE(purchase->property("totals").toMap().value(QStringLiteral("totalText")).toString(),
                 QStringLiteral("780.00"));

        // En Costo, con un producto que ya esta: a su linea, sin repetir ni sumar.
        human(w, QStringLiteral("2"), Qt::Key_Return);     // cantidad de Galletas y a Costo
        QQuickItem *cost = w->activeFocusItem();
        const QString before = prop(cost, "text");
        scan(w, QStringLiteral("7501234567890"));
        QCOMPARE(prop(cost, "text"), before);
        QCOMPARE(items(purchase).size(), 2);
        QCOMPARE(line(purchase, 1, "cost"), before);
        QCOMPARE(w->activeFocusItem(), qty);

        // Codigo desconocido desde Cantidad: nada cambia y queda en el buscador con su rechazo.
        scan(w, QStringLiteral("999999"));
        QCOMPARE(line(purchase, 0, "qty"), QStringLiteral("12"));
        QCOMPARE(items(purchase).size(), 2);
        QVERIFY(prop(purchase, "errorText").contains(QStringLiteral("999999")));
        QCOMPARE(prop(w->activeFocusItem(), "text"), QStringLiteral("999999"));

        // 503 escrito a mano como cantidad: se queda, con aviso amarillo al salir.
        qty->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(qty, "selectAll"));
        QVERIFY(!hasText(w->contentItem(), QStringLiteral("También es el código de")));
        human(w, QStringLiteral("503"), Qt::Key_Return);
        QCOMPARE(line(purchase, 0, "qty"), QStringLiteral("503"));
        QTRY_VERIFY(hasText(w->contentItem(), QStringLiteral("503 unidades? También es el código de Galletas")));
    }

    static void click(QQuickWindow *w, QQuickItem *item)
    {
        QTest::mouseClick(w, Qt::LeftButton, Qt::NoModifier,
                          item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
    }
    // Campos de texto visibles con ese contenido.
    static QQuickItem *field(QQuickItem *item, const QString &text)
    {
        if (item->inherits("QQuickTextInput") && item->isVisible() && prop(item, "text") == text)
            return item;
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = field(child, text))
                return found;
        }
        return nullptr;
    }

    // Un solo clic en Cantidad o Costo de otra linea basta para escribir ahi.
    void oneClickPerField(QQuickWindow *w)
    {
        QObject *purchase = w->property("purchase").value<QObject *>();
        human(w, QStringLiteral("45"));                       // costo de la primera linea
        QCOMPARE(line(purchase, 0, "cost"), QStringLiteral("45"));
        for (int turn = 0; turn < 2; ++turn) {
            for (const QPair<int, const char *> &target : QVector<QPair<int, const char *>>{{1, "qty"}, {0, "cost"}, {1, "cost"}, {0, "qty"}}) {
                QQuickItem *item = field(w->contentItem(), line(purchase, target.first, target.second));
                QVERIFY(item);
                click(w, item);
                QCOMPARE(w->activeFocusItem(), item);
                const QString value = QString::number(100 * (turn + 1) + 10 * target.first + (target.second[0] == 'q' ? 1 : 2));
                press(w, Qt::Key_A, QString(), g_clock += 1000, false, Qt::ControlModifier);
                human(w, value);
                QCOMPARE(line(purchase, target.first, target.second), value);
            }
        }
        QVERIFY(QMetaObject::invokeMethod(purchase, "close"));
        QTRY_VERIFY(!purchase->property("visible").toBool());
    }

    static qint64 stock(int id)
    {
        Product p;
        ProductRepository(Database::connection()).get(id, &p);
        return p.stockMilli;
    }
    static QQuickItem *named(QQuickItem *item, const QString &name)
    {
        if (item->objectName() == name && item->isVisible())
            return item;
        for (QQuickItem *child : item->childItems()) {
            if (QQuickItem *found = named(child, name))
                return found;
        }
        return nullptr;
    }

    // Una cantidad que parece un codigo no se guarda con Enter, Tab ni Ctrl+S: hay que confirmarla.
    void doubtfulQuantity(QQuickWindow *w, InventoryController &inventory, const char *name)
    {
        QObject *dialog = w->property(name).value<QObject *>();
        const bool entry = qstrcmp(name, "entry") == 0;
        Product p;
        QVERIFY(ProductRepository(Database::connection()).getByCode(QStringLiteral("77"), &p));
        inventory.reload();
        inventory.setSelectedProductId(0);
        inventory.setSelectedProductId(p.id);
        const qint64 before = p.stockMilli;
        QVERIFY(QMetaObject::invokeMethod(dialog, "openFor", Q_ARG(QVariant, QVariant(inventory.selectedProduct()))));
        QTRY_VERIFY(dialog->property("opened").toBool());

        // Lectura cortada: 5 a mano, 503 sin Enter y otro Enter despues.
        human(w, QStringLiteral("5503"), Qt::Key_Return);
        QVERIFY(prop(dialog, "doubtText").contains(QStringLiteral("Termina en 503")));
        QTRY_VERIFY(named(w->contentItem(), QStringLiteral("confirmDoubt")));
        for (int i = 0; i < 8; ++i) {
            press(w, Qt::Key_Return, QStringLiteral("\r"), g_clock += 1000);
            press(w, Qt::Key_Space, QStringLiteral(" "), g_clock += 1000);
            press(w, Qt::Key_Tab, QStringLiteral("\t"), g_clock += 1000);
        }
        press(w, Qt::Key_S, QString(), g_clock += 1000, false, Qt::ControlModifier);
        scan(w, QStringLiteral("7501234567890"));
        QCOMPARE(stock(p.id), before);   // el Espacio en Cancelar puede haber cerrado: nada guardado

        // Otra cantidad quita la pregunta y vuelve a comprobarse.
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "openFor", Q_ARG(QVariant, QVariant(inventory.selectedProduct()))));
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(prop(dialog, "doubtText"), QString());
        human(w, QStringLiteral("503"), Qt::Key_Return);
        QVERIFY(prop(dialog, "doubtText").contains(QStringLiteral("503 también es el código de Galletas")));
        human(w, QStringLiteral("5000"));
        QCOMPARE(prop(dialog, "doubtText"), QString());
        press(w, Qt::Key_Return, QStringLiteral("\r"), g_clock += 1000);
        QVERIFY(prop(dialog, "doubtText").contains(QStringLiteral("mucho más de lo habitual")));
        QCOMPARE(stock(p.id), before);
        QTRY_VERIFY(named(w->contentItem(), QStringLiteral("confirmDoubt")));
        QTest::qWait(50);
        click(w, named(w->contentItem(), QStringLiteral("confirmDoubt")));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QCOMPARE(stock(p.id), entry ? before + 5000000 : 5000000);

        // Lo normal entra a la primera; se deja el stock en 20.
        inventory.setSelectedProductId(0);
        inventory.setSelectedProductId(p.id);
        QVERIFY(inventory.adjust({{QStringLiteral("productId"), p.id}, {QStringLiteral("counted"), QStringLiteral("20")},
                                  {QStringLiteral("reason"), inventory.adjustReasons().first()}}).value(QStringLiteral("ok")).toBool());
        QVERIFY(QMetaObject::invokeMethod(dialog, "openFor", Q_ARG(QVariant, QVariant(inventory.selectedProduct()))));
        QTRY_VERIFY(dialog->property("opened").toBool());
        human(w, QStringLiteral("24"), Qt::Key_Return);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QCOMPARE(stock(p.id), entry ? qint64(44000) : qint64(24000));
        QSqlQuery(Database::connection()).exec(QStringLiteral("DELETE FROM stock_movements"));
    }
};

QTEST_MAIN(TstScanGuard)
#include "tst_scanguard.moc"
