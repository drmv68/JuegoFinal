#ifndef MISION_H
#define MISION_H

#include "personajes/objeto_del_escenario.h"
#include "personajes/personaje_no_jugable.h"
#include "juego/teclado.h"
#include <QString>
#include <vector>
#include <memory>

class Scooby;
class Mapa;
class AzarConSemilla;

enum class TipoDeEfectoDeMision : uint8_t {
    AbrirPuerta, CerrarPuerta, CrearObjetoEnElMapa, MostrarMarcaEnSuelo,
    CambiarDialogoDePersonaje, EntregarProvisiones, EntregarGemas, AlertarZona,
    TacharSospechoso, EscribirEnLibreta, SolicitarAcertijo, PulsoSensor
};

enum class EstadoDeLaMision : uint8_t {
    EnEsperaPorPasoAnterior, ActivaEnCurso, CompletadaConExito
};

struct EfectoDeMisionEnElMundo {
    TipoDeEfectoDeMision tipo = TipoDeEfectoDeMision::EscribirEnLibreta;
    CoordenadaCasilla casilla{-1, -1};
    CategoriaDeObjeto categoria = CategoriaDeObjeto::PistaDeLugar;
    int cantidad = 0;
    QString texto;
    QString claveDePersonaje;
    int codigoDeLaMision = -1;
    int codigoDeEvidencia = -1;
    bool esRumorSinConfirmar = false;
    bool objetoPermanente = false;
    bool marcaRequiereLinterna = false;
};

struct SituacionActualDelMundo {
    const Scooby& scooby;
    const Mapa& mapa;
    const EstadoDeTeclado& teclado;
    const std::vector<std::unique_ptr<PersonajeNoJugable>>& personajes;
    const std::vector<std::unique_ptr<ObjetoDelEscenario>>& objetos;
    bool esDeNoche = false;
    int numeroDeSerieDelPersonajeInteractuado = -1;
    double segundosTranscurridos = 0.0;
    double radioDeLinternaEnCasillas = 0.0;
};

class MisionBase {
public:
    static constexpr double centroDeCasilla = 0.5;
    static constexpr double radioDeInteraccionEnCasillas = 2.0;
    static constexpr int cantidadMaximaDeEfectosPorMision = 16;

    MisionBase(int codigo, int paso, QString titulo, QString pista);
    virtual ~MisionBase() = default;
    MisionBase(const MisionBase&) = delete;
    MisionBase& operator=(const MisionBase&) = delete;

    virtual void prepararMision(AzarConSemilla& azar, const Mapa& mapa) = 0;
    virtual bool evaluarCumplimientoEnCuadro(const SituacionActualDelMundo& situacion,
                                           std::vector<EfectoDeMisionEnElMundo>& efectos) = 0;
    virtual bool registrarRecoleccion(const ObjetoDelEscenario& objeto,
                                     std::vector<EfectoDeMisionEnElMundo>& efectos);
    void activar(std::vector<EfectoDeMisionEnElMundo>& efectos);
    void finalizarYMarcarComoCompletada(std::vector<EfectoDeMisionEnElMundo>& efectos);
    void agregarEfectoAlCompletar(EfectoDeMisionEnElMundo efecto);

    int obtenerCodigoDeLaMision() const { return codigoDeLaMision; }
    int obtenerPasoDeUbicacionCorrespondiente() const { return pasoDeUbicacionCorrespondiente; }
    const QString& obtenerTituloParaLaLibreta() const { return tituloParaLaLibreta; }
    const QString& obtenerTextoDeLaPistaParaLaLibreta() const { return textoDeLaPistaParaLaLibreta; }
    EstadoDeLaMision obtenerEstadoActual() const { return estadoActual; }

protected:
    static bool estaCerca(const Scooby& scooby, double destinoX, double destinoY, double radio);
    static bool esCasillaAlcanzable(CoordenadaCasilla casilla, const Mapa& mapa);
    bool estaActiva() const { return estadoActual == EstadoDeLaMision::ActivaEnCurso; }
    int codigoDeLaMision;
    int pasoDeUbicacionCorrespondiente;
    QString tituloParaLaLibreta;
    QString textoDeLaPistaParaLaLibreta;
    EstadoDeLaMision estadoActual = EstadoDeLaMision::EnEsperaPorPasoAnterior;
    std::vector<EfectoDeMisionEnElMundo> listaDeEfectosAlIniciar;
    std::vector<EfectoDeMisionEnElMundo> listaDeEfectosAlCompletar;
};

#endif
