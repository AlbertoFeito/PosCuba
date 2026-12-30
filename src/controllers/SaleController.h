#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QSqlDatabase>
#include <QVariantList>
#include <QVariantMap>

#include "core/Session.h"
#include "core/services/CashService.h"
#include "core/services/SaleService.h"
#include "data/repositories/CurrencyRepository.h"
#include "data/repositories/ProductRepository.h"
#include "models/CartModel.h"
#include "models/ProductListModel.h"

class SaleController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *cart READ cart CONSTANT)
    Q_PROPERTY(QAbstractItemModel *searchResults READ searchResults CONSTANT)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY totalsChanged)
    Q_PROPERTY(QString subtotalText READ subtotalText NOTIFY totalsChanged)
    Q_PROPERTY(QString discountText READ discountText NOTIFY totalsChanged)
    Q_PROPERTY(QString discountLabel READ discountLabel NOTIFY totalsChanged)
    Q_PROPERTY(QString totalText READ totalText NOTIFY totalsChanged)
    Q_PROPERTY(double totalCents READ totalCents NOTIFY totalsChanged)
    Q_PROPERTY(bool hasOpenSession READ hasOpenSession NOTIFY sessionChanged)
    Q_PROPERTY(QVariantList currencies READ currencies NOTIFY currenciesChanged)
    Q_PROPERTY(QString baseCurrency READ baseCurrency NOTIFY currenciesChanged)
    // Pedido de elaboracion
    Q_PROPERTY(QString service READ service WRITE setService NOTIFY serviceChanged)
    Q_PROPERTY(QString orderNote READ orderNote WRITE setOrderNote NOTIFY orderNoteChanged)
    Q_PROPERTY(bool hasPrepared READ hasPrepared NOTIFY totalsChanged)
    // La cuenta por areas (antes del descuento general)
    Q_PROPERTY(bool hasMarket READ hasMarket NOTIFY totalsChanged)
    Q_PROPERTY(bool hasCafe READ hasCafe NOTIFY totalsChanged)
    Q_PROPERTY(QString marketSubtotalText READ marketSubtotalText NOTIFY totalsChanged)
    Q_PROPERTY(QString cafeSubtotalText READ cafeSubtotalText NOTIFY totalsChanged)

public:
    SaleController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    // La edicion Tienda no vende productos de elaboracion.
    void setMarketEdition(bool market) { m_kind = market ? ProductFilter::ForSale : ProductFilter::Closed; }
    // Area abierta: busqueda, lector y botones solo ven sus productos.
    void setArea(const QString &area);
    bool hasMarket() const;
    bool hasCafe() const;
    QString marketSubtotalText() const;
    QString cafeSubtotalText() const;

    QString service() const { return m_service; }
    void setService(const QString &service);
    QString orderNote() const { return m_orderNote; }
    void setOrderNote(const QString &note);
    bool hasPrepared() const;

    QAbstractItemModel *cart() { return &m_cart; }
    QAbstractItemModel *searchResults() { return &m_results; }
    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);

    int itemCount() const { return m_cart.count(); }
    QString subtotalText() const;
    QString discountText() const;
    QString discountLabel() const;
    QString totalText() const;
    double totalCents() const { return static_cast<double>(total()); }
    bool hasOpenSession() const { return m_hasOpenSession; }
    QVariantList currencies() const { return m_currencies; }
    QString baseCurrency() const { return m_baseCurrency; }

    // Si la busqueda solo coincide con algo agotado (que no sale en la lista), el aviso; si no, vacio.
    Q_INVOKABLE QString soldOutMessage();
    // "codigo", "codigo de barras" o "3*codigo". Salida: { ok, row, error, notFound, otherArea }
    // otherArea: el producto solo existe en la otra area y el usuario puede cambiar a ella.
    // Ninguna via pasa de las existencias.
    Q_INVOKABLE QVariantMap addByCode(const QString &text);
    Q_INVOKABLE QVariantMap addProduct(int productId, const QString &qtyText = QStringLiteral("1"));
    // Una unidad del envase para llevar (solo con comida en la cuenta).
    Q_INVOKABLE QVariantMap addContainer(int productId);
    Q_INVOKABLE QVariantMap setQty(int row, const QString &qtyText);
    // Salida: { ok, row, error, notFound, otherArea }; error vacio si solo bajaria de cero.
    Q_INVOKABLE QVariantMap changeQty(int row, int deltaUnits);
    Q_INVOKABLE QString qtyTextAt(int row) const;
    Q_INVOKABLE void removeLine(int row);
    Q_INVOKABLE void clearCart();
    // value: importe ("50") o porcentaje ("10") segun percent. Vacio o "0" quita el descuento.
    Q_INVOKABLE QVariantMap setDiscount(const QString &value, bool percent);

    // form: cash, cashCurrency, transfer, reference (textos).
    // Salida: { valid, error, paidText, changeText, remainingText }
    Q_INVOKABLE QVariantMap previewPayment(const QVariantMap &form) const;
    // form: igual que previewPayment.
    // Salida: { ok, error, stockIssues: [..], number, changeText, hasOrder, orderId, orderNumber }
    Q_INVOKABLE QVariantMap checkout(const QVariantMap &form);

public slots:
    void refreshSession();
    // Relee la busqueda en curso (cambiaron stock o costos fuera de la venta).
    void refreshResults();
    void refreshCurrencies();

signals:
    void creditSale();
    void searchTextChanged();
    void totalsChanged();
    void sessionChanged();
    void currenciesChanged();
    void serviceChanged();
    void orderNoteChanged();
    void saleCompleted(int number);
    void containerRemoved();   // se quito el envase: ya no hay comida

private:
    qint64 subtotal() const;
    qint64 discount() const;
    qint64 total() const;
    void resetOrder();
    bool buildPayments(const QVariantMap &form, QVector<Payment> *out, QString *error) const;
    QVariantMap addLine(const Product &p, qint64 qtyMilli, bool container = false);
    bool canUse(const QString &area) const { return !m_session || m_session->canUse(area); }
    bool isContainer(int productId);
    // "" si caben qtyMilli del producto ademas de lo que ya esta en la cuenta.
    QString stockError(const Product &p, qint64 qtyMilli, int exceptRow) const;
    QVariantMap elsewhere(const Product &p) const;
    QVariantMap applyQty(int row, qint64 qtyMilli);

    QSqlDatabase m_db;
    const Session *m_session;
    ProductRepository m_productsRepo;
    mutable CurrencyRepository m_currencyRepo;
    SaleService m_saleService;
    CashService m_cashService;
    CartModel m_cart;
    ProductListModel m_results;
    QString m_searchText;
    bool m_discountPercent = false;
    qint64 m_discountValue = 0;   // centavos, o centesimas de % si m_discountPercent
    bool m_hasOpenSession = false;
    QVariantList m_currencies;
    QString m_baseCurrency;
    ProductFilter::Kind m_kind = ProductFilter::ForSale;
    QString m_area = QStringLiteral("market");
    QString m_service = ServiceType::here();
    QString m_orderNote;
};
