#ifndef PERSONAJE_NO_JUGABLE_H
#define PERSONAJE_NO_JUGABLE_H

#include "personajes/elemento_del_mapa.h"
#include "fisicas/movimiento.h"
#include <QString>
#include <memory>

enum class TipoRolDelPersonaje : uint8_t {
    CiudadanoInformativo, AmigoVelma, AmigoFred, AmigoShaggy, AmigoDaphne,
    SecuazVigilante, CentinelaAlmacen, VillanoFantasma
};

enum class IconoSobreLaCabeza : uint8_t {
    Ninguno, SignoDeInterrogacion, SignoDeExclamacion, AuraDeFuria
};

enum class ServicioDeAmigo : uint8_t {
    Ninguno, SoloConversacion, CambiarGemaPorProvisiones, RecibirEvidenciasDeVelma,
    DarIndicioSutil, OcultarAScooby
};

class PersonajeNoJugable final : public ElementoDelMapaBase {
public:
    static constexpr double dimensionDeColision = 0.70;
    static constexpr double velocidadBasePersonajeNoJugable = 3.0;
    static constexpr double distanciaToleranciaLlegada = 0.05;
    static constexpr double velocidadMaximaSegura = 1.0 / segundosMaximosPorCuadro;

    PersonajeNoJugable(TipoRolDelPersonaje rolAsignado, double posicionInicialX, double posicionInicialY);
    void avanzarUnCuadro(double segundosTranscurridos) override;
    void asignarMovimientoDeRecorrido(std::unique_ptr<MovimientoBase> nuevoMovimiento);
    void moverHacia(double destinoX, double destinoY, const Mapa& mapa, double segundosTranscurridos);
    void establecerVelocidadActualEnCasillasPorSegundo(double velocidad);
    void establecerPresencia(bool presente);
    TipoRolDelPersonaje obtenerRol() const { return rol; }
    IconoSobreLaCabeza obtenerIconoSobreLaCabeza() const { return iconoSobreLaCabeza; }
    void establecerIconoSobreLaCabeza(IconoSobreLaCabeza icono) { iconoSobreLaCabeza = icono; }
    ServicioDeAmigo obtenerServicioDisponible() const { return servicioDisponible; }
    void establecerServicioDisponible(ServicioDeAmigo servicio) { servicioDisponible = servicio; }
    double obtenerVelocidadActualEnCasillasPorSegundo() const { return velocidadActualEnCasillasPorSegundo; }
    CoordenadaCasilla obtenerDestinoActual() const { return destinoActual; }
    void establecerDestinoActual(CoordenadaCasilla destino) { destinoActual = destino; }
    const QString& obtenerClaveDeDialogo() const { return claveDeDialogo; }
    void establecerClaveDeDialogo(const QString& clave) { claveDeDialogo = clave; }
    bool obtenerEstaCaminando() const { return estaCaminando; }
    double obtenerTiempoDeAnimacion() const { return tiempoDeAnimacion; }

private:
    TipoRolDelPersonaje rol;
    std::unique_ptr<MovimientoBase> movimientoDeRecorrido;
    IconoSobreLaCabeza iconoSobreLaCabeza = IconoSobreLaCabeza::Ninguno;
    ServicioDeAmigo servicioDisponible = ServicioDeAmigo::Ninguno;
    double velocidadActualEnCasillasPorSegundo = velocidadBasePersonajeNoJugable;
    CoordenadaCasilla destinoActual;
    QString claveDeDialogo;
    bool estaCaminando = false;
    double tiempoDeAnimacion = 0.0;
};

#endif
