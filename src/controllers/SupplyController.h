#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>

#include "core/Area.h"
#include "core/Session.h"
#include "core/services/SupplyService.h"

// Insumos de elaboracion, expuesto a QML como "supplyCtrl".
// El cajero ve cantidades, saca, devuelve y trae del mercado; nunca ve costos ni crea insumos.
class SupplyController : public QObject
{
    Q_OBJECT
    // [{ id, name, unit, stockText, minText, usedTodayText, low, empty, costText }]
    Q_PROPERTY(QVariantList supplies READ supplies NOTIFY changed)
    Q_PROPERTY(int lowCount READ lowCount NOTIFY changed)
    // Hoy: [{ timeText, userName, supplyName, qtyText, flow, kindText, note }]
    Q_PROPERTY(QVariantList activity READ activity NOTIFY changed)
    // Traslados entre areas: el usuario tiene las dos.
    Q_PROPERTY(bool canTransfer READ canTransfer NOTIFY changed)

public:
    SupplyController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    void setMarketEdition(bool market) { m_market = market; }

    QVariantList supplies() const { return m_supplies; }
    int lowCount() const { return m_lowCount; }
    QVariantList activity() const { return m_activity; }
    bool canTransfer() const
    {
        return active() && m_session->canUse(Area::market()) && m_session->canUse(Area::cafe());
    }

    // Insumos desactivados [{ id, code, name }] para reactivarlos (solo administrador).
    Q_INVOKABLE QVariantList inactiveSupplies();
    // Productos cerrados de fromArea ("market"|"cafe") con existencia, por nombre o codigo (sin costos).
    // [{ id, code, name, unit, stockText, area, twinId, twinStockText, twinPriceText }]
    // Para un cajero solo se puede trasladar si twinId > 0.
    Q_INVOKABLE QVariantList transferChoices(const QString &fromArea, const QString &text = QString());
    // El producto y su gemelo: { id, name, unit, area, areaText, stockText, priceText, otherArea,
    // otherAreaText, exists, twinId, twinName, twinStockText, twinPriceText, canTransfer } o vacio.
    Q_INVOKABLE QVariantMap twinOf(int productId);
    // create (solo si no hay gemelo, administrador): { name, price, minQty } textos.
    // Salida: { ok, error, targetId }
    Q_INVOKABLE QVariantMap transfer(int productId, const QString &qtyText, const QString &note = QString(),
                                     const QVariantMap &create = QVariantMap());

    // Salida: { ok, error }
    Q_INVOKABLE QVariantMap takeOut(int supplyId, const QString &qtyText, const QString &note);
    Q_INVOKABLE QVariantMap giveBack(int supplyId, const QString &qtyText, const QString &note);
    // target: id de un insumo, o { name, unit, minQty } para crear uno (solo administrador).
    // qtyIn vacio = la misma cantidad que sale. Salida: { ok, error, supplyId }
    Q_INVOKABLE QVariantMap moveToSupply(int productId, const QVariant &target, const QString &qtyOut,
                                         const QString &qtyIn, const QString &note);
    // [{ id, name, unit, stockText, remembered }] con el recordado primero.
    Q_INVOKABLE QVariantList supplyChoices(int productId);
    // Productos del mercado con existencia, para "Traer del mercado" (sin costos).
    // [{ id, code, name, unit, stockText }]
    Q_INVOKABLE QVariantList searchSaleProducts(const QString &text);
    // { id, code, name, unit, stockText, supplyId } o vacio.
    Q_INVOKABLE QVariantMap saleProduct(int productId);

public slots:
    void refresh();

signals:
    void changed();
    void stockChanged();   // inventario, productos, venta y reportes deben releer

private:
    int userId() const { return m_session ? m_session->userId : 0; }
    bool isAdmin() const { return m_session && m_session->isAdmin(); }
    bool active() const { return m_market && userId() > 0; }
    bool seesCafe() const { return !m_session || m_session->canUse(Area::cafe()); }
    QVariantMap done(bool ok, const QString &error);

    SupplyService m_service;
    ProductRepository m_products;
    const Session *m_session;
    bool m_market = true;
    QVariantList m_supplies;
    QVariantList m_activity;
    int m_lowCount = 0;
};
