#include "inteligencia/cerebro_villano.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/scooby.h"
#include "mapa/mapa.h"
#include "herramientas/azar_con_semilla.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

CerebroVillano::CerebroVillano(const ParametrosDeDificultad& parametros, double desfase)
    : CerebroBase(parametros.rangoDeVisionDeSecuacesEnCasillas * factorDeVisionDelVillano, desfase),
      avistamientosParaAlerta(parametros.avistamientosParaAlertaDelVillano),
      segundosDeEnfriamientoConfigurados(parametros.segundosDeEnfriamientoDelVillano)
{
    if (avistamientosParaAlerta <= 0 || !std::isfinite(segundosDeEnfriamientoConfigurados) || segundosDeEnfriamientoConfigurados < 0.0)
        throw std::invalid_argument("Parametros del villano invalidos.");
}

void CerebroVillano::activarEstadoDePanico()
{
    if (panicoActivo) return;
    CerebroBase::activarEstadoDePanico();
    estadoMentalActual = EstadoMentalDelAgente::HuyendoEnPanico;
    destinoActual = {-1, -1};
    necesitaIntervaloDeFuria = true;
}

bool CerebroVillano::consumirSolicitudDeBloqueo(CoordenadaCasilla& casilla)
{
    if (!bloqueoSolicitado) return false;
    casilla = zonaDeBloqueoSolicitada;
    bloqueoSolicitado = false;
    return true;
}

void CerebroVillano::actualizarTemporizadores(double segundos)
{
    CerebroBase::actualizarTemporizadores(segundos);
    segundosDeEnfriamientoDelBloqueoDePasillo = std::max(0.0, segundosDeEnfriamientoDelBloqueoDePasillo - segundos);
    memoriaPropia.segundosParaOlvidarLaSospecha = std::max(0.0, memoriaPropia.segundosParaOlvidarLaSospecha - segundos);
    if (memoriaPropia.segundosParaOlvidarLaSospecha <= 0.0) {
        memoriaPropia.contadorDeAvistamientosEnLaZonaActual = 0;
        memoriaPropia.zonaDelUltimoAvistamiento = -1;
    }
}

EstimuloPercibido CerebroVillano::percibirEntorno(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
    const Mapa& mapa, const BuzonCompartidoDeAvisos& buzon) const
{
    return percibirAmenaza(cuerpo, scooby, mapa, buzon);
}

void CerebroVillano::alternarEntrePanicoYFuria(AzarConSemilla& azar)
{
    if (necesitaIntervaloDeFuria) {
        segundosRestantesEnElEstadoActual = azar.generarDecimalEnRango(segundosMinimosEntreRafagas, segundosMaximosEntreRafagas);
        necesitaIntervaloDeFuria = false;
        return;
    }
    if (segundosRestantesEnElEstadoActual > 0.0) return;
    switch (estadoMentalActual) {
    case EstadoMentalDelAgente::HuyendoEnPanico:
        estadoMentalActual = EstadoMentalDelAgente::PreparandoFuria;
        segundosRestantesEnElEstadoActual = segundosDePausaAntesDeLaIra;
        break;
    case EstadoMentalDelAgente::PreparandoFuria:
        estadoMentalActual = EstadoMentalDelAgente::FuriaDeContraataque;
        segundosRestantesEnElEstadoActual = duracionDeLaIraActivaEnSegundos;
        break;
    default:
        estadoMentalActual = EstadoMentalDelAgente::HuyendoEnPanico;
        segundosRestantesEnElEstadoActual = azar.generarDecimalEnRango(segundosMinimosEntreRafagas, segundosMaximosEntreRafagas);
        destinoActual = {-1, -1};
        break;
    }
}

CoordenadaCasilla CerebroVillano::elegirCasillaDeHuidaLejanaDeScooby(const PersonajeNoJugable& cuerpo, CoordenadaCasilla amenaza,
    const Mapa& mapa, AzarConSemilla& azar) const
{
    const auto origen = cuerpo.obtenerCasillaActual();
    CoordenadaCasilla mejor = origen;
    double mejorDistancia = -1.0;
    for (int intento = 0; intento < cantidadDeCandidatasDeHuida; ++intento) {
        const CoordenadaCasilla candidata{origen.columna + azar.generarEnteroEnRango(-radioDeHuidaEnCasillas, radioDeHuidaEnCasillas),
            origen.fila + azar.generarEnteroEnRango(-radioDeHuidaEnCasillas, radioDeHuidaEnCasillas)};
        if (!mapa.esCasillaValida(candidata.columna, candidata.fila) || candidata == origen
            || !mapa.esPosicionTransitable(candidata.columna + centroDeCasilla, candidata.fila + centroDeCasilla, true)) continue;
        if (amenaza.columna >= 0) {
            const double producto = static_cast<double>(candidata.columna - origen.columna) * (origen.columna - amenaza.columna)
                + static_cast<double>(candidata.fila - origen.fila) * (origen.fila - amenaza.fila);
            if (producto < 0.0) continue;
        }
        const double distancia = CalculosEspaciales::calcularDistanciaAlCuadrado(candidata.columna, candidata.fila,
            amenaza.columna >= 0 ? amenaza.columna : origen.columna, amenaza.fila >= 0 ? amenaza.fila : origen.fila);
        if (distancia > mejorDistancia) {
            mejor = candidata;
            mejorDistancia = distancia;
        }
    }
    return mejor;
}

