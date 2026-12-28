#include "SupplierRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {
const char *const kBalance =
    "COALESCE((SELECT SUM(CASE WHEN e.kind = 'charge' THEN e.amount_cents ELSE -e.amount_cents END) "
    "FROM supplier_entries e WHERE e.supplier_id = s.id), 0)";

QString selectSql()
{
    return QStringLiteral("SELECT s.id, s.name, COALESCE(s.phone, ''), COALESCE(s.note, ''), s.active, %1, "
                          "(SELECT MAX(e.created_at) FROM supplier_entries e WHERE e.supplier_id = s.id) "
                          "FROM suppliers s ")
        .arg(QString::fromLatin1(kBalance));
}

Supplier readRow(const QSqlQuery &q)
{
    Supplier s;
    s.id = q.value(0).toInt();
    s.name = q.value(1).toString();
    s.phone = q.value(2).toString();
    s.note = q.value(3).toString();
    s.active = q.value(4).toInt() != 0;
    s.balanceCents = q.value(5).toLongLong();
    s.lastActivity = q.value(6).toString();
    return s;
}

const char *const kEntrySelect =
    "SELECT e.id, e.supplier_id, e.kind, e.amount_cents, COALESCE(p.number, 0), COALESCE(p.invoice, ''), "
    "COALESCE(e.cash_movement_id, 0), COALESCE(m.session_id, 0), COALESCE(e.method, ''), COALESCE(e.note, ''), "
    "COALESCE(u.name, ''), e.created_at "
    "FROM supplier_entries e LEFT JOIN purchases p ON p.id = e.purchase_id "
    "LEFT JOIN cash_movements m ON m.id = e.cash_movement_id LEFT JOIN users u ON u.id = e.user_id ";

SupplierEntry readEntry(const QSqlQuery &q)
{
    SupplierEntry e;
    e.id = q.value(0).toInt();
    e.supplierId = q.value(1).toInt();
    e.kind = q.value(2).toString();
    e.amountCents = q.value(3).toLongLong();
    e.purchaseNumber = q.value(4).toInt();
    e.invoice = q.value(5).toString();
    e.cashMovementId = q.value(6).toInt();
    e.cashSessionId = q.value(7).toInt();
    e.method = q.value(8).toString();
    e.note = q.value(9).toString();
    e.userName = q.value(10).toString();
    e.createdAt = q.value(11).toString();
    return e;
}

QVariant nullIfEmpty(const QString &s) { return s.isEmpty() ? QVariant() : QVariant(s); }
} // namespace

SupplierRepository::SupplierRepository(QSqlDatabase db)
    : m_db(db)
{
}

QVector<Supplier> SupplierRepository::list(const QString &search, bool includeInactive, bool onlyOwed)
{
    QVector<Supplier> out;
    const QString text = search.trimmed();
    QStringList where;
    if (!includeInactive)
        where << QStringLiteral("s.active = 1");
    if (!text.isEmpty())
        where << QStringLiteral("(s.name LIKE :s1 OR s.phone LIKE :s2)");
    if (onlyOwed)
        where << QStringLiteral("%1 > 0").arg(QString::fromLatin1(kBalance));
    QString sql = selectSql();
    if (!where.isEmpty())
        sql += QStringLiteral("WHERE ") + where.join(QStringLiteral(" AND "));
    sql += QStringLiteral(" ORDER BY s.name COLLATE NOCASE");
    QSqlQuery q(m_db);
    q.prepare(sql);
    if (!text.isEmpty()) {
        const QString like = QStringLiteral("%") + text + QStringLiteral("%");
        q.bindValue(QStringLiteral(":s1"), like);
        q.bindValue(QStringLiteral(":s2"), like);
    }
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(readRow(q));
    return out;
}

bool SupplierRepository::get(int id, Supplier *out)
{
    QSqlQuery q(m_db);
    q.prepare(selectSql() + QStringLiteral("WHERE s.id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec() || !q.next())
        return false;
    if (out)
        *out = readRow(q);
    return true;
}

bool SupplierRepository::nameExists(const QString &name, int exceptId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT 1 FROM suppliers WHERE name = :n COLLATE NOCASE AND id <> :id"));
    q.bindValue(QStringLiteral(":n"), name);
    q.bindValue(QStringLiteral(":id"), exceptId);
    return q.exec() && q.next();
}

int SupplierRepository::insert(const Supplier &s)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO suppliers (name, phone, note, active) VALUES (:n, :p, :no, :a)"));
    q.bindValue(QStringLiteral(":n"), s.name);
    q.bindValue(QStringLiteral(":p"), nullIfEmpty(s.phone));
    q.bindValue(QStringLiteral(":no"), nullIfEmpty(s.note));
    q.bindValue(QStringLiteral(":a"), s.active ? 1 : 0);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return -1;
    }
    return q.lastInsertId().toInt();
}

