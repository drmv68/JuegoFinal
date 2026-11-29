#ifndef MISION_TRAER_H
#define MISION_TRAER_H

#include "investigacion/misiones/mision.h"

class MisionTraer final : public MisionBase {
public:
    static constexpr int cantidadMaximaDeObjetos = 8;
    MisionTraer(int codigo, int paso, QString titulo, QString pista, CategoriaDeObjeto categoria,
                int cantidad, CoordenadaCasilla entrega, bool generaAlerta, bool usarArbustos);
    void prepararMision(AzarConSemilla& azar, const Mapa& mapa) override;
    bool evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                    std::vector<EfectoDeMisionEnElMundo>& efectos) override;
    bool registrarRecoleccion(const ObjetoDelEscenario& objeto, std::vector<EfectoDeMisionEnElMundo>& efectos) override;
    int obtenerCantidadRecolectadaHastaAhora() const { return cantidadRecolectadaHastaAhora; }
    int obtenerCantidadRequerida() const { return cantidadRequerida; }
    CoordenadaCasilla obtenerCasillaDeEntrega() const { return casillaDeEntrega; }

private:
    CategoriaDeObjeto categoriaDelObjetoRequerido;
    int cantidadRequerida;
    int cantidadRecolectadaHastaAhora = 0;
    CoordenadaCasilla casillaDeEntrega;
    bool generaAlertaAlRecoger;
    bool usarArbustosComoOrigen;
    std::vector<int> numerosDeSerieRecolectados;
};

#endif
