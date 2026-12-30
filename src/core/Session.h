#pragma once

#include <QString>

// Usuario que opera la aplicacion. Lo fija el login (hito de usuarios);
// mientras tanto, el administrador inicial.
struct Session
{
    int userId = 0;
    QString userName;
    QString role;
    QString shelf;   // area que atiende un cajero; vacio = las dos

    // El administrador siempre puede las dos.
    bool canUse(const QString &area) const { return isAdmin() || shelf.isEmpty() || shelf == area; }
    bool isValid() const { return userId > 0; }
    bool isAdmin() const { return role == QLatin1String("admin"); }
};
