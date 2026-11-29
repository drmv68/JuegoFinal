#include "inteligencia/cerebro_ciudadano_y_amigo.h"
#include "inteligencia/cerebro_secuaz.h"
#include "inteligencia/cerebro_villano.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/scooby.h"
#include "herramientas/azar_con_semilla.h"
#include "mapa/mapa.h"
#include <memory>
#include <iostream>
#include <stdexcept>

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

int main()
{
    try {
        Mapa mapa;
        mapa.inicializarDimensiones(20, 20);
        for (int fila = 1; fila < 19; ++fila)
            for (int columna = 1; columna < 19; ++columna)
                mapa.modificarCasilla(columna, fila).esTransitable = 1;
        AzarConSemilla azar(12345);
        BuzonCompartidoDeAvisos buzon;
        buzon.publicarNuevoAviso({1, {2,2}, 2.0, false});
        buzon.publicarNuevoAviso({2, {18,18}, 1.0, true});
        AvisoDeVigilancia aviso;
        comprobar(buzon.buscarAvisoCercanoParaElAgente({2,2}, aviso) && aviso.numeroDeSerieDelEmisor == 2, "Prioridad de orden directa");
        buzon.descontarTiempoDeVigencia(1.1);
        comprobar(buzon.cantidadDeAvisosActivos == 1, "Caducidad de aviso");
        buzon.descontarTiempoDeVigencia(2.0);
        comprobar(buzon.cantidadDeAvisosActivos == 0, "Buzon vacio");
        Scooby scooby(7.5,5.5,3.0);
        const auto parametros = Dificultad::obtenerParametros(NivelDeDificultad::Medio);
        PersonajeNoJugable guardia(TipoRolDelPersonaje::SecuazVigilante,5.5,5.5);
        guardia.establecerDireccionMirada(DireccionMirada::Este);
        auto cerebro = std::make_unique<CerebroSecuaz>(parametros,true);
        auto* observador = cerebro.get();
        guardia.asignarCerebro(std::move(cerebro));
        for (int cuadro=0; cuadro<3; ++cuadro) guardia.pensarYActuar(scooby,mapa,buzon,azar,0.05);
        comprobar(observador->obtenerEstadoMentalActual() == EstadoMentalDelAgente::SospechandoConDuda, "Sospecha inicial");
        for (int cuadro=0; cuadro<12; ++cuadro) guardia.pensarYActuar(scooby,mapa,buzon,azar,0.05);
        comprobar(observador->obtenerEstadoMentalActual() == EstadoMentalDelAgente::PersiguiendoObjetivo, "Confirmacion de sospecha");
        comprobar(observador->obtenerCantidadDePensamientos() == 5, "Frecuencia de razonamiento");
        comprobar(buzon.cantidadDeAvisosActivos == 1, "Aviso de secuaz");
        comprobar(observador->obtenerMemoria().recuerdaUltimaPosicionDeScooby, "Memoria de avistamiento");
        comprobar(guardia.obtenerPosicionX() == 5.5, "Centinela no persigue");

        PersonajeNoJugable amigo(TipoRolDelPersonaje::AmigoFred,6.5,5.5);
        auto social = std::make_unique<CerebroCiudadanoYAmigo>(false);
        auto* observadorSocial = social.get();
        amigo.asignarCerebro(std::move(social));
        for (int cuadro=0; cuadro<3; ++cuadro) amigo.pensarYActuar(scooby,mapa,buzon,azar,0.05);
        comprobar(observadorSocial->obtenerEstadoMentalActual() == EstadoMentalDelAgente::PausaDeVigilancia, "Atencion social");
        observadorSocial->registrarDialogoEntregado(0);
        comprobar(observadorSocial->obtenerVarianteDeDialogo(0) == QStringLiteral("repetido"), "Memoria de dialogo");
        observadorSocial->registrarServicioPrestado(45.0);
        comprobar(!observadorSocial->puedePrestarServicio(), "Enfriamiento de Fred");
        PersonajeNoJugable villano(TipoRolDelPersonaje::VillanoFantasma,12.5,12.5);
        villano.establecerPresencia(true);
        auto cerebroVillano = std::make_unique<CerebroVillano>(parametros);
        auto* observadorVillano = cerebroVillano.get();
        villano.asignarCerebro(std::move(cerebroVillano));
        villano.activarEstadoDePanico();
        comprobar(observadorVillano->obtenerEstadoMentalActual() == EstadoMentalDelAgente::HuyendoEnPanico, "Inicio del panico");
        bool huboFuria = false;
        for (int cuadro=0; cuadro<300; ++cuadro) {
            villano.pensarYActuar(scooby,mapa,buzon,azar,0.05);
            huboFuria = huboFuria || observadorVillano->estaEnFuria();
        }
        comprobar(huboFuria, "Alternancia de furia");
        std::cout << "Inteligencia: pruebas superadas.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
