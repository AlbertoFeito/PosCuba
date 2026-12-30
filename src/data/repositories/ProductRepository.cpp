#include "ProductRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include "core/Area.h"
#include "core/Market.h"

namespace {

// El codigo de barras de un producto es el de su area (solo este archivo lo sabe).
#define POS_BARCODE "(CASE WHEN p.shelf = 'cafe' THEN p.cafe_barcode ELSE p.barcode END)"

const char *kSelect =
    "SELECT p.id, p.code, " POS_BARCODE ", p.name, p.category_id, c.name, p.cost_cents, "
    "p.price_cents, p.unit, p.stock_milli, p.min_stock_milli, p.active, p.kind, p.in_menu, p.area, p.supply_id, p.shelf, p.twin_id "
    "FROM products p LEFT JOIN categories c ON c.id = p.category_id ";

Product readRow(const QSqlQuery &q)
{
    Product p;
    p.id = q.value(0).toInt();
    p.code = q.value(1).toString();
    p.barcode = q.value(2).toString();
    p.name = q.value(3).toString();
    p.categoryId = q.value(4).toInt();
    p.categoryName = q.value(5).toString();
    p.costCents = q.value(6).toLongLong();
    p.priceCents = q.value(7).toLongLong();
    p.unit = q.value(8).toString();
    p.stockMilli = q.value(9).toLongLong();
    p.minStockMilli = q.value(10).toLongLong();
    p.active = q.value(11).toBool();
    p.kind = q.value(12).toString();
    p.inMenu = q.value(13).toBool();
    // Unico sitio que traduce kind + area al tipo logico (y de vuelta en kindColumn/areaColumn).
    if (q.value(14).toString() == QLatin1String("kitchen"))
        p.kind = ProductKind::supply();
    p.supplyId = q.value(15).toInt();
    p.area = q.value(16).toString();
    p.twinId = q.value(17).toInt();
    return p;
}

QString escapeLike(QString s)
{
    s.replace(QLatin1Char('\\'), QLatin1String("\\\\"));
    s.replace(QLatin1Char('%'), QLatin1String("\\%"));
    s.replace(QLatin1Char('_'), QLatin1String("\\_"));
    return s;
}

QString kindClause(ProductFilter::Kind kind)
{
    switch (kind) {
    case ProductFilter::Closed: return QStringLiteral("AND p.kind = 'closed' AND p.area = 'sale' ");
    case ProductFilter::Prepared: return QStringLiteral("AND p.kind = 'prepared' ");
    case ProductFilter::Supply: return QStringLiteral("AND p.area = 'kitchen' ");
    case ProductFilter::ForSale: return QStringLiteral("AND p.area = 'sale' ");
    case ProductFilter::All: break;
    }
    return QString();
}

QString kindColumn(const Product &p) { return p.isSupply() ? ProductKind::closed() : p.kind; }
QString areaColumn(const Product &p)
{
    return p.isSupply() ? QStringLiteral("kitchen") : QStringLiteral("sale");
}

QVariant nullIfEmpty(const QString &s) { return s.isEmpty() ? QVariant() : QVariant(s); }
QVariant nullIfZero(int id) { return id > 0 ? QVariant(id) : QVariant(); }

QVariant barcodeColumn(const Product &p, bool cafe)
{
    return cafe == (p.area == Area::cafe()) ? nullIfEmpty(p.barcode) : QVariant();
}

} // namespace

ProductRepository::ProductRepository(QSqlDatabase db)
    : m_db(db)
{
}

