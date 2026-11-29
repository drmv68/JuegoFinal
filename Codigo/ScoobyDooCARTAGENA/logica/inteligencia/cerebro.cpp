#include "inteligencia/cerebro.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/scooby.h"
#include "mapa/mapa.h"
#include "herramientas/azar_con_semilla.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

CerebroBase::CerebroBase(double rangoDeVision, double desfaseInicial)
    : rangoDeVisionEnCasillas(rangoDeVision),
      segundosAcumuladosParaPensar(std::clamp(desfaseInicial, 0.0, intervaloEntrePensamientos))
{
    if (!std::isfinite(rangoDeVision) || rangoDeVision <= 0.0 || !std::isfinite(desfaseInicial))
        throw std::invalid_argument("Parametros de percepcion invalidos.");
}

void CerebroBase::configurarPatrulla(std::vector<CoordenadaCasilla> puntos, bool libre)
{
    memoriaPropia.listaDePuntosDeRutaFija = std::move(puntos);
    memoriaPropia.indiceDelPuntoObjetivoActual = 0;
    memoriaPropia.usaPatrullaLibreAleatoria = libre;
    destinoActual = {-1, -1};
    siguientePaso = {-1, -1};
}

void CerebroBase::actualizarTemporizadores(double segundos)
{
    segundosRestantesEnElEstadoActual = std::max(0.0, segundosRestantesEnElEstadoActual - segundos);
    segundosParaReintentarRuta = std::max(0.0, segundosParaReintentarRuta - segundos);
    memoriaPropia.segundosDeEnfriamientoDelServicio = std::max(0.0, memoriaPropia.segundosDeEnfriamientoDelServicio - segundos);
}

void CerebroBase::registrarServicioPrestado(double segundosDeEnfriamiento)
{
    memoriaPropia.yaEntregoLaPistaPrincipal = true;
    if (std::isfinite(segundosDeEnfriamiento) && segundosDeEnfriamiento > 0.0)
        memoriaPropia.segundosDeEnfriamientoDelServicio = segundosDeEnfriamiento;
}

void CerebroBase::actualizarCerebroEnCuadro(PersonajeNoJugable& cuerpo, const Scooby& scooby, Mapa& mapa,
                                            BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar, double segundosTranscurridos)
{
    if (!cuerpo.obtenerEstaActivo() || !std::isfinite(segundosTranscurridos)) return;
    const double segundos = std::clamp(segundosTranscurridos, 0.0, segundosMaximosPorCuadro);
    if (segundos <= 0.0) return;
    actualizarTemporizadores(segundos);
    segundosAcumuladosParaPensar += segundos;
    const bool correspondePensar = segundosAcumuladosParaPensar + CalculosEspaciales::toleranciaDistanciaCero >= intervaloEntrePensamientos;
    if (correspondePensar) {
        segundosAcumuladosParaPensar = std::max(0.0, segundosAcumuladosParaPensar - intervaloEntrePensamientos);
        ultimoEstimulo = percibirEntorno(cuerpo, scooby, mapa, buzon);
        razonarSiguienteDecision(cuerpo, ultimoEstimulo, mapa, buzon, azar);
        ++cantidadDePensamientos;
    }
    ejecutarMovimientoOAccion(cuerpo, scooby, mapa, azar, segundos);
    if (correspondePensar) actualizarMemoriaYAprendizaje(ultimoEstimulo);
    actualizarIcono(cuerpo);
}

