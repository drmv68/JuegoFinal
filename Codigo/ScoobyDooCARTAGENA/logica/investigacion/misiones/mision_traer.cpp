#include "investigacion/misiones/mision_traer.h"
#include "mapa/mapa.h"
#include "herramientas/azar_con_semilla.h"
#include "personajes/scooby.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

MisionTraer::MisionTraer(int codigo, int paso, QString titulo, QString pista, CategoriaDeObjeto categoria,
                         int cantidad, CoordenadaCasilla entrega, bool generaAlerta, bool usarArbustos)
    : MisionBase(codigo, paso, std::move(titulo), std::move(pista)), categoriaDelObjetoRequerido(categoria),
      cantidadRequerida(cantidad), casillaDeEntrega(entrega), generaAlertaAlRecoger(generaAlerta),
      usarArbustosComoOrigen(usarArbustos)
{
    if (cantidad <= 0 || cantidad > cantidadMaximaDeObjetos || categoria == CategoriaDeObjeto::LamparaOscilante
        || categoria == CategoriaDeObjeto::BalaDeCanon || categoria == CategoriaDeObjeto::MarcaEnSuelo)
        throw std::invalid_argument("Objetos de mision invalidos.");
    numerosDeSerieRecolectados.reserve(static_cast<std::size_t>(cantidadRequerida));
}

void MisionTraer::prepararMision(AzarConSemilla& azar, const Mapa& mapa)
{
    if (!esCasillaAlcanzable(casillaDeEntrega, mapa)) throw std::runtime_error("Entrega inaccesible.");
    std::vector<CoordenadaCasilla> candidatas;
    if (usarArbustosComoOrigen) {
        candidatas.reserve(mapa.obtenerListaDeArbustos().size());
        for (const auto casilla : mapa.obtenerListaDeArbustos())
            if (casilla != casillaDeEntrega && esCasillaAlcanzable(casilla, mapa)) candidatas.push_back(casilla);
    } else {
        candidatas.reserve(static_cast<std::size_t>(mapa.obtenerAnchoEnCasillas()) * mapa.obtenerAltoEnCasillas());
        for (int fila = 0; fila < mapa.obtenerAltoEnCasillas(); ++fila)
            for (int columna = 0; columna < mapa.obtenerAnchoEnCasillas(); ++columna)
                if (CoordenadaCasilla{columna, fila} != casillaDeEntrega && esCasillaAlcanzable({columna,fila}, mapa))
                    candidatas.push_back({columna,fila});
    }
    if (candidatas.size() < static_cast<std::size_t>(cantidadRequerida))
        throw std::runtime_error("No hay suficientes casillas para la mision de entrega.");
    azar.barajarListaDeCasillas(candidatas);
    listaDeEfectosAlIniciar.clear();
    for (int indice = 0; indice < cantidadRequerida; ++indice) {
        EfectoDeMisionEnElMundo efecto;
        efecto.tipo = TipoDeEfectoDeMision::CrearObjetoEnElMapa;
        efecto.casilla = candidatas[static_cast<std::size_t>(indice)];
        efecto.categoria = categoriaDelObjetoRequerido;
        efecto.codigoDeLaMision = codigoDeLaMision;
        efecto.objetoPermanente = true;
        listaDeEfectosAlIniciar.push_back(std::move(efecto));
    }
}

bool MisionTraer::registrarRecoleccion(const ObjetoDelEscenario& objeto, std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (!estaActiva() || cantidadRecolectadaHastaAhora >= cantidadRequerida || !objeto.obtenerFueRecolectado()
        || objeto.obtenerCodigoDeLaMisionAsociada() != codigoDeLaMision || objeto.obtenerCategoria() != categoriaDelObjetoRequerido) return false;
    const int serie = objeto.obtenerNumeroDeSerie();
    if (std::find(numerosDeSerieRecolectados.begin(), numerosDeSerieRecolectados.end(), serie) != numerosDeSerieRecolectados.end()) return false;
    numerosDeSerieRecolectados.push_back(serie);
    ++cantidadRecolectadaHastaAhora;
    if (generaAlertaAlRecoger) {
        EfectoDeMisionEnElMundo efecto;
        efecto.tipo = TipoDeEfectoDeMision::AlertarZona;
        efecto.casilla = objeto.obtenerCasillaActual();
        efecto.codigoDeLaMision = codigoDeLaMision;
        efectos.push_back(std::move(efecto));
    }
    return true;
}

bool MisionTraer::evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                            std::vector<EfectoDeMisionEnElMundo>&)
{
    return estaActiva() && cantidadRecolectadaHastaAhora == cantidadRequerida && situacion.teclado.interactuarRecienPulsado
        && estaCerca(situacion.scooby, casillaDeEntrega.columna + centroDeCasilla,
                    casillaDeEntrega.fila + centroDeCasilla, radioDeInteraccionEnCasillas);
}
