#include "ventana_principal.h"
#include "juego/controlador_del_juego.h"
#include "escena/vista_del_juego.h"
#include "paneles/panel_de_datos.h"
#include "paneles/guia_del_jugador.h"
#include "paneles/cuadro_de_dialogo.h"
#include <QLabel>
#include <QMessageBox>
#include "paneles/libreta_del_investigador.h"
#include <QApplication>
#include <QEventLoop>
#include <QKeyEvent>
#include <QStandardPaths>
#include <QTimer>
#include <QPixmap>
#include <iostream>
#include <stdexcept>

namespace {
void comprobar(bool condicion,const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

void esperarEventos(int milisegundos)
{
    QEventLoop ciclo;
    QTimer::singleShot(milisegundos,&ciclo,&QEventLoop::quit);
    ciclo.exec();
}

void enviarTecla(QWidget& ventana,QEvent::Type tipo,int codigo)
{
    QKeyEvent evento(tipo,codigo,Qt::NoModifier);
    QApplication::sendEvent(&ventana,&evento);
}
}

class PruebasDelControlador {
public:
    static void completarTutorial(ControladorDelJuego& controlador,VentanaPrincipal& ventana)
    {
        controlador.relojDeCuadros.stop();
        for (auto& personaje : controlador.personajes)
            if (personaje.get()!=controlador.centinelaObservado) personaje->establecerPresencia(false);
        auto* centinela=controlador.centinelaObservado;
        comprobar(centinela!=nullptr,"Centinela para probar guia");
        controlador.scooby->establecerPosicion(centinela->obtenerPosicionX(),centinela->obtenerPosicionY());
        EstadoDeTeclado interactuar;
        interactuar.interactuarPresionado=true;
        controlador.procesarEntradaTeclado(interactuar);
        controlador.actualizarCuadro(0.001);
        const auto estado=GuiaDelJugador::consultarEstado(controlador);
        comprobar(estado.objetivo.tipo==TipoObjetivoDeGuia::Lampara,"Guia cambia a lampara");
        auto* titulo=ventana.findChild<QLabel*>(QStringLiteral("tituloGuia"));
        comprobar(titulo && titulo->text()==estado.titulo,"Titulo se actualiza tras completar mision");
        for (auto* componente : ventana.findChildren<QWidget*>())
            if (auto* dialogo=dynamic_cast<CuadroDeDialogo*>(componente))
                if (dialogo->isVisible()) dialogo->accept();
        controlador.cerrarConversacion();
        controlador.relojDeCuadros.stop();
        controlador.procesarEntradaTeclado({});
        const auto casilla=controlador.datosDelNivel.casillaLampara;
        controlador.scooby->establecerPosicion(casilla.columna+0.5,casilla.fila+0.5);
        bool clave=false;
        for (int cuadro=0;cuadro<300;++cuadro) {
            for (const auto& objeto : controlador.objetos)
                if (objeto->obtenerCategoria()==CategoriaDeObjeto::LamparaOscilante && objeto->estaLamparaEnAnguloMaximo()) clave=true;
            if (clave) break;
            controlador.actualizarCuadro(0.01);
        }
        comprobar(clave,"Extremo de la lampara");
        controlador.procesarEntradaTeclado(interactuar);
        controlador.actualizarCuadro(0.001);
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::ExploracionNivelDos,"Tutorial completado");
        const auto segundo=GuiaDelJugador::consultarEstado(controlador);
        comprobar(segundo.progreso.contains(QStringLiteral("Evidencias confirmadas")) && !segundo.instruccion.isEmpty()
            && titulo->text()==segundo.titulo,"Guia del nivel dos");
    }
};

