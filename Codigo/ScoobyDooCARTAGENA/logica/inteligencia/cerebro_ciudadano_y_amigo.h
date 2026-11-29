#ifndef CEREBRO_CIUDADANO_Y_AMIGO_H
#define CEREBRO_CIUDADANO_Y_AMIGO_H

#include "inteligencia/cerebro.h"
#include <QString>

class CerebroCiudadanoYAmigo final : public CerebroBase {
public:
    static constexpr double radioDeDeteccionDeSaludoEnCasillas = 3.5;
    static constexpr double radioDeAtencionEnCasillas = 2.5;
    static constexpr double segundosDeEsperaDeFred = 45.0;
    static constexpr double segundosDeEsperaDeDaphne = 60.0;
    static constexpr double segundosDeEsconditeDeDaphne = 6.0;
    explicit CerebroCiudadanoYAmigo(bool puedeCaminar, double desfase = 0.0);
    bool puedePrestarServicio() const { return memoriaPropia.segundosDeEnfriamientoDelServicio <= 0.0; }
    QString obtenerVarianteDeDialogo(int pasoDeInvestigacion) const;
    void registrarDialogoEntregado(int pasoDeInvestigacion);

protected:
    EstimuloPercibido percibirEntorno(const PersonajeNoJugable&, const Scooby&, const Mapa&, const BuzonCompartidoDeAvisos&) const override;
    void razonarSiguienteDecision(PersonajeNoJugable&, const EstimuloPercibido&, Mapa&, BuzonCompartidoDeAvisos&, AzarConSemilla&) override;
    void ejecutarMovimientoOAccion(PersonajeNoJugable&, const Scooby&, Mapa&, AzarConSemilla&, double segundos) override;
    void actualizarMemoriaYAprendizaje(const EstimuloPercibido&) override;

private:
    bool puedeCaminarPorRutaCorta;
    int ultimoPasoDeDialogo = -1;
    int pasoDeDialogoPendiente = -1;
};

#endif
