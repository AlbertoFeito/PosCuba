#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QDir>
#include <QLockFile>
#include <QUrl>

#include "app/AppController.h"
#include "app/Formatter.h"
#include "controllers/AreaController.h"
#include "controllers/BackupController.h"
#include "controllers/CashController.h"
#include "controllers/CatalogController.h"
#include "controllers/CurrencyController.h"
#include "controllers/CustomerController.h"
#include "controllers/ExpenseController.h"
#include "controllers/HelpController.h"
#include "controllers/InventoryController.h"
#include "controllers/MarketController.h"
#include "controllers/ProductController.h"
#include "controllers/PurchaseController.h"
#include "controllers/RefundController.h"
#include "controllers/ReportController.h"
#include "controllers/SaleController.h"
#include "controllers/ScanGuard.h"
#include "controllers/SupplyController.h"
#include "controllers/TicketController.h"
#include "controllers/TransfermovilController.h"
#include "controllers/UserController.h"
#include "data/Database.h"
#include "qr/QrItem.h"

#ifndef POS_MARKET_EDITION
#define POS_MARKET_EDITION 0
#endif

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif

    // PCs viejas con drivers OpenGL malos: ejecutar con --software
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], "--software") == 0)
            QQuickWindow::setSceneGraphBackend(QStringLiteral("software"));
    }

    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("PosCuba"));
    QCoreApplication::setApplicationName(QStringLiteral("PosCuba"));
    QCoreApplication::setApplicationVersion(QStringLiteral(POS_VERSION));
    const bool market = POS_MARKET_EDITION != 0;
    QGuiApplication::setWindowIcon(QIcon(market ? QStringLiteral(":/icons/poscuba-mercado.png")
                                                : QStringLiteral(":/icons/poscuba.png")));

    // Fusion existe en Qt 5.14 y Qt 6 y se ve igual en ambos.
    QQuickStyle::setStyle(QStringLiteral("Fusion"));

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    // Las dos ediciones comparten la base de datos: solo una abierta a la vez.
    QLockFile lock(QDir(dataDir).filePath(QStringLiteral("pos.lock")));
    lock.setStaleLockTime(0);   // solo se descarta si su proceso ya no existe
    const bool locked = lock.tryLock(200);

    AppController controller;
    controller.setMarketEdition(market);
    if (!locked && lock.error() == QLockFile::LockFailedError) {
        QQmlApplicationEngine notice;
        notice.rootContext()->setContextProperty(QStringLiteral("app"), &controller);
        notice.load(QUrl(QStringLiteral("qrc:/qml/AlreadyOpen.qml")));
        if (notice.rootObjects().isEmpty())
            return -1;
        return app.exec();
    }
    controller.initialize(QDir(dataDir).filePath(QStringLiteral("pos.db")));

    Formatter formatter;
    // Area abierta. Va primero: al cambiar la sesion fija el area antes de que se relea lo demas.
    AreaController areaController(controller.session());
    areaController.setMarketEdition(market);
    QObject::connect(&controller, &AppController::sessionChanged, &areaController, &AreaController::sessionChanged);
    ProductController productController(Database::connection(), controller.session());
    InventoryController inventoryController(Database::connection(), controller.session());
    SaleController saleController(Database::connection(), controller.session());
    CashController cashController(Database::connection(), controller.session());
    TicketController ticketController(Database::connection(), controller.session());
    TransfermovilController transfermovilController(Database::connection(), controller.session());
    ReportController reportController(Database::connection(), controller.session());
    UserController userController(controller.userService(), controller.session());
    BackupController backupController(Database::connection(), controller.session());
    CurrencyController currencyController(Database::connection(), controller.session());
    HelpController helpController(Database::connection());
    helpController.setMarketEdition(market);
    helpController.setSession(controller.session());
    QObject::connect(&controller, &AppController::sessionChanged, &helpController, &HelpController::sessionChanged);
    CatalogController catalogController(Database::connection(), controller.session());
    QObject::connect(&catalogController, &CatalogController::catalogChanged, &app, [&]() {
        productController.reloadCategories();
        productController.reload();
        inventoryController.reload();
    });
    CustomerController customerController(Database::connection(), controller.session());
    ExpenseController expenseController(Database::connection(), controller.session());
    expenseController.reload();   // registra los gastos fijos que tocan
    QObject::connect(&backupController, &BackupController::dataRestored, &customerController, &CustomerController::reload);
    QObject::connect(&backupController, &BackupController::dataRestored, &expenseController, &ExpenseController::reload);
    QObject::connect(&customerController, &CustomerController::paymentRegistered, &cashController, &CashController::refresh);
    QObject::connect(&saleController, &SaleController::creditSale, &customerController, &CustomerController::reload);
    QObject::connect(&expenseController, &ExpenseController::cashChanged, &cashController, &CashController::refresh);
    QObject::connect(&expenseController, &ExpenseController::expensesChanged, &reportController, &ReportController::refresh);
    PurchaseController purchaseController(Database::connection(), controller.session());
    QObject::connect(&controller, &AppController::sessionChanged, &purchaseController, &PurchaseController::reload);
    QObject::connect(&backupController, &BackupController::dataRestored, &purchaseController, &PurchaseController::reload);
    QObject::connect(&purchaseController, &PurchaseController::cashChanged, &cashController, &CashController::refresh);
    QObject::connect(&purchaseController, &PurchaseController::stockChanged, &app, [&]() {
        inventoryController.reload();
        productController.reloadCategories();
        productController.reload();
        saleController.refreshResults();
        reportController.refresh();
    });
    RefundController refundController(Database::connection(), controller.session(), controller.userService());
    QObject::connect(&refundController, &RefundController::refunded, &app, [&]() {
        cashController.refresh();
        inventoryController.reload();
        productController.reload();
        reportController.refresh();
        customerController.reload();
    });
    QObject::connect(&currencyController, &CurrencyController::currenciesEdited, &app, [&]() {
        saleController.refreshCurrencies();
        ticketController.reloadSettings();
        cashController.refresh();
    });
    QObject::connect(&userController, &UserController::usersChanged, &controller, &AppController::refreshLoginUsers);
    QObject::connect(&userController, &UserController::usersChanged, &controller, &AppController::refreshSessionUser);
    MarketController marketController(Database::connection(), controller.session());
    marketController.setMarketEdition(market);
    productController.setMarketEdition(market);
    catalogController.setMarketEdition(market);
    saleController.setMarketEdition(market);
    inventoryController.setMarketEdition(market);
    purchaseController.setMarketEdition(market);
    reportController.setMarketEdition(market);

    // Insumos: se releen con compras, inventario, catalogo y sesion; al moverlos se relee el resto.
    SupplyController supplyController(Database::connection(), controller.session());
    supplyController.setMarketEdition(market);
    QObject::connect(&purchaseController, &PurchaseController::stockChanged, &supplyController, &SupplyController::refresh);
    QObject::connect(&inventoryController, &InventoryController::stockChanged, &supplyController, &SupplyController::refresh);
    QObject::connect(&productController, &ProductController::productsChanged, &supplyController, &SupplyController::refresh);
    QObject::connect(&catalogController, &CatalogController::catalogChanged, &supplyController, &SupplyController::refresh);
    QObject::connect(&saleController, &SaleController::saleCompleted, &supplyController, &SupplyController::refresh);
    QObject::connect(&controller, &AppController::sessionChanged, &supplyController, &SupplyController::refresh);
    QObject::connect(&controller, &AppController::sessionChanged, &marketController, &MarketController::resetCategories);
    QObject::connect(&areaController, &AreaController::areaChanged, &app, [&]() {
        const QString area = areaController.area();
        saleController.setArea(area);
        marketController.setArea(area);
        productController.setArea(area);
        inventoryController.setArea(area);
        purchaseController.setArea(area);
        catalogController.setArea(area);
    });
    // Toda via que cambie existencias relee la venta: la cuenta abierta marca lo que no alcanza.
    QObject::connect(&inventoryController, &InventoryController::stockChanged,
                     &saleController, &SaleController::refreshResults);
    QObject::connect(&productController, &ProductController::productsChanged,
                     &saleController, &SaleController::refreshResults);
    QObject::connect(&catalogController, &CatalogController::catalogChanged,
                     &saleController, &SaleController::refreshResults);
    QObject::connect(&refundController, &RefundController::refunded,
                     &saleController, &SaleController::refreshResults);
    QObject::connect(&supplyController, &SupplyController::stockChanged, &app, [&]() {
        productController.reloadCategories();
        inventoryController.reload();
        productController.reload();
        saleController.refreshResults();
        marketController.refresh();
        reportController.refresh();
    });
    // Menu, pedidos y raciones se releen con cualquier cambio de ventas, productos, stock o sesion.
    QObject::connect(&saleController, &SaleController::saleCompleted, &marketController, &MarketController::refresh);
    QObject::connect(&refundController, &RefundController::refunded, &marketController, &MarketController::refresh);
    QObject::connect(&productController, &ProductController::productsChanged,
                     &marketController, &MarketController::refresh);
    QObject::connect(&catalogController, &CatalogController::catalogChanged,
                     &marketController, &MarketController::refresh);
    QObject::connect(&inventoryController, &InventoryController::stockChanged,
                     &marketController, &MarketController::refresh);
    QObject::connect(&purchaseController, &PurchaseController::stockChanged,
                     &marketController, &MarketController::refresh);
    QObject::connect(&controller, &AppController::sessionChanged, &marketController, &MarketController::refresh);
    QObject::connect(&marketController, &MarketController::stockChanged, &app, [&]() {
        inventoryController.reload();
        productController.reload();
        saleController.refreshResults();
        reportController.refresh();
    });
    ticketController.refreshPrinters();
    if (controller.dbReady()) {
        productController.reloadCategories();
        productController.reload();
        inventoryController.reload();
        saleController.refreshCurrencies();
        saleController.refreshSession();
        cashController.refresh();
        ticketController.reloadSettings();
        transfermovilController.reload();
        marketController.refresh();
        supplyController.refresh();
        backupController.autoBackupIfDue();
    }
    QObject::connect(&cashController, &CashController::sessionClosed, &backupController, &BackupController::autoBackupNow);
    // Tras restaurar un respaldo todo se relee de la base (sin reiniciar la app).
    QObject::connect(&backupController, &BackupController::dataRestored, &app, [&]() {
        saleController.clearCart();
        productController.reloadCategories();
        productController.reload();
        inventoryController.reload();
        saleController.refreshCurrencies();
        saleController.refreshSession();
        cashController.refresh();
        ticketController.reloadSettings();
        transfermovilController.reload();
        reportController.refresh();
        currencyController.refresh();
        helpController.reloadSettings();
        marketController.refresh();
        supplyController.refresh();
        controller.reloadAfterRestore();
    });
    QObject::connect(&cashController, &CashController::sessionOpenedOrClosed,
                     &saleController, &SaleController::refreshSession);
    QObject::connect(&saleController, &SaleController::saleCompleted, &cashController, &CashController::refresh);
    QObject::connect(&saleController, &SaleController::saleCompleted,
                     &inventoryController, &InventoryController::reload);
    QObject::connect(&saleController, &SaleController::saleCompleted, &productController, &ProductController::reload);
    QObject::connect(&productController, &ProductController::productsChanged,
                     &inventoryController, &InventoryController::reload);
    QObject::connect(&inventoryController, &InventoryController::stockChanged,
                     &productController, &ProductController::reload);

    qmlRegisterType<QrItem>("PosCuba", 1, 0, "QrItem");

    ScanGuard scanGuard;
    QQmlApplicationEngine engine;
    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty(QStringLiteral("app"), &controller);
    ctx->setContextProperty(QStringLiteral("areaCtrl"), &areaController);
    ctx->setContextProperty(QStringLiteral("fmt"), &formatter);
    ctx->setContextProperty(QStringLiteral("productCtrl"), &productController);
    ctx->setContextProperty(QStringLiteral("inventoryCtrl"), &inventoryController);
    ctx->setContextProperty(QStringLiteral("saleCtrl"), &saleController);
    ctx->setContextProperty(QStringLiteral("cashCtrl"), &cashController);
    ctx->setContextProperty(QStringLiteral("ticketCtrl"), &ticketController);
    ctx->setContextProperty(QStringLiteral("transfermovilCtrl"), &transfermovilController);
    ctx->setContextProperty(QStringLiteral("reportCtrl"), &reportController);
    ctx->setContextProperty(QStringLiteral("userCtrl"), &userController);
    ctx->setContextProperty(QStringLiteral("backupCtrl"), &backupController);
    ctx->setContextProperty(QStringLiteral("currencyCtrl"), &currencyController);
    ctx->setContextProperty(QStringLiteral("help"), &helpController);
    ctx->setContextProperty(QStringLiteral("refundCtrl"), &refundController);
    ctx->setContextProperty(QStringLiteral("catalogCtrl"), &catalogController);
    ctx->setContextProperty(QStringLiteral("customerCtrl"), &customerController);
    ctx->setContextProperty(QStringLiteral("expenseCtrl"), &expenseController);
    ctx->setContextProperty(QStringLiteral("purchaseCtrl"), &purchaseController);
    ctx->setContextProperty(QStringLiteral("marketCtrl"), &marketController);
    ctx->setContextProperty(QStringLiteral("supplyCtrl"), &supplyController);
    ctx->setContextProperty(QStringLiteral("scanGuard"), &scanGuard);
    engine.load(QUrl(QStringLiteral("qrc:/qml/main.qml")));
    if (engine.rootObjects().isEmpty())
        return -1;
    scanGuard.watch(qobject_cast<QQuickWindow *>(engine.rootObjects().first()));

    return app.exec();
}
