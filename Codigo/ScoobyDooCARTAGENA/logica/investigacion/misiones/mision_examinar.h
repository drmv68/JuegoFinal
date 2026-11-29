#ifndef MISION_EXAMINAR_H
#define MISION_EXAMINAR_H

#include "investigacion/misiones/mision.h"

class MisionExaminar final : public MisionBase {
public:
    static constexpr double intervaloMinimoDelSensor = 0.18;
    static constexpr double intervaloMaximoDelSensor = 1.4;
    static constexpr double factorDistanciaDelSensor = 0.12;
    MisionExaminar(int codigo, int paso, QString titulo, QString pista, CoordenadaCasilla marca,
                   bool soloDeNoche, bool sensorSonoro);
    void prepararMision(AzarConSemilla& azar, const Mapa& mapa) override;
    bool evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                    std::vector<EfectoDeMisionEnElMundo>& efectos) override;
    CoordenadaCasilla obtenerCasillaDeLaMarca() const { return casillaDeLaMarca; }
    double obtenerDistanciaAlCuadradoALaMarca() const { return distanciaAlCuadradoALaMarca; }
    bool requiereLinterna() const { return soloVisibleDeNocheConLinterna; }

private:
    CoordenadaCasilla casillaDeLaMarca;
    bool soloVisibleDeNocheConLinterna;
    bool usaSensorDeProximidadSonoro;
    double distanciaAlCuadradoALaMarca = 0.0;
    double segundosParaElProximoPulso = 0.0;
};

#endif
