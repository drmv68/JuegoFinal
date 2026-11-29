#include "ventana_principal.h"
#include "juego/controlador_del_juego.h"
#include "investigacion/misiones/mision_hablar.h"
#include "escena/vista_del_juego.h"
#include "paneles/panel_de_datos.h"
#include "paneles/guia_del_jugador.h"
#include "paneles/libreta_del_investigador.h"
#include "paneles/cuadro_de_dialogo.h"
#include "menus/menu_principal.h"
#include "menus/selector_de_nivel_y_dificultad.h"
#include "menus/galeria_de_villanos.h"
#include "menus/pantalla_de_fin.h"
#include "sonido/gestor_de_sonido.h"
#include <QCloseEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QFrame>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QPixmap>
#include <QIcon>
#include <QFile>
#include <QSlider>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <exception>

namespace {
QString rutaDeRetrato(const QString& clave,bool amigo)
{
    return QStringLiteral(":/recursos_estaticos/imagenes/interfaz/retratos/")+
        (amigo?QStringLiteral("amigos/retrato_"):QStringLiteral("sospechosos/"))+clave+QStringLiteral(".png");
}
}

VentanaPrincipal::VentanaPrincipal(QWidget* padre)
    : QMainWindow(padre),controlador(new ControladorDelJuego(this)),pantallas(new QStackedWidget(this)),
      menu(new MenuPrincipal(pantallas)),selector(new SelectorDeNivelYDificultad(pantallas)),
      galeria(new GaleriaDeVillanos(pantallas)),pantallaDeFin(new PantallaDeFin(pantallas)),
      pantallaDePartida(new QWidget(pantallas)),vista(new VistaDelJuego(pantallaDePartida)),
      panel(new PanelDeDatos(pantallaDePartida)),libreta(new LibretaDelInvestigador(this)),
      dialogo(new CuadroDeDialogo(this)),sonido(new GestorDeSonido(this)),
      estadoVisible(new QLabel(pantallaDePartida)),tituloDeGuia(new QLabel(pantallaDePartida)),
      instruccionDeGuia(new QLabel(pantallaDePartida)),progresoDeGuia(new QLabel(pantallaDePartida)),botonPausa(new QPushButton(QStringLiteral("Pausa"),pantallaDePartida))
{
    setWindowTitle(QStringLiteral("Scooby-Doo en Cartagena"));
    setFixedSize(anchoDeVentana,altoDeVentana);
    setWindowIcon(QIcon(QStringLiteral(":/recursos_estaticos/imagenes/interfaz/aplicacion/icono_aplicacion.png")));
    setFocusPolicy(Qt::StrongFocus);
    setCentralWidget(pantallas);
    pantallas->addWidget(menu);
    pantallas->addWidget(selector);
    pantallas->addWidget(galeria);
    pantallas->addWidget(pantallaDeFin);
    pantallas->addWidget(pantallaDePartida);
    auto* distribucion=new QVBoxLayout(pantallaDePartida);
    distribucion->setContentsMargins(0,0,0,0);
    distribucion->setSpacing(0);
    distribucion->addWidget(panel);
    auto* guia=new QFrame(pantallaDePartida);
    guia->setObjectName(QStringLiteral("panelGuia"));
    guia->setStyleSheet(QStringLiteral("QFrame#panelGuia { background: #23343b; border-bottom: 2px solid #c7a56a; } QLabel { color: #f6edd9; background: transparent; }"));
    auto* distribucionGuia=new QVBoxLayout(guia);
    distribucionGuia->setContentsMargins(14,6,14,7);
    distribucionGuia->setSpacing(2);
    tituloDeGuia->setObjectName(QStringLiteral("tituloGuia"));
    instruccionDeGuia->setObjectName(QStringLiteral("instruccionGuia"));
    progresoDeGuia->setObjectName(QStringLiteral("progresoGuia"));
    tituloDeGuia->setStyleSheet(QStringLiteral("font-weight: bold; color: #f3cc80; font-size: 16px;"));
    instruccionDeGuia->setStyleSheet(QStringLiteral("font-size: 14px;"));
    progresoDeGuia->setStyleSheet(QStringLiteral("font-size: 12px; color: #d7c8a9;"));
    for (auto* etiqueta : {tituloDeGuia,instruccionDeGuia,progresoDeGuia}) {
        etiqueta->setTextFormat(Qt::PlainText);
        etiqueta->setWordWrap(true);
        distribucionGuia->addWidget(etiqueta);
    }
    distribucion->addWidget(guia);
    distribucion->addWidget(vista,1);
    auto* controles=new QHBoxLayout;
    auto* botonLibreta=new QPushButton(QStringLiteral("Libreta [Tab]"),pantallaDePartida);
    auto* botonMenu=new QPushButton(QStringLiteral("Menú"),pantallaDePartida);
    auto* botonAyuda=new QPushButton(QStringLiteral("Ayuda [F1]"),pantallaDePartida);
    auto* volumen=new QSlider(Qt::Horizontal,pantallaDePartida);
    volumen->setRange(0,porcentajeMaximo);
    volumen->setValue(static_cast<int>(controlador->obtenerPerfil().volumenGuardado*porcentajeMaximo));
    volumen->setMaximumWidth(100);
    for (auto* boton : {botonPausa,botonLibreta,botonMenu,botonAyuda}) boton->setFocusPolicy(Qt::NoFocus);
    volumen->setFocusPolicy(Qt::NoFocus);
    estadoVisible->setTextFormat(Qt::PlainText);
    controles->addWidget(estadoVisible,1);
    controles->addWidget(botonAyuda);
    controles->addWidget(botonLibreta);
    controles->addWidget(botonPausa);
    controles->addWidget(new QLabel(QStringLiteral("Volumen"),pantallaDePartida));
    controles->addWidget(volumen);
    controles->addWidget(botonMenu);
    distribucion->addLayout(controles);
    vista->establecerControlador(controlador);
    sonido->establecerVolumenGeneral(controlador->obtenerPerfil().volumenGuardado);
    connect(botonAyuda,&QPushButton::clicked,this,&VentanaPrincipal::mostrarAyuda);
    connect(botonLibreta,&QPushButton::clicked,this,&VentanaPrincipal::abrirLibreta);
    connect(botonPausa,&QPushButton::clicked,this,&VentanaPrincipal::alternarPausa);
    connect(botonMenu,&QPushButton::clicked,this,[this]{
        const bool estabaJugando=etapaEsJugable();
        if (estabaJugando) controlador->pausarPartida();
        if (QMessageBox::question(this,QStringLiteral("Salir del caso"),QStringLiteral("¿Abandonar esta partida?"),
            QMessageBox::Yes|QMessageBox::No,QMessageBox::No)==QMessageBox::Yes) controlador->regresarAlMenu();
        else if (estabaJugando) controlador->reanudarPartida();
    });
    connect(volumen,&QSlider::valueChanged,this,[this](int valor){
        const double normalizado=static_cast<double>(valor)/porcentajeMaximo;
        sonido->establecerVolumenGeneral(normalizado);
        controlador->establecerVolumenDelPerfil(normalizado);
    });
    for (int indice=0;indice<cantidadDeDificultades;++indice) {
        const auto parametros=Dificultad::obtenerParametros(static_cast<NivelDeDificultad>(indice));
        selector->establecerDescripcionDeDificultad(indice,
            QStringLiteral("%1 minutos · %2 secuaces · %3 acusaciones · visión: %4 casillas")
                .arg(parametros.segundosIniciales/60.0,0,'f',1).arg(parametros.cantidadDeSecuaces)
                .arg(parametros.oportunidadesDeAcusacionIniciales).arg(parametros.rangoDeVisionDeSecuacesEnCasillas));
    }
    selector->habilitarInicioDePartida(true);
    configurarConexionesEntreLogicaEInterfaz();
    mostrarPerfil();
    interfazInicializada=true;
    cambiarPantallaActiva(EtapaDelJuego::MenuPrincipal);
}

