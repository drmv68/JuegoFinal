#include "ventana_principal.h"
#include "escena/vista_del_juego.h"
#include "paneles/panel_de_datos.h"
#include "paneles/libreta_del_investigador.h"
#include "paneles/cuadro_de_dialogo.h"
#include "menus/menu_principal.h"
#include "menus/selector_de_nivel_y_dificultad.h"
#include "menus/galeria_de_villanos.h"
#include "menus/pantalla_de_fin.h"

#include <QCloseEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
constexpr int anchoInicialDeVentana = 960;
constexpr int altoInicialDeVentana = 640;
constexpr int anchoMinimoDeVentana = 640;
constexpr int altoMinimoDeVentana = 480;
constexpr int anchoDeMapaDePrueba = 12;
constexpr int altoDeMapaDePrueba = 10;
constexpr int margenDelContenedor = 24;
constexpr int espaciadoDelContenedor = 12;
constexpr double oscuridadDePrueba = 0.85;
}

VentanaPrincipal::VentanaPrincipal(QWidget* padre)
    : QMainWindow(padre), pantallas(new QStackedWidget(this))
{
    setWindowTitle(QStringLiteral("Scooby-Doo en Cartagena"));
    resize(anchoInicialDeVentana, altoInicialDeVentana);
    setMinimumSize(anchoMinimoDeVentana, altoMinimoDeVentana);
    setCentralWidget(pantallas);

    auto* pantallaInicial = new QWidget(pantallas);
    auto* distribucion = new QVBoxLayout(pantallaInicial);
    distribucion->setContentsMargins(margenDelContenedor, margenDelContenedor,
                                    margenDelContenedor, margenDelContenedor);
    distribucion->setSpacing(espaciadoDelContenedor);
    auto* titulo = new QLabel(QStringLiteral("Scooby-Doo en Cartagena"), pantallaInicial);
    titulo->setAlignment(Qt::AlignCenter);
    auto* descripcion = new QLabel(QStringLiteral("Demostración técnica de escena • Mapa y personajes provisionales"),
                                  pantallaInicial);
    descripcion->setAlignment(Qt::AlignCenter);
    auto* cuadricula = new VistaDelJuego(pantallaInicial);
    QVector<CasillaVisual> casillas;
    casillas.reserve(anchoDeMapaDePrueba * altoDeMapaDePrueba);
    for (int fila = 0; fila < altoDeMapaDePrueba; ++fila) {
        for (int columna = 0; columna < anchoDeMapaDePrueba; ++columna) {
            const bool borde = fila == 0 || columna == 0 || fila == altoDeMapaDePrueba - 1
                            || columna == anchoDeMapaDePrueba - 1;
            const bool camino = fila == altoDeMapaDePrueba / 2 || columna == anchoDeMapaDePrueba / 2;
            casillas.append(CasillaVisual{QColor(borde ? "#45685e" : camino ? "#b79b70" : "#758653"), borde, {}});
        }
    }
    cuadricula->establecerMapa(anchoDeMapaDePrueba, altoDeMapaDePrueba, casillas);
    cuadricula->establecerCamara(QPointF(6, 5), false);
    cuadricula->establecerPosicionDeScooby(QPointF(6.5, 5.5));
    cuadricula->establecerElementos({
        {QPointF(6.5, 5.5), 0.0, 1.0, QColor("#c9894e"), {}, 12.0, true},
        {QPointF(4.5, 5.5), 0.0, 1.0, QColor("#c4b4e2"), {}, 10.0, true},
        {QPointF(7.5, 3.5), 0.0, 1.0, QColor("#d0c272"), {}, 11.0, true}
    });
    cuadricula->establecerAvisos({{QPointF(8.5, 6.5), QColor(200, 65, 55, 90), 1.0}});
    auto* panel = new PanelDeDatos(pantallaInicial);
    const DatosVisualesDePartida datosDeDemostracion{185, 72, 100, 2, 85, 3, 48291, false};
    panel->actualizarDatosEnPantalla(datosDeDemostracion);
    auto* libreta = new LibretaDelInvestigador(this);
    libreta->agregarAnotacionDePista(QStringLiteral("Pista de demostración: una huella cerca del patio."), false);
    libreta->agregarAnotacionDePista(QStringLiteral("Un testigo menciona una sombra."), true);
    libreta->establecerSospechosos({
        {1, QStringLiteral("Sospechoso A"), QStringLiteral("Ficha de prueba"), QStringLiteral("Rasgos provisionales"), false, false},
        {2, QStringLiteral("Sospechoso B"), QStringLiteral("Ficha de prueba"), QStringLiteral("Rasgos provisionales"), true, false}
    });
    auto* dialogo = new CuadroDeDialogo(this);
    auto* botonLibreta = new QPushButton(QStringLiteral("Libreta"), pantallaInicial);
    connect(botonLibreta, &QPushButton::clicked, libreta, &QDialog::open);
    connect(this, &VentanaPrincipal::alSolicitarLibreta, libreta, &QDialog::open);
    auto* botonDialogo = new QPushButton(QStringLiteral("Diálogo"), pantallaInicial);
    connect(botonDialogo, &QPushButton::clicked, dialogo, [dialogo] {
        dialogo->mostrarConversacionSimple(QStringLiteral("Velma"), QString(),
            QStringLiteral("Esta es una conversación de demostración. Las pistas reales llegarán desde la lógica."));
    });
    auto* botonAcertijo = new QPushButton(QStringLiteral("Acertijo"), pantallaInicial);
    connect(botonAcertijo, &QPushButton::clicked, dialogo, [dialogo] {
        dialogo->mostrarAcertijoConTresOpciones(1, QStringLiteral("Velma"),
            QStringLiteral("Selecciona una opción de prueba."),
            {QStringLiteral("Opción A"), QStringLiteral("Opción B"), QStringLiteral("Opción C")}, true);
    });
    auto* botonNoche = new QPushButton(QStringLiteral("Noche"), pantallaInicial);
    botonNoche->setCheckable(true);
    connect(botonNoche, &QPushButton::toggled, cuadricula, [cuadricula](bool noche) {
        cuadricula->establecerAtmosfera(noche ? oscuridadDePrueba : 0.0, false);
        cuadricula->activarTransicion();
    });
    auto* botonTemblor = new QPushButton(QStringLiteral("Temblor"), pantallaInicial);
    connect(botonTemblor, &QPushButton::clicked, cuadricula, &VistaDelJuego::activarTemblor);
    connect(botonNoche, &QPushButton::toggled, panel, [panel, datosDeDemostracion](bool noche) {
        auto datos = datosDeDemostracion;
        datos.esDeNoche = noche;
        panel->actualizarDatosEnPantalla(datos);
    });
    auto* controles = new QHBoxLayout;
    controles->addWidget(botonLibreta);
    controles->addWidget(botonDialogo);
    controles->addWidget(botonAcertijo);
    controles->addWidget(botonNoche);
    controles->addWidget(botonTemblor);
    auto* botonSalir = new QPushButton(QStringLiteral("Salir"), pantallaInicial);
    distribucion->addWidget(titulo);
    distribucion->addWidget(descripcion);
    distribucion->addWidget(panel);
    distribucion->addWidget(cuadricula, 1);
    distribucion->addLayout(controles);
    distribucion->addWidget(botonSalir);
    connect(botonSalir, &QPushButton::clicked, this, &QWidget::close);
    auto* menu = new MenuPrincipal(pantallas);
    auto* selector = new SelectorDeNivelYDificultad(pantallas);
    auto* galeria = new GaleriaDeVillanos(pantallas);
    auto* pantallaDeFin = new PantallaDeFin(pantallas);
    const int indiceMenu = agregarPantalla(menu);
    const int indiceSelector = agregarPantalla(selector);
    const int indiceGaleria = agregarPantalla(galeria);
    agregarPantalla(pantallaDeFin);
    const int indiceDemostracion = agregarPantalla(pantallaInicial);
    connect(menu, &MenuPrincipal::alPulsarBotonJugar, this, [this, indiceSelector] {
        cambiarPantallaActiva(indiceSelector);
    });
    connect(menu, &MenuPrincipal::alSolicitarGaleria, this, [this, indiceGaleria] {
        cambiarPantallaActiva(indiceGaleria);
    });
    connect(menu, &MenuPrincipal::alSolicitarSalida, this, &QWidget::close);
    connect(selector, &SelectorDeNivelYDificultad::alSolicitarVolver, this, [this, indiceMenu] {
        cambiarPantallaActiva(indiceMenu);
    });
    connect(selector, &SelectorDeNivelYDificultad::alSolicitarDemostracion, this, [this, indiceDemostracion] {
        cambiarPantallaActiva(indiceDemostracion);
    });
    connect(galeria, &GaleriaDeVillanos::alSolicitarVolver, this, [this, indiceMenu] {
        cambiarPantallaActiva(indiceMenu);
    });
    connect(pantallaDeFin, &PantallaDeFin::alSolicitarReintentar, this, [this, indiceSelector] {
        cambiarPantallaActiva(indiceSelector);
    });
    connect(pantallaDeFin, &PantallaDeFin::alSolicitarVolverAlMenu, this, [this, indiceMenu] {
        cambiarPantallaActiva(indiceMenu);
    });
    botonSalir->setText(QStringLiteral("Volver al menú"));
    disconnect(botonSalir, &QPushButton::clicked, this, &QWidget::close);
    connect(botonSalir, &QPushButton::clicked, this, [this, indiceMenu] {
        cambiarPantallaActiva(indiceMenu);
    });
    cambiarPantallaActiva(indiceMenu);
}

