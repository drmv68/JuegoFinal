#ifndef ACUSACION_H
#define ACUSACION_H

#include "juego/etapa_del_juego.h"

class Caso;
class RecursosDeLaPartida;
class RelojDiaNoche;
struct BuzonCompartidoDeAvisos;

enum class ResultadoDeAcusacion : uint8_t {
    AciertoVillanoExpuesto, ErrorInocenteTachado, ErrorSinOportunidadesDerrota, AcusacionNoPermitida
};

class Acusacion final {
public:
    static constexpr double segundosDeBono = 30.0;
    static constexpr int gemasDeBono = 1;
    static constexpr double proporcionDePenalizacion = 0.20;
    static constexpr double segundosMinimosDePenalizacion = 20.0;
    static constexpr double segundosDeAlerta = 15.0;

    bool puedeFormularAcusacionAhora(EtapaDelJuego etapa, const RecursosDeLaPartida& recursos) const;
    ResultadoDeAcusacion procesarAcusacionContraSospechoso(int indice, EtapaDelJuego etapa, Caso& caso,
        RecursosDeLaPartida& recursos, RelojDiaNoche& reloj, BuzonCompartidoDeAvisos& buzon);
};

#endif
