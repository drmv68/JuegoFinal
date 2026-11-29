#include "investigacion/misiones/mision_hablar.h"
#include "personajes/scooby.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

MisionHablar::MisionHablar(int codigo, int paso, QString titulo, QString pista, TipoRolDelPersonaje rol, QString claveObjetivo)
    : MisionBase(codigo, paso, std::move(titulo), std::move(pista)),
      rolDelPersonajeObjetivo(rol), claveDelPersonajeObjetivo(std::move(claveObjetivo))
{}

void MisionHablar::configurarAcertijo(QString pregunta, std::array<QString, cantidadDeOpciones> opciones, int correcta)
{
    if (estadoActual != EstadoDeLaMision::EnEsperaPorPasoAnterior || pregunta.isEmpty()
        || correcta < 0 || correcta >= cantidadDeOpciones
        || std::any_of(opciones.begin(), opciones.end(), [](const QString& opcion){ return opcion.isEmpty(); })
        || opciones[0] == opciones[1] || opciones[0] == opciones[2] || opciones[1] == opciones[2])
        throw std::invalid_argument("Acertijo invalido.");
    preguntaDelAcertijo = std::move(pregunta);
    opcionesDeRespuesta = std::move(opciones);
    indiceDeLaRespuestaCorrecta = correcta;
    requiereAcertijoConOpciones = true;
}

void MisionHablar::configurarTestigos(std::vector<QString> claves)
{
    if (estadoActual != EstadoDeLaMision::EnEsperaPorPasoAnterior || claves.size() > cantidadMaximaDeTestigos)
        throw std::invalid_argument("Cantidad de testigos invalida.");
    for (std::size_t indice = 0; indice < claves.size(); ++indice)
        if (claves[indice].isEmpty() || std::find(claves.begin(), claves.begin() + indice, claves[indice]) != claves.begin() + indice)
            throw std::invalid_argument("Testigo invalido o repetido.");
    clavesDePersonajesQueDebenHablarAntes = std::move(claves);
}

void MisionHablar::prepararMision(AzarConSemilla&, const Mapa&)
{}

bool MisionHablar::evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                             std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    if (!estaActiva()) return false;
    if (respuestaAcertada) return true;
    if (acertijoPendiente || !situacion.teclado.interactuarRecienPulsado || situacion.numeroDeSerieDelPersonajeInteractuado < 0)
        return false;
    for (const auto& personaje : situacion.personajes) {
        if (!personaje || !personaje->obtenerEstaActivo()
            || personaje->obtenerNumeroDeSerie() != situacion.numeroDeSerieDelPersonajeInteractuado) continue;
        if (!estaCerca(situacion.scooby, personaje->obtenerPosicionX(), personaje->obtenerPosicionY(), radioDeInteraccionEnCasillas)) return false;
        for (std::size_t indice = 0; indice < clavesDePersonajesQueDebenHablarAntes.size(); ++indice)
            if (personaje->obtenerClaveDeDialogo() == clavesDePersonajesQueDebenHablarAntes[indice])
                testigosConsultados[indice] = true;
        if (personaje->obtenerRol() != rolDelPersonajeObjetivo
            || (!claveDelPersonajeObjetivo.isEmpty() && personaje->obtenerClaveDeDialogo() != claveDelPersonajeObjetivo)) return false;
        for (std::size_t indice = 0; indice < clavesDePersonajesQueDebenHablarAntes.size(); ++indice)
            if (!testigosConsultados[indice]) return false;
        if (!requiereAcertijoConOpciones) return true;
        EfectoDeMisionEnElMundo efecto;
        efecto.tipo = TipoDeEfectoDeMision::SolicitarAcertijo;
        efecto.codigoDeLaMision = codigoDeLaMision;
        efecto.claveDePersonaje = personaje->obtenerClaveDeDialogo();
        efectos.push_back(std::move(efecto));
        acertijoPendiente = true;
        return false;
    }
    return false;
}

bool MisionHablar::responderAcertijo(int indice)
{
    if (!estaActiva() || !acertijoPendiente || indice < 0 || indice >= cantidadDeOpciones
        || indice == indiceDeLaOpcionDescartadaPorGema) return false;
    acertijoPendiente = false;
    respuestaAcertada = indice == indiceDeLaRespuestaCorrecta;
    return respuestaAcertada;
}

int MisionHablar::descartarOpcionPorGema()
{
    if (!estaActiva() || !acertijoPendiente || indiceDeLaOpcionDescartadaPorGema != opcionSinAsignar) return opcionSinAsignar;
    for (int indice = 0; indice < cantidadDeOpciones; ++indice)
        if (indice != indiceDeLaRespuestaCorrecta) {
            indiceDeLaOpcionDescartadaPorGema = indice;
            return indice;
        }
    return opcionSinAsignar;
}
