#ifndef DIFICULTAD_H
#define DIFICULTAD_H

#include <cstdint>

enum class NivelDeDificultad : uint8_t { Facil, Medio, Dificil, Leyenda };

struct ParametrosDeDificultad {
    double frecuenciaDelPenduloEnHertz;
    double amplitudDelPenduloEnRadianes;
    double radioDelCentinelaEnCasillas;
    double velocidadAngularDelCentinela;
    double segundosEntreDisparosDeCanon;
    int cantidadDeSecuaces;
    double rangoDeVisionDeSecuacesEnCasillas;
    double segundosDeRalentizacion;
    int avistamientosParaAlertaDelVillano;
    double segundosDeEnfriamientoDelVillano;
    double segundosParaConfirmarSospecha;
    double segundosIniciales;
    double provisionesPerdidasPorSegundo;
    double multiplicadorDeRoboNocturno;
    double segundosDelDia;
    double segundosDeLaNoche;
    int oportunidadesDeAcusacionIniciales;
    bool mostrarPistaCercanaDeLaTrampa;
};

class Dificultad final {
public:
    static constexpr int derrotasParaAsistencia = 2;
    static constexpr double factorDeVisionConAsistencia = 0.90;
    static ParametrosDeDificultad obtenerParametros(NivelDeDificultad nivel);
    static void aplicarAsistenciaPorDerrotas(ParametrosDeDificultad& parametros, int derrotasSeguidas);
};

#endif
