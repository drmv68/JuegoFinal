#include "investigacion/misiones/mision.h"
#include "personajes/scooby.h"
#include "mapa/mapa.h"
#include "herramientas/calculos_espaciales.h"
#include <stdexcept>
#include <utility>

MisionBase::MisionBase(int codigo, int paso, QString titulo, QString pista)
    : codigoDeLaMision(codigo), pasoDeUbicacionCorrespondiente(paso),
      tituloParaLaLibreta(std::move(titulo)), textoDeLaPistaParaLaLibreta(std::move(pista))
{
    if (codigo <= 0 || paso < 0 || tituloParaLaLibreta.isEmpty() || textoDeLaPistaParaLaLibreta.isEmpty())
        throw std::invalid_argument("Datos de mision invalidos.");
    listaDeEfectosAlIniciar.reserve(cantidadMaximaDeEfectosPorMision);
    listaDeEfectosAlCompletar.reserve(cantidadMaximaDeEfectosPorMision);
}

bool MisionBase::estaCerca(const Scooby& scooby, double destinoX, double destinoY, double radio)
{
    return scooby.obtenerEstaActivo() && CalculosEspaciales::calcularDistanciaAlCuadrado(
        scooby.obtenerPosicionX(), scooby.obtenerPosicionY(), destinoX, destinoY) <= radio * radio;
}

bool MisionBase::esCasillaAlcanzable(CoordenadaCasilla casilla, const Mapa& mapa)
{
    return mapa.esCasillaValida(casilla.columna, casilla.fila)
        && mapa.esPosicionTransitable(casilla.columna + centroDeCasilla, casilla.fila + centroDeCasilla, true)
        && mapa.obtenerCasilla(casilla.columna, casilla.fila).esAlcanzableDesdeElInicio;
}

bool MisionBase::registrarRecoleccion(const ObjetoDelEscenario&, std::vector<EfectoDeMisionEnElMundo>&)
{
    return false;
}

void MisionBase::activar(std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (estadoActual != EstadoDeLaMision::EnEsperaPorPasoAnterior) return;
    efectos.insert(efectos.end(), listaDeEfectosAlIniciar.begin(), listaDeEfectosAlIniciar.end());
    estadoActual = EstadoDeLaMision::ActivaEnCurso;
}

void MisionBase::finalizarYMarcarComoCompletada(std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (!estaActiva()) return;
    efectos.insert(efectos.end(), listaDeEfectosAlCompletar.begin(), listaDeEfectosAlCompletar.end());
    EfectoDeMisionEnElMundo anotacion;
    anotacion.tipo = TipoDeEfectoDeMision::EscribirEnLibreta;
    anotacion.codigoDeLaMision = codigoDeLaMision;
    anotacion.texto = textoDeLaPistaParaLaLibreta;
    efectos.push_back(std::move(anotacion));
    estadoActual = EstadoDeLaMision::CompletadaConExito;
}

void MisionBase::agregarEfectoAlCompletar(EfectoDeMisionEnElMundo efecto)
{
    if (estadoActual != EstadoDeLaMision::EnEsperaPorPasoAnterior
        || listaDeEfectosAlCompletar.size() >= cantidadMaximaDeEfectosPorMision)
        throw std::logic_error("No se puede agregar otro efecto de mision.");
    efecto.codigoDeLaMision = codigoDeLaMision;
    listaDeEfectosAlCompletar.push_back(std::move(efecto));
}
