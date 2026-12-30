#include "core/ScanDetector.h"

bool ScanDetector::feed(QChar c, qint64 ms)
{
    // Sin hora del sistema no se puede distinguir: no se detecta.
    if (ms <= 0) {
        reset();
        return false;
    }
    const bool first = m_chars.isEmpty() || !follows(ms);
    if (first) {
        m_chars.clear();
        m_first = ms;
    }
    m_chars.append(c);
    m_last = ms;
    return first;
}

QString ScanDetector::end(qint64 ms)
{
    // La media cuenta tambien la tecla final: un intervalo por caracter.
    const bool scan = ms > 0 && m_chars.size() >= kMinChars && follows(ms)
                      && ms - m_first <= qint64(kMaxAverageMs) * m_chars.size();
    const QString code = scan ? m_chars : QString();
    reset();
    return code;
}
