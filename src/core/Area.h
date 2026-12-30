#pragma once

#include <QCoreApplication>
#include <QString>

// Areas del negocio: Mercado y Cafeteria. Cada producto es de una sola.
namespace Area {
inline QString market() { return QStringLiteral("market"); }
inline QString cafe() { return QStringLiteral("cafe"); }
inline bool isValid(const QString &a) { return a == market() || a == cafe(); }
inline QString other(const QString &a) { return a == cafe() ? market() : cafe(); }
inline QString name(const QString &a)
{
    return a == cafe() ? QCoreApplication::translate("Area", "Cafetería")
                       : QCoreApplication::translate("Area", "Mercado");
}
} // namespace Area
