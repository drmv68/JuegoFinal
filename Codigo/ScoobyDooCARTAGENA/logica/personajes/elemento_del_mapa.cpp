#include "personajes/elemento_del_mapa.h"
#include "herramientas/calculos_espaciales.h"
#include "mapa/mapa.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

int ElementoDelMapaBase::ultimoNumeroDeSerieAsignado = 0;

int ElementoDelMapaBase::asignarNumeroDeSerie()
{
    if (ultimoNumeroDeSerieAsignado == std::numeric_limits<int>::max())
        throw std::overflow_error("Se agotaron los numeros de serie.");
    return ++ultimoNumeroDeSerieAsignado;
}

ElementoDelMapaBase::ElementoDelMapaBase(double posicionInicialX, double posicionInicialY, double anchoInicial, double altoInicial)
    : posicionX(posicionInicialX), posicionY(posicionInicialY),
      anchoDeColision(anchoInicial), altoDeColision(altoInicial), numeroDeSerie(asignarNumeroDeSerie())
{
    if (!std::isfinite(posicionX) || !std::isfinite(posicionY)
        || !std::isfinite(anchoDeColision) || !std::isfinite(altoDeColision)
        || anchoDeColision <= 0.0 || altoDeColision <= 0.0
        || anchoDeColision > 1.0 || altoDeColision > 1.0)
        throw std::invalid_argument("Geometria del elemento invalida.");
}

void ElementoDelMapaBase::establecerPosicion(double nuevaPosicionX, double nuevaPosicionY)
{
    if (!std::isfinite(nuevaPosicionX) || !std::isfinite(nuevaPosicionY))
        throw std::invalid_argument("Posicion del elemento invalida.");
    posicionX = nuevaPosicionX;
    posicionY = nuevaPosicionY;
}

CoordenadaCasilla ElementoDelMapaBase::obtenerCasillaActual() const
{
    return CalculosEspaciales::convertirPosicionACasilla(posicionX, posicionY);
}

bool ElementoDelMapaBase::colisionaCon(const ElementoDelMapaBase& otroElemento) const
{
    return estaActivo && otroElemento.estaActivo && this != &otroElemento
        && std::abs(posicionX - otroElemento.posicionX) < (anchoDeColision + otroElemento.anchoDeColision) * mitadDeDimension
        && std::abs(posicionY - otroElemento.posicionY) < (altoDeColision + otroElemento.altoDeColision) * mitadDeDimension;
}

double ElementoDelMapaBase::acotarTiempoDeCuadro(double segundosTranscurridos)
{
    return std::isfinite(segundosTranscurridos) ? std::clamp(segundosTranscurridos, 0.0, segundosMaximosPorCuadro) : 0.0;
}

void ElementoDelMapaBase::orientarSegunDesplazamiento(double desplazamientoX, double desplazamientoY)
{
    if (desplazamientoX == 0.0 && desplazamientoY == 0.0) return;
    if (std::abs(desplazamientoX) >= std::abs(desplazamientoY))
        direccionMirada = desplazamientoX >= 0.0 ? DireccionMirada::Este : DireccionMirada::Oeste;
    else
        direccionMirada = desplazamientoY >= 0.0 ? DireccionMirada::Sur : DireccionMirada::Norte;
}

bool ElementoDelMapaBase::cabeEnPosicion(double destinoX, double destinoY, const Mapa& mapa, bool puedeEntrarAZonasRestringidas) const
{
    const double mitadAncho = anchoDeColision * mitadDeDimension;
    const double mitadAlto = altoDeColision * mitadDeDimension;
    const double izquierda = destinoX - mitadAncho;
    const double derecha = destinoX + mitadAncho;
    const double arriba = destinoY - mitadAlto;
    const double abajo = destinoY + mitadAlto;
    if (!std::isfinite(destinoX) || !std::isfinite(destinoY) || izquierda < 0.0 || arriba < 0.0
        || derecha >= mapa.obtenerAnchoEnCasillas() || abajo >= mapa.obtenerAltoEnCasillas()) return false;
    return mapa.esPosicionTransitable(izquierda, arriba, puedeEntrarAZonasRestringidas)
        && mapa.esPosicionTransitable(derecha, arriba, puedeEntrarAZonasRestringidas)
        && mapa.esPosicionTransitable(izquierda, abajo, puedeEntrarAZonasRestringidas)
        && mapa.esPosicionTransitable(derecha, abajo, puedeEntrarAZonasRestringidas);
}

bool ElementoDelMapaBase::moverValidandoPorEjes(double desplazamientoX, double desplazamientoY, const Mapa& mapa, bool puedeEntrarAZonasRestringidas)
{
    const double origenX = posicionX;
    const double origenY = posicionY;
    if (desplazamientoX != 0.0 && cabeEnPosicion(posicionX + desplazamientoX, posicionY, mapa, puedeEntrarAZonasRestringidas))
        posicionX += desplazamientoX;
    if (desplazamientoY != 0.0 && cabeEnPosicion(posicionX, posicionY + desplazamientoY, mapa, puedeEntrarAZonasRestringidas))
        posicionY += desplazamientoY;
    orientarSegunDesplazamiento(posicionX - origenX, posicionY - origenY);
    return posicionX != origenX || posicionY != origenY;
}
