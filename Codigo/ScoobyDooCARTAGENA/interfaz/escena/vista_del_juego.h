#ifndef VISTA_DEL_JUEGO_H
#define VISTA_DEL_JUEGO_H
#include <QWidget>
#include <QColor>
#include <QPixmap>
#include <QVector>
#include <QTimer>
#include <QPainterPath>
#include <vector>
#include "proyeccion_isometrica.h"
#include "../efectos/capa_de_luz.h"
#include "../efectos/temblor_y_transiciones.h"

struct CasillaVisual {
    QColor colorDelSuelo;
    bool pasoBloqueado = false;
    QPixmap textura;
};

struct ElementoVisual {
    QPointF posicion;
    double alturaZ = 0.0;
    double opacidad = 1.0;
    QColor colorProvisional;
    QPixmap imagen;
    double ordenDeDibujo = 0.0;
    bool visible = true;
};

struct AvisoVisual {
    QPointF posicion;
    QColor color;
    double radioEnCasillas = 1.0;
};

class VistaDelJuego final : public QWidget {
public:
    explicit VistaDelJuego(QWidget* padre = nullptr);
    bool establecerMapa(int ancho, int alto, const QVector<CasillaVisual>& casillas);
    void establecerElementos(const QVector<ElementoVisual>& elementos);
    void establecerAvisos(const QVector<AvisoVisual>& avisos);
    void establecerCamara(const QPointF& posicion, bool seguirPersonaje);
    void establecerPosicionDeScooby(const QPointF& posicion);
    void establecerAtmosfera(double oscuridad, bool niebla);
    void activarTemblor();
    void activarTransicion();
protected:
    void paintEvent(QPaintEvent* evento) override;
private:
    static constexpr int alcanceHorizontalDeCamara = 9;
    static constexpr int alcanceVerticalDeCamara = 7;
    static constexpr int intervaloVisualEnMilisegundos = 16;
    static constexpr int opacidadMaxima = 255;
    static constexpr double anchoDeMarcador = 22.0;
    static constexpr double altoDeMarcador = 30.0;
    static constexpr double mitad = 0.5;
    static constexpr int cantidadDeVerticesDelRombo = 4;

    void iniciarEfectos();
    int anchoDelMapa = 0;
    int altoDelMapa = 0;
    QVector<CasillaVisual> casillasDelMapa;
    QVector<ElementoVisual> elementosDelMapa;
    std::vector<qsizetype> listaTemporalDeDibujo;
    QPainterPath recorteDelRombo;
    QVector<AvisoVisual> avisosDelMapa;
    QPointF centroDeCamara;
    QPointF posicionDeScooby;
    bool camaraSeguidora = false;
    bool hayNiebla = false;
    double factorDeOscuridad = 0.0;
    ProyeccionIsometrica proyeccion;
    CapaDeLuz capaDeLuz;
    TemblorYTransiciones efectos;
    QTimer temporizadorVisual;
};
#endif