QVector<Product> ProductRepository::find(const ProductFilter &f)
{
    QVector<Product> result;
    const QString text = f.text.trimmed();

    QString sql = QString::fromLatin1(kSelect) + QStringLiteral("WHERE 1=1 ");
    if (!f.includeInactive)
        sql += QStringLiteral("AND p.active = 1 ");
    sql += kindClause(f.kind);
    if (!f.area.isEmpty())
        sql += QStringLiteral("AND p.shelf = :shelf ");
    if (f.categoryId > 0)
        sql += QStringLiteral("AND p.category_id = :cat ");
    if (f.lowStockOnly)
        sql += QStringLiteral("AND p.min_stock_milli > 0 AND p.stock_milli <= p.min_stock_milli ");
    if (f.inStockOnly)
        sql += QStringLiteral("AND p.stock_milli > 0 ");
    if (!text.isEmpty())
        sql += QStringLiteral("AND (p.name LIKE :like ESCAPE '\\' OR p.code LIKE :prefix ESCAPE '\\' "
                              "OR " POS_BARCODE " = :barcode) ");
    sql += QStringLiteral("ORDER BY p.name COLLATE NOCASE LIMIT :limit");

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (f.categoryId > 0)
        q.bindValue(QStringLiteral(":cat"), f.categoryId);
    if (!f.area.isEmpty())
        q.bindValue(QStringLiteral(":shelf"), f.area);
    if (!text.isEmpty()) {
        const QString esc = escapeLike(text);
        q.bindValue(QStringLiteral(":like"), QStringLiteral("%") + esc + QStringLiteral("%"));
        q.bindValue(QStringLiteral(":prefix"), esc + QStringLiteral("%"));
        q.bindValue(QStringLiteral(":barcode"), text);
    }
    q.bindValue(QStringLiteral(":limit"), f.limit);

    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return result;
    }
    while (q.next())
        result.append(readRow(q));
    return result;
}

bool ProductRepository::get(int id, Product *out)
{
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect) + QStringLiteral("WHERE p.id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (!q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}

bool ProductRepository::getByCode(const QString &code, Product *out)
{
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect) + QStringLiteral("WHERE p.code = :c"));
    q.bindValue(QStringLiteral(":c"), code);
    if (!q.exec() || !q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}

bool ProductRepository::getByBarcode(const QString &barcode, Product *out, const QString &area)
{
    if (barcode.isEmpty())
        return false;
    QString sql = QString::fromLatin1(kSelect) + QStringLiteral("WHERE " POS_BARCODE " = :b ");
    if (!area.isEmpty())
        sql += QStringLiteral("AND p.shelf = :shelf ");
    sql += QStringLiteral("ORDER BY p.shelf = 'market' DESC, p.id");
    QSqlQuery q(m_db);
    q.prepare(sql);
    q.bindValue(QStringLiteral(":b"), barcode);
    if (!area.isEmpty())
        q.bindValue(QStringLiteral(":shelf"), area);
    if (!q.exec() || !q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}

QString ProductRepository::nameByCodeAtEnd(const QString &text, QString *code)
{
    if (text.size() < 3)
        return QString();
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "SELECT name, c FROM (SELECT name, code AS c FROM products WHERE active = 1 "
        "UNION ALL SELECT name, barcode FROM products WHERE active = 1 "
        "UNION ALL SELECT name, cafe_barcode FROM products WHERE active = 1) "
        "WHERE LENGTH(c) >= 3 AND LENGTH(c) <= LENGTH(:t) AND SUBSTR(:t2, -LENGTH(c)) = c "
        "ORDER BY LENGTH(c) DESC LIMIT 1"));
    q.bindValue(QStringLiteral(":t"), text);
    q.bindValue(QStringLiteral(":t2"), text);
    if (!q.exec() || !q.next())
        return QString();
    *code = q.value(1).toString();
    return q.value(0).toString();
}

bool ProductRepository::codeExists(const QString &code, int excludeId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM products WHERE code = :code AND id <> :id"));
    q.bindValue(QStringLiteral(":code"), code);
    q.bindValue(QStringLiteral(":id"), excludeId);
    return q.exec() && q.next();
}

