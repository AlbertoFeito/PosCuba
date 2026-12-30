#include "PurchaseController.h"

#include <QDateTime>
#include <QDir>
#include <QStandardPaths>

#include "core/Area.h"
#include "core/CsvWriter.h"
#include "core/Money.h"
#include "data/Transaction.h"

namespace {
QVariantMap result(bool ok, const QString &error)
{
    return QVariantMap{{QStringLiteral("ok"), ok}, {QStringLiteral("error"), error}};
}

QString dateTimeText(const QString &sqlDate)
{
    const QDateTime dt = QDateTime::fromString(sqlDate, QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    return dt.isValid() ? dt.toString(QStringLiteral("dd/MM/yyyy HH:mm")) : sqlDate;
}

QString dateText(const QDate &d) { return d.toString(QStringLiteral("dd/MM/yyyy")); }

QDate parseDate(const QString &text)
{
    const QString t = text.trimmed();
    for (const char *fmt : {"dd/MM/yyyy", "d/M/yyyy", "dd-MM-yyyy", "yyyy-MM-dd"}) {
        const QDate d = QDate::fromString(t, QString::fromLatin1(fmt));
        if (d.isValid())
            return d;
    }
    return QDate();
}

QString stockText(qint64 milli)
{
    return (milli < 0 ? QStringLiteral("-") : QString()) + Money::formatMilli(qAbs(milli));
}

// Una linea del formulario: false si la cantidad o el costo no son validos.
bool parseLine(const QVariantMap &m, PurchaseLine *out)
{
    out->productId = m.value(QStringLiteral("productId")).toInt();
    out->updateCost = m.value(QStringLiteral("updateCost")).toBool();
    const bool qtyOk = Money::parseMilli(m.value(QStringLiteral("qty")).toString(), &out->qtyMilli);
    const bool costOk = Money::parseCents(m.value(QStringLiteral("cost")).toString(), &out->costCents);
    return qtyOk && costOk;
}
} // namespace

PurchaseController::PurchaseController(QSqlDatabase db, const Session *session, QObject *parent)
    : QObject(parent)
    , m_supplierService(db)
    , m_purchaseService(db)
    , m_products(db)
    , m_productService(db)
    , m_db(db)
    , m_session(session)
{
    reload();
}

void PurchaseController::setSupplierSearch(const QString &s)
{
    if (s == m_supplierSearch)
        return;
    m_supplierSearch = s;
    reload();
}

void PurchaseController::setOnlyOwed(bool on)
{
    if (on == m_onlyOwed)
        return;
    m_onlyOwed = on;
    reload();
}

void PurchaseController::setIncludeInactive(bool on)
{
    if (on == m_includeInactive)
        return;
    m_includeInactive = on;
    reload();
}

void PurchaseController::setPurchaseSearch(const QString &s)
{
    if (s == m_purchaseSearch)
        return;
    m_purchaseSearch = s;
    reload();
}

void PurchaseController::setArea(const QString &area)
{
    if (!m_market || !Area::isValid(area) || m_area == area)
        return;
    m_area = area;
    reload();
}

void PurchaseController::setShowAllAreas(bool on)
{
    if (on == m_showAllAreas)
        return;
    m_showAllAreas = on;
    reload();
}

void PurchaseController::setPurchaseSupplierId(int id)
{
    if (id == m_purchaseSupplierId)
        return;
    m_purchaseSupplierId = id;
    reload();
}

QString PurchaseController::payablesText() const
{
    return Money::formatCents(m_payables);
}

QVariantMap PurchaseController::toMap(const Supplier &s) const
{
    return QVariantMap{
        {QStringLiteral("id"), s.id},
        {QStringLiteral("name"), s.name},
        {QStringLiteral("phone"), s.phone},
        {QStringLiteral("note"), s.note},
        {QStringLiteral("balance"), double(s.balanceCents)},
        {QStringLiteral("balanceText"), Money::formatCents(qAbs(s.balanceCents))},
        {QStringLiteral("active"), s.active},
        {QStringLiteral("lastText"),
         s.lastActivity.isEmpty() ? QStringLiteral("—") : dateTimeText(s.lastActivity).left(10)},
    };
}

void PurchaseController::reload()
{
    m_suppliers.clear();
    m_purchases.clear();
    m_payables = 0;
    m_creditors = 0;
    if (isAdmin()) {
        for (const Supplier &s : m_supplierService.suppliers().list(m_supplierSearch, m_includeInactive, m_onlyOwed))
            m_suppliers.append(toMap(s));
        m_payables = m_supplierService.suppliers().payables(&m_creditors);
        for (const Purchase &p : m_purchaseService.purchases().list(
                 m_purchaseSearch, m_purchaseSupplierId, 500,
                 m_market && !m_showAllAreas ? m_area : QString())) {
            m_purchases.append(QVariantMap{
                {QStringLiteral("id"), p.id},
                {QStringLiteral("number"), p.number},
                {QStringLiteral("dateText"), dateText(p.date)},
                {QStringLiteral("supplierName"), p.supplierName},
                {QStringLiteral("invoice"), p.invoice},
                {QStringLiteral("totalText"), Money::formatCents(p.totalCents)},
                {QStringLiteral("itemCount"), p.itemCount},
                {QStringLiteral("voided"), p.voided},
            });
        }
    }
    emit changed();
}

QVariantMap PurchaseController::supplier(int id)
{
    Supplier s;
    if (!isAdmin() || !m_supplierService.suppliers().get(id, &s))
        return result(false, tr("No se encontró el proveedor."));
    QVariantMap m = toMap(s);
    m.insert(QStringLiteral("ok"), true);
    return m;
}

QVariantMap PurchaseController::saveSupplier(const QVariantMap &form)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede cambiar los proveedores."));
    Supplier s;
    const int id = form.value(QStringLiteral("id")).toInt();
    if (id > 0 && !m_supplierService.suppliers().get(id, &s))
        return result(false, tr("No se encontró el proveedor."));
    s.name = form.value(QStringLiteral("name")).toString();
    s.phone = form.value(QStringLiteral("phone")).toString();
    s.note = form.value(QStringLiteral("note")).toString();
    QString error;
    if (!m_supplierService.save(s, &error))
        return result(false, error);
    reload();
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("id"), s.id);
    return r;
}

