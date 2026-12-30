#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

#include "core/Product.h"

struct ProductFilter
{
    // Closed = cerrados de venta (sin insumos); ForSale = todo lo vendible (cerrados y elaborados).
    enum Kind { All, Closed, Prepared, Supply, ForSale };

    QString text;          // nombre (contiene), codigo (prefijo) o codigo de barras (exacto)
    int categoryId = 0;    // 0 = todas
    bool includeInactive = false;
    bool lowStockOnly = false;
    bool inStockOnly = false;
    Kind kind = All;       // se aplica antes del limite
    QString area;          // Area del producto; vacio = las dos
    int limit = 1000;
};

class ProductRepository
{
public:
    explicit ProductRepository(QSqlDatabase db);

    QVector<Product> find(const ProductFilter &filter);
    bool get(int id, Product *out);
    // Producto activo cuyo codigo o codigo de barras es exactamente text.
    bool findExact(const QString &text, Product *out, ProductFilter::Kind kind = ProductFilter::All,
                   const QString &area = QString());
    // Activo o no, por codigo o por codigo de barras exactos.
    bool getByCode(const QString &code, Product *out);
    bool getByBarcode(const QString &barcode, Product *out, const QString &area = QString());
    bool codeExists(const QString &code, int excludeId);
    // El codigo de barras es unico dentro de cada area.
    bool barcodeExists(const QString &barcode, int excludeId, const QString &area);
    // Nombre del producto activo cuyo codigo (3 o mas caracteres) es el final de text; code: ese codigo.
    QString nameByCodeAtEnd(const QString &text, QString *code);
    // Enlaza (en las dos filas) el mismo producto de las dos areas.
    bool setTwin(int first, int second);
    int insert(const Product &p);            // id, o -1 si falla
    bool update(const Product &p);           // no toca el stock
    bool setActive(int id, bool active);
    QString nextNumericCode();

    // Inventario (usar dentro de una transaccion).
    bool stockOf(int id, qint64 *stockMilli);
    bool setStock(int id, qint64 stockMilli);
    bool setCost(int id, qint64 costCents);
    bool setPrice(int id, qint64 priceCents);
    bool setInMenu(int id, bool on);
    bool hasSales(int id);
    bool setSupplyId(int productId, int supplyId);
    int countLowStock(const QString &area = QString());   // solo cerrados de venta
    int countLowSupplies();                  // solo insumos

    QString lastError() const { return m_lastError; }

private:
    QSqlDatabase m_db;
    QString m_lastError;
};
