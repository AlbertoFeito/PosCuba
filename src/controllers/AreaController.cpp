#include "AreaController.h"

AreaController::AreaController(const Session *session, QObject *parent)
    : QObject(parent)
    , m_session(session)
{
    m_allowed = allowedNow();
}

void AreaController::setMarketEdition(bool market)
{
    m_market = market;
    sessionChanged();
}

QStringList AreaController::allowedNow() const
{
    if (!m_market)
        return {Area::market()};
    QStringList out;
    for (const QString &a : {Area::market(), Area::cafe()}) {
        if (!m_session || !m_session->isValid() || m_session->canUse(a))
            out << a;
    }
    return out;
}

void AreaController::setArea(const QString &area)
{
    if (area == m_area || !m_allowed.contains(area))
        return;
    m_area = area;
    emit areaChanged();
}

void AreaController::sessionChanged()
{
    const int userId = m_session ? m_session->userId : 0;
    const bool newUser = userId != m_userId;
    m_userId = userId;
    const QStringList allowed = allowedNow();
    if (allowed != m_allowed) {
        m_allowed = allowed;
        emit allowedChanged();
    }
    // Otro usuario empieza en su area fija o en Mercado.
    if (newUser || !m_allowed.contains(m_area)) {
        const QString area = m_allowed.value(0, Area::market());
        if (area != m_area) {
            m_area = area;
            emit areaChanged();
        }
    }
}
