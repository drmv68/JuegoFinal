#include "personajes/scooby.h"
#include "mapa/mapa.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Scooby::Scooby(double posicionInicialX, double posicionInicialY, double duracionDeRalentizacion)
    : ElementoDelMapaBase(posicionInicialX, posicionInicialY, dimensionDeColision, dimensionDeColision),
      duracionDeRalentizacionPorToque(duracionDeRalentizacion)
{
    if (!std::isfinite(duracionDeRalentizacion) || duracionDeRalentizacion < 0.0)
        throw std::invalid_argument("Duracion de ralentizacion invalida.");
    evidenciasEnLaMano.reserve(cantidadMaximaDeEvidencias);
}

void Scooby::avanzarUnCuadro(double segundosTranscurridos)
{
    if (!estaActivo) return;
    const double segundos = acotarTiempoDeCuadro(segundosTranscurridos);
    actualizarTemporizadoresDeEstado(segundos);
    tiempoDeAnimacion += segundos;
}

void Scooby::actualizarTemporizadoresDeEstado(double segundosTranscurridos)
{
    const double segundos = acotarTiempoDeCuadro(segundosTranscurridos);
    segundosDeSprintInfinitoRestantes = std::max(0.0, segundosDeSprintInfinitoRestantes - segundos);
    segundosDeRalentizacionRestantes = std::max(0.0, segundosDeRalentizacionRestantes - segundos);
    segundosDeInmunidadRestantes = std::max(0.0, segundosDeInmunidadRestantes - segundos);
    segundosDeEsconditeDeDaphneRestantes = std::max(0.0, segundosDeEsconditeDeDaphneRestantes - segundos);
    if (contadorDeToquesDeSecuaz > 0) {
        segundosDesdeElUltimoToque += segundos;
        if (segundosDesdeElUltimoToque >= segundosParaOlvidarToques) contadorDeToquesDeSecuaz = 0;
    }
    if (dentroDeArbusto && !camuflajeInterrumpido) {
        segundosEscondidoEnElArbustoActual += segundos;
        if (segundosEscondidoEnElArbustoActual >= segundosMaximosDeCamuflajeEnArbusto) revelarPorVigilanciaCercana();
    }
}

void Scooby::moverSegunTeclado(const EstadoDeTeclado& teclado, double segundosTranscurridos, const Mapa& mapa)
{
    if (!estaActivo) return;
    const double segundos = acotarTiempoDeCuadro(segundosTranscurridos);
    double desplazamientoX = static_cast<int>(teclado.derecha) - static_cast<int>(teclado.izquierda);
    double desplazamientoY = static_cast<int>(teclado.abajo) - static_cast<int>(teclado.arriba);
    const bool hayEntrada = desplazamientoX != 0.0 || desplazamientoY != 0.0;
    if (desplazamientoX != 0.0 && desplazamientoY != 0.0) {
        desplazamientoX *= factorNormalizacionDiagonal;
        desplazamientoY *= factorNormalizacionDiagonal;
    }
    if (alientoActual >= alientoMinimoParaReiniciarSprint) sprintAgotado = false;
    const bool frutaActiva = segundosDeSprintInfinitoRestantes > 0.0;
    estaEnSprint = hayEntrada && teclado.correrActivo && (frutaActiva || (!sprintAgotado && alientoActual > 0.0))
        && segundosDeDeslizamientoRestantes <= 0.0;
    double velocidad = velocidadDeScoobyEnCasillasPorSegundo;
    if (estaEnSprint) velocidad *= multiplicadorDeSprint;
    if (segundosDeRalentizacionRestantes > 0.0) velocidad *= factorDeRalentizacion;
    if (segundosDeDeslizamientoRestantes > 0.0) {
        const double duracion = std::min(segundos, segundosDeDeslizamientoRestantes);
        estaCaminando = moverValidandoPorEjes(velocidadDeDeslizamientoX * duracion, velocidadDeDeslizamientoY * duracion, mapa, true);
        segundosDeDeslizamientoRestantes = std::max(0.0, segundosDeDeslizamientoRestantes - duracion);
    } else {
        estaCaminando = moverValidandoPorEjes(desplazamientoX * velocidad * segundos, desplazamientoY * velocidad * segundos, mapa, true);
    }
    if (estaEnSprint && estaCaminando && !frutaActiva) {
        alientoActual = std::max(0.0, alientoActual - segundos);
        if (alientoActual <= 0.0) {
            sprintAgotado = true;
            estaEnSprint = false;
        }
    } else if (!estaEnSprint) {
        alientoActual = std::min(alientoMaximoEnSegundos, alientoActual + tasaRecuperacionAlientoPorSegundo * segundos);
    }
    if (!estaCaminando) estaEnSprint = false;
    const CoordenadaCasilla casilla = obtenerCasillaActual();
    const bool enArbusto = mapa.esCasillaValida(casilla.columna, casilla.fila)
        && mapa.obtenerCasilla(casilla.columna, casilla.fila).esArbustoParaOcultarse == Mapa::banderaEncendida;
    if (enArbusto && (!dentroDeArbusto || casilla != casillaDeArbustoActual)) {
        segundosEscondidoEnElArbustoActual = 0.0;
        camuflajeInterrumpido = false;
        casillaDeArbustoActual = casilla;
    } else if (!enArbusto) {
        segundosEscondidoEnElArbustoActual = 0.0;
        camuflajeInterrumpido = false;
    }
    dentroDeArbusto = enArbusto;
    estaOcultoEnArbusto = dentroDeArbusto && !camuflajeInterrumpido;
}

