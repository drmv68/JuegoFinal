#include "investigacion/acusacion.h"
#include "investigacion/caso.h"
#include "juego/recursos_de_la_partida.h"
#include "juego/reloj_dia_noche.h"
#include "inteligencia/avisos_entre_agentes.h"
#include <algorithm>

bool Acusacion::puedeFormularAcusacionAhora(EtapaDelJuego etapa, const RecursosDeLaPartida& recursos) const
{
    return etapa == EtapaDelJuego::ExploracionNivelDos && recursos.obtenerOportunidadesDeAcusacionRestantes() > 0;
}

ResultadoDeAcusacion Acusacion::procesarAcusacionContraSospechoso(int indice, EtapaDelJuego etapa, Caso& caso,
    RecursosDeLaPartida& recursos, RelojDiaNoche& reloj, BuzonCompartidoDeAvisos& buzon)
{
    if (!puedeFormularAcusacionAhora(etapa,recursos) || caso.esCasoDeTutorial() || caso.estaCulpableExpuesto()
        || caso.obtenerIndiceDelCulpable() < 0 || caso.estaSospechosoDescartado(indice))
        return ResultadoDeAcusacion::AcusacionNoPermitida;
    if (indice == caso.obtenerIndiceDelCulpable()) {
        if (!caso.marcarCulpableExpuesto(indice)) return ResultadoDeAcusacion::AcusacionNoPermitida;
        reloj.aplicarBonoDeTiempo(segundosDeBono);
        recursos.agregarGemas(gemasDeBono);
        return ResultadoDeAcusacion::AciertoVillanoExpuesto;
    }
    if (!caso.descartarSospechoso(indice)) return ResultadoDeAcusacion::AcusacionNoPermitida;
    recursos.descontarOportunidadDeAcusacion();
    reloj.aplicarDescuentoDeTiempo(std::max(segundosMinimosDePenalizacion,reloj.obtenerSegundosRestantes()*proporcionDePenalizacion));
    buzon.activarAlertaGlobal(segundosDeAlerta);
    return recursos.obtenerOportunidadesDeAcusacionRestantes() == 0
        ? ResultadoDeAcusacion::ErrorSinOportunidadesDerrota : ResultadoDeAcusacion::ErrorInocenteTachado;
}
