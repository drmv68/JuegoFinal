#ifndef VISTA_DEL_JUEGO_H
#define VISTA_DEL_JUEGO_H

#include <QWidget>
#include <QColor>
#include <QPixmap>
#include <QTimer>
#include <QJsonObject>
#include <vector>
#include <array>
#include "proyeccion_isometrica.h"
#include "animador_de_sprites.h"
#include "efectos/capa_de_luz.h"
#include "efectos/temblor_y_transiciones.h"
#include "mapa/mapa.h"
#include "paneles/guia_del_jugador.h"

class ControladorDelJuego;
class QPainter;

struct ElementoVisualOrdenable {
    double ordenDeDibujo;
    QPointF posicionEnPantalla;
    const QPixmap* textura;
    QPointF anclaje;
    double escala;
    double opacidad;
    QColor colorProvisional;
    IconoSobreLaCabeza iconoSuperior = IconoSobreLaCabeza::Ninguno;
    int numeroDeSerie = 0;
};

class VistaDelJuego final : public QWidget {
public:
    explicit VistaDelJuego(QWidget* padre=nullptr);
    void establecerControlador(const ControladorDelJuego* controlador);
    void cargarNivelVisual(int numeroDeNivel);
    void establecerActividad(bool activa);
    void activarTemblor();
    void establecerObjetivoDeGuia(const ObjetivoDeGuia& objetivo);
    void activarTransicion();
    bool tieneRecursosGraficos() const;
    std::size_t obtenerCantidadDeDecoraciones() const { return decoracionesDelNivel.size(); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    static constexpr int alcanceHorizontalDeCamara=9;
    static constexpr int alcanceVerticalDeCamara=7;
    static constexpr int intervaloVisualEnMilisegundos=16;
    static constexpr std::size_t capacidadDeDibujo=512;
    static constexpr int cantidadDeVariantesDePared=16;
    static constexpr std::size_t cantidadDeTexturasDeArquitectura=9;
    static constexpr std::size_t capacidadDeDecoraciones=32;
    static constexpr double anclajeVerticalDeParedModular=64.0;
    static constexpr double anclajeVerticalDeTerrenoElevado=72.0;
    static constexpr double mitad=0.5;
    static constexpr int opacidadMaxima=255;
    static constexpr double escalaDeObjeto=0.65;
    static constexpr double escalaDeCanon=0.7;
    static constexpr double escalaDeLampara=0.34375;
    static constexpr double alturaDelPivoteEnPixeles=100.0;
    static constexpr double gradosPorRadian=57.29577951308232;
    static constexpr double radioDeImpacto=1.0;
    static constexpr double tamanoDeIcono=24.0;
    static constexpr double anchoDeRotuloDeGuia=164.0;
    static constexpr double altoDeRotuloDeGuia=24.0;
    static constexpr double margenDeGuia=5.0;
    static constexpr double alturaDeRotuloPersonaje=100.0;
    static constexpr double alturaDeRotuloLampara=128.0;
    static constexpr double alturaDeRotuloSuelo=40.0;
    static constexpr double longitudDePunta=7.0;

    struct TerrenoVisual {
        const QPixmap* texturaElevada=nullptr;
        QPointF anclaje;
    };
    struct TexturaDeArquitectura {
        QString clave;
        QPixmap imagen;
        QPointF anclaje;
    };
    struct DecoracionVisual {
        CoordenadaCasilla casilla;
        const TexturaDeArquitectura* textura;
        double escala;
    };
    std::array<TexturaDeArquitectura,cantidadDeTexturasDeArquitectura> texturasDeArquitectura;
    std::vector<DecoracionVisual> decoracionesDelNivel;
    QJsonObject configuracionVisual;
    void precargarArquitectura();
    void prepararDecoracionesDelNivel(const Mapa& mapa);
    const ControladorDelJuego* controladorObservado=nullptr;
    ObjetivoDeGuia objetivoDeGuia;
    int nivelActual=0;
    int primeraColumna=0,ultimaColumna=-1,primeraFila=0,ultimaFila=-1;
    bool simulacionActiva=false;
    QPointF centroFijo;
    ProyeccionIsometrica proyeccion;
    AnimadorDeSprites animador;
    CapaDeLuz capaDeLuz;
    TemblorYTransiciones efectos;
    QTimer temporizadorVisual;
    std::vector<TerrenoVisual> cacheDeTerreno;
    std::vector<ElementoVisualOrdenable> listaDeElementosVisibles;
    QPixmap suelo,adoquin,agua,pared,arbusto;
    std::array<QPixmap,cantidadDeVariantesDePared> paredesModulares;
    std::array<QPixmap,9> texturasDeObjeto;
    std::array<QPixmap,5> texturasDeEvidencia;
    std::array<QPixmap,4> iconosDeEstado;
    std::array<QPixmap,4> trampasActivadas;
    QPixmap soportePendulo,canon;
    void precargarTexturas();
    void actualizarPosicionDeCamara();
    void pintarSueloYCapasDeBloqueo(QPainter& pintor);
    void pintarAdvertenciasDeCanonesYTrampa(QPainter& pintor);
    void recolectarYOrdenarElementosVisibles();
    void pintarElementosOrdenadosPorProfundidad(QPainter& pintor);
    bool posicionVisible(double x,double y) const;
    void agregarElemento(ElementoVisualOrdenable elemento);
    void pintarLampara(QPainter& pintor);
    void pintarObjetivoDeGuia(QPainter& pintor);
    static void pintarTextura(QPainter& pintor,const QPixmap& textura,QPointF posicion,QPointF anclaje,double escala=1.0);
};

#endif
