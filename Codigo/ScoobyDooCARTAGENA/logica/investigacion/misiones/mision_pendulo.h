#ifndef MISION_PENDULO_H
#define MISION_PENDULO_H

#include "investigacion/misiones/mision.h"

class MisionPendulo final : public MisionBase {
public:
    MisionPendulo(int codigo, int paso, QString titulo, QString pista, CoordenadaCasilla anclaje, CoordenadaCasilla marca);
    void prepararMision(AzarConSemilla& azar, const Mapa& mapa) override;
    bool evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                    std::vector<EfectoDeMisionEnElMundo>& efectos) override;

private:
    CoordenadaCasilla casillaDelAnclaje;
    CoordenadaCasilla casillaDeLaMarca;
};

#endif
