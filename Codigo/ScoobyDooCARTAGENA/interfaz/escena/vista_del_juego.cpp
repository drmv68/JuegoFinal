#include "vista_del_juego.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

VistaDelJuego::VistaDelJuego(QWidget* padre) : QWidget(padre)
{
    const double semiancho = ProyeccionIsometrica::anchoDeCasillaEnPixeles * mitad;
    const double semialto = ProyeccionIsometrica::altoDeCasillaEnPixeles * mitad;
    recorteDelRombo.moveTo(0.0, 0.0);
    recorteDelRombo.lineTo(semiancho, semialto);
    recorteDelRombo.lineTo(0.0, semialto + semialto);
    recorteDelRombo.lineTo(-semiancho, semialto);
    recorteDelRombo.closeSubpath();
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
    listaTemporalDeDibujo.reserve(static_cast<std::size_t>(elementos.size()));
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
    const QPen bordeDelSuelo(QColor("#536b63"));
    const QColor veloDeBloqueo(70, 75, 85, 145);
    const double semiancho = ProyeccionIsometrica::anchoDeCasillaEnPixeles * mitad;
    const double semialto = ProyeccionIsometrica::altoDeCasillaEnPixeles * mitad;
    const QRectF areaDeTextura(-semiancho, 0.0,
                             ProyeccionIsometrica::anchoDeCasillaEnPixeles,
                             ProyeccionIsometrica::altoDeCasillaEnPixeles);
    for (int fila = primeraFila; fila <= ultimaFila; ++fila) {
        for (int columna = primeraColumna; columna <= ultimaColumna; ++columna) {
            const auto& casilla = casillasDelMapa.at(fila * anchoDelMapa + columna);
            const QPointF origen = proyeccion.proyectar(columna, fila);
            const QPointF vertices[cantidadDeVerticesDelRombo] = {
                origen, origen + QPointF(semiancho, semialto),
                origen + QPointF(0.0, semialto + semialto),
                origen + QPointF(-semiancho, semialto)
            };
            pintor.setPen(bordeDelSuelo);
            pintor.setBrush(casilla.colorDelSuelo);
            pintor.drawPolygon(vertices, cantidadDeVerticesDelRombo);
            if (!casilla.textura.isNull()) {
                pintor.save();
                pintor.translate(origen);
                pintor.setClipPath(recorteDelRombo);
                pintor.drawPixmap(areaDeTextura, casilla.textura, QRectF(casilla.textura.rect()));
                pintor.restore();
            }
            if (casilla.pasoBloqueado) {
                pintor.setPen(Qt::NoPen);
                pintor.setBrush(veloDeBloqueo);
                pintor.drawPolygon(vertices, cantidadDeVerticesDelRombo);
            }
        }
    }
    pintor.setPen(Qt::NoPen);

    for (const auto& aviso : avisosDelMapa) {
        const QPointF pixel = proyeccion.proyectar(aviso.posicion.x(), aviso.posicion.y());
        pintor.setBrush(aviso.color);
        pintor.drawEllipse(pixel, aviso.radioEnCasillas * ProyeccionIsometrica::anchoDeCasillaEnPixeles * mitad,
                          aviso.radioEnCasillas * ProyeccionIsometrica::altoDeCasillaEnPixeles * mitad);
    }
    listaTemporalDeDibujo.clear();
    for (qsizetype indice = 0; indice < elementosDelMapa.size(); ++indice) {
        const auto& elemento = elementosDelMapa.at(indice);
        if (!elemento.visible || elemento.posicion.x() < primeraColumna
            || elemento.posicion.x() >= ultimaColumna + 1
            || elemento.posicion.y() < primeraFila || elemento.posicion.y() >= ultimaFila + 1) continue;
        listaTemporalDeDibujo.push_back(indice);
    }
    std::sort(listaTemporalDeDibujo.begin(), listaTemporalDeDibujo.end(),
              [this](qsizetype primero, qsizetype segundo) {
        const double ordenPrimero = elementosDelMapa.at(primero).ordenDeDibujo;
        const double ordenSegundo = elementosDelMapa.at(segundo).ordenDeDibujo;
        if (ordenPrimero < ordenSegundo) return true;
        if (ordenSegundo < ordenPrimero) return false;
        return primero < segundo;
    });
    for (const qsizetype indice : listaTemporalDeDibujo) {
        const auto& elemento = elementosDelMapa.at(indice);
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
