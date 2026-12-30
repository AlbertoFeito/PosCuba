#pragma once

#include <QObject>
#include <QStringList>

#include "core/Area.h"
#include "core/Session.h"

// Area abierta (Mercado o Cafeteria), expuesta a QML como "areaCtrl".
// Se recuerda durante la sesion; al entrar un usuario es su area fija o "market".
// La Tienda siempre esta en "market".
class AreaController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString area READ area WRITE setArea NOTIFY areaChanged)
    Q_PROPERTY(QString areaName READ areaName NOTIFY areaChanged)
    Q_PROPERTY(bool canSwitch READ canSwitch NOTIFY allowedChanged)
    Q_PROPERTY(QStringList allowedAreas READ allowedAreas NOTIFY allowedChanged)

public:
    explicit AreaController(const Session *session, QObject *parent = nullptr);

    void setMarketEdition(bool market);
    QString area() const { return m_area; }
    void setArea(const QString &area);   // sin efecto si el usuario no puede usarla
    QString areaName() const { return Area::name(m_area); }
    QStringList allowedAreas() const { return m_allowed; }
    bool canSwitch() const { return m_allowed.size() > 1; }

    Q_INVOKABLE void toggle() { setArea(Area::other(m_area)); }
    Q_INVOKABLE QString nameOf(const QString &area) const { return Area::name(area); }

public slots:
    void sessionChanged();

signals:
    void areaChanged();
    void allowedChanged();

private:
    QStringList allowedNow() const;

    const Session *m_session;
    bool m_market = true;
    int m_userId = 0;
    QString m_area = Area::market();
    QStringList m_allowed;
};