VentanaPrincipal::~VentanaPrincipal()
{
    interfazInicializada=false;
    vista->establecerActividad(false);
    vista->establecerControlador(nullptr);
}

void VentanaPrincipal::configurarConexionesEntreLogicaEInterfaz()
{
    connect(menu,&MenuPrincipal::alSolicitarCambioDeNombre,this,[this](const QString& nombre){
        try {controlador->establecerNombreDelDetective(nombre);controlador->guardarPerfilAlSalir();}
        catch (const std::exception& error) {QMessageBox::warning(this,QStringLiteral("Perfil"),QString::fromUtf8(error.what()));}
    });
    connect(menu,&MenuPrincipal::alPulsarBotonJugar,this,[this]{
        selector->actualizarEstadoDeDesbloqueoDelNivelDos(controlador->obtenerPerfil().nivelUnoTutorialSuperado);
        pantallas->setCurrentWidget(selector);
    });
    connect(menu,&MenuPrincipal::alSolicitarGaleria,this,[this]{actualizarGaleria();pantallas->setCurrentWidget(galeria);});
    connect(menu,&MenuPrincipal::alSolicitarSalida,this,&QWidget::close);
    connect(menu,&MenuPrincipal::alSolicitarAyuda,this,&VentanaPrincipal::mostrarAyuda);
    connect(selector,&SelectorDeNivelYDificultad::alSolicitarInicioDePartida,this,[this](int nivel,int dificultad,unsigned int semilla){
        if (dificultad>=0 && dificultad<cantidadDeDificultades)
            controlador->iniciarPartida(nivel,static_cast<NivelDeDificultad>(dificultad),semilla);
    });
    connect(selector,&SelectorDeNivelYDificultad::alSolicitarVolver,this,[this]{pantallas->setCurrentWidget(menu);});
    connect(galeria,&GaleriaDeVillanos::alSolicitarVolver,this,[this]{pantallas->setCurrentWidget(menu);});
    connect(pantallaDeFin,&PantallaDeFin::alSolicitarVolverAlMenu,controlador,&ControladorDelJuego::regresarAlMenu);
    connect(pantallaDeFin,&PantallaDeFin::alSolicitarReintentar,this,[this]{
        controlador->regresarAlMenu();
        selector->actualizarEstadoDeDesbloqueoDelNivelDos(controlador->obtenerPerfil().nivelUnoTutorialSuperado);
        pantallas->setCurrentWidget(selector);
    });
    connect(controlador,&ControladorDelJuego::alCambiarEtapa,this,&VentanaPrincipal::cambiarPantallaActiva);
    connect(controlador,&ControladorDelJuego::alCargarNivel,this,&VentanaPrincipal::cargarNivelVisual);
    connect(controlador,&ControladorDelJuego::alActualizarRecursos,this,&VentanaPrincipal::actualizarPanel);
    connect(controlador,&ControladorDelJuego::alAnotarEnLibreta,libreta,&LibretaDelInvestigador::agregarAnotacionDePista);
    connect(controlador,&ControladorDelJuego::alAnotarEnLibreta,this,[this](const QString&,bool){actualizarGuia();});
    connect(controlador,&ControladorDelJuego::alTacharSospechoso,libreta,&LibretaDelInvestigador::marcarSospechosoComoDescartado);
    connect(controlador,&ControladorDelJuego::alOcurrirEventoVisual,this,&VentanaPrincipal::alRecibirEventoVisualDesdeLogica);
    connect(controlador,&ControladorDelJuego::alCambiarMomentoDelDia,this,[this](bool){vista->activarTransicion();});
    connect(controlador,&ControladorDelJuego::alIniciarConversacion,this,[this](const QString& nombre,const QString& clave,const QString& texto){
        dialogo->mostrarConversacionSimple(nombre,rutaDeRetrato(clave,true),texto);
    });
    connect(controlador,&ControladorDelJuego::alIniciarAcertijo,this,&VentanaPrincipal::mostrarAcertijo);
    connect(controlador,&ControladorDelJuego::alDescartarOpcionDeAcertijo,dialogo,&CuadroDeDialogo::descartarOpcion);
    connect(controlador,&ControladorDelJuego::alEmitirPulsoSensor,this,[this]{sonido->reproducirEfectoPuntual(QStringLiteral("pulso_sensor"));});
    connect(controlador,&ControladorDelJuego::alTerminarPartida,this,&VentanaPrincipal::mostrarResultado);
    connect(controlador,&ControladorDelJuego::alOcurrirErrorCritico,this,[this](const QString& mensaje){
        QMessageBox::warning(this,QStringLiteral("Error del juego"),mensaje);
    });
    connect(dialogo,&CuadroDeDialogo::alResponderAcertijo,this,[this](int,int indice){controlador->responderAcertijo(indice);});
    connect(dialogo,&CuadroDeDialogo::alSolicitarGastarGema,this,[this](int){controlador->gastarGemaEnAcertijo();});
    connect(dialogo,&QDialog::finished,this,[this](int){if (!cerrando) controlador->cerrarConversacion();});
    connect(libreta,&LibretaDelInvestigador::alSolicitarAcusacion,controlador,&ControladorDelJuego::acusarASospechoso);
    connect(libreta,&QDialog::finished,this,[this](int){if (!cerrando) controlador->reanudarPartida();});
}