bool ProductRepository::barcodeExists(const QString &barcode, int excludeId, const QString &area)
{
    if (barcode.isEmpty())
        return false;
    QSqlQuery q(m_db);
    q.prepare(area == Area::cafe()
                  ? QStringLiteral("SELECT 1 FROM products WHERE cafe_barcode = :bc AND id <> :id")
                  : QStringLiteral("SELECT 1 FROM products WHERE barcode = :bc AND id <> :id"));
    q.bindValue(QStringLiteral(":bc"), barcode);
    q.bindValue(QStringLiteral(":id"), excludeId);
    return q.exec() && q.next();
}

bool ProductRepository::setTwin(int first, int second)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET twin_id = CASE id WHEN :a THEN :b ELSE :a2 END "
                             "WHERE id IN (:a3, :b2)"));
    q.bindValue(QStringLiteral(":a"), first);
    q.bindValue(QStringLiteral(":b"), second);
    q.bindValue(QStringLiteral(":a2"), first);
    q.bindValue(QStringLiteral(":a3"), first);
    q.bindValue(QStringLiteral(":b2"), second);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 2;
}

int ProductRepository::insert(const Product &p)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO products (code, barcode, name, category_id, cost_cents, price_cents, "
        "unit, min_stock_milli, active, kind, in_menu, area, shelf, cafe_barcode) "
        "VALUES (:code, :barcode, :name, :cat, :cost, :price, :unit, :min, :active, :kind, :menu, :area, "
        ":shelf, :cafebc)"));
    q.bindValue(QStringLiteral(":code"), p.code);
    q.bindValue(QStringLiteral(":barcode"), barcodeColumn(p, false));
    q.bindValue(QStringLiteral(":cafebc"), barcodeColumn(p, true));
    q.bindValue(QStringLiteral(":shelf"), p.area);
    q.bindValue(QStringLiteral(":name"), p.name);
    q.bindValue(QStringLiteral(":cat"), nullIfZero(p.categoryId));
    q.bindValue(QStringLiteral(":cost"), p.costCents);
    q.bindValue(QStringLiteral(":price"), p.priceCents);
    q.bindValue(QStringLiteral(":unit"), p.unit);
    q.bindValue(QStringLiteral(":min"), p.minStockMilli);
    q.bindValue(QStringLiteral(":active"), p.active ? 1 : 0);
    q.bindValue(QStringLiteral(":kind"), kindColumn(p));
    q.bindValue(QStringLiteral(":area"), areaColumn(p));
    q.bindValue(QStringLiteral(":menu"), p.inMenu ? 1 : 0);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool ProductRepository::update(const Product &p)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "UPDATE products SET code = :code, barcode = :barcode, name = :name, category_id = :cat, "
        "cost_cents = :cost, price_cents = :price, unit = :unit, min_stock_milli = :min, "
        "kind = :kind, in_menu = :menu, area = :area, shelf = :shelf, cafe_barcode = :cafebc, "
        "updated_at = datetime('now','localtime') WHERE id = :id"));
    q.bindValue(QStringLiteral(":code"), p.code);
    q.bindValue(QStringLiteral(":barcode"), barcodeColumn(p, false));
    q.bindValue(QStringLiteral(":cafebc"), barcodeColumn(p, true));
    q.bindValue(QStringLiteral(":shelf"), p.area);
    q.bindValue(QStringLiteral(":name"), p.name);
    q.bindValue(QStringLiteral(":cat"), nullIfZero(p.categoryId));
    q.bindValue(QStringLiteral(":cost"), p.costCents);
    q.bindValue(QStringLiteral(":price"), p.priceCents);
    q.bindValue(QStringLiteral(":unit"), p.unit);
    q.bindValue(QStringLiteral(":min"), p.minStockMilli);
    q.bindValue(QStringLiteral(":kind"), kindColumn(p));
    q.bindValue(QStringLiteral(":area"), areaColumn(p));
    q.bindValue(QStringLiteral(":menu"), p.inMenu ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), p.id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::setActive(int id, bool active)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET active = :a, updated_at = datetime('now','localtime') "
                             "WHERE id = :id"));
    q.bindValue(QStringLiteral(":a"), active ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

QString ProductRepository::nextNumericCode()
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT COALESCE(MAX(CAST(code AS INTEGER)), 0) + 1 FROM products "
                              "WHERE code <> '' AND code NOT GLOB '*[^0-9]*' AND length(code) <= 12"))
        && q.next())
        return QString::number(q.value(0).toLongLong());
    return QStringLiteral("1");
}

