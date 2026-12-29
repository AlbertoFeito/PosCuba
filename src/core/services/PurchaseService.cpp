#include "PurchaseService.h"

#include <QCoreApplication>
#include <QSet>
#include <QStringList>

#include "core/Money.h"
#include "data/Transaction.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("PurchaseService", s); }
void setErr(QString *error, const QString &msg) { if (error) *error = msg; }
} // namespace

PurchaseService::PurchaseService(QSqlDatabase db)
    : m_db(db)
    , m_purchases(db)
    , m_inventory(db)
    , m_suppliers(db)
{
}

bool PurchaseService::lineTotal(qint64 qtyMilli, qint64 costCents, qint64 *out)
{
    if (qtyMilli <= 0 || qtyMilli > PurchaseLimits::maxQtyMilli || costCents < 0 || costCents > PurchaseLimits::maxCents
        || (costCents > 0 && qtyMilli > PurchaseLimits::maxCents * 1000 / costCents))
        return false;
    if (out)
        *out = (qtyMilli * costCents + 500) / 1000;
    return true;
}

bool PurchaseService::save(const PurchaseDraft &draft, int userId, Purchase *saved, QString *error, const QDate &today)
{
    Purchase p;
    p.supplierId = draft.supplierId;
    p.invoice = draft.invoice.simplified();
    p.date = draft.date;
    p.note = draft.note.trimmed();

    if (userId <= 0) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    if (!p.date.isValid()) {
        setErr(error, tr("Fecha no válida."));
        return false;
    }
    if (p.date > today) {
        setErr(error, tr("La fecha de la compra no puede ser futura."));
        return false;
    }
    if (p.invoice.size() > 40) {
        setErr(error, tr("El número de factura no puede tener más de 40 caracteres."));
        return false;
    }
    if (p.note.size() > 200) {
        setErr(error, tr("La nota no puede tener más de 200 caracteres."));
        return false;
    }
    if (draft.lines.isEmpty()) {
        setErr(error, tr("Agrega al menos un producto a la compra."));
        return false;
    }
    if (draft.paidCents < 0) {
        setErr(error, tr("El pago no puede ser negativo."));
        return false;
    }

    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }

    Supplier supplier;
    if (p.supplierId <= 0 || !m_suppliers.suppliers().get(p.supplierId, &supplier)) {
        setErr(error, tr("Elige el proveedor."));
        return false;
    }
    if (!supplier.active) {
        setErr(error, tr("El proveedor «%1» está desactivado.").arg(supplier.name));
        return false;
    }
    p.supplierName = supplier.name;

    QVector<PurchaseItem> items;
    QSet<int> seen;
    for (int i = 0; i < draft.lines.size(); ++i) {
        const PurchaseLine &l = draft.lines.at(i);
        Product product;
        if (!m_inventory.products().get(l.productId, &product)) {
            setErr(error, tr("El producto de la línea %1 no existe.").arg(i + 1));
            return false;
        }
        if (product.isPrepared()) {
            setErr(error, tr("«%1» es de elaboración: las raciones se suman en Elaboración.").arg(product.name));
            return false;
        }
        if (seen.contains(l.productId)) {
            setErr(error, tr("«%1» está repetido: júntalo en una sola línea.").arg(product.name));
            return false;
        }
        seen.insert(l.productId);
        PurchaseItem item;
        item.productId = product.id;
        item.name = product.name;
        item.qtyMilli = l.qtyMilli;
        item.costCents = l.costCents;
        item.previousCostCents = product.costCents;
        item.costUpdated = l.updateCost;
        if (l.qtyMilli <= 0) {
            setErr(error, tr("«%1»: la cantidad debe ser mayor que cero.").arg(product.name));
            return false;
        }
        if (l.costCents < 0) {
            setErr(error, tr("«%1»: el costo no puede ser negativo.").arg(product.name));
            return false;
        }
        if (!lineTotal(l.qtyMilli, l.costCents, &item.lineTotalCents)
            || item.lineTotalCents > PurchaseLimits::maxCents - p.totalCents) {
            setErr(error, tr("El importe de la compra es demasiado grande."));
            return false;
        }
        p.totalCents += item.lineTotalCents;
        items.append(item);
    }
    if (p.totalCents <= 0) {
        setErr(error, tr("El total de la compra debe ser mayor que cero."));
        return false;
    }
    if (draft.paidCents > p.totalCents) {
        setErr(error, tr("El pago no puede ser mayor que el total de la compra (%1).")
                          .arg(Money::formatCents(p.totalCents)));
        return false;
    }

    p.number = m_purchases.nextNumber();
    p.id = m_purchases.insert(p, userId);
    if (p.id <= 0) {
        setErr(error, tr("No se pudo guardar la compra: %1").arg(m_purchases.lastError()));
        return false;
    }
    p.itemCount = items.size();
    const QString movementNote = tr("Compra #%1 · %2").arg(p.number).arg(supplier.name);
    for (const PurchaseItem &item : items) {
        if (!m_purchases.insertItem(p.id, item)) {
            setErr(error, tr("No se pudo guardar la compra: %1").arg(m_purchases.lastError()));
            return false;
        }
        StockChange c;
        c.productId = item.productId;
        c.deltaMilli = item.qtyMilli;
        c.type = MovementType::purchase();
        c.costCents = item.costCents;
        c.purchaseId = p.id;
        c.userId = userId;
        c.note = movementNote;
        // Una entrada siempre se permite, aunque el stock estuviera en negativo.
        if (!m_inventory.applyChange(c, true, nullptr, error))
            return false;
        if (item.costUpdated && !m_inventory.products().setCost(item.productId, item.costCents)) {
            setErr(error, tr("No se pudo actualizar el costo: %1").arg(m_inventory.products().lastError()));
            return false;
        }
    }
    if (!m_suppliers.suppliers().insertEntry(p.supplierId, SupplierEntryKind::charge(), p.totalCents, p.id, 0,
                                             QString(), QString(), userId)) {
        setErr(error, tr("No se pudo guardar la compra: %1").arg(m_suppliers.suppliers().lastError()));
        return false;
    }
    if (draft.paidCents > 0
        && !m_suppliers.applyPayment(p.supplierId, draft.paidCents, draft.method, QString(), p.id, userId, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la compra."));
        return false;
    }
    if (saved)
        *saved = p;
    return true;
}

