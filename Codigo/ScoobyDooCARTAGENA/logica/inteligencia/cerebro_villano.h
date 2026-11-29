#ifndef CEREBRO_VILLANO_H
#define CEREBRO_VILLANO_H

#include "inteligencia/cerebro.h"
#include "juego/dificultad.h"

class CerebroVillano final : public CerebroBase {
public:
    static constexpr double factorDeVisionDelVillano = 1.25;
    static constexpr double segundosDePausaAntesDeLaIra = 0.8;
    static constexpr double duracionDeLaIraActivaEnSegundos = 2.5;
    static constexpr double segundosMinimosEntreRafagas = 6.0;
    static constexpr double segundosMaximosEntreRafagas = 10.0;
    static constexpr double factorVelocidadDeFuria = 1.05;
    static constexpr double segundosDeOrdenDirecta = 5.0;
    static constexpr double segundosDeMemoriaTerritorial = 12.0;
    static constexpr int cantidadDeCandidatasDeHuida = 16;
    static constexpr int radioDeHuidaEnCasillas = 7;

    explicit CerebroVillano(const ParametrosDeDificultad& parametros, double desfase = 0.0);
    void activarEstadoDePanico() override;
    bool consumirSolicitudDeBloqueo(CoordenadaCasilla& casilla);
    bool estaEnFuria() const { return estadoMentalActual == EstadoMentalDelAgente::FuriaDeContraataque; }

protected:
    EstimuloPercibido percibirEntorno(const PersonajeNoJugable&, const Scooby&, const Mapa&, const BuzonCompartidoDeAvisos&) const override;
    void razonarSiguienteDecision(PersonajeNoJugable&, const EstimuloPercibido&, Mapa&, BuzonCompartidoDeAvisos&, AzarConSemilla&) override;
    void ejecutarMovimientoOAccion(PersonajeNoJugable&, const Scooby&, Mapa&, AzarConSemilla&, double segundos) override;
    void actualizarMemoriaYAprendizaje(const EstimuloPercibido&) override;
    void actualizarTemporizadores(double segundos) override;

private:
    const int avistamientosParaAlerta;
    const double segundosDeEnfriamientoConfigurados;
    double segundosDeEnfriamientoDelBloqueoDePasillo = 0.0;
    bool habiaAvistadoAScooby = false;
    bool bloqueoSolicitado = false;
    CoordenadaCasilla zonaDeBloqueoSolicitada{-1, -1};
    bool necesitaIntervaloDeFuria = false;
    void alternarEntrePanicoYFuria(AzarConSemilla& azar);
    CoordenadaCasilla elegirCasillaDeHuidaLejanaDeScooby(const PersonajeNoJugable& cuerpo, CoordenadaCasilla amenaza,
                                                       const Mapa& mapa, AzarConSemilla& azar) const;
};

#endif