bool VentanaPrincipal::esPantallaDePartida() const
{
    return pantallas->currentWidget()==pantallaDePartida;
}

bool VentanaPrincipal::etapaEsJugable() const
{
    const auto etapa=controlador->obtenerEtapaActual();
    return etapa==EtapaDelJuego::TutorialNivelUno || etapa==EtapaDelJuego::ExploracionNivelDos || etapa==EtapaDelJuego::ClimaxTrampaArmada;
}

void VentanaPrincipal::mostrarPerfil()
{
    const auto& perfil=controlador->obtenerPerfil();
    menu->cargarDatosDelPerfil(perfil.nombreDelDetective,QStringLiteral("Casos resueltos: %1").arg(perfil.casosResueltosTotales));
}

void VentanaPrincipal::actualizarGaleria()
{
    const auto& perfil=controlador->obtenerPerfil();
    const auto fichas=controlador->obtenerBancoDeIdentidades().value(QStringLiteral("identidades")).toArray();
    QStringList fragmentos;
    bool completo=fichas.size()==GaleriaDeVillanos::cantidadDeIdentidades;
    for (int indice=0;indice<GaleriaDeVillanos::cantidadDeIdentidades;++indice) {
        const auto ficha=fichas.at(indice).toObject();
        const bool descubierta=perfil.villanosDesenmascarados[indice];
        const QString fragmento=ficha.value(QStringLiteral("fragmentoDeCarta")).toString();
        galeria->actualizarIdentidad(indice,descubierta,ficha.value(QStringLiteral("nombre")).toString(),
            fragmento,QPixmap(rutaDeRetrato(ficha.value(QStringLiteral("retrato")).toString(),false)));
        if (descubierta) fragmentos.append(fragmento);
        else completo=false;
    }
    galeria->actualizarEstadoDelAsedio(completo,completo?fragmentos.join(QLatin1Char('\n')):QString());
}

