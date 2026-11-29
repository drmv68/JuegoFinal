#ifndef CEREBRO_SECUAZ_H
#define CEREBRO_SECUAZ_H

#include "inteligencia/cerebro.h"
#include "juego/dificultad.h"

class CerebroSecuaz final : public CerebroBase {
public:
    static constexpr double segundosMinimosDePausa = 1.0;
    static constexpr double segundosMaximosDePausa = 1.5;
    static constexpr double segundosDeAviso = 4.0;
    static constexpr double segundosDeRastreo = 3.0;
    static constexpr int cantidadDeCasillasAdyacentesParaRevisar = 2;
    explicit CerebroSecuaz(const ParametrosDeDificultad& parametros, bool controlFisico = false, double desfase = 0.0);

protected:
    EstimuloPercibido percibirEntorno(const PersonajeNoJugable&, const Scooby&, const Mapa&, const BuzonCompartidoDeAvisos&) const override;
    void razonarSiguienteDecision(PersonajeNoJugable&, const EstimuloPercibido&, Mapa&, BuzonCompartidoDeAvisos&, AzarConSemilla&) override;
    void ejecutarMovimientoOAccion(PersonajeNoJugable&, const Scooby&, Mapa&, AzarConSemilla&, double segundos) override;
    void actualizarMemoriaYAprendizaje(const EstimuloPercibido&) override;

private:
    const double segundosParaConfirmarLaSospecha;
    const bool movimientoLoControlaLaFisica;
    int casillasAdyacentesRevisadas = 0;
    CoordenadaCasilla centroDeRastreo{-1, -1};
    CoordenadaCasilla ultimoAvisoInvestigado{-1, -1};
    void comenzarRastreo(CoordenadaCasilla casilla);
    void volverAPatrullar();
};

#endif