ConsecuenciaDelToque Scooby::recibirToqueDeSecuaz(bool partidaEnPanico)
{
    if (partidaEnPanico) return ConsecuenciaDelToque::Captura;
    if (segundosDeInmunidadRestantes > 0.0) return ConsecuenciaDelToque::IgnoradoPorInmunidad;
    ++contadorDeToquesDeSecuaz;
    segundosDesdeElUltimoToque = 0.0;
    segundosDeInmunidadRestantes = segundosDeInmunidadTrasToque;
    revelarPorVigilanciaCercana();
    ralentizarPorToque(duracionDeRalentizacionPorToque);
    if (contadorDeToquesDeSecuaz >= toquesParaCaptura) return ConsecuenciaDelToque::Captura;
    if (contadorDeToquesDeSecuaz == toquesParaAlerta) return ConsecuenciaDelToque::ActivarAlertaGlobal;
    return ConsecuenciaDelToque::SoloRalentizado;
}

void Scooby::aplicarEmpujeDeFantasma(double origenX, double origenY)
{
    if (segundosDeDeslizamientoRestantes > 0.0) return;
    double diferenciaX = posicionX - origenX;
    double diferenciaY = posicionY - origenY;
    double distancia = std::hypot(diferenciaX, diferenciaY);
    if (!std::isfinite(distancia)) return;
    if (distancia <= CalculosEspaciales::toleranciaDistanciaCero) {
        diferenciaX = direccionMirada == DireccionMirada::Este ? -1.0 : direccionMirada == DireccionMirada::Oeste ? 1.0 : 0.0;
        diferenciaY = direccionMirada == DireccionMirada::Sur ? -1.0 : direccionMirada == DireccionMirada::Norte ? 1.0 : 0.0;
        distancia = 1.0;
    }
    velocidadDeDeslizamientoX = diferenciaX * velocidadDeEmpuje / distancia;
    velocidadDeDeslizamientoY = diferenciaY * velocidadDeEmpuje / distancia;
    segundosDeDeslizamientoRestantes = segundosDeEmpuje;
}

void Scooby::activarEsconditeDeDaphne(double segundos)
{
    if (std::isfinite(segundos) && segundos > 0.0)
        segundosDeEsconditeDeDaphneRestantes = std::max(segundosDeEsconditeDeDaphneRestantes, segundos);
}

void Scooby::activarSprintInfinitoPorFruta()
{
    segundosDeSprintInfinitoRestantes = segundosDeSprintInfinito;
}

void Scooby::ralentizarPorToque(double duracionSegundos)
{
    if (std::isfinite(duracionSegundos) && duracionSegundos > 0.0)
        segundosDeRalentizacionRestantes = std::max(segundosDeRalentizacionRestantes, duracionSegundos);
}

void Scooby::revelarPorVigilanciaCercana()
{
    camuflajeInterrumpido = dentroDeArbusto;
    estaOcultoEnArbusto = false;
}

bool Scooby::estaVisibleParaLosEnemigos() const
{
    return obtenerEsVisible() && !estaOcultoEnArbusto && segundosDeEsconditeDeDaphneRestantes <= 0.0;
}

double Scooby::obtenerOpacidadVisual() const
{
    return estaVisibleParaLosEnemigos() ? 1.0 : opacidadOculto;
}

bool Scooby::cargarProvision()
{
    if (provisionesCargadas >= cantidadMaximaDeProvisionesCargadas) return false;
    ++provisionesCargadas;
    return true;
}

int Scooby::descargarProvisionesCompletas()
{
    const int cantidad = provisionesCargadas;
    provisionesCargadas = 0;
    return cantidad;
}

void Scooby::agregarEvidencia(int codigoEvidencia)
{
    if (codigoEvidencia >= 0 && evidenciasEnLaMano.size() < cantidadMaximaDeEvidencias
        && std::find(evidenciasEnLaMano.begin(), evidenciasEnLaMano.end(), codigoEvidencia) == evidenciasEnLaMano.end())
        evidenciasEnLaMano.push_back(codigoEvidencia);
}