void VentanaPrincipal::cargarNivelVisual(int numero)
{
    libreta->limpiarLibreta();
    if (numero==2 && controlador->obtenerCaso()) {
        const auto rasgos=controlador->obtenerBancoDeIdentidades().value(QStringLiteral("rasgos")).toArray();
        QVector<FichaVisualDeSospechoso> fichas;
        fichas.reserve(Caso::cantidadDeSospechosos);
        const auto& sospechosos=controlador->obtenerCaso()->obtenerSospechosos();
        for (int indice=0;indice<Caso::cantidadDeSospechosos;++indice) {
            const auto& sospechoso=sospechosos[indice];
            QStringList nombres;
            for (int codigo : sospechoso.codigosDeRasgo)
                for (const auto& rasgo : rasgos)
                    if (rasgo.toObject().value(QStringLiteral("codigo")).toInt(-1)==codigo)
                        nombres.append(rasgo.toObject().value(QStringLiteral("nombre")).toString());
            fichas.append({indice,sospechoso.nombre,sospechoso.oficio,nombres.join(QStringLiteral(" · ")),false,false});
        }
        libreta->establecerSospechosos(fichas);
    }
    vista->cargarNivelVisual(numero);
    vista->activarTransicion();
    actualizarPanel();
    actualizarGuia();
    if (!vista->tieneRecursosGraficos()) estadoVisible->setText(QStringLiteral("Recursos visuales pendientes · WASD / Espacio / E"));
}

void VentanaPrincipal::actualizarPanel()
{
    const auto* scooby=controlador->obtenerScooby();
    if (!scooby) return;
    const auto& recursos=controlador->obtenerRecursos();
    panel->actualizarDatosEnPantalla({static_cast<int>(std::ceil(controlador->obtenerReloj().obtenerSegundosRestantes())),
        static_cast<int>(recursos.obtenerProvisionesActuales()),static_cast<int>(recursos.obtenerProvisionesMaximas()),
        recursos.obtenerGemasDisponibles(),static_cast<int>(scooby->obtenerAlientoActual()*porcentajeMaximo/Scooby::alientoMaximoEnSegundos),
        recursos.obtenerOportunidadesDeAcusacionRestantes(),controlador->obtenerSemilla(),controlador->obtenerReloj().esDeNoche()});
    actualizarGuia();
}

