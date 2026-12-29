#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>

#include "core/Session.h"
#include "core/services/MarketService.h"
#include "core/services/OrderService.h"
#include "data/repositories/SettingsRepository.h"
#include "models/MenuModel.h"

// Menu, pedidos, raciones y mermas, expuesto a QML como "marketCtrl".
class MarketController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *menu READ menu CONSTANT)
    Q_PROPERTY(QVariantList menuCategories READ menuCategories NOTIFY menuChanged)
    Q_PROPERTY(int menuCategory READ menuCategory WRITE setMenuCategory NOTIFY menuCategoryChanged)
    // "market" (cerrados del menu) o "cafe" (elaboracion): pestanas de Venta. Se recuerda en la sesion.
    Q_PROPERTY(QString menuArea READ menuArea WRITE setMenuArea NOTIFY menuAreaChanged)
    Q_PROPERTY(QVariantList pendingOrders READ pendingOrders NOTIFY ordersChanged)
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY ordersChanged)
    Q_PROPERTY(QVariantList deliveredOrders READ deliveredOrders NOTIFY ordersChanged)
    Q_PROPERTY(QVariantList portions READ portions NOTIFY portionsChanged)
    Q_PROPERTY(QVariantList activity READ activity NOTIFY portionsChanged)
    Q_PROPERTY(bool hasLeftovers READ hasLeftovers NOTIFY portionsChanged)
    // kitchenTicket, kitchenPrinter, containerProductId, containerName, containerPriceText
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)

public:
    MarketController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    void setMarketEdition(bool market) { m_market = market; }

    QAbstractItemModel *menu() { return &m_menu; }
    QVariantList menuCategories() const { return m_menuCategories; }
    int menuCategory() const { return m_menuCategory; }
    void setMenuCategory(int id);
    QString menuArea() const { return m_menuArea; }
    void setMenuArea(const QString &area);
    QVariantList pendingOrders() const { return m_pending; }
    int pendingCount() const { return m_pending.size(); }
    QVariantList deliveredOrders() const { return m_delivered; }
    QVariantList portions() const { return m_portions; }
    QVariantList activity() const { return m_activity; }
    bool hasLeftovers() const { return m_hasLeftovers; }
    QVariantMap settings() const { return m_settings; }

    // Salida: { ok, error }
    Q_INVOKABLE QVariantMap deliver(int orderId);
    Q_INVOKABLE QVariantMap undeliver(int orderId);
    Q_INVOKABLE QVariantMap addPortions(int productId, const QString &qtyText, const QString &note);
    // [{ id, name, portionsText }]
    Q_INVOKABLE QVariantList leftovers();
    // items: [{ id, qtyText, reason }]. Salida: { ok, error, count }
    Q_INVOKABLE QVariantMap registerWaste(const QVariantList &items);
    Q_INVOKABLE QVariantMap saveSettings(const QVariantMap &values);
    // [{ id, name }]
    Q_INVOKABLE QVariantList containerChoices();

public slots:
    void refresh();
    // Al entrar otro usuario se vuelve a la pestana Mercado.
    void resetMenuArea();

signals:
    void menuChanged();
    void menuCategoryChanged();
    void menuAreaChanged();
    void ordersChanged();
    void portionsChanged();
    void settingsChanged();
    void stockChanged();   // raciones o mermas: inventario, productos y reportes cambian

private:
    int userId() const { return m_session ? m_session->userId : 0; }
    bool isAdmin() const { return m_session && m_session->isAdmin(); }
    void reloadMenu();
    void reloadOrders();
    void reloadPortions();
    void reloadSettings();

    OrderService m_orderService;
    MarketService m_service;
    ProductRepository m_productsRepo;
    SettingsRepository m_settingsRepo;
    const Session *m_session;
    bool m_market = true;
    MenuModel m_menu;
    QVector<MenuItem> m_allMenu;
    QVariantList m_menuCategories;
    int m_menuCategory = 0;
    QString m_menuArea = QStringLiteral("market");
    int m_otherCategory = 0;   // categoria de la otra pestana
    QVariantList m_pending;
    QVariantList m_delivered;
    QVariantList m_portions;
    QVariantList m_activity;
    bool m_hasLeftovers = false;
    QVariantMap m_settings;
};
