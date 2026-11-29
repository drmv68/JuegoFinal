#include "juego/controlador_del_juego.h"
#include "inteligencia/cerebro.h"
#include "fisicas/tiro_parabolico.h"
#include <algorithm>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <iostream>
#include <stdexcept>
#include <cmath>

class PruebasDelControlador {
public:
    static void comprobar(bool condicion, const char* mensaje)
    {
        if (!condicion) throw std::runtime_error(mensaje);
    }

    static void ejecutar()
    {
        QTemporaryDir carpeta;
        comprobar(carpeta.isValid(),"Directorio de pruebas");
        ControladorDelJuego controlador;
        controlador.gestorDeGuardado.inicializarRutasEnDirectorio(carpeta.path());
        controlador.perfil = PerfilDeUsuario{};
        QString ultimoError, motivo;
        int cambiosDeNivel=0;
        int recursosNotificados=0;
        QObject::connect(&controlador,&ControladorDelJuego::alOcurrirErrorCritico,[&](QString error){ultimoError=error;});
        QObject::connect(&controlador,&ControladorDelJuego::alTerminarPartida,[&](bool,QString resultado){motivo=resultado;});
        QObject::connect(&controlador,&ControladorDelJuego::alCargarNivel,[&](int){++cambiosDeNivel;});
        QObject::connect(&controlador,&ControladorDelJuego::alActualizarRecursos,[&](){++recursosNotificados;});
        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::MenuPrincipal && !ultimoError.isEmpty(),"Nivel dos bloqueado");
        ultimoError.clear();
        controlador.iniciarPartida(1,NivelDeDificultad::Medio,12345);
        if (!ultimoError.isEmpty()) throw std::runtime_error(ultimoError.toStdString());
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::TutorialNivelUno && controlador.obtenerMapa(),"Carga tutorial");
        comprobar(controlador.obtenerMapa()->obtenerAnchoEnCasillas()==36 && cambiosDeNivel==1,"Dimensiones y senal tutorial");
        comprobar(controlador.relojDeCuadros.isActive(),"Temporizador activo");
        EstadoDeTeclado pulsacionRapida;
        pulsacionRapida.interactuarRecienPulsado=true;
        controlador.procesarEntradaTeclado(pulsacionRapida);
        controlador.procesarEntradaTeclado({});
        comprobar(controlador.ultimoEstadoDeTeclado.interactuarRecienPulsado,"Conserva pulsacion rapida entre cuadros");
        controlador.pausarPartida();
        comprobar(!controlador.ultimoEstadoDeTeclado.interactuarRecienPulsado,"Pausa limpia pulsaciones pendientes");
        controlador.reanudarPartida();
        const auto tiempo=controlador.obtenerReloj().obtenerSegundosRestantes();
        controlador.pausarPartida();
        controlador.actualizarCuadro(0.05);
        comprobar(!controlador.relojDeCuadros.isActive() && controlador.obtenerReloj().obtenerSegundosRestantes()==tiempo,"Pausa sin simulacion");
        controlador.reanudarPartida();
        controlador.actualizarCuadro(2.0);
        comprobar(std::abs(tiempo-controlador.obtenerReloj().obtenerSegundosRestantes()-0.05)<0.000001,"Delta acotado");
        comprobar(controlador.obtenerRecursos().obtenerProvisionesActuales()==100.0,"Tutorial sin consumo");
        for (auto& personaje : controlador.personajes)
            if (personaje.get()!=controlador.centinelaObservado) personaje->establecerPresencia(false);
        auto* centinela=controlador.centinelaObservado;
        comprobar(centinela!=nullptr,"Centinela creado");
        controlador.scooby->establecerPosicion(centinela->obtenerPosicionX(),centinela->obtenerPosicionY());
        EstadoDeTeclado interactuar;
        interactuar.interactuarPresionado=true;
        controlador.procesarEntradaTeclado(interactuar);
        controlador.actualizarCuadro(0.001);
        comprobar(controlador.casoActivo->obtenerPasoActualDeUbicacion()==1,"Conversacion tutorial");
        comprobar(controlador.recursos.obtenerGemasDisponibles()==1,"Gema tutorial");
        controlador.cerrarConversacion();
        controlador.procesarEntradaTeclado({});
        const auto lampara=controlador.datosDelNivel.casillaLampara;
        controlador.scooby->establecerPosicion(lampara.columna+0.5,lampara.fila+0.5);
        bool clave=false;
        for (int cuadro=0; cuadro<300; ++cuadro) {
            for (const auto& objeto : controlador.objetos)
                if (objeto->obtenerCategoria()==CategoriaDeObjeto::LamparaOscilante && objeto->estaLamparaEnAnguloMaximo()) clave=true;
            if (clave) break;
            controlador.actualizarCuadro(0.01);
        }
        comprobar(clave,"Ventana de interaccion pendular");
        controlador.procesarEntradaTeclado(interactuar);
        controlador.actualizarCuadro(0.001);
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::ExploracionNivelDos && controlador.obtenerPerfil().nivelUnoTutorialSuperado
            && cambiosDeNivel==2,"Transicion de tutorial a nivel dos");
        comprobar(controlador.obtenerMapa()->obtenerAnchoEnCasillas()==60 && controlador.obtenerTrampa(),"Mapa y trampa nivel dos");

        constexpr std::array<NivelDeDificultad,4> dificultades{NivelDeDificultad::Facil,NivelDeDificultad::Medio,NivelDeDificultad::Dificil,NivelDeDificultad::Leyenda};
        for (auto dificultad : dificultades) {
            controlador.iniciarPartida(2,dificultad,12345);
            if (!ultimoError.isEmpty()) throw std::runtime_error(ultimoError.toStdString());
            int secuaces=0;
            for (const auto& personaje : controlador.obtenerPersonajes())
                if (personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante) ++secuaces;
            comprobar(secuaces==Dificultad::obtenerParametros(dificultad).cantidadDeSecuaces,"Cantidad de secuaces segun dificultad");
            controlador.pausarPartida();
            const auto antes=controlador.obtenerReloj().obtenerSegundosRestantes();
            controlador.acusarASospechoso(controlador.casoActivo->obtenerIndiceDelCulpable());
            comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Pausa
                && controlador.obtenerEtapaAntesDeLaPausa()==EtapaDelJuego::ClimaxTrampaArmada,"Acusacion inicia climax sin reanudar libreta");
            comprobar(controlador.obtenerReloj().obtenerSegundosRestantes()==antes+30.0 && controlador.obtenerRecursos().obtenerGemasDisponibles()==1,"Premio acusacion");
            controlador.reanudarPartida();
            comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::ClimaxTrampaArmada,"Climax reanudado");
            comprobar(controlador.villanoObservado && controlador.villanoObservado->obtenerEstaActivo(),"Fantasma aparece");
        }

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::ExploracionNivelDos,"Reinicio");
        for (auto& personaje : controlador.personajes) personaje->establecerPresencia(false);
        const auto cantidadGemas=controlador.recursos.obtenerGemasDisponibles();
        controlador.objetos.push_back(std::make_unique<ObjetoDelEscenario>(CategoriaDeObjeto::GemaDeIntercambio,
            controlador.scooby->obtenerPosicionX(),controlador.scooby->obtenerPosicionY()));
        controlador.resolverColisiones();
        comprobar(controlador.recursos.obtenerGemasDisponibles()==cantidadGemas+1,"Recoleccion integrada");
        controlador.resolverColisiones();
        comprobar(controlador.recursos.obtenerGemasDisponibles()==cantidadGemas+1,"Objeto consumido una sola vez");
        controlador.relojDiaNoche.aplicarDescuentoDeTiempo(controlador.relojDiaNoche.obtenerSegundosRestantes());
        controlador.evaluarReglasDeFinDePartida();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("tiempo"))
            && !controlador.relojDeCuadros.isActive(),"Derrota por tiempo");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        controlador.recursos.sumarProvisiones(-RecursosDeLaPartida::provisionesMaximas);
        controlador.evaluarReglasDeFinDePartida();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("provisiones")),"Derrota por provisiones");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        const int culpable=controlador.casoActivo->obtenerIndiceDelCulpable();
        int acusaciones=0;
        for (int indice=0; indice<Caso::cantidadDeSospechosos && acusaciones<2; ++indice)
            if (indice!=culpable) {controlador.acusarASospechoso(indice);++acusaciones;}
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("acusaci")),"Derrota por acusaciones");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        controlador.iniciarClimax();
        for (auto& personaje : controlador.personajes) personaje->establecerPresencia(false);
        auto* guardia=controlador.centinelaObservado;
        comprobar(guardia!=nullptr,"Centinela para prueba de captura");
        guardia->establecerPresencia(true);
        guardia->establecerPosicion(controlador.scooby->obtenerPosicionX(),controlador.scooby->obtenerPosicionY());
        controlador.resolverColisiones();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("capturado")),
            "Derrota por captura durante climax");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        controlador.iniciarClimax();
        for (auto& personaje : controlador.personajes) personaje->establecerPresencia(false);
        auto* trampaPropia=controlador.trampa.get();
        const double centroPropioX=trampaPropia->obtenerPosicionX(),centroPropioY=trampaPropia->obtenerPosicionY();
        controlador.scooby->establecerPosicion(centroPropioX,centroPropioY);
        for (int cuadro=0;cuadro<70;++cuadro)
            trampaPropia->armarSiScoobyMantieneLaInteraccion(*controlador.scooby,true,0.05);
        comprobar(trampaPropia->obtenerEstadoActual()==EstadoDeLaTrampa::ArmadaInvisible,"Trampa propia armada");
        trampaPropia->revisarSiScoobyOElVillanoPisanLaZona(*controlador.scooby,*controlador.villanoObservado);
        comprobar(!trampaPropia->obtenerScoobyCayoEnLaTrampa(),"Puede abandonar la zona al armar");
        const auto fuera=std::find_if(controlador.casillasAlcanzables.begin(),controlador.casillasAlcanzables.end(),
            [trampaPropia](CoordenadaCasilla casilla){return !trampaPropia->contienePosicion(casilla.columna+0.5,casilla.fila+0.5);});
        comprobar(fuera!=controlador.casillasAlcanzables.end(),"Salida de la trampa");
        controlador.scooby->establecerPosicion(fuera->columna+0.5,fuera->fila+0.5);
        trampaPropia->revisarSiScoobyOElVillanoPisanLaZona(*controlador.scooby,*controlador.villanoObservado);
        controlador.scooby->establecerPosicion(centroPropioX,centroPropioY);
        trampaPropia->revisarSiScoobyOElVillanoPisanLaZona(*controlador.scooby,*controlador.villanoObservado);
        controlador.evaluarReglasDeFinDePartida();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("propia trampa")),
            "Derrota por trampa propia");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        controlador.iniciarClimax();
        for (auto& personaje : controlador.personajes) personaje->establecerPresencia(false);
        const double objetivoX=controlador.scooby->obtenerPosicionX(),objetivoY=controlador.scooby->obtenerPosicionY();
        auto bala=std::make_unique<ObjetoDelEscenario>(CategoriaDeObjeto::BalaDeCanon,objetivoX-4.0,objetivoY);
        auto tiro=std::make_unique<TiroParabolico>();
        tiro->configurarDisparoHaciaUnPunto(objetivoX-4.0,objetivoY,1.0,objetivoX,objetivoY,1.0,TiroParabolico::gravedadTerrestreSimulada);
        bala->asignarMovimientoMatematico(std::move(tiro));
        for (int cuadro=0;cuadro<25 && !bala->obtuvoImpactoDeCanon();++cuadro) bala->avanzarUnCuadro(0.05);
        comprobar(bala->obtuvoImpactoDeCanon(),"Impacto calculado por fisica parabolica");
        controlador.objetos.push_back(std::move(bala));
        controlador.resolverColisiones();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Derrota && motivo.contains(QStringLiteral("cañón")),
            "Derrota por canon durante climax");

        controlador.iniciarPartida(2,NivelDeDificultad::Medio,12345);
        auto* trampa=controlador.trampa.get();
        const double centroX=trampa->obtenerPosicionX(), centroY=trampa->obtenerPosicionY();
        controlador.scooby->establecerPosicion(centroX,centroY);
        for (int cuadro=0; cuadro<70; ++cuadro)
            trampa->armarSiScoobyMantieneLaInteraccion(*controlador.scooby,true,0.05);
        controlador.iniciarClimax();
        controlador.villanoObservado->establecerPresencia(true);
        controlador.villanoObservado->establecerPosicion(centroX,centroY);
        trampa->revisarSiScoobyOElVillanoPisanLaZona(*controlador.scooby,*controlador.villanoObservado);
        const int casosAntes=controlador.obtenerPerfil().casosResueltosTotales;
        const int indiceCulpable=controlador.casoActivo->obtenerIndiceDelCulpable();
        controlador.evaluarReglasDeFinDePartida();
        comprobar(controlador.obtenerEtapaActual()==EtapaDelJuego::Victoria
            && controlador.obtenerPerfil().casosResueltosTotales==casosAntes+1
            && controlador.obtenerPerfil().villanosDesenmascarados[indiceCulpable],"Victoria actualiza perfil");
        PerfilDeUsuario leido;
        controlador.gestorDeGuardado.cargarPerfilDesdeDisco(leido);
        comprobar(leido.casosResueltosTotales==casosAntes+1 && leido.nivelUnoTutorialSuperado,"Guardado de victoria");
        controlador.regresarAlMenu();
        comprobar(!controlador.obtenerMapa() && !controlador.relojDeCuadros.isActive(),"Liberacion al regresar");
        comprobar(recursosNotificados>0,"Senales de recursos");
        std::cout<<"Controlador: carga, tutorial, pausa, cuatro dificultades, acusaciones, seis derrotas y victoria comprobadas.\n";
    }
};

int main(int argc,char** argv)
{
    QCoreApplication aplicacion(argc,argv);
    QCoreApplication::setApplicationName(QStringLiteral("PruebasScoobyCartagena"));
    QStandardPaths::setTestModeEnabled(true);
    try { PruebasDelControlador::ejecutar(); return 0; }
    catch (const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
