#ifndef OBJETO_DEL_ESCENARIO_H
#define OBJETO_DEL_ESCENARIO_H

#include "personajes/elemento_del_mapa.h"
#include "fisicas/movimiento.h"
#include <memory>

class Scooby;
class PenduloAmortiguado;
class TiroParabolico;

enum class CategoriaDeObjeto : uint8_t {
    PistaDeLugar, EvidenciaDeSospechoso, MarcaEnSuelo, ProvisionDeSuministro,
    FrutaSprintInfinito, GemaDeIntercambio, RelojTiempoExtra, LamparaOscilante, BalaDeCanon
};

class ObjetoDelEscenario final : public ElementoDelMapaBase {
public:
    static constexpr double segundosDeVidaPermanente = -1.0;
    static constexpr double segundosDeVidaDelRelojExtra = 6.5;
    static constexpr double segundosDeVidaDeLaFruta = 12.0;
    static constexpr double segundosDeVidaDeLaProvision = 20.0;
    static constexpr double distanciaParaRevelarMarcaEnCasillas = 2.0;
    static constexpr double dimensionDeColision = 0.60;
    static constexpr int codigoSinAsignar = -1;

    ObjetoDelEscenario(CategoriaDeObjeto categoriaObjeto, double posicionInicialX, double posicionInicialY);
    void avanzarUnCuadro(double segundosTranscurridos) override;
    void asignarMovimientoMatematico(std::unique_ptr<MovimientoBase> nuevoMovimiento);
    void establecerSegundosDeVidaRestante(double segundos);
    bool esRecolectablePorScooby() const;
    bool marcarComoRecolectado();
    void revelarSiScoobyEstaCerca(const Scooby& scooby, bool esDeNoche = false, double radioDeLinterna = 0.0);
    void establecerMarcaRequiereLinterna(bool requiere) { marcaRequiereLinterna = requiere; }
    CoordenadaFisicaTresEjes obtenerPuntoDeImpactoPrevisto() const;
    double obtenerProgresoDeVueloNormalizado() const;
    bool estaLamparaEnAnguloMaximo() const;
    double obtenerAnguloDeLampara() const;
    bool obtuvoImpactoDeCanon() const;
    CategoriaDeObjeto obtenerCategoria() const { return categoria; }
    bool obtenerFueRecolectado() const { return fueRecolectado; }
    double obtenerSegundosDeVidaRestante() const { return segundosDeVidaRestante; }
    double obtenerAlturaZ() const { return alturaZ; }
    double obtenerAnclajeX() const { return anclajeX; }
    double obtenerAnclajeY() const { return anclajeY; }
    int obtenerCodigoDeEvidencia() const { return codigoDeEvidencia; }
    int obtenerCodigoDeLaMisionAsociada() const { return codigoDeLaMisionAsociada; }
    void establecerCodigoDeEvidencia(int codigo) { codigoDeEvidencia = codigo; }
    void establecerCodigoDeLaMisionAsociada(int codigo) { codigoDeLaMisionAsociada = codigo; }
    const MovimientoBase* obtenerMovimientoMatematico() const { return movimientoMatematico.get(); }

private:
    CategoriaDeObjeto categoria;
    bool fueRecolectado = false;
    bool marcaRequiereLinterna = false;
    double segundosDeVidaRestante = segundosDeVidaPermanente;
    double alturaZ = 0.0;
    const double anclajeX;
    const double anclajeY;
    int codigoDeEvidencia = codigoSinAsignar;
    int codigoDeLaMisionAsociada = codigoSinAsignar;
    std::unique_ptr<MovimientoBase> movimientoMatematico;
    const PenduloAmortiguado* penduloObservado = nullptr;
    const TiroParabolico* proyectilObservado = nullptr;
};

#endif
