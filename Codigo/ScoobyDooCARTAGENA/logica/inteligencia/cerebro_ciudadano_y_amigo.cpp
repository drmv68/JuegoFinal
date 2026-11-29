#include "inteligencia/cerebro_ciudadano_y_amigo.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/scooby.h"
#include "herramientas/calculos_espaciales.h"
#include <cmath>

CerebroCiudadanoYAmigo::CerebroCiudadanoYAmigo(bool puedeCaminar, double desfase)
    : CerebroBase(radioDeDeteccionDeSaludoEnCasillas, desfase), puedeCaminarPorRutaCorta(puedeCaminar)
{}

EstimuloPercibido CerebroCiudadanoYAmigo::percibirEntorno(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
    const Mapa&, const BuzonCompartidoDeAvisos&) const
{
    EstimuloPercibido estimulo;
    estimulo.distanciaAlCuadradoHaciaScooby = CalculosEspaciales::calcularDistanciaAlCuadrado(cuerpo.obtenerPosicionX(),
        cuerpo.obtenerPosicionY(), scooby.obtenerPosicionX(), scooby.obtenerPosicionY());
    estimulo.veAScooby = scooby.obtenerEstaActivo() && estimulo.distanciaAlCuadradoHaciaScooby
        <= radioDeDeteccionDeSaludoEnCasillas * radioDeDeteccionDeSaludoEnCasillas;
    if (estimulo.veAScooby) estimulo.casillaDondeLoVio = scooby.obtenerCasillaActual();
    return estimulo;
}

void CerebroCiudadanoYAmigo::razonarSiguienteDecision(PersonajeNoJugable& cuerpo, const EstimuloPercibido& estimulo,
    Mapa&, BuzonCompartidoDeAvisos&, AzarConSemilla& azar)
{
    estadoMentalActual = estimulo.veAScooby && estimulo.distanciaAlCuadradoHaciaScooby <= radioDeAtencionEnCasillas * radioDeAtencionEnCasillas
        ? EstadoMentalDelAgente::PausaDeVigilancia : EstadoMentalDelAgente::PatrullandoSector;
    if (estadoMentalActual == EstadoMentalDelAgente::PatrullandoSector && puedeCaminarPorRutaCorta)
        seleccionarDestinoDePatrulla(cuerpo, azar);
}

void CerebroCiudadanoYAmigo::ejecutarMovimientoOAccion(PersonajeNoJugable& cuerpo, const Scooby& scooby,
    Mapa& mapa, AzarConSemilla&, double segundos)
{
    if (estadoMentalActual == EstadoMentalDelAgente::PausaDeVigilancia) {
        cuerpo.detenerMovimiento();
        const double diferenciaX = scooby.obtenerPosicionX() - cuerpo.obtenerPosicionX();
        const double diferenciaY = scooby.obtenerPosicionY() - cuerpo.obtenerPosicionY();
        if (std::abs(diferenciaX) + std::abs(diferenciaY) > CalculosEspaciales::toleranciaDistanciaCero)
            cuerpo.establecerDireccionMirada(std::abs(diferenciaX) >= std::abs(diferenciaY)
                ? (diferenciaX >= 0.0 ? DireccionMirada::Este : DireccionMirada::Oeste)
                : (diferenciaY >= 0.0 ? DireccionMirada::Sur : DireccionMirada::Norte));
    } else if (puedeCaminarPorRutaCorta && destinoActual.columna >= 0) {
        cuerpo.establecerVelocidadActualEnCasillasPorSegundo(velocidadNormalDePatrulla);
        cuerpo.moverHacia(destinoActual.columna + centroDeCasilla, destinoActual.fila + centroDeCasilla, mapa, segundos);
    } else cuerpo.detenerMovimiento();
}

QString CerebroCiudadanoYAmigo::obtenerVarianteDeDialogo(int pasoDeInvestigacion) const
{
    if (memoriaPropia.yaEntregoLaPistaPrincipal && ultimoPasoDeDialogo == pasoDeInvestigacion)
        return QStringLiteral("repetido");
    return pasoDeInvestigacion <= 0 ? QStringLiteral("sinPistas") : QStringLiteral("conPistas");
}

void CerebroCiudadanoYAmigo::registrarDialogoEntregado(int pasoDeInvestigacion)
{
    if (pasoDeInvestigacion >= 0) {
        pasoDeDialogoPendiente = pasoDeInvestigacion;
        memoriaPropia.yaEntregoLaPistaPrincipal = true;
        ultimoPasoDeDialogo = pasoDeInvestigacion;
    }
}

void CerebroCiudadanoYAmigo::actualizarMemoriaYAprendizaje(const EstimuloPercibido&)
{
    if (pasoDeDialogoPendiente >= 0) {
        ultimoPasoDeDialogo = pasoDeDialogoPendiente;
        pasoDeDialogoPendiente = -1;
    }
}