QVariantMap PurchaseController::setSupplierActive(int id, bool active)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede desactivar proveedores."));
    QString error;
    if (!m_supplierService.setActive(id, active, &error))
        return result(false, error);
    reload();
    return result(true, QString());
}

QVariantList PurchaseController::supplierEntries(int id)
{
    QVariantList out;
    if (!isAdmin())
        return out;
    for (const SupplierEntry &e : m_supplierService.suppliers().entries(id)) {
        const bool charge = e.kind == SupplierEntryKind::charge();
        QString kindText;
        QStringList detail;
        if (e.kind == SupplierEntryKind::payment()) {
            kindText = tr("Pago");
            if (e.method == SupplierPayMethod::till())
                detail << tr("Efectivo de la caja");
            else if (e.method == SupplierPayMethod::transfer())
                detail << tr("Transferencia");
            else
                detail << tr("Dinero fuera de la caja");
        } else {
            kindText = charge ? tr("Compra") : tr("Anulación");
        }
        if (e.purchaseNumber > 0)
            detail << tr("Compra #%1").arg(e.purchaseNumber);
        if (charge && !e.invoice.isEmpty())
            detail << tr("Factura %1").arg(e.invoice);
        if (!e.note.isEmpty())
            detail << e.note;
        if (!e.userName.isEmpty())
            detail << e.userName;
        out.append(QVariantMap{
            {QStringLiteral("id"), e.id},
            {QStringLiteral("dateText"), dateTimeText(e.createdAt)},
            {QStringLiteral("kind"), e.kind},
            {QStringLiteral("kindText"), kindText},
            {QStringLiteral("amountText"),
             (charge ? QStringLiteral("+") : QStringLiteral("−")) + Money::formatCents(e.amountCents)},
            {QStringLiteral("detail"), detail.join(QStringLiteral(" · "))},
            {QStringLiteral("balanceText"), Money::formatCents(e.balanceAfter)},
            {QStringLiteral("removable"), m_supplierService.canRemove(e)},
        });
    }
    return out;
}

QVariantMap PurchaseController::registerPayment(int id, const QString &amountText, const QString &method,
                                                const QString &note)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede pagar a proveedores."));
    qint64 amount = 0;
    if (!Money::parseCents(amountText, &amount))
        return result(false, tr("Importe no válido."));
    QString error;
    if (!m_supplierService.registerPayment(id, amount, method, note, m_session->userId, &error))
        return result(false, error);
    reload();
    if (method == SupplierPayMethod::till())
        emit cashChanged();
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("amountText"), Money::formatCents(amount));
    r.insert(QStringLiteral("balanceText"),
             Money::formatCents(qAbs(m_supplierService.suppliers().balance(id))));
    return r;
}

