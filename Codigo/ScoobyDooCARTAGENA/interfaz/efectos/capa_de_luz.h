#ifndef CAPA_DE_LUZ_H
#define CAPA_DE_LUZ_H
#include <QPixmap>
#include <QPointF>
#include <QSize>

class QPainter;

class CapaDeLuz final {
public:
    void dibujar(QPainter& pintor, const QSize& tamano, const QPointF& centro,
                 double factorDeOscuridad, bool hayNiebla);
private:
    QPixmap velo;
};
#endif
