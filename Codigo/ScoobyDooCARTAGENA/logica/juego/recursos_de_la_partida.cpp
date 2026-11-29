#include "recursos_de_la_partida.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

void RecursosDeLaPartida::reiniciar(const ParametrosDeDificultad& parametros, bool esTutorial)
{
    if (!std::isfinite(parametros.provisionesPerdidasPorSegundo)
        || parametros.provisionesPerdidasPorSegundo < 0.0
        || !std::isfinite(parametros.multiplicadorDeRoboNocturno)
        || parametros.multiplicadorDeRoboNocturno < 1.0
        || parametros.oportunidadesDeAcusacionIniciales < 0)
        throw std::invalid_argument("Parametros de recursos invalidos.");
    provisionesActuales = provisionesMaximas;
    provisionesPerdidasPorSegundo = esTutorial ? 0.0 : parametros.provisionesPerdidasPorSegundo;
    multiplicadorDeRoboNocturno = parametros.multiplicadorDeRoboNocturno;
    gemasDisponibles = 0;
    oportunidadesDeAcusacionRestantes = parametros.oportunidadesDeAcusacionIniciales;
}

void RecursosDeLaPartida::actualizarConsumoDeProvisiones(double segundosTranscurridos, bool villanoRobandoDeNoche)
{
    if (!std::isfinite(segundosTranscurridos) || segundosTranscurridos <= 0.0) return;
    const double factor = villanoRobandoDeNoche ? multiplicadorDeRoboNocturno : 1.0;
    provisionesActuales = std::max(0.0, provisionesActuales - segundosTranscurridos * provisionesPerdidasPorSegundo * factor);
}

void RecursosDeLaPartida::sumarProvisiones(double cantidad)
{
    if (std::isfinite(cantidad))
        provisionesActuales = std::clamp(provisionesActuales + cantidad, 0.0, provisionesMaximas);
}

void RecursosDeLaPartida::agregarGemas(int cantidad)
{
    if (cantidad > 0)
        gemasDisponibles += std::min(cantidad, std::numeric_limits<int>::max() - gemasDisponibles);
}

bool RecursosDeLaPartida::consumirGemas(int cantidad)
{
    if (cantidad <= 0 || cantidad > gemasDisponibles) return false;
    gemasDisponibles -= cantidad;
    return true;
}

void RecursosDeLaPartida::descontarOportunidadDeAcusacion()
{
    if (oportunidadesDeAcusacionRestantes > 0) --oportunidadesDeAcusacionRestantes;
}