int VentanaPrincipal::agregarPantalla(QWidget* pantalla)
{
    return pantalla ? pantallas->addWidget(pantalla) : -1;
}

void VentanaPrincipal::cambiarPantallaActiva(int indice)
{
    if (indice >= 0 && indice < pantallas->count()) {
        liberarTeclasPresionadas();
        pantallas->setCurrentIndex(indice);
        if (entradaDePartidaHabilitada)
            setFocus();
    }
}

void VentanaPrincipal::habilitarEntradaDePartida(bool habilitada)
{
    liberarTeclasPresionadas();
    entradaDePartidaHabilitada = habilitada;
    if (habilitada)
        setFocus();
}

bool VentanaPrincipal::event(QEvent* evento)
{
    if (evento->type() == QEvent::WindowDeactivate)
        liberarTeclasPresionadas();

    if (entradaDePartidaHabilitada && evento->type() == QEvent::KeyPress) {
        auto* tecla = static_cast<QKeyEvent*>(evento);
        if (tecla->key() == Qt::Key_Tab) {
            if (!tecla->isAutoRepeat())
                emit alSolicitarLibreta();
            tecla->accept();
            return true;
        }
    }
    return QMainWindow::event(evento);
}

void VentanaPrincipal::keyPressEvent(QKeyEvent* evento)
{
    if (!entradaDePartidaHabilitada) {
        QMainWindow::keyPressEvent(evento);
        return;
    }
    evento->accept();
    if (evento->isAutoRepeat())
        return;

    const int codigo = evento->key();
    if (codigo == Qt::Key_Escape) {
        emit alSolicitarPausaOReanudacion();
        return;
    }
    if (codigo == Qt::Key_Tab) {
        emit alSolicitarLibreta();
        return;
    }
    if (!teclasPresionadas.contains(codigo)) {
        teclasPresionadas.insert(codigo);
        emit alPresionarTecla(codigo);
    }
}

void VentanaPrincipal::keyReleaseEvent(QKeyEvent* evento)
{
    if (!entradaDePartidaHabilitada) {
        QMainWindow::keyReleaseEvent(evento);
        return;
    }
    evento->accept();
    if (!evento->isAutoRepeat() && teclasPresionadas.remove(evento->key()))
        emit alLiberarTecla(evento->key());
}

void VentanaPrincipal::liberarTeclasPresionadas()
{
    const auto teclas = teclasPresionadas;
    teclasPresionadas.clear();
    for (int codigo : teclas)
        emit alLiberarTecla(codigo);
}

void VentanaPrincipal::closeEvent(QCloseEvent* evento)
{
    liberarTeclasPresionadas();
    emit alSolicitarGuardarPerfil();
    QMainWindow::closeEvent(evento);
}
