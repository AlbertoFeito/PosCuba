#include "SupplierService.h"

#include <QCoreApplication>

#include "core/Money.h"
#include "data/Transaction.h"

namespace {
QString tr(const char *s) { return QCoreApplication::translate("SupplierService", s); }
void setErr(QString *error, const QString &msg) { if (error) *error = msg; }
} // namespace

SupplierService::SupplierService(QSqlDatabase db)
    : m_db(db)
    , m_suppliers(db)
    , m_cashRepo(db)
    , m_cash(db)
{
}

QString SupplierService::validate(const Supplier &s)
{
    const QString name = s.name.trimmed();
    if (name.isEmpty())
        return tr("Escribe el nombre del proveedor.");
    if (name.size() > 80)
        return tr("El nombre no puede tener más de 80 caracteres.");
    if (s.phone.trimmed().size() > 30)
        return tr("El teléfono no puede tener más de 30 caracteres.");
    if (s.note.trimmed().size() > 200)
        return tr("La nota no puede tener más de 200 caracteres.");
    return QString();
}

bool SupplierService::save(Supplier &s, QString *error)
{
    s.name = s.name.simplified();
    s.phone = s.phone.trimmed();
    s.note = s.note.trimmed();
    const QString invalid = validate(s);
    if (!invalid.isEmpty()) {
        setErr(error, invalid);
        return false;
    }
    if (m_suppliers.nameExists(s.name, s.id)) {
        setErr(error, tr("Ya existe un proveedor llamado «%1».").arg(s.name));
        return false;
    }
    if (s.id > 0) {
        if (!m_suppliers.update(s)) {
            setErr(error, tr("No se pudo guardar el proveedor: %1").arg(m_suppliers.lastError()));
            return false;
        }
        return true;
    }
    const int id = m_suppliers.insert(s);
    if (id <= 0) {
        setErr(error, tr("No se pudo guardar el proveedor: %1").arg(m_suppliers.lastError()));
        return false;
    }
    s.id = id;
    return true;
}

bool SupplierService::setActive(int id, bool active, QString *error)
{
    const qint64 balance = m_suppliers.balance(id);
    if (!active && balance > 0) {
        setErr(error, tr("No se puede desactivar: todavía le debes %1.").arg(Money::formatCents(balance)));
        return false;
    }
    if (!m_suppliers.setActive(id, active)) {
        setErr(error, tr("No se pudo cambiar el proveedor: %1").arg(m_suppliers.lastError()));
        return false;
    }
    return true;
}

bool SupplierService::registerPayment(int supplierId, qint64 amount, const QString &method, const QString &note,
                                      int userId, QString *error)
{
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    if (!applyPayment(supplierId, amount, method, note, 0, userId, error))
        return false;
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar el pago."));
        return false;
    }
    return true;
}

bool SupplierService::applyPayment(int supplierId, qint64 amount, const QString &method, const QString &note,
                                   int purchaseId, int userId, QString *error)
{
    if (amount <= 0) {
        setErr(error, tr("El pago debe ser mayor que cero."));
        return false;
    }
    if (method != SupplierPayMethod::till() && method != SupplierPayMethod::transfer()
        && method != SupplierPayMethod::other()) {
        setErr(error, tr("Elige de dónde sale el dinero del pago."));
        return false;
    }
    if (note.trimmed().size() > 200) {
        setErr(error, tr("La nota no puede tener más de 200 caracteres."));
        return false;
    }
    if (userId <= 0) {
        setErr(error, tr("No hay un usuario activo."));
        return false;
    }
    Supplier s;
    if (!m_suppliers.get(supplierId, &s)) {
        setErr(error, tr("No se encontró el proveedor."));
        return false;
    }
    if (amount > s.balanceCents) {
        setErr(error, s.balanceCents > 0
                          ? tr("El pago no puede ser mayor que lo que le debes (%1).").arg(Money::formatCents(s.balanceCents))
                          : tr("No le debes nada a %1.").arg(s.name));
        return false;
    }
    int movement = 0;
    if (method == SupplierPayMethod::till()) {
        CashSession session;
        if (!m_cashRepo.current(&session)) {
            setErr(error, tr("No hay caja abierta: ábrela o paga con dinero de fuera de la caja."));
            return false;
        }
        const qint64 available = m_cash.summary(session).expected.first().expectedCents;
        if (amount > available) {
            setErr(error, tr("No hay suficiente efectivo en caja (hay %1).").arg(Money::formatCents(available)));
            return false;
        }
        movement = m_cashRepo.insertMovement(session.id, userId, -amount, tr("Pago a proveedor · %1").arg(s.name));
        if (movement <= 0) {
            setErr(error, tr("No se pudo registrar el retiro: %1").arg(m_cashRepo.lastError()));
            return false;
        }
    }
    if (!m_suppliers.insertEntry(supplierId, SupplierEntryKind::payment(), amount, purchaseId, movement, method, note,
                                 userId)) {
        setErr(error, tr("No se pudo registrar el pago: %1").arg(m_suppliers.lastError()));
        return false;
    }
    return true;
}

bool SupplierService::canRemove(const SupplierEntry &e)
{
    if (e.kind != SupplierEntryKind::payment())
        return false;
    if (e.method != SupplierPayMethod::till())
        return true;
    CashSession s;
    return m_cashRepo.current(&s) && s.id == e.cashSessionId;
}

bool SupplierService::removePayment(int entryId, QString *error)
{
    Transaction tx(m_db);
    if (!tx.isActive()) {
        setErr(error, tr("No se pudo iniciar la transacción."));
        return false;
    }
    SupplierEntry e;
    if (!m_suppliers.getEntry(entryId, &e) || e.kind != SupplierEntryKind::payment()) {
        setErr(error, tr("No se encontró el pago."));
        return false;
    }
    if (!canRemove(e)) {
        setErr(error, tr("Este pago salió de una caja que ya se cerró: no se puede borrar. "
                         "Si fue un error, registra un ingreso en la caja."));
        return false;
    }
    // Primero el pago (referencia al retiro), luego el retiro.
    if (!m_suppliers.removeEntry(entryId)) {
        setErr(error, tr("No se pudo borrar el pago: %1").arg(m_suppliers.lastError()));
        return false;
    }
    if (e.cashMovementId > 0 && !m_cashRepo.deleteMovement(e.cashMovementId)) {
        setErr(error, tr("No se pudo borrar el retiro de la caja: %1").arg(m_cashRepo.lastError()));
        return false;
    }
    if (!tx.commit()) {
        setErr(error, tr("No se pudo confirmar."));
        return false;
    }
    return true;
}
