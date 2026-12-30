#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QSqlDatabase>
#include <QStringList>
#include <QVariantMap>

#include "core/Session.h"
#include "core/services/ProductService.h"
#include "models/CategoryListModel.h"
#include "models/ProductListModel.h"

class ProductController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel *products READ products CONSTANT)
    Q_PROPERTY(QAbstractItemModel *categoryFilterModel READ categoryFilterModel CONSTANT)
    Q_PROPERTY(QAbstractItemModel *categoryModel READ categoryModel CONSTANT)
    Q_PROPERTY(QStringList units READ units CONSTANT)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY filterChanged)
    Q_PROPERTY(int categoryFilter READ categoryFilter WRITE setCategoryFilter NOTIFY filterChanged)
    Q_PROPERTY(bool showInactive READ showInactive WRITE setShowInactive NOTIFY filterChanged)
    // Dentro del area abierta: "" lo que se vende | "closed" | "prepared" | "supply" (los dos
    // ultimos solo en Cafeteria)
    Q_PROPERTY(QString kindFilter READ kindFilter WRITE setKindFilter NOTIFY filterChanged)

public:
    ProductController(QSqlDatabase db, const Session *session, QObject *parent = nullptr);

    // La edicion Tienda no muestra los productos de elaboracion ni los insumos.
    void setMarketEdition(bool market)
    {
        m_market = market;
        m_filter.kind = market ? ProductFilter::ForSale : ProductFilter::Closed;
    }
    // Area abierta: lista, categorias y productos nuevos son de ella.
    void setArea(const QString &area);
    QString kindFilter() const { return m_kindFilter; }
    void setKindFilter(const QString &kind);

    QAbstractItemModel *products() { return &m_products; }
    QAbstractItemModel *categoryFilterModel() { return &m_categoryFilter; }
    QAbstractItemModel *categoryModel() { return &m_categoryForm; }
    QStringList units() const;

    QString searchText() const { return m_filter.text; }
    void setSearchText(const QString &text);
    int categoryFilter() const { return m_filter.categoryId; }
    void setCategoryFilter(int id);
    bool showInactive() const { return m_filter.includeInactive; }
    void setShowInactive(bool show);

    Q_INVOKABLE void reload();
    Q_INVOKABLE void reloadCategories();
    // Mapa con los campos del formulario como texto; vacio si no existe.
    // Incluye area, areaName, twinId y twin ({id, area, areaText, name, stockText, priceText, unit}).
    Q_INVOKABLE QVariantMap get(int id);
    // Entrada: id, code, barcode, name, categoryId, cost, price, unit, minStock (textos), kind ("closed"|"prepared"|"supply"),
    // inMenu (bool). El insumo no lleva precio. Uno nuevo queda en el area abierta (elaborados e
    // insumos, siempre en Cafeteria); el area de uno existente no cambia.
    // Salida: { ok, error, id }
    Q_INVOKABLE QVariantMap save(const QVariantMap &form);
    // Salida: { ok, error, id }
    Q_INVOKABLE QVariantMap setActive(int id, bool active);
    // Boton de Venta, sin abrir la ficha (solo PosCuba Mercado). Salida: { ok, error, id }
    Q_INVOKABLE QVariantMap setInMenu(int id, bool on);
    // Salida: { ok, error, id }
    Q_INVOKABLE QVariantMap addCategory(const QString &name);
    Q_INVOKABLE QString nextCode();

signals:
    void filterChanged();
    void productsChanged();   // tras guardar o (des)activar: otras pantallas deben recargar

private:
    bool isAdmin() const { return m_session && m_session->isAdmin(); }

    ProductService m_service;
    const Session *m_session;
    ProductListModel m_products;
    CategoryListModel m_categoryFilter;
    CategoryListModel m_categoryForm;
    ProductFilter m_filter;
    QString m_kindFilter;
    bool m_market = true;
};