void CerebroVillano::razonarSiguienteDecision(PersonajeNoJugable& cuerpo, const EstimuloPercibido& estimulo,
    Mapa& mapa, BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar)
{
    if (panicoActivo) {
        if (estadoMentalActual == EstadoMentalDelAgente::HuyendoEnPanico) {
            const auto amenaza = estimulo.veAScooby ? estimulo.casillaDondeLoVio : memoriaPropia.ultimaCasillaDondeVioAScooby;
            if (destinoActual.columna < 0 || llegoACasilla(cuerpo, destinoActual) || estimulo.veAScooby)
                destinoActual = elegirCasillaDeHuidaLejanaDeScooby(cuerpo, amenaza, mapa, azar);
        } else if (estadoMentalActual == EstadoMentalDelAgente::FuriaDeContraataque && estimulo.veAScooby)
            destinoActual = estimulo.casillaDondeLoVio;
        return;
    }
    if (estimulo.veAScooby) {
        const bool zonaNueva = memoriaPropia.zonaDelUltimoAvistamiento != estimulo.zonaObservada;
        const int avistamientosPrevistos = (zonaNueva ? 0 : memoriaPropia.contadorDeAvistamientosEnLaZonaActual)
            + ((!habiaAvistadoAScooby || zonaNueva) ? 1 : 0);
        if (avistamientosPrevistos >= avistamientosParaAlerta && segundosDeEnfriamientoDelBloqueoDePasillo <= 0.0) {
            bloqueoSolicitado = true;
            zonaDeBloqueoSolicitada = estimulo.casillaDondeLoVio;
            segundosDeEnfriamientoDelBloqueoDePasillo = segundosDeEnfriamientoConfigurados;
            buzon.publicarNuevoAviso({cuerpo.obtenerNumeroDeSerie(), estimulo.casillaDondeLoVio, segundosDeOrdenDirecta, true});
        }
        estadoMentalActual = EstadoMentalDelAgente::SospechandoConDuda;
        destinoActual = estimulo.casillaDondeLoVio;
    } else {
        if (estadoMentalActual != EstadoMentalDelAgente::PatrullandoSector) destinoActual = {-1, -1};
        estadoMentalActual = EstadoMentalDelAgente::PatrullandoSector;
        seleccionarDestinoDePatrulla(cuerpo, azar);
    }
}

void CerebroVillano::ejecutarMovimientoOAccion(PersonajeNoJugable& cuerpo, const Scooby&, Mapa& mapa,
    AzarConSemilla& azar, double segundos)
{
    if (panicoActivo) {
        const auto anterior = estadoMentalActual;
        alternarEntrePanicoYFuria(azar);
        if (anterior != estadoMentalActual && estadoMentalActual == EstadoMentalDelAgente::FuriaDeContraataque)
            destinoActual = memoriaPropia.ultimaCasillaDondeVioAScooby;
    }
    if (estadoMentalActual == EstadoMentalDelAgente::PreparandoFuria) {
        cuerpo.detenerMovimiento();
        return;
    }
    const double velocidad = estaEnFuria() ? velocidadDePersecucion * factorVelocidadDeFuria
        : panicoActivo ? velocidadDePersecucion : velocidadNormalDePatrulla;
    cuerpo.establecerVelocidadActualEnCasillasPorSegundo(velocidad);
    cuerpo.establecerDestinoActual(destinoActual);
    avanzarHaciaCasillaEsquivandoObstaculos(cuerpo, destinoActual, mapa, segundos);
}

void CerebroVillano::actualizarMemoriaYAprendizaje(const EstimuloPercibido& estimulo)
{
    recordarAvistamiento(estimulo);
    if (estimulo.veAScooby) {
        const bool zonaNueva = memoriaPropia.zonaDelUltimoAvistamiento != estimulo.zonaObservada;
        if (zonaNueva) {
            memoriaPropia.contadorDeAvistamientosEnLaZonaActual = 0;
            memoriaPropia.zonaDelUltimoAvistamiento = estimulo.zonaObservada;
        }
        if (!habiaAvistadoAScooby || zonaNueva)
            memoriaPropia.contadorDeAvistamientosEnLaZonaActual = std::min(avistamientosParaAlerta,
                memoriaPropia.contadorDeAvistamientosEnLaZonaActual + 1);
        memoriaPropia.segundosParaOlvidarLaSospecha = segundosDeMemoriaTerritorial;
    }
    habiaAvistadoAScooby = estimulo.veAScooby;
}