bool PurchaseService::voidPurchase(int id, int userId, QString *error)
{
    if (userId <= 0) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    Purchase p;
    if (!m_purchases.get(id, &p)) {
        setErr(error, tr("No se encontró la compra."));
        return false;
    }
    if (p.voided) {
        setErr(error, tr("La compra #%1 ya está anulada.").arg(p.number));
        return false;
    }
    const QVector<PurchaseItem> items = m_purchases.items(id);
    QStringList missing;
    for (const PurchaseItem &item : items) {
        qint64 stock = 0;
        if (!m_inventory.products().stockOf(item.productId, &stock)) {
            setErr(error, tr("Un producto de la compra ya no existe."));
            return false;
        }
        if (stock < item.qtyMilli) {
            missing << tr("%1 (hay %2, se quitan %3)")
                           .arg(item.name, Money::formatMilli(stock), Money::formatMilli(item.qtyMilli));
        }
    }
    if (!missing.isEmpty()) {
        setErr(error, tr("No se puede anular: quedarían en negativo %1.").arg(missing.join(QStringLiteral("; "))));
        return false;
    }
    for (const PurchaseItem &item : items) {
        StockChange c;
        c.productId = item.productId;
        c.deltaMilli = -item.qtyMilli;
        c.type = MovementType::adjust();
        c.purchaseId = p.id;
        c.userId = userId;
        c.note = tr("Anulación de compra #%1").arg(p.number);
        if (!m_inventory.applyChange(c, false, nullptr, error))
            return false;
        Product product;
        if (item.costUpdated && m_inventory.products().get(item.productId, &product)
            && product.costCents == item.costCents && !m_purchases.hasLaterCost(item.productId, id)
            && !m_inventory.products().setCost(item.productId, item.previousCostCents)) {
            setErr(error, tr("No se pudo restaurar el costo: %1").arg(m_inventory.products().lastError()));
            return false;
        }
    }
    if (!m_purchases.markVoided(id, userId)) {
        setErr(error, tr("No se pudo anular la compra: %1").arg(m_purchases.lastError()));
        return false;
    }
    if (!m_suppliers.suppliers().insertEntry(p.supplierId, SupplierEntryKind::voided(), p.totalCents, p.id, 0,
                                             QString(), QString(), userId)) {
        setErr(error, tr("No se pudo anular la compra: %1").arg(m_suppliers.suppliers().lastError()));
        return false;
    }
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar la anulación."));
        return false;
    }
    return true;
}