QVariantMap PurchaseController::removePayment(int entryId)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede borrar pagos."));
    SupplierEntry e;
    const bool fromTill = m_supplierService.suppliers().getEntry(entryId, &e) && e.method == SupplierPayMethod::till();
    QString error;
    if (!m_supplierService.removePayment(entryId, &error))
        return result(false, error);
    reload();
    if (fromTill)
        emit cashChanged();
    return result(true, QString());
}

QVariantList PurchaseController::pickSuppliers(const QString &text)
{
    QVariantList out;
    if (!isAdmin())
        return out;
    for (const Supplier &s : m_supplierService.suppliers().list(text, false, false)) {
        if (out.size() >= 50)
            break;
        out.append(QVariantMap{
            {QStringLiteral("id"), s.id},
            {QStringLiteral("name"), s.name},
            {QStringLiteral("balance"), double(s.balanceCents)},
            {QStringLiteral("balanceText"), Money::formatCents(qAbs(s.balanceCents))},
        });
    }
    return out;
}

QVariantMap PurchaseController::productMap(const Product &p, const QString &createIn) const
{
    return QVariantMap{
        {QStringLiteral("id"), p.id},
        {QStringLiteral("code"), p.code},
        {QStringLiteral("name"), p.name},
        {QStringLiteral("unit"), p.unit},
        {QStringLiteral("costText"), Money::formatCents(p.costCents)},
        {QStringLiteral("stockText"), stockText(p.stockMilli)},
        {QStringLiteral("supply"), p.isSupply()},
        {QStringLiteral("area"), p.isSupply() ? QStringLiteral("supply") : p.area},
        {QStringLiteral("createIn"), createIn},
    };
}

QVariantList PurchaseController::searchProducts(const QString &text, const QString &destination)
{
    QVariantList out;
    if (!isAdmin())
        return out;
    const QString target = !m_market ? Area::market() : destination.isEmpty() ? m_area : destination;
    const bool supply = target == QLatin1String("supply");
    if (!supply && !Area::isValid(target))
        return out;
    ProductFilter f;
    f.text = text;
    f.limit = 30;
    f.kind = supply ? ProductFilter::Supply : ProductFilter::Closed;
    f.area = supply ? QString() : target;
    QVector<Product> found = m_products.find(f);
    Product exact;
    if (!supply && m_products.getByBarcode(text.trimmed(), &exact, target) && exact.active && exact.isClosed()) {
        for (int i = found.size() - 1; i >= 0; --i) {
            if (found.at(i).id == exact.id)
                found.remove(i);
        }
        found.prepend(exact);
        if (found.size() > f.limit)
            found.resize(f.limit);
    }
    QVector<int> listed;
    for (const Product &p : found) {
        listed.append(p.id);
        out.append(productMap(p));
    }
    // Lo que solo existe en la otra area se ofrece para crearlo en esta.
    if (m_market && !supply && !text.trimmed().isEmpty()) {
        f.area = Area::other(target);
        for (const Product &p : m_products.find(f)) {
            Product twin;
            if (p.twinId == 0) {
                out.append(productMap(p, target));
            } else if (!listed.contains(p.twinId) && m_products.get(p.twinId, &twin) && twin.active) {
                listed.append(twin.id);
                out.append(productMap(twin));
            }
        }
    }
    return out;
}

QString PurchaseController::productWithCode(const QString &text)
{
    Product p;
    const QString code = text.trimmed();
    if (!isAdmin() || code.isEmpty())
        return QString();
    if ((m_products.getByCode(code, &p) && p.active && p.code == code)
        || (m_products.getByBarcode(code, &p) && p.active && p.barcode == code))
        return p.name;
    return QString();
}

