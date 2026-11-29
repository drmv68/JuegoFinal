#ifndef ETAPA_DEL_JUEGO_H
#define ETAPA_DEL_JUEGO_H

#include <cstdint>

enum class EtapaDelJuego : uint8_t {
    MenuPrincipal, TutorialNivelUno, ExploracionNivelDos, ClimaxTrampaArmada,
    Pausa, Derrota, Victoria
};

enum class TipoDeEventoVisual : uint8_t {
    ObjetoRecogido, PistaDescubierta, MisionCompletada, ScoobyRalentizado,
    AlertaGlobalActivada, CanonDisparado, CanonImpactoCercano, TrampaArmada,
    CambioDeMomentoDelDia, AcusacionAcertada, AcusacionFallida, ScoobyCapturado,
    VillanoAtrapado
};

#endif
