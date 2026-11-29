#ifndef MISION_HABLAR_H
#define MISION_HABLAR_H

#include "investigacion/misiones/mision.h"
#include <array>

class MisionHablar final : public MisionBase {
public:
    static constexpr int cantidadDeOpciones = 3;
    static constexpr int opcionSinAsignar = -1;
    static constexpr int cantidadMaximaDeTestigos = 2;
    MisionHablar(int codigo, int paso, QString titulo, QString pista, TipoRolDelPersonaje rol, QString claveObjetivo);
    void configurarAcertijo(QString pregunta, std::array<QString, cantidadDeOpciones> opciones, int correcta);
    void configurarTestigos(std::vector<QString> claves);
    void prepararMision(AzarConSemilla& azar, const Mapa& mapa) override;
    bool evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                    std::vector<EfectoDeMisionEnElMundo>& efectos) override;
    bool responderAcertijo(int indice);
    int descartarOpcionPorGema();
    const QString& obtenerClaveDelSiguienteInterlocutor() const
    {
        for (std::size_t indice=0;indice<clavesDePersonajesQueDebenHablarAntes.size();++indice)
            if (!testigosConsultados[indice]) return clavesDePersonajesQueDebenHablarAntes[indice];
        return claveDelPersonajeObjetivo;
    }
    bool esperaRespuesta() const { return acertijoPendiente; }
    const QString& obtenerPreguntaDelAcertijo() const { return preguntaDelAcertijo; }
    const std::array<QString, cantidadDeOpciones>& obtenerOpcionesDeRespuesta() const { return opcionesDeRespuesta; }
    int obtenerIndiceDeLaOpcionDescartadaPorGema() const { return indiceDeLaOpcionDescartadaPorGema; }

private:
    TipoRolDelPersonaje rolDelPersonajeObjetivo;
    QString claveDelPersonajeObjetivo;
    bool requiereAcertijoConOpciones = false;
    bool acertijoPendiente = false;
    bool respuestaAcertada = false;
    QString preguntaDelAcertijo;
    std::array<QString, cantidadDeOpciones> opcionesDeRespuesta{};
    int indiceDeLaRespuestaCorrecta = opcionSinAsignar;
    int indiceDeLaOpcionDescartadaPorGema = opcionSinAsignar;
    std::vector<QString> clavesDePersonajesQueDebenHablarAntes;
    std::array<bool, cantidadMaximaDeTestigos> testigosConsultados{};
};

#endif
