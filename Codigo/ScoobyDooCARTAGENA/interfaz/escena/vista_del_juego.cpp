#include "vista_del_juego.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

namespace {
constexpr int alcanceHorizontalDeCamara = 9;
constexpr int alcanceVerticalDeCamara = 7;
constexpr int intervaloVisualEnMilisegundos = 16;
constexpr int opacidadMaxima = 255;
constexpr double anchoDeMarcador = 22.0;
constexpr double altoDeMarcador = 30.0;
constexpr double mitad = 0.5;
}

VistaDelJuego::VistaDelJuego(QWidget* padre) : QWidget(padre)
{
    temporizadorVisual.setInterval(intervaloVisualEnMilisegundos);
    connect(&temporizadorVisual, &QTimer::timeout, this, [this] {
        update();
        if (!efectos.hayEfectosActivos()) temporizadorVisual.stop();
    });
}

bool VistaDelJuego::establecerMapa(int ancho, int alto, const QVector<CasillaVisual>& casillas)
{
    if (ancho <= 0 || alto <= 0 || static_cast<qint64>(ancho) * alto != casillas.size())
        return false;
    anchoDelMapa = ancho;
    altoDelMapa = alto;
    casillasDelMapa = casillas;
    update();
    return true;
}

void VistaDelJuego::establecerElementos(const QVector<ElementoVisual>& elementos)
{
    elementosDelMapa = elementos;
    std::stable_sort(elementosDelMapa.begin(), elementosDelMapa.end(),
                     [](const ElementoVisual& primero, const ElementoVisual& segundo) {
                         return primero.ordenDeDibujo < segundo.ordenDeDibujo;
                     });
    update();
}

void VistaDelJuego::establecerAvisos(const QVector<AvisoVisual>& avisos)
{
    avisosDelMapa = avisos;
    update();
}

void VistaDelJuego::establecerCamara(const QPointF& posicion, bool seguirPersonaje)
{
    centroDeCamara = posicion;
    camaraSeguidora = seguirPersonaje;
    update();
}

void VistaDelJuego::establecerPosicionDeScooby(const QPointF& posicion)
{
    posicionDeScooby = posicion;
    update();
}

void VistaDelJuego::establecerAtmosfera(double oscuridad, bool niebla)
{
    factorDeOscuridad = std::clamp(oscuridad, 0.0, 1.0);
    hayNiebla = niebla;
    update();
}

void VistaDelJuego::iniciarEfectos()
{
    if (!temporizadorVisual.isActive()) temporizadorVisual.start();
    update();
}

void VistaDelJuego::activarTemblor()
{
    efectos.iniciarTemblor();
    iniciarEfectos();
}

void VistaDelJuego::activarTransicion()
{
    efectos.iniciarTransicion();
    iniciarEfectos();
}

void VistaDelJuego::paintEvent(QPaintEvent*)
{
    QPainter pintor(this);
    pintor.setRenderHint(QPainter::Antialiasing);
    pintor.fillRect(rect(), QColor("#122126"));
    const QPointF centro = camaraSeguidora ? posicionDeScooby : centroDeCamara;
    proyeccion.establecerOrigen(QPointF());
    const QPointF centroProyectado = proyeccion.proyectar(centro.x(), centro.y());
    proyeccion.establecerOrigen(QPointF(width() * mitad, height() * mitad)
                              - centroProyectado + efectos.obtenerDesplazamiento());
    const int columnaCentral = static_cast<int>(std::floor(centro.x()));
    const int filaCentral = static_cast<int>(std::floor(centro.y()));
    const int primeraColumna = std::max(0, columnaCentral - alcanceHorizontalDeCamara);
    const int ultimaColumna = std::min(anchoDelMapa - 1, columnaCentral + alcanceHorizontalDeCamara);
    const int primeraFila = std::max(0, filaCentral - alcanceVerticalDeCamara);
    const int ultimaFila = std::min(altoDelMapa - 1, filaCentral + alcanceVerticalDeCamara);
    pintor.setPen(QColor("#536b63"));
    for (int fila = primeraFila; fila <= ultimaFila; ++fila) {
        for (int columna = primeraColumna; columna <= ultimaColumna; ++columna) {
            const auto& casilla = casillasDelMapa.at(fila * anchoDelMapa + columna);
            const auto rombo = proyeccion.obtenerRomboDeCasilla(columna, fila);
            pintor.setBrush(casilla.colorDelSuelo);
            pintor.drawPolygon(rombo);
            if (!casilla.textura.isNull()) {
                pintor.save();
                QPainterPath recorte;
                recorte.addPolygon(rombo);
                pintor.setClipPath(recorte);
                pintor.drawPixmap(rombo.boundingRect(), casilla.textura, QRectF(casilla.textura.rect()));
                pintor.restore();
            }
        }
    }
    pintor.setPen(Qt::NoPen);
    pintor.setBrush(QColor(70, 75, 85, 145));
    for (int fila = primeraFila; fila <= ultimaFila; ++fila)
        for (int columna = primeraColumna; columna <= ultimaColumna; ++columna)
            if (casillasDelMapa.at(fila * anchoDelMapa + columna).pasoBloqueado)
                pintor.drawPolygon(proyeccion.obtenerRomboDeCasilla(columna, fila));

    for (const auto& aviso : avisosDelMapa) {
        const QPointF pixel = proyeccion.proyectar(aviso.posicion.x(), aviso.posicion.y());
        pintor.setBrush(aviso.color);
        pintor.drawEllipse(pixel, aviso.radioEnCasillas * ProyeccionIsometrica::anchoDeCasillaEnPixeles * mitad,
                          aviso.radioEnCasillas * ProyeccionIsometrica::altoDeCasillaEnPixeles * mitad);
    }
    for (const auto& elemento : elementosDelMapa) {
        if (!elemento.visible || elemento.posicion.x() < primeraColumna
            || elemento.posicion.x() >= ultimaColumna + 1
            || elemento.posicion.y() < primeraFila || elemento.posicion.y() >= ultimaFila + 1) continue;
        const QPointF pixel = proyeccion.proyectar(elemento.posicion.x(), elemento.posicion.y(), elemento.alturaZ);
        pintor.save();
        pintor.setOpacity(std::clamp(elemento.opacidad, 0.0, 1.0));
        if (!elemento.imagen.isNull()) {
            const QSizeF tamano = elemento.imagen.deviceIndependentSize();
            pintor.drawPixmap(QRectF(pixel.x() - tamano.width() * mitad, pixel.y() - tamano.height(),
                                    tamano.width(), tamano.height()), elemento.imagen, QRectF(elemento.imagen.rect()));
        } else {
            pintor.setBrush(elemento.colorProvisional);
            pintor.drawEllipse(QRectF(pixel.x() - anchoDeMarcador * mitad, pixel.y() - altoDeMarcador,
                                     anchoDeMarcador, altoDeMarcador));
        }
        pintor.restore();
    }
    capaDeLuz.dibujar(pintor, size(), proyeccion.proyectar(posicionDeScooby.x(), posicionDeScooby.y()),
                      factorDeOscuridad, hayNiebla);
    const double oscuridadDeTransicion = efectos.obtenerOscurecimiento();
    if (oscuridadDeTransicion > 0.0)
        pintor.fillRect(rect(), QColor(0, 0, 0, qRound(oscuridadDeTransicion * opacidadMaxima)));
}
