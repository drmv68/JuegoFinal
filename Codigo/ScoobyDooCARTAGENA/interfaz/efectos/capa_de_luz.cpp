#include "capa_de_luz.h"
#include <QPainter>
#include <QRadialGradient>
#include <algorithm>

namespace {
constexpr double radioDeLinterna = 150.0;
constexpr double factorDeRadioConNiebla = 0.7;
constexpr int opacidadMaximaDeNoche = 225;
constexpr double limiteInteriorDeLuz = 0.35;
}

void CapaDeLuz::dibujar(QPainter& pintor, const QSize& tamano, const QPointF& centro,
                        double factorDeOscuridad, bool hayNiebla)
{
    const double oscuridad = std::clamp(factorDeOscuridad, 0.0, 1.0);
    if (oscuridad <= 0.0 || tamano.isEmpty())
        return;
    if (velo.size() != tamano)
        velo = QPixmap(tamano);
    velo.fill(Qt::transparent);
    QPainter pintorDelVelo(&velo);
    pintorDelVelo.fillRect(velo.rect(), QColor(9, 16, 35, qRound(oscuridad * opacidadMaximaDeNoche)));
    const double radio = radioDeLinterna * (hayNiebla ? factorDeRadioConNiebla : 1.0);
    QRadialGradient linterna(centro, radio);
    linterna.setColorAt(0.0, Qt::black);
    linterna.setColorAt(limiteInteriorDeLuz, Qt::black);
    linterna.setColorAt(1.0, Qt::transparent);
    pintorDelVelo.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    pintorDelVelo.setPen(Qt::NoPen);
    pintorDelVelo.setBrush(linterna);
    pintorDelVelo.drawEllipse(centro, radio, radio);
    pintorDelVelo.end();
    pintor.drawPixmap(QPointF(), velo);
}
