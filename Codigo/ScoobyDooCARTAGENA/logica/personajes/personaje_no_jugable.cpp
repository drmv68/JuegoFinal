#include "personajes/personaje_no_jugable.h"
#include "inteligencia/cerebro.h"
#include "fisicas/movimiento_circular.h"
#include "mapa/mapa.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <utility>

PersonajeNoJugable::PersonajeNoJugable(TipoRolDelPersonaje rolAsignado, double posicionInicialX, double posicionInicialY)
    : ElementoDelMapaBase(posicionInicialX, posicionInicialY, dimensionDeColision, dimensionDeColision),
      rol(rolAsignado), destinoActual(obtenerCasillaActual())
{
    switch (rol) {
    case TipoRolDelPersonaje::CiudadanoInformativo: servicioDisponible = ServicioDeAmigo::SoloConversacion; break;
    case TipoRolDelPersonaje::AmigoVelma: servicioDisponible = ServicioDeAmigo::RecibirEvidenciasDeVelma; break;
    case TipoRolDelPersonaje::AmigoFred: servicioDisponible = ServicioDeAmigo::CambiarGemaPorProvisiones; break;
    case TipoRolDelPersonaje::AmigoShaggy: servicioDisponible = ServicioDeAmigo::DarIndicioSutil; break;
    case TipoRolDelPersonaje::AmigoDaphne: servicioDisponible = ServicioDeAmigo::OcultarAScooby; break;
    case TipoRolDelPersonaje::SecuazVigilante:
    case TipoRolDelPersonaje::CentinelaAlmacen: break;
    case TipoRolDelPersonaje::VillanoFantasma: establecerPresencia(false); break;
    default: throw std::invalid_argument("Rol de personaje invalido.");
    }
}

void PersonajeNoJugable::establecerPresencia(bool presente)
{
    estaActivo = presente;
    esVisible = presente;
    if (!presente) estaCaminando = false;
}

void PersonajeNoJugable::asignarMovimientoDeRecorrido(std::unique_ptr<MovimientoBase> nuevoMovimiento)
{
    auto* circular = dynamic_cast<MovimientoCircular*>(nuevoMovimiento.get());
    if (rol != TipoRolDelPersonaje::CentinelaAlmacen || !circular)
        throw std::invalid_argument("El recorrido circular corresponde al centinela.");
    movimientoDeRecorrido = std::move(nuevoMovimiento);
    recorridoCircularObservado = circular;
    const auto posicion = movimientoDeRecorrido->avanzarYCalcularPosicion(0.0);
    establecerPosicion(posicion.posicionX, posicion.posicionY);
    destinoActual = obtenerCasillaActual();
}

void PersonajeNoJugable::avanzarUnCuadro(double segundosTranscurridos)
{
    if (!estaActivo) return;
    const double segundos = acotarTiempoDeCuadro(segundosTranscurridos);
    tiempoDeAnimacion += segundos;
    if (!movimientoDeRecorrido) return;
    estaCaminando = false;
    if (!movimientoDeRecorrido->obtenerEstaSimulacionActiva()) return;
    const auto posicion = movimientoDeRecorrido->avanzarYCalcularPosicion(segundos);
    const double diferenciaX = posicion.posicionX - posicionX;
    const double diferenciaY = posicion.posicionY - posicionY;
    estaCaminando = diferenciaX != 0.0 || diferenciaY != 0.0;
    orientarSegunDesplazamiento(diferenciaX, diferenciaY);
    posicionX = posicion.posicionX;
    posicionY = posicion.posicionY;
}

void PersonajeNoJugable::establecerVelocidadActualEnCasillasPorSegundo(double velocidad)
{
    if (!std::isfinite(velocidad) || velocidad < 0.0 || velocidad >= velocidadMaximaSegura)
        throw std::invalid_argument("Velocidad de personaje fuera de rango.");
    velocidadActualEnCasillasPorSegundo = velocidad;
}

void PersonajeNoJugable::moverHacia(double destinoX, double destinoY, const Mapa& mapa, double segundosTranscurridos)
{
    if (!estaActivo || movimientoDeRecorrido) return;
    estaCaminando = false;
    if (!std::isfinite(destinoX) || !std::isfinite(destinoY)) return;
    const double diferenciaX = destinoX - posicionX;
    const double diferenciaY = destinoY - posicionY;
    const double distanciaAlCuadrado = diferenciaX * diferenciaX + diferenciaY * diferenciaY;
    constexpr double toleranciaAlCuadrado = distanciaToleranciaLlegada * distanciaToleranciaLlegada;
    if (distanciaAlCuadrado <= toleranciaAlCuadrado) return;
    const double pasoMaximo = velocidadActualEnCasillasPorSegundo * acotarTiempoDeCuadro(segundosTranscurridos);
    if (pasoMaximo <= 0.0) return;
    const double factor = distanciaAlCuadrado <= pasoMaximo * pasoMaximo
        ? 1.0 : pasoMaximo / std::sqrt(distanciaAlCuadrado);
    const bool puedeEntrarAZonasRestringidas = rol == TipoRolDelPersonaje::SecuazVigilante
        || rol == TipoRolDelPersonaje::CentinelaAlmacen || rol == TipoRolDelPersonaje::VillanoFantasma;
    estaCaminando = moverValidandoPorEjes(diferenciaX * factor, diferenciaY * factor, mapa, puedeEntrarAZonasRestringidas);
}

PersonajeNoJugable::~PersonajeNoJugable() = default;

void PersonajeNoJugable::asignarCerebro(std::unique_ptr<CerebroBase> nuevoCerebro)
{
    cerebro = std::move(nuevoCerebro);
}

void PersonajeNoJugable::pensarYActuar(const Scooby& scooby, Mapa& mapa, BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar, double segundosTranscurridos)
{
    if (!estaActivo) return;
    if (recorridoCircularObservado && recorridoCircularObservado->correspondeVariarPatrulla())
        recorridoCircularObservado->variarUnSoloParametroDePatrulla(azar);
    if (cerebro) cerebro->actualizarCerebroEnCuadro(*this, scooby, mapa, buzon, azar, segundosTranscurridos);
}

void PersonajeNoJugable::activarEstadoDePanico()
{
    if (cerebro) cerebro->activarEstadoDePanico();
}