bool ProductRepository::stockOf(int id, qint64 *stockMilli)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT stock_milli FROM products WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (!q.next())
        return false;
    if (stockMilli)
        *stockMilli = q.value(0).toLongLong();
    return true;
}

bool ProductRepository::setStock(int id, qint64 stockMilli)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET stock_milli = :s, updated_at = datetime('now','localtime') "
                             "WHERE id = :id"));
    q.bindValue(QStringLiteral(":s"), stockMilli);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::setCost(int id, qint64 costCents)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET cost_cents = :c, updated_at = datetime('now','localtime') "
                             "WHERE id = :id"));
    q.bindValue(QStringLiteral(":c"), costCents);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::setInMenu(int id, bool on)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET in_menu = :m, updated_at = datetime('now','localtime') "
                             "WHERE id = :id AND area = 'sale'"));
    q.bindValue(QStringLiteral(":m"), on ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::setPrice(int id, qint64 priceCents)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET price_cents = :p, updated_at = datetime('now','localtime') "
                             "WHERE id = :id"));
    q.bindValue(QStringLiteral(":p"), priceCents);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::setSupplyId(int productId, int supplyId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE products SET supply_id = :s WHERE id = :id"));
    q.bindValue(QStringLiteral(":s"), nullIfZero(supplyId));
    q.bindValue(QStringLiteral(":id"), productId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool ProductRepository::hasSales(int id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM sale_items WHERE product_id = :id LIMIT 1"));
    q.bindValue(QStringLiteral(":id"), id);
    return q.exec() && q.next();
}

int ProductRepository::countLowSupplies()
{
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT COUNT(*) FROM products WHERE active = 1 AND area = 'kitchen' AND min_stock_milli > 0 "
                              "AND stock_milli <= min_stock_milli")) && q.next())
        return q.value(0).toInt();
    return 0;
}

int ProductRepository::countLowStock(const QString &area)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM products WHERE active = 1 AND kind = 'closed' AND area = 'sale' "
                             "AND min_stock_milli > 0 AND stock_milli <= min_stock_milli "
                             "AND (:s = '' OR shelf = :s2)"));
    const QString shelf = area.isEmpty() ? QStringLiteral("") : area;
    q.bindValue(QStringLiteral(":s"), shelf);
    q.bindValue(QStringLiteral(":s2"), shelf);
    if (q.exec() && q.next())
        return q.value(0).toInt();
    return 0;
}

bool ProductRepository::findExact(const QString &text, Product *out, ProductFilter::Kind kind,
                                  const QString &area)
{
    const QString t = text.trimmed();
    if (t.isEmpty())
        return false;
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kSelect)
              + QStringLiteral("WHERE p.active = 1 AND (" POS_BARCODE " = :b OR p.code = :c) ") + kindClause(kind)
              + (area.isEmpty() ? QString() : QStringLiteral("AND p.shelf = :shelf "))
              + QStringLiteral("ORDER BY (" POS_BARCODE " IS :b2) DESC, p.shelf = 'market' DESC LIMIT 1"));
    if (!area.isEmpty())
        q.bindValue(QStringLiteral(":shelf"), area);
    q.bindValue(QStringLiteral(":b"), t);
    q.bindValue(QStringLiteral(":c"), t);
    q.bindValue(QStringLiteral(":b2"), t);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    if (!q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}
