#ifndef TRAMPA_H
#define TRAMPA_H

#include "personajes/elemento_del_mapa.h"

class Scooby;
class PersonajeNoJugable;

enum class EstadoDeLaTrampa : uint8_t { OcultaSinArmar, ArmadaInvisible, DisparadaConCaptura };

class Trampa final : public ElementoDelMapaBase {
public:
    static constexpr double mitadDelLadoDeLaZonaEnCasillas = 2.5;
    static constexpr double segundosNecesariosParaArmar = 3.5;
    static constexpr double distanciaMaximaParaIniciarArmado = 1.5;
    static constexpr double dimensionDeElemento = 1.0;

    Trampa(double posicionInicialX, double posicionInicialY);
    void avanzarUnCuadro(double segundosTranscurridos) override;
    bool armarSiScoobyMantieneLaInteraccion(const Scooby& scooby, bool interaccionSostenida, double segundosTranscurridos);
    void revisarSiScoobyOElVillanoPisanLaZona(const Scooby& scooby, const PersonajeNoJugable& villano);
    bool contienePosicion(double puntoX, double puntoY) const;
    EstadoDeLaTrampa obtenerEstadoActual() const { return estadoActual; }
    double obtenerSegundosAcumuladosParaArmar() const { return segundosAcumuladosParaArmar; }
    double obtenerProgresoDeArmadoNormalizado() const { return segundosAcumuladosParaArmar / segundosNecesariosParaArmar; }
    bool obtenerVillanoCayoEnLaTrampa() const { return villanoCayoEnLaTrampa; }
    bool obtenerScoobyCayoEnLaTrampa() const { return scoobyCayoEnLaTrampa; }

private:
    EstadoDeLaTrampa estadoActual = EstadoDeLaTrampa::OcultaSinArmar;
    double segundosAcumuladosParaArmar = 0.0;
    bool villanoCayoEnLaTrampa = false;
    bool scoobyCayoEnLaTrampa = false;
    bool scoobyYaSalioDeLaZona = false;
};

#endif