QVariantMap PurchaseController::createTwin(int productId, const QString &area, const QString &priceText)
{
    if (!isAdmin() || !m_market)
        return result(false, tr("Solo un administrador puede hacer esto."));
    Product source;
    if (!m_products.get(productId, &source) || !Area::isValid(area) || source.area == area)
        return result(false, tr("Ese producto no se puede crear ahí."));
    qint64 price = 0;
    if (!Money::parseCents(priceText, &price))
        return result(false, tr("Precio de venta no válido (ej.: 150 o 150.00)."));
    Transaction tx(m_db);
    int id = 0;
    QString error;
    if (!tx.isActive() || !m_productService.createTwin(productId, QString(), price, 0, &id, &error))
        return result(false, error);
    if (!tx.commit())
        return result(false, tr("No se pudo confirmar la operación."));
    Product twin;
    m_products.get(id, &twin);
    emit stockChanged();
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("id"), id);
    r.insert(QStringLiteral("product"), productMap(twin));
    return r;
}

QVariantMap PurchaseController::lineTotals(const QVariantList &lines)
{
    bool valid = !lines.isEmpty();
    qint64 total = 0;
    QVariantList rows;
    for (const QVariant &v : lines) {
        PurchaseLine l;
        qint64 amount = 0;
        bool ok = parseLine(v.toMap(), &l) && PurchaseService::lineTotal(l.qtyMilli, l.costCents, &amount);
        ok = ok && amount <= PurchaseLimits::maxCents - total;
        if (ok)
            total += amount;
        else
            valid = false;
        rows.append(QVariantMap{{QStringLiteral("ok"), ok},
                                {QStringLiteral("totalText"), ok ? Money::formatCents(amount) : QString()}});
    }
    return QVariantMap{
        {QStringLiteral("valid"), valid},
        {QStringLiteral("total"), double(total)},
        {QStringLiteral("totalText"), Money::formatCents(total)},
        {QStringLiteral("lines"), rows},
    };
}

QVariantMap PurchaseController::savePurchase(const QVariantMap &form)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede registrar compras."));
    PurchaseDraft d;
    d.supplierId = form.value(QStringLiteral("supplierId")).toInt();
    d.invoice = form.value(QStringLiteral("invoice")).toString();
    d.date = parseDate(form.value(QStringLiteral("date")).toString());
    if (!d.date.isValid())
        return result(false, tr("Fecha no válida. Usa dd/mm/aaaa."));
    d.note = form.value(QStringLiteral("note")).toString();
    const QVariantList items = form.value(QStringLiteral("items")).toList();
    for (int i = 0; i < items.size(); ++i) {
        PurchaseLine l;
        if (!parseLine(items.at(i).toMap(), &l))
            return result(false, tr("Línea %1: cantidad o costo no válido.").arg(i + 1));
        Product product;
        if (!m_market && m_products.get(l.productId, &product) && product.isSupply())
            return result(false, tr("Línea %1: los insumos solo se compran en PosCuba Mercado.").arg(i + 1));
        if (!m_market && m_products.get(l.productId, &product) && product.area != Area::market())
            return result(false, tr("Línea %1: ese producto no se puede comprar aquí.").arg(i + 1));
        d.lines.append(l);
    }
    const QString paid = form.value(QStringLiteral("paid")).toString().trimmed();
    if (!paid.isEmpty() && !Money::parseCents(paid, &d.paidCents))
        return result(false, tr("El importe pagado no es válido."));
    d.method = form.value(QStringLiteral("method")).toString();

    Purchase p;
    QString error;
    if (!m_purchaseService.save(d, m_session->userId, &p, &error))
        return result(false, error);
    reload();
    emit stockChanged();
    if (d.paidCents > 0 && d.method == SupplierPayMethod::till())
        emit cashChanged();
    // Un saldo a favor cubre parte de la compra.
    const qint64 pending = qMax(qint64(0), qMin(p.totalCents - d.paidCents,
                                                m_supplierService.suppliers().balance(p.supplierId)));
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("id"), p.id);
    r.insert(QStringLiteral("number"), p.number);
    r.insert(QStringLiteral("totalText"), Money::formatCents(p.totalCents));
    r.insert(QStringLiteral("pendingText"), Money::formatCents(pending));
    return r;
}

