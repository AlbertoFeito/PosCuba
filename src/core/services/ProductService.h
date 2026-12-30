#pragma once

#include <QSqlDatabase>
#include <QString>

#include "core/Product.h"
#include "data/repositories/CategoryRepository.h"
#include "data/repositories/ProductRepository.h"

class ProductService
{
public:
    explicit ProductService(QSqlDatabase db);

    // Valida, comprueba duplicados e inserta (id == 0) o actualiza. Asigna p.id.
    bool save(Product &p, QString *error);
    // Crea en la otra area el gemelo de un producto cerrado: copia codigo de barras, unidad,
    // categoria y costo, y enlaza los dos. name vacio = el mismo. Sin transaccion propia.
    bool createTwin(int sourceId, const QString &name, qint64 priceCents, qint64 minStockMilli, int *twinId,
                    QString *error);
    bool setActive(int id, bool active, QString *error);
    // Crea la categoria o devuelve la existente con el mismo nombre.
    int ensureCategory(const QString &name, QString *error);

    ProductRepository &products() { return m_products; }
    CategoryRepository &categories() { return m_categories; }

private:
    ProductRepository m_products;
    CategoryRepository m_categories;
};
