#include "reloj_dia_noche.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

void RelojDiaNoche::reiniciar(double totalSegundos, double segundosDeDia, double segundosDeNoche)
{
    if (!std::isfinite(totalSegundos) || totalSegundos <= 0.0
        || !std::isfinite(segundosDeDia) || segundosDeDia <= 0.0
        || !std::isfinite(segundosDeNoche) || segundosDeNoche < 0.0
        || !std::isfinite(segundosDeDia + segundosDeNoche))
        throw std::invalid_argument("Duraciones del reloj invalidas.");
    segundosIniciales = segundosRestantesTotales = totalSegundos;
    duracionDelCicloDeDia = segundosDeDia;
    duracionDelCicloDeNoche = segundosDeNoche;
    actualizarFase();
}

bool RelojDiaNoche::avanzarTiempo(double segundosTranscurridos)
{
    const MomentoDelDia momentoAnterior = momentoActual;
    aplicarDescuentoDeTiempo(segundosTranscurridos);
    return momentoAnterior != momentoActual;
}

void RelojDiaNoche::aplicarBonoDeTiempo(double segundosExtra)
{
    if (!std::isfinite(segundosExtra) || segundosExtra <= 0.0 || !std::isfinite(segundosRestantesTotales + segundosExtra)) return;
    segundosRestantesTotales += segundosExtra;
    actualizarFase();
}

void RelojDiaNoche::aplicarDescuentoDeTiempo(double segundosMenos)
{
    if (!std::isfinite(segundosMenos) || segundosMenos <= 0.0) return;
    segundosRestantesTotales = std::max(0.0, segundosRestantesTotales - segundosMenos);
    actualizarFase();
}

void RelojDiaNoche::actualizarFase()
{
    if (duracionDelCicloDeNoche <= 0.0) {
        momentoActual = MomentoDelDia::Dia;
        tiempoEnElCicloActual = 0.0;
        factorDeOscuridad = 0.0;
        return;
    }
    const double duracionTotal = duracionDelCicloDeDia + duracionDelCicloDeNoche;
    const double fase = std::fmod(std::max(0.0, segundosIniciales - segundosRestantesTotales), duracionTotal);
    const bool noche = fase >= duracionDelCicloDeDia;
    momentoActual = noche ? MomentoDelDia::Noche : MomentoDelDia::Dia;
    tiempoEnElCicloActual = noche ? fase - duracionDelCicloDeDia : fase;
    const double duracion = noche ? duracionDelCicloDeNoche : duracionDelCicloDeDia;
    const double transicion = std::min(segundosDeTransicion, duracion);
    const double progreso = std::clamp((tiempoEnElCicloActual - (duracion - transicion)) / transicion, 0.0, 1.0);
    factorDeOscuridad = noche ? 1.0 - progreso : progreso;
}
