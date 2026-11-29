#ifndef AVISOS_ENTRE_AGENTES_H
#define AVISOS_ENTRE_AGENTES_H

#include "herramientas/tipos_espaciales.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

struct AvisoDeVigilancia {
    int numeroDeSerieDelEmisor = 0;
    CoordenadaCasilla casillaReportada;
    double segundosRestantesDeVigencia = 0.0;
    bool esOrdenDirectaDelVillano = false;
};

struct BuzonCompartidoDeAvisos {
    static constexpr std::size_t capacidadDeAvisos = 16;
    static constexpr double rangoDeAvisoLocal = 7.0;
    std::array<AvisoDeVigilancia, capacidadDeAvisos> listaDeAvisosActivos{};
    std::size_t cantidadDeAvisosActivos = 0;
    double segundosDeAlertaGlobalRestantes = 0.0;

    void publicarNuevoAviso(const AvisoDeVigilancia& aviso)
    {
        if (aviso.numeroDeSerieDelEmisor <= 0 || !std::isfinite(aviso.segundosRestantesDeVigencia)
            || aviso.segundosRestantesDeVigencia <= 0.0) return;
        std::size_t indiceMenosUrgente = 0;
        for (std::size_t indice = 0; indice < cantidadDeAvisosActivos; ++indice) {
            auto& actual = listaDeAvisosActivos[indice];
            if (actual.numeroDeSerieDelEmisor == aviso.numeroDeSerieDelEmisor) {
                actual = aviso;
                return;
            }
            const auto& menor = listaDeAvisosActivos[indiceMenosUrgente];
            if ((!actual.esOrdenDirectaDelVillano && menor.esOrdenDirectaDelVillano)
                || (actual.esOrdenDirectaDelVillano == menor.esOrdenDirectaDelVillano
                    && actual.segundosRestantesDeVigencia < menor.segundosRestantesDeVigencia))
                indiceMenosUrgente = indice;
        }
        if (cantidadDeAvisosActivos < capacidadDeAvisos)
            listaDeAvisosActivos[cantidadDeAvisosActivos++] = aviso;
        else if (aviso.esOrdenDirectaDelVillano || !listaDeAvisosActivos[indiceMenosUrgente].esOrdenDirectaDelVillano)
            listaDeAvisosActivos[indiceMenosUrgente] = aviso;
    }

    void descontarTiempoDeVigencia(double segundosTranscurridos)
    {
        if (!std::isfinite(segundosTranscurridos) || segundosTranscurridos <= 0.0) return;
        segundosDeAlertaGlobalRestantes = std::max(0.0, segundosDeAlertaGlobalRestantes - segundosTranscurridos);
        std::size_t indice = 0;
        while (indice < cantidadDeAvisosActivos) {
            auto& aviso = listaDeAvisosActivos[indice];
            aviso.segundosRestantesDeVigencia -= segundosTranscurridos;
            if (aviso.segundosRestantesDeVigencia <= 0.0)
                aviso = listaDeAvisosActivos[--cantidadDeAvisosActivos];
            else ++indice;
        }
    }

    bool buscarAvisoCercanoParaElAgente(CoordenadaCasilla posicionDelAgente, AvisoDeVigilancia& avisoEncontrado,
                                       int numeroDeSeriePropio = 0) const
    {
        bool encontrado = false;
        double menorDistancia = std::numeric_limits<double>::max();
        for (std::size_t indice = 0; indice < cantidadDeAvisosActivos; ++indice) {
            const auto& aviso = listaDeAvisosActivos[indice];
            if (aviso.numeroDeSerieDelEmisor == numeroDeSeriePropio) continue;
            const double diferenciaX = static_cast<double>(aviso.casillaReportada.columna) - posicionDelAgente.columna;
            const double diferenciaY = static_cast<double>(aviso.casillaReportada.fila) - posicionDelAgente.fila;
            const double distancia = diferenciaX * diferenciaX + diferenciaY * diferenciaY;
            if (!aviso.esOrdenDirectaDelVillano && segundosDeAlertaGlobalRestantes <= 0.0
                && distancia > rangoDeAvisoLocal * rangoDeAvisoLocal) continue;
            if (!encontrado || (aviso.esOrdenDirectaDelVillano && !avisoEncontrado.esOrdenDirectaDelVillano)
                || (aviso.esOrdenDirectaDelVillano == avisoEncontrado.esOrdenDirectaDelVillano && distancia < menorDistancia)) {
                avisoEncontrado = aviso;
                menorDistancia = distancia;
                encontrado = true;
            }
        }
        return encontrado;
    }

    void activarAlertaGlobal(double duracionEnSegundos)
    {
        if (std::isfinite(duracionEnSegundos) && duracionEnSegundos > 0.0)
            segundosDeAlertaGlobalRestantes = std::max(segundosDeAlertaGlobalRestantes, duracionEnSegundos);
    }
};

#endif