int main(int argc,char** argv)
{
    QApplication aplicacion(argc,argv);
    QCoreApplication::setApplicationName(QStringLiteral("PruebasInterfazScooby"));
    QStandardPaths::setTestModeEnabled(true);
    try {
        VentanaPrincipal ventana;
        ventana.show();
        esperarEventos(30);
        auto* controlador=ventana.findChild<ControladorDelJuego*>();
        comprobar(controlador!=nullptr,"Controlador de ventana");
        VistaDelJuego* vista=nullptr;
        LibretaDelInvestigador* libreta=nullptr;
        for (auto* componente : ventana.findChildren<QWidget*>()) {
            if (auto* candidata=dynamic_cast<VistaDelJuego*>(componente)) vista=candidata;
            if (auto* candidata=dynamic_cast<LibretaDelInvestigador*>(componente)) libreta=candidata;
        }
        comprobar(vista && libreta,"Escena y libreta");
#ifdef RECURSOS_GRAFICOS_PRESENTES
        comprobar(vista->tieneRecursosGraficos(),"Recursos graficos definitivos completos");
        AnimadorDeSprites animador;
        animador.precargarYRecortarHojasDeSprites();
        for (std::size_t indice=0;indice<static_cast<std::size_t>(FamiliaDeSprite::Cantidad);++indice)
            comprobar(animador.tieneAtlas(static_cast<FamiliaDeSprite>(indice)),"Atlas presente");
        for (const auto direccion : {DireccionMirada::Norte,DireccionMirada::Sur,DireccionMirada::Este,DireccionMirada::Oeste})
            for (int cuadro=0;cuadro<3;++cuadro) {
                const auto& pixmap=animador.obtenerCuadroActualDeScooby(direccion,true,false,0.12*cuadro+0.01);
                comprobar(pixmap.width()==96 && pixmap.height()==96 && pixmap.hasAlphaChannel(),"Cuadro de Scooby");
            }
#else
        comprobar(!vista->tieneRecursosGraficos(),"Modo provisional sin imagenes");
        std::cout<<"ATENCION: prueba de interfaz sin recursos graficos definitivos.\n";
#endif
        controlador->iniciarPartida(1,NivelDeDificultad::Medio,12345);
        comprobar(controlador->obtenerEtapaActual()==EtapaDelJuego::TutorialNivelUno,"Inicio desde ventana");
        const auto guia=GuiaDelJugador::consultarEstado(*controlador);
        comprobar(guia.objetivo.tipo==TipoObjetivoDeGuia::Personaje && guia.objetivo.clave==QStringLiteral("CENTINELA_ALMACEN"),"Objetivo inicial tutorial");
        auto* instruccion=ventana.findChild<QLabel*>(QStringLiteral("instruccionGuia"));
        comprobar(instruccion && instruccion->isVisible() && instruccion->text().contains(QStringLiteral("pulsa E")),"Instruccion visible");
        bool ayudaComprobada=false;
        QTimer::singleShot(20,&ventana,[&]{
            ayudaComprobada=controlador->obtenerEtapaActual()==EtapaDelJuego::Pausa;
            if (auto* mensaje=qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) mensaje->accept();
        });
        enviarTecla(ventana,QEvent::KeyPress,Qt::Key_F1);
        comprobar(ayudaComprobada && controlador->obtenerEtapaActual()==EtapaDelJuego::TutorialNivelUno,"Ayuda pausa y reanuda");
        esperarEventos(60);
        comprobar(vista->isVisible() && !vista->grab().isNull(),"Dibujo de mapa real");
#ifdef RECURSOS_GRAFICOS_PRESENTES
        comprobar(vista->obtenerCantidadDeDecoraciones()==9,"Arquitectura del tutorial");
#endif
        const auto* scooby=controlador->obtenerScooby();
        const double x=scooby->obtenerPosicionX();
        enviarTecla(ventana,QEvent::KeyPress,Qt::Key_D);
        esperarEventos(100);
        enviarTecla(ventana,QEvent::KeyRelease,Qt::Key_D);
        comprobar(scooby->obtenerPosicionX()>x,"Teclado mueve al jugador");
        enviarTecla(ventana,QEvent::KeyPress,Qt::Key_Tab);
        comprobar(libreta->isVisible() && controlador->obtenerEtapaActual()==EtapaDelJuego::Pausa,"Libreta pausa el mundo");
        const double segundos=controlador->obtenerReloj().obtenerSegundosRestantes();
        esperarEventos(50);
        comprobar(controlador->obtenerReloj().obtenerSegundosRestantes()==segundos,"Tiempo congelado");
        libreta->reject();
        comprobar(controlador->obtenerEtapaActual()==EtapaDelJuego::TutorialNivelUno,"Cerrar libreta reanuda");
        enviarTecla(ventana,QEvent::KeyPress,Qt::Key_Escape);
        comprobar(controlador->obtenerEtapaActual()==EtapaDelJuego::Pausa,"Escape pausa");
        enviarTecla(ventana,QEvent::KeyPress,Qt::Key_Escape);
        comprobar(controlador->obtenerEtapaActual()==EtapaDelJuego::TutorialNivelUno,"Escape reanuda");
        PruebasDelControlador::completarTutorial(*controlador,ventana);
        controlador->regresarAlMenu();
        comprobar(controlador->obtenerEtapaActual()==EtapaDelJuego::MenuPrincipal && !vista->isVisible(),"Volver al menu");
        ventana.close();
        std::cout<<"Interfaz: inicio, escena, teclado, libreta, pausa y retorno al menu comprobados.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
