#include "personajes/scooby.h"
#include "personajes/objeto_del_escenario.h"
#include "personajes/personaje_no_jugable.h"
#include "personajes/trampa.h"
#include "fisicas/pendulo_amortiguado.h"
#include "fisicas/tiro_parabolico.h"
#include "mapa/mapa.h"
#include <memory>
#include <stdexcept>
#include <iostream>
#include <cmath>

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

int main()
{
    try {
        Mapa mapa;
        mapa.inicializarDimensiones(12, 12);
        for (int fila = 1; fila < 11; ++fila)
            for (int columna = 1; columna < 11; ++columna)
                mapa.modificarCasilla(columna, fila).esTransitable = 1;
        Scooby scooby(5.5, 5.5, 3.0);
        EstadoDeTeclado teclado;
        teclado.derecha = true;
        scooby.moverSegunTeclado(teclado, 0.05, mapa);
        comprobar(std::abs(scooby.obtenerPosicionX() - 5.665) < 0.00001, "Movimiento normal");
        scooby.establecerPosicion(10.5, 5.5);
        for (int cuadro = 0; cuadro < 20; ++cuadro) scooby.moverSegunTeclado(teclado, 0.05, mapa);
        comprobar(scooby.obtenerPosicionX() < 10.65, "Colision con borde");
        comprobar(scooby.recibirToqueDeSecuaz(false) == ConsecuenciaDelToque::SoloRalentizado, "Primer toque");
        comprobar(scooby.recibirToqueDeSecuaz(false) == ConsecuenciaDelToque::IgnoradoPorInmunidad, "Inmunidad");
        for (int cuadro = 0; cuadro < 31; ++cuadro) scooby.avanzarUnCuadro(0.05);
        comprobar(scooby.recibirToqueDeSecuaz(false) == ConsecuenciaDelToque::ActivarAlertaGlobal, "Segundo toque");
        ObjetoDelEscenario gema(CategoriaDeObjeto::GemaDeIntercambio, 5.5, 5.5);
        comprobar(gema.marcarComoRecolectado() && !gema.marcarComoRecolectado(), "Recoleccion unica");
        ObjetoDelEscenario reloj(CategoriaDeObjeto::RelojTiempoExtra, 5.5, 5.5);
        for (int cuadro = 0; cuadro < 130; ++cuadro) reloj.avanzarUnCuadro(0.05);
        comprobar(!reloj.obtenerEstaActivo(), "Caducidad del reloj");
        ObjetoDelEscenario lampara(CategoriaDeObjeto::LamparaOscilante, 5.5, 5.5);
        auto pendulo = std::make_unique<PenduloAmortiguado>();
        pendulo->configurarParametrosPendulo(5.5, 5.5, 1.0, 0.4, 0.3, 0.01);
        lampara.asignarMovimientoMatematico(std::move(pendulo));
        comprobar(lampara.estaLamparaEnAnguloMaximo(), "Angulo inicial");
        const double angulo = lampara.obtenerAnguloDeLampara();
        lampara.avanzarUnCuadro(0.05);
        comprobar(lampara.obtenerAnguloDeLampara() != angulo && lampara.obtenerAnclajeX() == 5.5, "Pendulo y anclaje");
        ObjetoDelEscenario bala(CategoriaDeObjeto::BalaDeCanon, 2.5, 2.5);
        auto tiro = std::make_unique<TiroParabolico>();
        tiro->configurarDisparoHaciaUnPunto(2.5, 2.5, 1.0, 7.5, 7.5, 2.0, 9.81);
        bala.asignarMovimientoMatematico(std::move(tiro));
        for (int cuadro = 0; cuadro < 41; ++cuadro) bala.avanzarUnCuadro(0.05);
        comprobar(bala.obtuvoImpactoDeCanon() && bala.obtenerAlturaZ() == 0.0 && std::abs(bala.obtenerPosicionX()-7.5)<0.00001, "Impacto de proyectil");
        scooby.establecerPosicion(5.5, 5.5);
        PersonajeNoJugable villano(TipoRolDelPersonaje::VillanoFantasma, 9.5, 9.5);
        Trampa trampa(5.5, 5.5);
        for (int cuadro = 0; cuadro < 70; ++cuadro) trampa.armarSiScoobyMantieneLaInteraccion(scooby, true, 0.05);
        comprobar(trampa.obtenerEstadoActual() == EstadoDeLaTrampa::ArmadaInvisible, "Armado sostenido");
        trampa.revisarSiScoobyOElVillanoPisanLaZona(scooby, villano);
        comprobar(!trampa.obtenerScoobyCayoEnLaTrampa(), "Salida inicial permitida");
        scooby.establecerPosicion(9.5, 5.5);
        trampa.revisarSiScoobyOElVillanoPisanLaZona(scooby, villano);
        scooby.establecerPosicion(5.5, 5.5);
        trampa.revisarSiScoobyOElVillanoPisanLaZona(scooby, villano);
        comprobar(trampa.obtenerScoobyCayoEnLaTrampa(), "Reentrada activa derrota");
        std::cout << "Elementos: pruebas superadas.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
