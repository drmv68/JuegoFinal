#include "ventana_principal.h"
#include "escena/proyeccion_isometrica.h"

#include <QCloseEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
constexpr int anchoInicialDeVentana = 960;
constexpr int altoInicialDeVentana = 640;
constexpr int anchoMinimoDeVentana = 640;
constexpr int altoMinimoDeVentana = 480;
constexpr int ladoDeCuadriculaDePrueba = 8;
constexpr int margenSuperiorDeCuadricula = 24;
constexpr int margenDelContenedor = 24;
constexpr int espaciadoDelContenedor = 12;

class CuadriculaDePrueba final : public QWidget {
public:
    using QWidget::QWidget;

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter pintor(this);
        pintor.setRenderHint(QPainter::Antialiasing);
        pintor.fillRect(rect(), QColor("#122126"));
        ProyeccionIsometrica proyeccion(QPointF(width() / 2.0, margenSuperiorDeCuadricula));
        pintor.setPen(QColor("#506b62"));

        for (int fila = 0; fila < ladoDeCuadriculaDePrueba; ++fila) {
            for (int columna = 0; columna < ladoDeCuadriculaDePrueba; ++columna) {
                const bool esBorde = fila == 0 || columna == 0
                    || fila == ladoDeCuadriculaDePrueba - 1
                    || columna == ladoDeCuadriculaDePrueba - 1;
                pintor.setBrush(esBorde ? QColor("#344e48") : QColor("#b69a6c"));
                pintor.drawPolygon(proyeccion.obtenerRomboDeCasilla(columna, fila));
            }
        }
    }
};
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
    auto* descripcion = new QLabel(QStringLiteral("Vista técnica de la proyección isométrica 64 × 32.\n"
                                                  "La lógica y los recursos del juego aún no están conectados."),
                                  pantallaInicial);
    descripcion->setAlignment(Qt::AlignCenter);
    auto* cuadricula = new CuadriculaDePrueba(pantallaInicial);
    auto* botonSalir = new QPushButton(QStringLiteral("Salir"), pantallaInicial);
    distribucion->addWidget(titulo);
    distribucion->addWidget(descripcion);
    distribucion->addWidget(cuadricula, 1);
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
