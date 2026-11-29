#include "personajes/trampa.h"
#include "personajes/scooby.h"
#include "personajes/personaje_no_jugable.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>

Trampa::Trampa(double posicionInicialX, double posicionInicialY)
    : ElementoDelMapaBase(posicionInicialX, posicionInicialY, dimensionDeElemento, dimensionDeElemento)
{
    esVisible = false;
}

void Trampa::avanzarUnCuadro(double)
{
    if (estadoActual == EstadoDeLaTrampa::ArmadaInvisible) esVisible = false;
}

bool Trampa::armarSiScoobyMantieneLaInteraccion(const Scooby& scooby, bool interaccionSostenida, double segundosTranscurridos)
{
    if (!estaActivo || estadoActual != EstadoDeLaTrampa::OcultaSinArmar) return false;
    constexpr double distanciaAlCuadrado = distanciaMaximaParaIniciarArmado * distanciaMaximaParaIniciarArmado;
    if (!interaccionSostenida || !scooby.obtenerEstaActivo()
        || CalculosEspaciales::calcularDistanciaAlCuadrado(posicionX, posicionY,
            scooby.obtenerPosicionX(), scooby.obtenerPosicionY()) > distanciaAlCuadrado) {
        segundosAcumuladosParaArmar = 0.0;
        return false;
    }
    segundosAcumuladosParaArmar = std::min(segundosNecesariosParaArmar,
        segundosAcumuladosParaArmar + acotarTiempoDeCuadro(segundosTranscurridos));
    if (segundosNecesariosParaArmar - segundosAcumuladosParaArmar > CalculosEspaciales::toleranciaDistanciaCero)
        return false;
    segundosAcumuladosParaArmar = segundosNecesariosParaArmar;
    estadoActual = EstadoDeLaTrampa::ArmadaInvisible;
    esVisible = false;
    scoobyYaSalioDeLaZona = false;
    return true;
}

bool Trampa::contienePosicion(double puntoX, double puntoY) const
{
    return std::abs(puntoX - posicionX) <= mitadDelLadoDeLaZonaEnCasillas
        && std::abs(puntoY - posicionY) <= mitadDelLadoDeLaZonaEnCasillas;
}

void Trampa::revisarSiScoobyOElVillanoPisanLaZona(const Scooby& scooby, const PersonajeNoJugable& villano)
{
    if (!estaActivo || estadoActual != EstadoDeLaTrampa::ArmadaInvisible) return;
    if (villano.obtenerRol() == TipoRolDelPersonaje::VillanoFantasma && villano.obtenerEstaActivo()
        && contienePosicion(villano.obtenerPosicionX(), villano.obtenerPosicionY())) {
        villanoCayoEnLaTrampa = true;
    } else if (scooby.obtenerEstaActivo()) {
        if (!contienePosicion(scooby.obtenerPosicionX(), scooby.obtenerPosicionY())) scoobyYaSalioDeLaZona = true;
        else if (scoobyYaSalioDeLaZona) scoobyCayoEnLaTrampa = true;
    }
    if (villanoCayoEnLaTrampa || scoobyCayoEnLaTrampa) {
        estadoActual = EstadoDeLaTrampa::DisparadaConCaptura;
        esVisible = true;
    }
}
