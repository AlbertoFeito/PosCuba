#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QStringList>

// Migraciones versionadas con PRAGMA user_version.
// Cada script :/sql/NNN_*.sql se aplica en una transaccion.
// Antes de actualizar una base existente se guarda una copia; si no se puede, no se migra.
class Migrator
{
public:
    // keepOriginal: guardar antes una copia al lado (no hace falta si db ya es una copia).
    static bool run(QSqlDatabase db, QString *error, bool keepOriginal = true);
    static int currentVersion(QSqlDatabase db);
    static int latestVersion();

    // Nombre de la copia que se guarda junto a la base antes de actualizarla.
    static QString preUpgradeFileName();

    // Publico para tests: separa un script en sentencias, quitando comentarios "--".
    static QStringList splitStatements(const QString &script);
};