void VentanaPrincipal::cambiarPantallaActiva(EtapaDelJuego etapa)
{
    limpiarTeclas();
    const bool jugable=etapaEsJugable();
    vista->establecerActividad(jugable);
    if (jugable || etapa==EtapaDelJuego::Pausa) {
        pantallas->setCurrentWidget(pantallaDePartida);
        estadoVisible->setText(etapa==EtapaDelJuego::Pausa?QStringLiteral("Partida pausada"):
            QStringLiteral("WASD · Espacio · E"));
        actualizarGuia();
        botonPausa->setText(etapa==EtapaDelJuego::Pausa?QStringLiteral("Reanudar"):QStringLiteral("Pausa"));
        if (jugable) {
            sonido->cambiarMusica(etapa==EtapaDelJuego::ClimaxTrampaArmada?QStringLiteral("persecucion"):QStringLiteral("exploracion"));
            setFocus(Qt::OtherFocusReason);
            setCursor(Qt::BlankCursor);
        } else unsetCursor();
    } else {
        unsetCursor();
        if (etapa==EtapaDelJuego::Victoria || etapa==EtapaDelJuego::Derrota) {
            pantallas->setCurrentWidget(pantallaDeFin);
            sonido->detenerMusica();
        } else {
            mostrarPerfil();
            pantallas->setCurrentWidget(menu);
            sonido->cambiarMusica(QStringLiteral("menu"));
        }
    }
}

void VentanaPrincipal::abrirLibreta()
{
    if (!etapaEsJugable() || controlador->hayConversacionAbierta()) return;
    controlador->pausarPartida();
    libreta->open();
}

void VentanaPrincipal::alternarPausa()
{
    if (controlador->hayConversacionAbierta() || libreta->isVisible()) return;
    if (etapaEsJugable()) controlador->pausarPartida();
    else if (controlador->obtenerEtapaActual()==EtapaDelJuego::Pausa) controlador->reanudarPartida();
}

void VentanaPrincipal::mostrarAcertijo(int codigo)
{
    const auto* caso=controlador->obtenerCaso();
    const auto* mision=caso?dynamic_cast<const MisionHablar*>(caso->obtenerMisionActual()):nullptr;
    if (!mision || mision->obtenerCodigoDeLaMision()!=codigo) return;
    QStringList opciones;
    for (const auto& opcion : mision->obtenerOpcionesDeRespuesta()) opciones.append(opcion);
    const int descartada=mision->obtenerIndiceDeLaOpcionDescartadaPorGema();
    dialogo->mostrarAcertijoConTresOpciones(codigo,QStringLiteral("Acertijo"),mision->obtenerPreguntaDelAcertijo(),opciones,
        controlador->obtenerRecursos().obtenerGemasDisponibles()>0 && descartada<0);
    if (descartada>=0) dialogo->descartarOpcion(descartada);
}

void VentanaPrincipal::alRecibirEventoVisualDesdeLogica(TipoDeEventoVisual evento,int serie)
{
    switch (evento) {
    case TipoDeEventoVisual::ObjetoRecogido:
    case TipoDeEventoVisual::PistaDescubierta: sonido->reproducirEfectoPuntual(QStringLiteral("recoger_objeto"));break;
    case TipoDeEventoVisual::ScoobyRalentizado:
    case TipoDeEventoVisual::AlertaGlobalActivada: sonido->reproducirEfectoPuntual(QStringLiteral("alerta_guardia"));break;
    case TipoDeEventoVisual::CanonImpactoCercano:
        vista->activarTemblor();sonido->reproducirEfectoPuntual(QStringLiteral("explosion_canon"));break;
    case TipoDeEventoVisual::CanonDisparado: sonido->reproducirEfectoPuntual(QStringLiteral("explosion_canon"));break;
    case TipoDeEventoVisual::TrampaArmada:
    case TipoDeEventoVisual::VillanoAtrapado: sonido->reproducirEfectoPuntual(QStringLiteral("engranajes_trampa"));break;
    case TipoDeEventoVisual::AcusacionAcertada:
        libreta->marcarSospechosoComoResuelto(serie);
        sonido->reproducirEfectoPuntual(QStringLiteral("redoble_acusacion"));break;
    case TipoDeEventoVisual::AcusacionFallida: sonido->reproducirEfectoPuntual(QStringLiteral("redoble_acusacion"));break;
    default: break;
    }
    actualizarGuia();
}

