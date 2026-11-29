#ifndef CEREBRO_H
#define CEREBRO_H

#include "inteligencia/memoria_del_agente.h"
#include <cstdint>
#include <vector>

class PersonajeNoJugable;
class Scooby;
class Mapa;
class AzarConSemilla;
struct BuzonCompartidoDeAvisos;

enum class EstadoMentalDelAgente : uint8_t {
    InactivoDurmiendo, PatrullandoSector, PausaDeVigilancia, SospechandoConDuda,
    PersiguiendoObjetivo, BuscandoEnUltimaPosicion, HuyendoEnPanico,
    PreparandoFuria, FuriaDeContraataque
};

struct EstimuloPercibido {
    bool veAScooby = false;
    bool scoobyEstaEnZonaRestringida = false;
    bool observoEscondite = false;
    bool detectoEsconditeAprendido = false;
    double distanciaAlCuadradoHaciaScooby = 0.0;
    CoordenadaCasilla casillaDondeLoVio{-1, -1};
    bool recibioAvisoDeAlerta = false;
    CoordenadaCasilla casillaDelAvisoRecibido{-1, -1};
    int zonaObservada = -1;
};

class CerebroBase {
public:
    static constexpr double intervaloEntrePensamientos = 0.15;
    static constexpr double segundosMaximosPorCuadro = 0.05;
    static constexpr double velocidadBase = 3.0;
    static constexpr double factorVelocidadDePatrulla = 0.8;
    static constexpr double centroDeCasilla = 0.5;
    static constexpr double aperturaDelConoEnRadianes = 1.5707963267948966;
    static constexpr double radioDeObservacionDeEscondite = 2.0;
    static constexpr int repeticionesParaAprenderEscondite = 3;

    explicit CerebroBase(double rangoDeVision, double desfaseInicial = 0.0);
    virtual ~CerebroBase() = default;
    CerebroBase(const CerebroBase&) = delete;
    CerebroBase& operator=(const CerebroBase&) = delete;
    void actualizarCerebroEnCuadro(PersonajeNoJugable& cuerpo, const Scooby& scooby, Mapa& mapa,
                                  BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar, double segundosTranscurridos);
    void configurarPatrulla(std::vector<CoordenadaCasilla> puntos, bool libre);
    virtual void activarEstadoDePanico() { panicoActivo = true; }
    virtual void registrarServicioPrestado(double segundosDeEnfriamiento);
    EstadoMentalDelAgente obtenerEstadoMentalActual() const { return estadoMentalActual; }
    const MemoriaDelAgente& obtenerMemoria() const { return memoriaPropia; }
    bool obtuvoDeteccionDeEsconditeAprendido() const { return ultimoEstimulo.detectoEsconditeAprendido; }
    unsigned int obtenerCantidadDePensamientos() const { return cantidadDePensamientos; }
    unsigned int obtenerCantidadDeBusquedas() const { return cantidadDeBusquedas; }

protected:
    virtual EstimuloPercibido percibirEntorno(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
                                            const Mapa& mapa, const BuzonCompartidoDeAvisos& buzon) const = 0;
    virtual void razonarSiguienteDecision(PersonajeNoJugable& cuerpo, const EstimuloPercibido& estimulo,
                                         Mapa& mapa, BuzonCompartidoDeAvisos& buzon, AzarConSemilla& azar) = 0;
    virtual void ejecutarMovimientoOAccion(PersonajeNoJugable& cuerpo, const Scooby& scooby,
                                           Mapa& mapa, AzarConSemilla& azar, double segundos) = 0;
    virtual void actualizarMemoriaYAprendizaje(const EstimuloPercibido& estimulo) = 0;
    virtual void actualizarTemporizadores(double segundos);
    EstimuloPercibido percibirAmenaza(const PersonajeNoJugable& cuerpo, const Scooby& scooby,
                                     const Mapa& mapa, const BuzonCompartidoDeAvisos& buzon) const;
    void recordarAvistamiento(const EstimuloPercibido& estimulo);
    void avanzarHaciaCasillaEsquivandoObstaculos(PersonajeNoJugable& cuerpo, CoordenadaCasilla destino,
                                                 Mapa& mapa, double segundos);
    bool llegoACasilla(const PersonajeNoJugable& cuerpo, CoordenadaCasilla destino) const;
    bool seleccionarDestinoDePatrulla(const PersonajeNoJugable& cuerpo, AzarConSemilla& azar);
    void actualizarIcono(PersonajeNoJugable& cuerpo) const;

    EstadoMentalDelAgente estadoMentalActual = EstadoMentalDelAgente::PatrullandoSector;
    MemoriaDelAgente memoriaPropia;
    EstimuloPercibido ultimoEstimulo;
    double segundosRestantesEnElEstadoActual = 0.0;
    const double rangoDeVisionEnCasillas;
    const double velocidadNormalDePatrulla = velocidadBase * factorVelocidadDePatrulla;
    const double velocidadDePersecucion = velocidadBase;
    bool panicoActivo = false;
    CoordenadaCasilla destinoActual{-1, -1};

private:
    double segundosAcumuladosParaPensar;
    double segundosParaReintentarRuta = 0.0;
    CoordenadaCasilla siguientePaso{-1, -1};
    CoordenadaCasilla destinoDeLaRuta{-1, -1};
    unsigned int cantidadDePensamientos = 0;
    unsigned int cantidadDeBusquedas = 0;
};

#endif
