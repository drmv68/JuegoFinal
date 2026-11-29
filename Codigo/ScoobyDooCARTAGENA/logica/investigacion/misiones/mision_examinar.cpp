#include "investigacion/misiones/mision_examinar.h"
#include "personajes/scooby.h"
#include "herramientas/calculos_espaciales.h"
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <utility>

MisionExaminar::MisionExaminar(int codigo, int paso, QString titulo, QString pista, CoordenadaCasilla marca,
                               bool soloDeNoche, bool sensorSonoro)
    : MisionBase(codigo, paso, std::move(titulo), std::move(pista)), casillaDeLaMarca(marca),
      soloVisibleDeNocheConLinterna(soloDeNoche), usaSensorDeProximidadSonoro(sensorSonoro)
{}

void MisionExaminar::prepararMision(AzarConSemilla&, const Mapa& mapa)
{
    if (!esCasillaAlcanzable(casillaDeLaMarca, mapa)) throw std::runtime_error("Marca inaccesible.");
    listaDeEfectosAlIniciar.clear();
    EfectoDeMisionEnElMundo efecto;
    efecto.tipo = TipoDeEfectoDeMision::MostrarMarcaEnSuelo;
    efecto.casilla = casillaDeLaMarca;
    efecto.codigoDeLaMision = codigoDeLaMision;
    efecto.objetoPermanente = true;
    efecto.marcaRequiereLinterna = soloVisibleDeNocheConLinterna;
    listaDeEfectosAlIniciar.push_back(std::move(efecto));
}

bool MisionExaminar::evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                               std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (!estaActiva()) return false;
    distanciaAlCuadradoALaMarca = CalculosEspaciales::calcularDistanciaAlCuadrado(situacion.scooby.obtenerPosicionX(),
        situacion.scooby.obtenerPosicionY(), casillaDeLaMarca.columna + centroDeCasilla, casillaDeLaMarca.fila + centroDeCasilla);
    if (usaSensorDeProximidadSonoro) {
        if (std::isfinite(situacion.segundosTranscurridos) && situacion.segundosTranscurridos > 0.0)
            segundosParaElProximoPulso -= situacion.segundosTranscurridos;
        if (segundosParaElProximoPulso <= 0.0) {
            EfectoDeMisionEnElMundo efecto;
            efecto.tipo = TipoDeEfectoDeMision::PulsoSensor;
            efecto.codigoDeLaMision = codigoDeLaMision;
            efectos.push_back(std::move(efecto));
            segundosParaElProximoPulso = std::clamp(std::sqrt(distanciaAlCuadradoALaMarca) * factorDistanciaDelSensor,
                intervaloMinimoDelSensor, intervaloMaximoDelSensor);
        }
    }
    if (!situacion.scooby.obtenerEstaActivo() || !situacion.teclado.interactuarRecienPulsado
        || distanciaAlCuadradoALaMarca > radioDeInteraccionEnCasillas * radioDeInteraccionEnCasillas) return false;
    if (soloVisibleDeNocheConLinterna && (!situacion.esDeNoche || situacion.radioDeLinternaEnCasillas <= 0.0
        || distanciaAlCuadradoALaMarca > situacion.radioDeLinternaEnCasillas * situacion.radioDeLinternaEnCasillas)) return false;
    return true;
}
