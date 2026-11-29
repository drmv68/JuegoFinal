#include "ventana_principal.h"
#include "escena/vista_del_juego.h"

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
    auto* botonNoche = new QPushButton(QStringLiteral("Noche"), pantallaInicial);
    botonNoche->setCheckable(true);
    connect(botonNoche, &QPushButton::toggled, cuadricula, [cuadricula](bool noche) {
        cuadricula->establecerAtmosfera(noche ? oscuridadDePrueba : 0.0, false);
        cuadricula->activarTransicion();
    });
    auto* botonTemblor = new QPushButton(QStringLiteral("Temblor"), pantallaInicial);
    connect(botonTemblor, &QPushButton::clicked, cuadricula, &VistaDelJuego::activarTemblor);
    auto* controles = new QHBoxLayout;
    controles->addWidget(botonNoche);
    controles->addWidget(botonTemblor);
    auto* botonSalir = new QPushButton(QStringLiteral("Salir"), pantallaInicial);
    distribucion->addWidget(titulo);
    distribucion->addWidget(descripcion);
    distribucion->addWidget(cuadricula, 1);
    distribucion->addLayout(controles);
    distribucion->addWidget(botonSalir);
    connect(botonSalir, &QPushButton::clicked, this, &QWidget::close);
    agregarPantalla(pantallaInicial);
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
