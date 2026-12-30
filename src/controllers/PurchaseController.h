#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>

#include "core/Session.h"
#include "core/services/ProductService.h"
#include "core/services/PurchaseService.h"
#include "core/services/SupplierService.h"
#include "data/repositories/ProductRepository.h"

// Proveedores y compras (solo administradores), expuesto a QML como "purchaseCtrl".
class PurchaseController : public QObject
{
    Q_OBJECT
    // [{ id, name, phone, note, balance, balanceText, active, lastText }]
    Q_PROPERTY(QVariantList suppliers READ suppliers NOTIFY changed)
    Q_PROPERTY(QString supplierSearch READ supplierSearch WRITE setSupplierSearch NOTIFY changed)
    Q_PROPERTY(bool onlyOwed READ onlyOwed WRITE setOnlyOwed NOTIFY changed)
    Q_PROPERTY(bool includeInactive READ includeInactive WRITE setIncludeInactive NOTIFY changed)
    Q_PROPERTY(QString payablesText READ payablesText NOTIFY changed)
    Q_PROPERTY(int creditorsCount READ creditorsCount NOTIFY changed)
    // [{ id, number, dateText, supplierName, invoice, totalText, itemCount, voided }]
    Q_PROPERTY(QVariantList purchases READ purchases NOTIFY changed)
    Q_PROPERTY(QString purchaseSearch READ purchaseSearch WRITE setPurchaseSearch NOTIFY changed)
    Q_PROPERTY(int purchaseSupplierId READ purchaseSupplierId WRITE setPurchaseSupplierId NOTIFY changed)
    // La lista de compras muestra las que tienen alguna linea del area abierta, o todas.
    Q_PROPERTY(QString area READ area NOTIFY changed)
    Q_PROPERTY(bool showAllAreas READ showAllAreas WRITE setShowAllAreas NOTIFY changed)

public:
    PurchaseController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    QVariantList suppliers() const { return m_suppliers; }
    QString supplierSearch() const { return m_supplierSearch; }
    void setSupplierSearch(const QString &s);
    bool onlyOwed() const { return m_onlyOwed; }
    void setOnlyOwed(bool on);
    bool includeInactive() const { return m_includeInactive; }
    void setIncludeInactive(bool on);
    QString payablesText() const;
    int creditorsCount() const { return m_creditors; }
    QVariantList purchases() const { return m_purchases; }
    QString purchaseSearch() const { return m_purchaseSearch; }
    void setPurchaseSearch(const QString &s);
    int purchaseSupplierId() const { return m_purchaseSupplierId; }
    void setPurchaseSupplierId(int id);

    QString area() const { return m_area; }
    void setArea(const QString &area);
    bool showAllAreas() const { return m_showAllAreas; }
    void setShowAllAreas(bool on);

    Q_INVOKABLE QVariantMap supplier(int id);
    Q_INVOKABLE QVariantMap saveSupplier(const QVariantMap &form);
    Q_INVOKABLE QVariantMap setSupplierActive(int id, bool active);
    Q_INVOKABLE QVariantList supplierEntries(int id);
    Q_INVOKABLE QVariantMap registerPayment(int id, const QString &amountText, const QString &method,
                                            const QString &note);
    Q_INVOKABLE QVariantMap removePayment(int entryId);
    Q_INVOKABLE QVariantList pickSuppliers(const QString &text);
    // destination: "market" | "cafe" | "supply"; vacio = el area abierta.
    // [{ id, code, name, unit, costText, stockText, supply, area, createIn }]
    // createIn != "": solo existe en la otra area (id es el de alla): usar createTwin antes de anadirlo.
    Q_INVOKABLE QVariantList searchProducts(const QString &text, const QString &destination = QString());
    // Crea en area el gemelo de productId. Salida: { ok, error, id, product (como los de la busqueda) }
    Q_INVOKABLE QVariantMap createTwin(int productId, const QString &area, const QString &priceText);
    // La Tienda no compra insumos.
    void setMarketEdition(bool market) { m_market = market; }
    // Nombre del producto cuyo codigo o codigo de barras es exactamente text; vacio si no hay.
    Q_INVOKABLE QString productWithCode(const QString &text);
    Q_INVOKABLE QVariantMap lineTotals(const QVariantList &lines);
    Q_INVOKABLE QVariantMap savePurchase(const QVariantMap &form);
    Q_INVOKABLE QVariantMap purchase(int id);
    Q_INVOKABLE QVariantMap voidPurchase(int id);
    Q_INVOKABLE QVariantList priceHistory(int productId);
    // format "es" | "std"
    Q_INVOKABLE QVariantMap exportPayables(const QString &format);

public slots:
    void reload();

signals:
    void changed();
    void stockChanged();
    void cashChanged();

private:
    bool isAdmin() const { return m_session && m_session->isAdmin(); }
    QVariantMap toMap(const Supplier &s) const;
    QVariantMap productMap(const Product &p, const QString &createIn = QString()) const;

    SupplierService m_supplierService;
    PurchaseService m_purchaseService;
    ProductRepository m_products;
    ProductService m_productService;
    QSqlDatabase m_db;
    QString m_area = QStringLiteral("market");
    bool m_showAllAreas = false;
    const Session *m_session;
    QVariantList m_suppliers;
    QVariantList m_purchases;
    QString m_supplierSearch;
    QString m_purchaseSearch;
    int m_purchaseSupplierId = 0;
    bool m_onlyOwed = false;
    bool m_market = true;
    bool m_includeInactive = false;
    qint64 m_payables = 0;
    int m_creditors = 0;
};
