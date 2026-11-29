#include "inteligencia/cerebro_secuaz.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/scooby.h"
#include "herramientas/azar_con_semilla.h"
#include "mapa/mapa.h"
#include <array>
#include <cmath>
#include <stdexcept>

CerebroSecuaz::CerebroSecuaz(const ParametrosDeDificultad& parametros, bool controlFisico, double desfase)
    : CerebroBase(parametros.rangoDeVisionDeSecuacesEnCasillas, desfase),
      segundosParaConfirmarLaSospecha(parametros.segundosParaConfirmarSospecha),
      movimientoLoControlaLaFisica(controlFisico)
{
    if (!std::isfinite(segundosParaConfirmarLaSospecha) || segundosParaConfirmarLaSospecha < 0.0)
        throw std::invalid_argument("Tiempo de sospecha invalido.");
}

EstimuloPercibido CerebroSecuaz::percibirEntorno(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
    const Mapa& mapa, const BuzonCompartidoDeAvisos& buzon) const
{
    return percibirAmenaza(cuerpo, scooby, mapa, buzon);
}

void CerebroSecuaz::comenzarRastreo(CoordenadaCasilla casilla)
{
    estadoMentalActual = EstadoMentalDelAgente::BuscandoEnUltimaPosicion;
    destinoActual = centroDeRastreo = casilla;
    casillasAdyacentesRevisadas = 0;
    segundosRestantesEnElEstadoActual = segundosDeRastreo;
}

void CerebroSecuaz::volverAPatrullar()
{
    estadoMentalActual = EstadoMentalDelAgente::PatrullandoSector;
    destinoActual = {-1, -1};
    memoriaPropia.recuerdaUltimaPosicionDeScooby = false;
}

void CerebroSecuaz::razonarSiguienteDecision(PersonajeNoJugable& cuerpo, const EstimuloPercibido& estimulo,
    Mapa& mapa, BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar)
{
    if (!estimulo.recibioAvisoDeAlerta) ultimoAvisoInvestigado = {-1, -1};
    if (estimulo.veAScooby) {
        destinoActual = estimulo.casillaDondeLoVio;
        if (panicoActivo || estimulo.detectoEsconditeAprendido || estadoMentalActual == EstadoMentalDelAgente::PersiguiendoObjetivo
            || (estadoMentalActual == EstadoMentalDelAgente::SospechandoConDuda && segundosRestantesEnElEstadoActual <= 0.0)) {
            estadoMentalActual = EstadoMentalDelAgente::PersiguiendoObjetivo;
            buzon.publicarNuevoAviso({cuerpo.obtenerNumeroDeSerie(), destinoActual, segundosDeAviso, false});
        } else if (estadoMentalActual != EstadoMentalDelAgente::SospechandoConDuda) {
            estadoMentalActual = EstadoMentalDelAgente::SospechandoConDuda;
            segundosRestantesEnElEstadoActual = segundosParaConfirmarLaSospecha;
        }
        return;
    }
    if (movimientoLoControlaLaFisica) {
        estadoMentalActual = EstadoMentalDelAgente::PatrullandoSector;
        return;
    }
    if (estadoMentalActual == EstadoMentalDelAgente::PersiguiendoObjetivo || estadoMentalActual == EstadoMentalDelAgente::SospechandoConDuda) {
        if (memoriaPropia.recuerdaUltimaPosicionDeScooby) comenzarRastreo(memoriaPropia.ultimaCasillaDondeVioAScooby);
        else volverAPatrullar();
        return;
    }
    if (estimulo.recibioAvisoDeAlerta && estimulo.casillaDelAvisoRecibido != ultimoAvisoInvestigado) {
        ultimoAvisoInvestigado = estimulo.casillaDelAvisoRecibido;
        comenzarRastreo(ultimoAvisoInvestigado);
        return;
    }
    if (estadoMentalActual == EstadoMentalDelAgente::BuscandoEnUltimaPosicion) {
        if (segundosRestantesEnElEstadoActual <= 0.0) volverAPatrullar();
        else if (llegoACasilla(cuerpo, destinoActual)) {
            constexpr std::array<CoordenadaCasilla, 4> desplazamientos{{{1,0},{-1,0},{0,1},{0,-1}}};
            bool nuevoDestino = false;
            while (casillasAdyacentesRevisadas < cantidadDeCasillasAdyacentesParaRevisar) {
                const auto desplazamiento = desplazamientos[static_cast<std::size_t>(casillasAdyacentesRevisadas++)];
                const CoordenadaCasilla candidata{centroDeRastreo.columna + desplazamiento.columna, centroDeRastreo.fila + desplazamiento.fila};
                if (mapa.esCasillaValida(candidata.columna, candidata.fila)
                    && mapa.esPosicionTransitable(candidata.columna + centroDeCasilla, candidata.fila + centroDeCasilla, true)) {
                    destinoActual = candidata;
                    nuevoDestino = true;
                    break;
                }
            }
            if (!nuevoDestino) volverAPatrullar();
        }
        return;
    }
    if (estadoMentalActual == EstadoMentalDelAgente::PausaDeVigilancia) {
        if (segundosRestantesEnElEstadoActual > 0.0) return;
        volverAPatrullar();
    }
    if (destinoActual.columna >= 0 && llegoACasilla(cuerpo, destinoActual)) {
        estadoMentalActual = EstadoMentalDelAgente::PausaDeVigilancia;
        segundosRestantesEnElEstadoActual = azar.generarDecimalEnRango(segundosMinimosDePausa, segundosMaximosDePausa);
        cuerpo.establecerDireccionMirada(static_cast<DireccionMirada>(azar.generarEnteroEnRango(0, 3)));
        return;
    }
    seleccionarDestinoDePatrulla(cuerpo, azar);
}

void CerebroSecuaz::ejecutarMovimientoOAccion(PersonajeNoJugable& cuerpo, const Scooby&, Mapa& mapa,
    AzarConSemilla&, double segundos)
{
    if (movimientoLoControlaLaFisica) return;
    if (estadoMentalActual == EstadoMentalDelAgente::PausaDeVigilancia || estadoMentalActual == EstadoMentalDelAgente::SospechandoConDuda) {
        cuerpo.detenerMovimiento();
        return;
    }
    const bool persigue = estadoMentalActual == EstadoMentalDelAgente::PersiguiendoObjetivo;
    cuerpo.establecerVelocidadActualEnCasillasPorSegundo(persigue ? velocidadDePersecucion : velocidadNormalDePatrulla);
    cuerpo.establecerDestinoActual(destinoActual);
    avanzarHaciaCasillaEsquivandoObstaculos(cuerpo, destinoActual, mapa, segundos);
}

void CerebroSecuaz::actualizarMemoriaYAprendizaje(const EstimuloPercibido& estimulo)
{
    recordarAvistamiento(estimulo);
}