EstimuloPercibido CerebroBase::percibirAmenaza(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
                                              const Mapa& mapa, const BuzonCompartidoDeAvisos& buzon) const
{
    EstimuloPercibido estimulo;
    estimulo.distanciaAlCuadradoHaciaScooby = CalculosEspaciales::calcularDistanciaAlCuadrado(
        cuerpo.obtenerPosicionX(), cuerpo.obtenerPosicionY(), scooby.obtenerPosicionX(), scooby.obtenerPosicionY());
    AvisoDeVigilancia aviso;
    estimulo.recibioAvisoDeAlerta = buzon.buscarAvisoCercanoParaElAgente(cuerpo.obtenerCasillaActual(), aviso, cuerpo.obtenerNumeroDeSerie());
    if (estimulo.recibioAvisoDeAlerta) estimulo.casillaDelAvisoRecibido = aviso.casillaReportada;
    if (!scooby.obtenerEstaActivo() || estimulo.distanciaAlCuadradoHaciaScooby > rangoDeVisionEnCasillas * rangoDeVisionEnCasillas)
        return estimulo;
    const auto casilla = scooby.obtenerCasillaActual();
    if (!mapa.esCasillaValida(casilla.columna, casilla.fila)) return estimulo;
    const auto terreno = mapa.obtenerCasilla(casilla.columna, casilla.fila);
    const bool oculto = !scooby.estaVisibleParaLosEnemigos();
    const bool arbusto = scooby.obtenerEstaOcultoEnArbusto() && terreno.esArbustoParaOcultarse;
    const bool aprendido = arbusto && memoriaPropia.vecesEscondidoEnElMismoArbusto >= repeticionesParaAprenderEscondite
        && memoriaPropia.ultimoArbustoDondeSeEscondio == casilla;
    const bool entradaObservada = arbusto && (ultimoEstimulo.veAScooby || memoriaPropia.estabaObservandoEscondite)
        && estimulo.distanciaAlCuadradoHaciaScooby <= radioDeObservacionDeEscondite * radioDeObservacionDeEscondite;
    if (oculto && !aprendido && !entradaObservada) return estimulo;
    if (!CalculosEspaciales::estaPuntoDentroDelConoDeVision(cuerpo.obtenerPosicionX(), cuerpo.obtenerPosicionY(),
            cuerpo.obtenerDireccionMirada(), scooby.obtenerPosicionX(), scooby.obtenerPosicionY(), aperturaDelConoEnRadianes))
        return estimulo;
    if (!mapa.tieneLineaDeVista(cuerpo.obtenerCasillaActual(), casilla)) return estimulo;
    estimulo.veAScooby = true;
    estimulo.observoEscondite = entradaObservada || aprendido;
    estimulo.detectoEsconditeAprendido = aprendido;
    estimulo.casillaDondeLoVio = casilla;
    estimulo.scoobyEstaEnZonaRestringida = terreno.esZonaRestringida;
    estimulo.zonaObservada = terreno.numeroDeZona;
    return estimulo;
}

void CerebroBase::recordarAvistamiento(const EstimuloPercibido& estimulo)
{
    if (estimulo.veAScooby) {
        memoriaPropia.recuerdaUltimaPosicionDeScooby = true;
        memoriaPropia.ultimaCasillaDondeVioAScooby = estimulo.casillaDondeLoVio;
    }
    if (estimulo.observoEscondite && !memoriaPropia.estabaObservandoEscondite) {
        if (memoriaPropia.ultimoArbustoDondeSeEscondio == estimulo.casillaDondeLoVio) {
            memoriaPropia.vecesEscondidoEnElMismoArbusto = std::min(repeticionesParaAprenderEscondite,
                memoriaPropia.vecesEscondidoEnElMismoArbusto + 1);
        } else {
            memoriaPropia.ultimoArbustoDondeSeEscondio = estimulo.casillaDondeLoVio;
            memoriaPropia.vecesEscondidoEnElMismoArbusto = 1;
        }
    }
    memoriaPropia.estabaObservandoEscondite = estimulo.observoEscondite;
}

bool CerebroBase::llegoACasilla(const PersonajeNoJugable& cuerpo, CoordenadaCasilla destino) const
{
    constexpr double tolerancia = PersonajeNoJugable::distanciaToleranciaLlegada;
    return CalculosEspaciales::calcularDistanciaAlCuadrado(cuerpo.obtenerPosicionX(), cuerpo.obtenerPosicionY(),
        destino.columna + centroDeCasilla, destino.fila + centroDeCasilla) <= tolerancia * tolerancia;
}