bool SupplierRepository::update(const Supplier &s)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE suppliers SET name = :n, phone = :p, note = :no WHERE id = :id"));
    q.bindValue(QStringLiteral(":n"), s.name);
    q.bindValue(QStringLiteral(":p"), nullIfEmpty(s.phone));
    q.bindValue(QStringLiteral(":no"), nullIfEmpty(s.note));
    q.bindValue(QStringLiteral(":id"), s.id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

bool SupplierRepository::setActive(int id, bool active)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE suppliers SET active = :a WHERE id = :id"));
    q.bindValue(QStringLiteral(":a"), active ? 1 : 0);
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

qint64 SupplierRepository::balance(int supplierId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(CASE WHEN kind = 'charge' THEN amount_cents ELSE -amount_cents END), 0) "
                             "FROM supplier_entries WHERE supplier_id = :s"));
    q.bindValue(QStringLiteral(":s"), supplierId);
    if (q.exec() && q.next())
        return q.value(0).toLongLong();
    return 0;
}

bool SupplierRepository::insertEntry(int supplierId, const QString &kind, qint64 amountCents, int purchaseId,
                                     int cashMovementId, const QString &method, const QString &note, int userId)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(
        "INSERT INTO supplier_entries (supplier_id, kind, amount_cents, purchase_id, cash_movement_id, method, note, "
        "user_id) VALUES (:s, :k, :a, :p, :cm, :m, :n, :u)"));
    q.bindValue(QStringLiteral(":s"), supplierId);
    q.bindValue(QStringLiteral(":k"), kind);
    q.bindValue(QStringLiteral(":a"), amountCents);
    q.bindValue(QStringLiteral(":p"), purchaseId > 0 ? QVariant(purchaseId) : QVariant());
    q.bindValue(QStringLiteral(":cm"), cashMovementId > 0 ? QVariant(cashMovementId) : QVariant());
    q.bindValue(QStringLiteral(":m"), nullIfEmpty(method));
    q.bindValue(QStringLiteral(":n"), nullIfEmpty(note.trimmed()));
    q.bindValue(QStringLiteral(":u"), userId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return true;
}

QVector<SupplierEntry> SupplierRepository::entries(int supplierId)
{
    QVector<SupplierEntry> out;
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kEntrySelect) + QStringLiteral("WHERE e.supplier_id = :s ORDER BY e.id"));
    q.bindValue(QStringLiteral(":s"), supplierId);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return out;
    }
    qint64 balance = 0;
    while (q.next()) {
        SupplierEntry e = readEntry(q);
        balance += e.kind == SupplierEntryKind::charge() ? e.amountCents : -e.amountCents;
        e.balanceAfter = balance;
        out.prepend(e);
    }
    return out;
}

bool SupplierRepository::getEntry(int id, SupplierEntry *out)
{
    QSqlQuery q(m_db);
    q.prepare(QString::fromLatin1(kEntrySelect) + QStringLiteral("WHERE e.id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec() || !q.next())
        return false;
    if (out)
        *out = readEntry(q);
    return true;
}

bool SupplierRepository::removeEntry(int id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM supplier_entries WHERE id = :id"));
    q.bindValue(QStringLiteral(":id"), id);
    if (!q.exec()) {
        m_lastError = q.lastError().text();
        return false;
    }
    return q.numRowsAffected() == 1;
}

qint64 SupplierRepository::payables(int *creditors)
{
    QSqlQuery q(m_db);
    qint64 total = 0;
    int count = 0;
    if (q.exec(QStringLiteral("SELECT COALESCE(SUM(b), 0), COUNT(*) FROM (SELECT %1 AS b FROM suppliers s) WHERE b > 0")
                   .arg(QString::fromLatin1(kBalance)))
        && q.next()) {
        total = q.value(0).toLongLong();
        count = q.value(1).toInt();
    }
    if (creditors)
        *creditors = count;
    return total;
}
