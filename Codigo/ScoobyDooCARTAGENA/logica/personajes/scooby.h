#ifndef SCOOBY_H
#define SCOOBY_H

#include "personajes/elemento_del_mapa.h"
#include "juego/teclado.h"
#include <vector>

enum class ConsecuenciaDelToque : uint8_t { SoloRalentizado, ActivarAlertaGlobal, Captura, IgnoradoPorInmunidad };

class Scooby final : public ElementoDelMapaBase {
public:
    static constexpr double velocidadDeScoobyEnCasillasPorSegundo = 3.3;
    static constexpr double alientoMaximoEnSegundos = 3.0;
    static constexpr double multiplicadorDeSprint = 1.6;
    static constexpr double segundosDeSprintInfinito = 20.0;
    static constexpr double factorDeRalentizacion = 0.67;
    static constexpr double segundosParaOlvidarToques = 20.0;
    static constexpr double segundosDeInmunidadTrasToque = 1.5;
    static constexpr double segundosMaximosDeCamuflajeEnArbusto = 4.5;
    static constexpr double opacidadOculto = 0.45;
    static constexpr int cantidadMaximaDeProvisionesCargadas = 2;
    static constexpr double alientoMinimoParaReiniciarSprint = 1.0;
    static constexpr double tasaRecuperacionAlientoPorSegundo = 0.5;
    static constexpr double factorNormalizacionDiagonal = 0.7071067811865475;
    static constexpr double velocidadDeEmpuje = 6.0;
    static constexpr double segundosDeEmpuje = 0.5;
    static constexpr double dimensionDeColision = 0.70;
    static constexpr int toquesParaCaptura = 3;
    static constexpr int toquesParaAlerta = 2;
    static constexpr int cantidadMaximaDeEvidencias = 5;

    Scooby(double posicionInicialX, double posicionInicialY, double duracionDeRalentizacion);
    void avanzarUnCuadro(double segundosTranscurridos) override;
    void moverSegunTeclado(const EstadoDeTeclado& teclado, double segundosTranscurridos, const Mapa& mapa);
    void actualizarTemporizadoresDeEstado(double segundosTranscurridos);
    ConsecuenciaDelToque recibirToqueDeSecuaz(bool partidaEnPanico);
    void aplicarEmpujeDeFantasma(double origenX, double origenY);
    void activarEsconditeDeDaphne(double segundos);
    void activarSprintInfinitoPorFruta();
    void ralentizarPorToque(double duracionSegundos);
    void revelarPorVigilanciaCercana();
    double obtenerOpacidadVisual() const;
    bool estaVisibleParaLosEnemigos() const;
    bool obtenerEstaOcultoEnArbusto() const { return estaOcultoEnArbusto && segundosDeEsconditeDeDaphneRestantes <= 0.0; }
    double obtenerAlientoActual() const { return alientoActual; }
    bool obtenerEstaEnSprint() const { return estaEnSprint; }
    bool obtenerEstaCaminando() const { return estaCaminando; }
    double obtenerTiempoDeAnimacion() const { return tiempoDeAnimacion; }
    int obtenerContadorDeToquesDeSecuaz() const { return contadorDeToquesDeSecuaz; }
    int obtenerProvisionesCargadas() const { return provisionesCargadas; }
    bool cargarProvision();
    int descargarProvisionesCompletas();
    const std::vector<int>& obtenerEvidenciasEnLaMano() const { return evidenciasEnLaMano; }
    void agregarEvidencia(int codigoEvidencia);
    void entregarEvidencias() { evidenciasEnLaMano.clear(); }

private:
    double alientoActual = alientoMaximoEnSegundos;
    bool estaEnSprint = false;
    bool sprintAgotado = false;
    bool estaCaminando = false;
    double tiempoDeAnimacion = 0.0;
    double segundosDeSprintInfinitoRestantes = 0.0;
    double segundosDeRalentizacionRestantes = 0.0;
    double duracionDeRalentizacionPorToque;
    int contadorDeToquesDeSecuaz = 0;
    double segundosDesdeElUltimoToque = 0.0;
    double segundosDeInmunidadRestantes = 0.0;
    bool estaOcultoEnArbusto = false;
    bool dentroDeArbusto = false;
    bool camuflajeInterrumpido = false;
    CoordenadaCasilla casillaDeArbustoActual;
    double segundosEscondidoEnElArbustoActual = 0.0;
    double segundosDeEsconditeDeDaphneRestantes = 0.0;
    double velocidadDeDeslizamientoX = 0.0;
    double velocidadDeDeslizamientoY = 0.0;
    double segundosDeDeslizamientoRestantes = 0.0;
    int provisionesCargadas = 0;
    std::vector<int> evidenciasEnLaMano;
};

#endif
