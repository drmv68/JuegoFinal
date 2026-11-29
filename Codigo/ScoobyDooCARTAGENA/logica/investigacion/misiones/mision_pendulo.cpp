#include "investigacion/misiones/mision_pendulo.h"
#include "mapa/mapa.h"
#include "personajes/scooby.h"
#include "herramientas/calculos_espaciales.h"
#include <stdexcept>
#include <utility>

MisionPendulo::MisionPendulo(int codigo, int paso, QString titulo, QString pista, CoordenadaCasilla anclaje, CoordenadaCasilla marca)
    : MisionBase(codigo, paso, std::move(titulo), std::move(pista)), casillaDelAnclaje(anclaje), casillaDeLaMarca(marca)
{}

void MisionPendulo::prepararMision(AzarConSemilla&, const Mapa& mapa)
{
    if (!mapa.esCasillaValida(casillaDelAnclaje.columna, casillaDelAnclaje.fila) || !esCasillaAlcanzable(casillaDeLaMarca, mapa))
        throw std::runtime_error("Datos espaciales del pendulo invalidos.");
}

bool MisionPendulo::evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                              std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (!estaActiva() || !situacion.teclado.interactuarRecienPulsado
        || !estaCerca(situacion.scooby, casillaDelAnclaje.columna + centroDeCasilla,
                     casillaDelAnclaje.fila + centroDeCasilla, radioDeInteraccionEnCasillas)) return false;
    for (const auto& objeto : situacion.objetos) {
        if (!objeto || objeto->obtenerCategoria() != CategoriaDeObjeto::LamparaOscilante
            || CalculosEspaciales::convertirPosicionACasilla(objeto->obtenerAnclajeX(), objeto->obtenerAnclajeY()) != casillaDelAnclaje
            || !objeto->estaLamparaEnAnguloMaximo()) continue;
        EfectoDeMisionEnElMundo efecto;
        efecto.tipo = TipoDeEfectoDeMision::MostrarMarcaEnSuelo;
        efecto.casilla = casillaDeLaMarca;
        efecto.codigoDeLaMision = codigoDeLaMision;
        efectos.push_back(std::move(efecto));
        return true;
    }
    return false;
}
