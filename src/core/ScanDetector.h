#pragma once

#include <QString>

// Reconoce una lectura del lector de barras (un teclado muy rapido que termina en Enter o Tab).
// Logica pura: recibe cada caracter con la hora del sistema de su tecla, en milisegundos.
class ScanDetector
{
public:
    static constexpr int kMinChars = 3;
    // Separacion maxima entre dos teclas y media maxima. Una persona rapida va a 60 ms o mas.
    // En Windows la hora avanza a saltos de unos 16 ms (0, 16, 16, 32...).
    static constexpr int kMaxGapMs = 35;
    static constexpr int kMaxAverageMs = 25;

    // true si este caracter empieza una posible rafaga.
    bool feed(QChar c, qint64 ms);
    // Llega Enter o Tab: devuelve el codigo si lo anterior fue una lectura; si no, vacio.
    QString end(qint64 ms);
    void reset() { m_chars.clear(); }

private:
    bool follows(qint64 ms) const { return ms >= m_last && ms - m_last <= kMaxGapMs; }

    QString m_chars;
    qint64 m_first = 0;
    qint64 m_last = 0;
};