QVariantMap PurchaseController::purchase(int id)
{
    Purchase p;
    if (!isAdmin() || !m_purchaseService.purchases().get(id, &p))
        return result(false, tr("No se encontró la compra."));
    QVariantList items;
    for (const PurchaseItem &i : m_purchaseService.purchases().items(id)) {
        items.append(QVariantMap{
            {QStringLiteral("name"), i.name},
            {QStringLiteral("unit"), i.unit},
            {QStringLiteral("supply"), i.supply},
            {QStringLiteral("area"), i.area},
            {QStringLiteral("qtyText"), Money::formatMilli(i.qtyMilli)},
            {QStringLiteral("costText"), Money::formatCents(i.costCents)},
            {QStringLiteral("totalText"), Money::formatCents(i.lineTotalCents)},
            {QStringLiteral("previousCostText"), Money::formatCents(i.previousCostCents)},
            {QStringLiteral("costChanged"), i.costUpdated && i.costCents != i.previousCostCents},
        });
    }
    QString voidedText;
    if (p.voided)
        voidedText = tr("Anulada el %1 por %2").arg(dateTimeText(p.voidedAt), p.voidedByName);
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("id"), p.id);
    r.insert(QStringLiteral("number"), p.number);
    r.insert(QStringLiteral("dateText"), dateText(p.date));
    r.insert(QStringLiteral("createdText"), dateTimeText(p.createdAt));
    r.insert(QStringLiteral("supplierId"), p.supplierId);
    r.insert(QStringLiteral("supplierName"), p.supplierName);
    r.insert(QStringLiteral("invoice"), p.invoice);
    r.insert(QStringLiteral("note"), p.note);
    r.insert(QStringLiteral("userName"), p.userName);
    r.insert(QStringLiteral("totalText"), Money::formatCents(p.totalCents));
    r.insert(QStringLiteral("voided"), p.voided);
    r.insert(QStringLiteral("voidedText"), voidedText);
    r.insert(QStringLiteral("items"), items);
    return r;
}

QVariantMap PurchaseController::voidPurchase(int id)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede anular compras."));
    QString error;
    if (!m_purchaseService.voidPurchase(id, m_session->userId, &error))
        return result(false, error);
    reload();
    emit stockChanged();
    return result(true, QString());
}

QVariantList PurchaseController::priceHistory(int productId)
{
    QVariantList out;
    if (!isAdmin())
        return out;
    for (const PurchasePrice &h : m_purchaseService.purchases().priceHistory(productId)) {
        const bool hasPrevious = h.previousCostCents >= 0;
        const bool increased = hasPrevious && h.costCents > h.previousCostCents;
        const bool decreased = hasPrevious && h.costCents < h.previousCostCents;
        QString change;
        if ((increased || decreased) && h.previousCostCents > 0) {
            const double percent = double(qAbs(h.costCents - h.previousCostCents)) * 100.0 / double(h.previousCostCents);
            change = (increased ? QStringLiteral("+") : QStringLiteral("−")) + QString::number(percent, 'f', 1)
                     + QStringLiteral(" %");
        }
        out.append(QVariantMap{
            {QStringLiteral("dateText"), dateText(h.date)},
            {QStringLiteral("supplierName"), h.supplierName},
            {QStringLiteral("qtyText"), Money::formatMilli(h.qtyMilli)},
            {QStringLiteral("costText"), Money::formatCents(h.costCents)},
            {QStringLiteral("changeText"), change},
            {QStringLiteral("increased"), increased},
            {QStringLiteral("decreased"), decreased},
        });
    }
    return out;
}

QVariantMap PurchaseController::exportPayables(const QString &format)
{
    if (!isAdmin())
        return result(false, tr("Solo un administrador puede exportar."));
    const QString folder = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                               .filePath(QStringLiteral("PosCuba/Reportes"));
    const QString path = QDir(folder).filePath(
        QStringLiteral("cuentas_por_pagar_%1.csv").arg(QDate::currentDate().toString(QStringLiteral("yyyy-MM-dd"))));
    const CsvWriter csv(format == QLatin1String("std") ? CsvWriter::Standard : CsvWriter::Spanish);
    QVector<QStringList> rows;
    for (const Supplier &s : m_supplierService.suppliers().list(QString(), true, true)) {
        rows.append({s.name, s.phone, csv.number(Money::formatCents(s.balanceCents)), s.lastActivity.left(10),
                     s.note});
    }
    QString error;
    if (!QDir().mkpath(folder)
        || !csv.write(path, {tr("Proveedor"), tr("Teléfono"), tr("Le debemos"), tr("Último movimiento"), tr("Nota")},
                      rows, &error))
        return result(false, error.isEmpty() ? tr("No se pudo crear la carpeta %1.").arg(QDir::toNativeSeparators(folder))
                                             : error);
    QVariantMap r = result(true, QString());
    r.insert(QStringLiteral("path"), QDir::toNativeSeparators(path));
    r.insert(QStringLiteral("count"), rows.size());
    return r;
}
