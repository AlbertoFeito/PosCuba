#pragma once

#include <QDir>
#include <QStandardPaths>
#include <QString>

// Carpeta Documentos. En las pruebas es una temporal: en Windows setTestModeEnabled no cambia
// Documentos y se escribiria sobre los reportes reales.
inline QString documentsDir()
{
    if (QStandardPaths::isTestModeEnabled())
        return QDir(QDir::tempPath()).filePath(QStringLiteral("PosCuba-pruebas"));
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}