void VentanaPrincipal::mostrarResultado(bool victoria,const QString& motivo)
{
    if (libreta->isVisible()) libreta->reject();
    if (victoria && controlador->obtenerCaso() && !controlador->obtenerCaso()->esCasoDeTutorial()) {
        const auto& culpable=controlador->obtenerCaso()->obtenerCulpable();
        pantallaDeFin->mostrarResultadoDeVictoria(culpable.nombre,culpable.fraseAlSerDescubierto,
            QPixmap(rutaDeRetrato(culpable.claveDelRetrato,false)),static_cast<int>(std::ceil(controlador->obtenerSegundosJugados())),
            controlador->obtenerRecursos().obtenerOportunidadesDeAcusacionRestantes(),QStringLiteral("Caso resuelto"));
    } else pantallaDeFin->mostrarResultadoDeDerrota(motivo);
    pantallas->setCurrentWidget(pantallaDeFin);
}

void VentanaPrincipal::modificarTecla(int codigo,bool presionada)
{
    switch (codigo) {
    case Qt::Key_W:teclado.arriba=presionada;break;
    case Qt::Key_S:teclado.abajo=presionada;break;
    case Qt::Key_A:teclado.izquierda=presionada;break;
    case Qt::Key_D:teclado.derecha=presionada;break;
    case Qt::Key_Space:teclado.correrActivo=presionada;break;
    case Qt::Key_E:teclado.interactuarPresionado=presionada;break;
    default:return;
    }
    controlador->procesarEntradaTeclado(teclado);
}

void VentanaPrincipal::limpiarTeclas()
{
    teclado={};
    controlador->procesarEntradaTeclado(teclado);
}

bool VentanaPrincipal::event(QEvent* evento)
{
    if (!interfazInicializada) return QMainWindow::event(evento);
    if (evento->type()==QEvent::WindowDeactivate) limpiarTeclas();
    if (evento->type()==QEvent::KeyPress && esPantallaDePartida()) {
        auto* tecla=static_cast<QKeyEvent*>(evento);
        if (tecla->key()==Qt::Key_Tab) {
            if (!tecla->isAutoRepeat()) abrirLibreta();
            tecla->accept();
            return true;
        }
    }
    return QMainWindow::event(evento);
}

void VentanaPrincipal::keyPressEvent(QKeyEvent* evento)
{
    if (evento->key()==Qt::Key_F1 && !evento->isAutoRepeat()) {evento->accept();mostrarAyuda();return;}
    if (!esPantallaDePartida()) {QMainWindow::keyPressEvent(evento);return;}
    evento->accept();
    if (evento->isAutoRepeat()) return;
    if (evento->key()==Qt::Key_Escape) alternarPausa();
    else if (evento->key()==Qt::Key_Tab) abrirLibreta();
    else if (etapaEsJugable()) modificarTecla(evento->key(),true);
}

void VentanaPrincipal::keyReleaseEvent(QKeyEvent* evento)
{
    if (!esPantallaDePartida()) {QMainWindow::keyReleaseEvent(evento);return;}
    evento->accept();
    if (!evento->isAutoRepeat()) modificarTecla(evento->key(),false);
}

void VentanaPrincipal::closeEvent(QCloseEvent* evento)
{
    cerrando=true;
    limpiarTeclas();
    try {controlador->guardarPerfilAlSalir();}
    catch (const std::exception& error) {QMessageBox::warning(this,QStringLiteral("Guardado"),QString::fromUtf8(error.what()));}
    QMainWindow::closeEvent(evento);
}

void VentanaPrincipal::actualizarGuia()
{
    const auto estado=GuiaDelJugador::consultarEstado(*controlador);
    if (tituloDeGuia->text()!=estado.titulo) tituloDeGuia->setText(estado.titulo);
    if (instruccionDeGuia->text()!=estado.instruccion) instruccionDeGuia->setText(estado.instruccion);
    if (progresoDeGuia->text()!=estado.progreso) progresoDeGuia->setText(estado.progreso);
    vista->establecerObjetivoDeGuia(estado.objetivo);
}

void VentanaPrincipal::mostrarAyuda()
{
    if (controlador->hayConversacionAbierta() || libreta->isVisible()) return;
    const bool estabaJugando=etapaEsJugable();
    if (estabaJugando) controlador->pausarPartida();
    QMessageBox ayuda(QMessageBox::Information,QStringLiteral("Cómo jugar · Guía del detective"),GuiaDelJugador::textoDeAyuda(),QMessageBox::Ok,this);
    ayuda.setTextFormat(Qt::PlainText);
    ayuda.exec();
    if (estabaJugando) controlador->reanudarPartida();
}
