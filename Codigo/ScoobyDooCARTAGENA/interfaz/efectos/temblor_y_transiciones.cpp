#include "temblor_y_transiciones.h"
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>

namespace {
constexpr double milisegundosPorSegundo = 1000.0;
constexpr double amplitudMaximaEnPixeles = 5.0;
constexpr double mitadDeTransicion = 0.5;
}

void TemblorYTransiciones::iniciarTemblor() { relojDeTemblor.start(); }
void TemblorYTransiciones::iniciarTransicion() { relojDeTransicion.start(); }

QPointF TemblorYTransiciones::obtenerDesplazamiento() const
{
    if (!relojDeTemblor.isValid()) return {};
    const double progreso = relojDeTemblor.elapsed() / (milisegundosPorSegundo * duracionDeTemblor);
    if (progreso >= 1.0) return {};
    const double amplitud = amplitudMaximaEnPixeles * (1.0 - progreso);
    auto* azar = QRandomGenerator::global();
    return QPointF((azar->generateDouble() * 2.0 - 1.0) * amplitud,
                   (azar->generateDouble() * 2.0 - 1.0) * amplitud);
}

double TemblorYTransiciones::obtenerOscurecimiento() const
{
    if (!relojDeTransicion.isValid()) return 0.0;
    const double progreso = relojDeTransicion.elapsed() / (milisegundosPorSegundo * duracionDeTransicion);
    return std::clamp(1.0 - std::abs(progreso - mitadDeTransicion) / mitadDeTransicion, 0.0, 1.0);
}

bool TemblorYTransiciones::hayEfectosActivos() const
{
    return (relojDeTemblor.isValid() && relojDeTemblor.elapsed() < milisegundosPorSegundo * duracionDeTemblor)
        || (relojDeTransicion.isValid() && relojDeTransicion.elapsed() < milisegundosPorSegundo * duracionDeTransicion);
}
