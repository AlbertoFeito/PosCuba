#include "Migrator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

struct Migration {
    int version;
    const char *resource;
};

// Agregar nuevas migraciones al final. Nunca modificar una ya publicada.
const Migration kMigrations[] = {
    {1, ":/sql/001_init.sql"},
    {2, ":/sql/002_inventory.sql"},
    {3, ":/sql/003_cash.sql"},
    {4, ":/sql/004_users.sql"},
    {5, ":/sql/005_refunds.sql"},
    {6, ":/sql/006_credit_expenses.sql"},
    {7, ":/sql/007_suppliers_purchases.sql"},
    {8, ":/sql/008_market.sql"},
    {9, ":/sql/009_supplies.sql"},
    {10, ":/sql/010_areas.sql"},
};

// Copia la base tal como esta. Si ya hay una copia se conserva la primera.
bool keepCopy(QSqlDatabase db, QString *error)
{
    const QString source = db.databaseName();
    if (source.isEmpty() || source.startsWith(QLatin1Char(':')))
        return true;   // base en memoria
    const QString path = QFileInfo(source).dir().filePath(Migrator::preUpgradeFileName());
    const QString fail = QStringLiteral("No se pudo guardar la copia de seguridad %1 antes de actualizar")
                             .arg(QDir::toNativeSeparators(path));
    const QFileInfo existing(path);
    if (existing.isFile())
        return true;
    if (existing.exists()) {
        if (error)
            *error = fail;
        return false;
    }

    // Primero a un archivo temporal: una copia a medias nunca queda con el nombre final.
    const QString partial = path + QStringLiteral(".tmp");
    QFile::remove(partial);
    QString escaped = partial;
    escaped.replace(QLatin1Char('\''), QStringLiteral("''"));
    QSqlQuery q(db);
    if (!q.exec(QStringLiteral("VACUUM INTO '%1'").arg(escaped))) {
        // SQLite < 3.27 no tiene VACUUM INTO: volcar el WAL y copiar el archivo.
        QFile::remove(partial);
        if (!q.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE)")) || !QFile::copy(source, partial)) {
            if (error)
                *error = fail;
            return false;
        }
    }
    q.finish();
    if (!QFile::rename(partial, path)) {
        QFile::remove(partial);
        if (error)
            *error = fail;
        return false;
    }
    return true;
}

} // namespace

QString Migrator::preUpgradeFileName()
{
    return QStringLiteral("pos_antes_de_v%1.db").arg(latestVersion());
}

int Migrator::latestVersion()
{
    int v = 0;
    for (const Migration &m : kMigrations)
        v = qMax(v, m.version);
    return v;
}

int Migrator::currentVersion(QSqlDatabase db)
{
    QSqlQuery q(db);
    if (q.exec(QStringLiteral("PRAGMA user_version")) && q.next())
        return q.value(0).toInt();
    return -1;
}

QStringList Migrator::splitStatements(const QString &script)
{
    // Los scripts no usan "--" ni ";" dentro de literales ni triggers.
    QString clean;
    const QStringList lines = script.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const int c = line.indexOf(QStringLiteral("--"));
        clean += (c >= 0 ? line.left(c) : line);
        clean += QLatin1Char('\n');
    }

    QStringList out;
    const QStringList parts = clean.split(QLatin1Char(';'));
    for (const QString &p : parts) {
        const QString s = p.trimmed();
        if (!s.isEmpty())
            out << s;
    }
    return out;
}

bool Migrator::run(QSqlDatabase db, QString *error, bool keepOriginal)
{
    const int current = currentVersion(db);
    if (current < 0) {
        if (error)
            *error = QStringLiteral("No se pudo leer la version del esquema");
        return false;
    }
    if (current > latestVersion()) {
        if (error)
            *error = QStringLiteral("La base de datos (v%1) es mas nueva que la aplicacion (v%2)")
                         .arg(current).arg(latestVersion());
        return false;
    }

    if (keepOriginal && current > 0 && current < latestVersion() && !keepCopy(db, error))
        return false;

    for (const Migration &m : kMigrations) {
        if (m.version <= current)
            continue;

        QFile f(QString::fromLatin1(m.resource));
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            if (error)
                *error = QStringLiteral("No se encontro %1").arg(f.fileName());
            return false;
        }
        const QStringList statements = splitStatements(QString::fromUtf8(f.readAll()));

        if (!db.transaction()) {
            if (error)
                *error = db.lastError().text();
            return false;
        }

        QSqlQuery q(db);
        for (const QString &sql : statements) {
            if (!q.exec(sql)) {
                if (error)
                    *error = QStringLiteral("Migracion %1: %2\n%3")
                                 .arg(m.version)
                                 .arg(q.lastError().text(), sql.left(200));
                db.rollback();
                return false;
            }
        }
        if (!q.exec(QStringLiteral("PRAGMA user_version = %1").arg(m.version)) || !db.commit()) {
            if (error)
                *error = QStringLiteral("Migracion %1: %2").arg(m.version).arg(db.lastError().text());
            db.rollback();
            return false;
        }
    }
    return true;
}
