#ifndef MEMORIA_DEL_AGENTE_H
#define MEMORIA_DEL_AGENTE_H

#include "herramientas/tipos_espaciales.h"
#include <vector>
#include <cstddef>

struct MemoriaDelAgente {
    std::vector<CoordenadaCasilla> listaDePuntosDeRutaFija;
    std::size_t indiceDelPuntoObjetivoActual = 0;
    bool usaPatrullaLibreAleatoria = false;
    CoordenadaCasilla destinoAleatorioActual{-1, -1};
    bool recuerdaUltimaPosicionDeScooby = false;
    CoordenadaCasilla ultimaCasillaDondeVioAScooby{-1, -1};
    CoordenadaCasilla ultimoArbustoDondeSeEscondio{-1, -1};
    int vecesEscondidoEnElMismoArbusto = 0;
    bool estabaObservandoEscondite = false;
    int contadorDeAvistamientosEnLaZonaActual = 0;
    int zonaDelUltimoAvistamiento = -1;
    double segundosParaOlvidarLaSospecha = 0.0;
    bool yaEntregoLaPistaPrincipal = false;
    double segundosDeEnfriamientoDelServicio = 0.0;
};

#endif
