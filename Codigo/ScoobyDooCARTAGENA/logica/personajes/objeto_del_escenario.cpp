#include "personajes/objeto_del_escenario.h"
#include "personajes/scooby.h"
#include "fisicas/pendulo_amortiguado.h"
#include "fisicas/tiro_parabolico.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

ObjetoDelEscenario::ObjetoDelEscenario(CategoriaDeObjeto categoriaObjeto, double posicionInicialX, double posicionInicialY)
    : ElementoDelMapaBase(posicionInicialX, posicionInicialY, dimensionDeColision, dimensionDeColision),
      categoria(categoriaObjeto), anclajeX(posicionInicialX), anclajeY(posicionInicialY)
{
    switch (categoria) {
    case CategoriaDeObjeto::ProvisionDeSuministro: segundosDeVidaRestante = segundosDeVidaDeLaProvision; break;
    case CategoriaDeObjeto::FrutaSprintInfinito: segundosDeVidaRestante = segundosDeVidaDeLaFruta; break;
    case CategoriaDeObjeto::RelojTiempoExtra: segundosDeVidaRestante = segundosDeVidaDelRelojExtra; break;
    case CategoriaDeObjeto::MarcaEnSuelo: esVisible = false; break;
    case CategoriaDeObjeto::PistaDeLugar:
    case CategoriaDeObjeto::EvidenciaDeSospechoso:
    case CategoriaDeObjeto::GemaDeIntercambio:
    case CategoriaDeObjeto::LamparaOscilante:
    case CategoriaDeObjeto::BalaDeCanon: break;
    default: throw std::invalid_argument("Categoria de objeto invalida.");
    }
}

void ObjetoDelEscenario::asignarMovimientoMatematico(std::unique_ptr<MovimientoBase> nuevoMovimiento)
{
    const auto* nuevoPendulo = dynamic_cast<const PenduloAmortiguado*>(nuevoMovimiento.get());
    const auto* nuevoProyectil = dynamic_cast<const TiroParabolico*>(nuevoMovimiento.get());
    if (!nuevoMovimiento || !((categoria == CategoriaDeObjeto::LamparaOscilante && nuevoPendulo)
        || (categoria == CategoriaDeObjeto::BalaDeCanon && nuevoProyectil)))
        throw std::invalid_argument("Modelo fisico incompatible con el objeto.");
    movimientoMatematico = std::move(nuevoMovimiento);
    penduloObservado = nuevoPendulo;
    proyectilObservado = nuevoProyectil;
    const auto posicion = movimientoMatematico->avanzarYCalcularPosicion(0.0);
    establecerPosicion(posicion.posicionX, posicion.posicionY);
    alturaZ = posicion.alturaZ;
}

void ObjetoDelEscenario::establecerSegundosDeVidaRestante(double segundos)
{
    if (!std::isfinite(segundos) || (segundos < 0.0 && segundos != segundosDeVidaPermanente))
        throw std::invalid_argument("Tiempo de vida de objeto invalido.");
    segundosDeVidaRestante = segundos;
    if (segundos == 0.0) establecerActivo(false);
}

void ObjetoDelEscenario::avanzarUnCuadro(double segundosTranscurridos)
{
    if (!estaActivo) return;
    const double segundos = acotarTiempoDeCuadro(segundosTranscurridos);
    if (segundosDeVidaRestante != segundosDeVidaPermanente) {
        segundosDeVidaRestante = std::max(0.0, segundosDeVidaRestante - segundos);
        if (segundosDeVidaRestante <= CalculosEspaciales::toleranciaDistanciaCero) {
            segundosDeVidaRestante = 0.0;
            estaActivo = false;
            return;
        }
    }
    if (!movimientoMatematico || !movimientoMatematico->obtenerEstaSimulacionActiva()) return;
    const auto posicion = movimientoMatematico->avanzarYCalcularPosicion(segundos);
    posicionX = posicion.posicionX;
    posicionY = posicion.posicionY;
    alturaZ = posicion.alturaZ;
}

bool ObjetoDelEscenario::esRecolectablePorScooby() const
{
    return estaActivo && esVisible && !fueRecolectado
        && categoria != CategoriaDeObjeto::MarcaEnSuelo
        && categoria != CategoriaDeObjeto::LamparaOscilante
        && categoria != CategoriaDeObjeto::BalaDeCanon;
}

bool ObjetoDelEscenario::marcarComoRecolectado()
{
    if (!esRecolectablePorScooby()) return false;
    fueRecolectado = true;
    estaActivo = false;
    esVisible = false;
    return true;
}

void ObjetoDelEscenario::revelarSiScoobyEstaCerca(const Scooby& scooby, bool esDeNoche, double radioDeLinterna)
{
    if (!estaActivo || categoria != CategoriaDeObjeto::MarcaEnSuelo) return;
    if (marcaRequiereLinterna && (!esDeNoche || radioDeLinterna <= 0.0)) {
        esVisible = false;
        return;
    }
    if (esVisible && !marcaRequiereLinterna) return;
    const double radio = marcaRequiereLinterna ? std::min(radioDeLinterna, distanciaParaRevelarMarcaEnCasillas)
        : distanciaParaRevelarMarcaEnCasillas;
    esVisible = CalculosEspaciales::calcularDistanciaAlCuadrado(posicionX, posicionY,
        scooby.obtenerPosicionX(), scooby.obtenerPosicionY()) <= radio * radio;
}

CoordenadaFisicaTresEjes ObjetoDelEscenario::obtenerPuntoDeImpactoPrevisto() const
{
    return proyectilObservado ? proyectilObservado->obtenerCoordenadaDeImpactoFinal()
        : CoordenadaFisicaTresEjes{posicionX, posicionY, 0.0};
}

double ObjetoDelEscenario::obtenerProgresoDeVueloNormalizado() const
{
    return proyectilObservado ? proyectilObservado->obtenerProgresoDeVueloNormalizado() : 0.0;
}

bool ObjetoDelEscenario::estaLamparaEnAnguloMaximo() const
{
    return estaActivo && penduloObservado && penduloObservado->estaEnMomentoClave();
}

double ObjetoDelEscenario::obtenerAnguloDeLampara() const
{
    return penduloObservado ? penduloObservado->obtenerAnguloActualEnRadianes() : 0.0;
}

bool ObjetoDelEscenario::obtuvoImpactoDeCanon() const
{
    return proyectilObservado && proyectilObservado->obtenerYaImpactoContraElSuelo();
}
