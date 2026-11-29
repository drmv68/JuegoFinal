#ifndef ELEMENTO_DEL_MAPA_H
#define ELEMENTO_DEL_MAPA_H

#include "herramientas/tipos_espaciales.h"

class Mapa;

class ElementoDelMapaBase {
public:
    static constexpr double mitadDeDimension = 0.5;
    static constexpr double segundosMaximosPorCuadro = 0.05;
    ElementoDelMapaBase(double posicionInicialX, double posicionInicialY, double anchoInicial, double altoInicial);
    virtual ~ElementoDelMapaBase() = default;
    ElementoDelMapaBase(const ElementoDelMapaBase&) = delete;
    ElementoDelMapaBase& operator=(const ElementoDelMapaBase&) = delete;
    virtual void avanzarUnCuadro(double segundosTranscurridos) = 0;
    CoordenadaCasilla obtenerCasillaActual() const;
    bool colisionaCon(const ElementoDelMapaBase& otroElemento) const;
    double calcularOrdenDeDibujo() const { return posicionX + posicionY; }
    int obtenerNumeroDeSerie() const { return numeroDeSerie; }
    double obtenerPosicionX() const { return posicionX; }
    double obtenerPosicionY() const { return posicionY; }
    DireccionMirada obtenerDireccionMirada() const { return direccionMirada; }
    bool obtenerEstaActivo() const { return estaActivo; }
    bool obtenerEsVisible() const { return estaActivo && esVisible; }
    void establecerDireccionMirada(DireccionMirada direccion) { direccionMirada = direccion; }
    void establecerActivo(bool activo) { estaActivo = activo; }
    void establecerVisible(bool visible) { esVisible = visible; }
    void establecerPosicion(double nuevaPosicionX, double nuevaPosicionY);
    bool cabeEnPosicion(double destinoX, double destinoY, const Mapa& mapa, bool puedeEntrarAZonasRestringidas) const;

protected:
    double posicionX;
    double posicionY;
    double anchoDeColision;
    double altoDeColision;
    DireccionMirada direccionMirada = DireccionMirada::Sur;
    bool estaActivo = true;
    bool esVisible = true;
    static double acotarTiempoDeCuadro(double segundosTranscurridos);
    void orientarSegunDesplazamiento(double desplazamientoX, double desplazamientoY);
    bool moverValidandoPorEjes(double desplazamientoX, double desplazamientoY, const Mapa& mapa, bool puedeEntrarAZonasRestringidas);

private:
    static int ultimoNumeroDeSerieAsignado;
    static int asignarNumeroDeSerie();
    const int numeroDeSerie;
};

#endif