bool CerebroBase::seleccionarDestinoDePatrulla(const PersonajeNoJugable& cuerpo, AzarConSemilla& azar)
{
    const auto& puntos = memoriaPropia.listaDePuntosDeRutaFija;
    if (puntos.empty()) return false;
    if (destinoActual.columna >= 0 && !llegoACasilla(cuerpo, destinoActual)) return true;
    if (memoriaPropia.usaPatrullaLibreAleatoria) {
        memoriaPropia.destinoAleatorioActual = puntos[static_cast<std::size_t>(azar.generarEnteroEnRango(0, static_cast<int>(puntos.size()) - 1))];
        destinoActual = memoriaPropia.destinoAleatorioActual;
    } else {
        destinoActual = puntos[memoriaPropia.indiceDelPuntoObjetivoActual];
        memoriaPropia.indiceDelPuntoObjetivoActual = (memoriaPropia.indiceDelPuntoObjetivoActual + 1) % puntos.size();
    }
    return true;
}

void CerebroBase::avanzarHaciaCasillaEsquivandoObstaculos(PersonajeNoJugable& cuerpo, CoordenadaCasilla destino,
                                                         Mapa& mapa, double segundos)
{
    if (!mapa.esCasillaValida(destino.columna, destino.fila) || llegoACasilla(cuerpo, destino)) {
        cuerpo.detenerMovimiento();
        return;
    }
    const auto origen = cuerpo.obtenerCasillaActual();
    if (origen == destino) {
        cuerpo.moverHacia(destino.columna + centroDeCasilla, destino.fila + centroDeCasilla, mapa, segundos);
        return;
    }
    const bool pasoValido = mapa.esCasillaValida(siguientePaso.columna, siguientePaso.fila)
        && mapa.esPosicionTransitable(siguientePaso.columna + centroDeCasilla, siguientePaso.fila + centroDeCasilla, true);
    if (!pasoValido || llegoACasilla(cuerpo, siguientePaso) || destinoDeLaRuta != destino) {
        if (segundosParaReintentarRuta > 0.0 && (!pasoValido || llegoACasilla(cuerpo, siguientePaso))) {
            cuerpo.detenerMovimiento();
            return;
        }
        if (segundosParaReintentarRuta <= 0.0) {
            siguientePaso = mapa.calcularSiguientePasoHacia(origen, destino, true);
            destinoDeLaRuta = destino;
            segundosParaReintentarRuta = intervaloEntrePensamientos;
            ++cantidadDeBusquedas;
            if (siguientePaso == origen) {
                siguientePaso = {-1, -1};
                cuerpo.detenerMovimiento();
                return;
            }
        }
    }
    cuerpo.moverHacia(siguientePaso.columna + centroDeCasilla, siguientePaso.fila + centroDeCasilla, mapa, segundos);
}

void CerebroBase::actualizarIcono(PersonajeNoJugable& cuerpo) const
{
    switch (estadoMentalActual) {
    case EstadoMentalDelAgente::SospechandoConDuda:
    case EstadoMentalDelAgente::BuscandoEnUltimaPosicion:
        cuerpo.establecerIconoSobreLaCabeza(IconoSobreLaCabeza::SignoDeInterrogacion); break;
    case EstadoMentalDelAgente::PersiguiendoObjetivo:
        cuerpo.establecerIconoSobreLaCabeza(IconoSobreLaCabeza::SignoDeExclamacion); break;
    case EstadoMentalDelAgente::PreparandoFuria:
    case EstadoMentalDelAgente::FuriaDeContraataque:
        cuerpo.establecerIconoSobreLaCabeza(IconoSobreLaCabeza::AuraDeFuria); break;
    default: cuerpo.establecerIconoSobreLaCabeza(IconoSobreLaCabeza::Ninguno); break;
    }
}
