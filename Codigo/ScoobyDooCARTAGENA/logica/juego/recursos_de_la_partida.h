#ifndef RECURSOS_DE_LA_PARTIDA_H
#define RECURSOS_DE_LA_PARTIDA_H

#include "dificultad.h"

class RecursosDeLaPartida final {
public:
    static constexpr double provisionesMaximas = 100.0;
    static constexpr double proporcionDeReservaCritica = 0.20;
    static constexpr double provisionesPorCarga = 20.0;
    static constexpr double provisionesPorIntercambioConFred = 25.0;

    void reiniciar(const ParametrosDeDificultad& parametros, bool esTutorial);
    void actualizarConsumoDeProvisiones(double segundosTranscurridos, bool villanoRobandoDeNoche);
    void sumarProvisiones(double cantidad);
    void agregarGemas(int cantidad);
    bool consumirGemas(int cantidad);
    void descontarOportunidadDeAcusacion();
    bool estanProvisionesAgotadas() const { return provisionesActuales <= 0.0; }
    bool estaEnReservaCritica() const { return provisionesActuales < provisionesMaximas * proporcionDeReservaCritica; }
    double obtenerProvisionesActuales() const { return provisionesActuales; }
    double obtenerProvisionesMaximas() const { return provisionesMaximas; }
    int obtenerGemasDisponibles() const { return gemasDisponibles; }
    int obtenerOportunidadesDeAcusacionRestantes() const { return oportunidadesDeAcusacionRestantes; }

private:
    double provisionesActuales = provisionesMaximas;
    double provisionesPerdidasPorSegundo = 0.0;
    double multiplicadorDeRoboNocturno = 1.0;
    int gemasDisponibles = 0;
    int oportunidadesDeAcusacionRestantes = 0;
};

#endif
