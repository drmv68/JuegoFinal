#ifndef CONTROLADOR_DEL_JUEGO_H
#define CONTROLADOR_DEL_JUEGO_H

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QString>
#include <array>
#include <memory>
#include <exception>
#include <vector>
#include "juego/etapa_del_juego.h"
#include "juego/teclado.h"
#include "juego/dificultad.h"
#include "juego/recursos_de_la_partida.h"
#include "juego/reloj_dia_noche.h"
#include "guardado/gestor_de_guardado.h"
#include "mapa/cargador_de_niveles.h"
#include "investigacion/caso.h"
#include "investigacion/acusacion.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "herramientas/azar_con_semilla.h"
#include "personajes/scooby.h"
#include "personajes/trampa.h"

class PruebasDelControlador;

class ControladorDelJuego final : public QObject {
    Q_OBJECT

public:
    static constexpr int intervaloDeCuadrosEnMilisegundos = 16;
    static constexpr double nanosegundosPorSegundo = 1000000000.0;
    static constexpr double segundosMaximosPorCuadro = 0.05;
    static constexpr double centroDeCasilla = 0.5;
    static constexpr double radioDeInteraccion = 2.0;
    static constexpr double radioDeLinterna = 4.0;
    static constexpr double mitadDeVistaHorizontal = 9.0;
    static constexpr double mitadDeVistaVertical = 7.0;
    static constexpr double longitudDelPendulo = 1.0;
    static constexpr double amortiguamientoDelPendulo = 0.01;
    static constexpr double intervaloMinimoDeComodin = 40.0;
    static constexpr double intervaloMaximoDeComodin = 120.0;
    static constexpr double distanciaMinimaDeComodin = 4.0;
    static constexpr double distanciaMaximaDeComodin = 8.0;
    static constexpr double segundosDeBonoDelReloj = 25.0;
    static constexpr double probabilidadDeReloj = 40.0;
    static constexpr double probabilidadAcumuladaDeFruta = 70.0;
    static constexpr double intervaloDeRetiroDeSecuaz = 1.2;
    static constexpr double alturaDelCanon = 1.0;
    static constexpr double radioDeImpactoDeCanon = 1.0;
    static constexpr double vueloMinimoDeCanon = 1.6;
    static constexpr double vueloMaximoDeCanon = 2.2;
    static constexpr double distanciaMinimaDeImpacto = 3.0;
    static constexpr double distanciaMaximaDeImpacto = 7.0;
    static constexpr double segundosDeAlertaPorPista = 5.0;
    static constexpr double segundosDeBloqueoDePasillo = 12.0;
    static constexpr double escalaDeAlientoParaAviso = 100.0;
    static constexpr std::size_t capacidadInicialDeObjetos = 64;
    static constexpr std::size_t capacidadInicialDePersonajes = 20;
    static constexpr int zonaDelTutorialPorDesbloquear = 2;

    explicit ControladorDelJuego(QObject* padre = nullptr);
    ~ControladorDelJuego() override = default;
    void iniciarPartida(int numeroDeNivel, NivelDeDificultad dificultad, unsigned int semillaManual = 0);
    void procesarEntradaTeclado(const EstadoDeTeclado& teclado);
    void pausarPartida();
    void reanudarPartida();
    void regresarAlMenu();
    void acusarASospechoso(int indiceDelSospechoso);
    void responderAcertijo(int indiceDeLaOpcion);
    void gastarGemaEnAcertijo();
    void cerrarConversacion();
    void guardarPerfilAlSalir();
    void establecerNombreDelDetective(const QString& nombre);
    void establecerVolumenDelPerfil(double volumen);

    const std::vector<CoordenadaCasilla>& obtenerCasillasCanones() const { return datosDelNivel.casillasCanones; }
    const QJsonObject& obtenerBancoDeIdentidades() const { return bancoDeIdentidades; }
    const Mapa* obtenerMapa() const { return mapa.get(); }
    const Scooby* obtenerScooby() const { return scooby.get(); }
    const std::vector<std::unique_ptr<PersonajeNoJugable>>& obtenerPersonajes() const { return personajes; }
    const std::vector<std::unique_ptr<ObjetoDelEscenario>>& obtenerObjetos() const { return objetos; }
    const Trampa* obtenerTrampa() const { return trampa.get(); }
    const Caso* obtenerCaso() const { return casoActivo.get(); }
    const RelojDiaNoche& obtenerReloj() const { return relojDiaNoche; }
    const RecursosDeLaPartida& obtenerRecursos() const { return recursos; }
    const PerfilDeUsuario& obtenerPerfil() const { return perfil; }
    EtapaDelJuego obtenerEtapaActual() const { return etapaActual; }
    EtapaDelJuego obtenerEtapaAntesDeLaPausa() const { return etapaAntesDeLaPausa; }
    unsigned int obtenerSemilla() const { return azar.obtenerNumeroDeSemillaActiva(); }
    double obtenerSegundosJugados() const { return segundosJugados; }
    bool obtenerNieblaActiva() const;
    bool hayConversacionAbierta() const { return conversacionAbierta; }

signals:
    void alCambiarEtapa(EtapaDelJuego etapaNueva);
    void alActualizarRecursos();
    void alOcurrirEventoVisual(TipoDeEventoVisual evento, int numeroDeSerie);
    void alCambiarMomentoDelDia(bool esDeNoche);
    void alIniciarConversacion(QString nombre, QString claveDeRetrato, QString mensaje);
    void alIniciarAcertijo(int codigoDeLaMision);
    void alDescartarOpcionDeAcertijo(int indice);
    void alAnotarEnLibreta(QString texto, bool esRumorSinConfirmar);
    void alTacharSospechoso(int indiceDelSospechoso);
    void alTerminarPartida(bool fueVictoria, QString motivo);
    void alCargarNivel(int numeroDeNivel);
    void alEmitirPulsoSensor();
    void alOcurrirErrorCritico(QString mensaje);

private:
    friend class PruebasDelControlador;
    QTimer relojDeCuadros;
    QElapsedTimer cronometroDeCuadros;
    EtapaDelJuego etapaActual = EtapaDelJuego::MenuPrincipal;
    EtapaDelJuego etapaAntesDeLaPausa = EtapaDelJuego::MenuPrincipal;
    EstadoDeTeclado ultimoEstadoDeTeclado;
    NivelDeDificultad dificultadActual = NivelDeDificultad::Medio;
    int numeroDelNivelActual = 0;
    int derrotasSeguidas = 0;
    bool conversacionAbierta = false;
    bool acertijoAbierto = false;
    bool ultimaFaseNocturna = false;
    bool cambioDeGuardiaAplicado = false;
    bool cambioDeGuardiaRestaurado = false;
    double segundosJugados = 0.0;
    double segundosParaElProximoComodin = 0.0;
    double segundosParaElProximoDisparoDeCanon = 0.0;
    double segundosParaRetirarSecuaz = 0.0;
    double instanteDeCambioDeGuardia = 0.0;
    double segundosDeBloqueoRestantes = 0.0;
    CoordenadaCasilla casillaBloqueada{-1,-1};
    std::array<int, 6> ultimosRecursosMostrados{{-1,-1,-1,-1,-1,-1}};
    std::unique_ptr<Mapa> mapa;
    std::unique_ptr<Scooby> scooby;
    std::vector<std::unique_ptr<PersonajeNoJugable>> personajes;
    std::vector<std::unique_ptr<ObjetoDelEscenario>> objetos;
    std::unique_ptr<Trampa> trampa;
    std::unique_ptr<Caso> casoActivo;
    PersonajeNoJugable* villanoObservado = nullptr;
    PersonajeNoJugable* centinelaObservado = nullptr;
    Acusacion acusacion;
    RelojDiaNoche relojDiaNoche;
    RecursosDeLaPartida recursos;
    BuzonCompartidoDeAvisos buzonDeAvisos;
    AzarConSemilla azar;
    ParametrosDeDificultad parametros{};
    PerfilDeUsuario perfil;
    GestorDeGuardado gestorDeGuardado;
    DatosInicialesDelNivel datosDelNivel;
    QJsonObject bancoDeMisiones, bancoDeIdentidades, bancoDeTrampas, bancoDeGiros;
    QHash<QString,QJsonObject> dialogosPorPersonaje;
    std::vector<CoordenadaCasilla> casillasAlcanzables;
    std::vector<CoordenadaCasilla> candidatasDeGeneracion;
    std::vector<CoordenadaCasilla> candidatasDePatrulla;
    std::vector<CoordenadaCasilla> rutaDePruebaDeBloqueo;
    std::vector<uint8_t> marcasDePruebaDeBloqueo;

    bool etapaPermiteSimular() const;
    void ejecutarPasoDeSimulacion();
    void limpiarNivel();
    void cargarBancos();
    void cargarNivel(int numeroDeNivel);
    void crearPersonajesDelNivel();
    void crearLampara();
    void actualizarCuadro(double segundosTranscurridos);
    void resolverColisiones();
    PersonajeNoJugable* resolverInteracciones(double segundosTranscurridos);
    void atenderConversacion(PersonajeNoJugable& personaje);
    void aplicarEfectosDeMision(const std::vector<EfectoDeMisionEnElMundo>& efectos);
    void aplicarEfectoDeMision(const EfectoDeMisionEnElMundo& efecto);
    void generarComodinCercanoAScooby();
    void dispararCanonSiCorresponde(double segundosTranscurridos);
    void actualizarPresenciaDelVillano();
    void actualizarGiroYBloqueo(double segundosTranscurridos);
    void iniciarClimax();
    void retirarSecuazFueraDeVista(double segundosTranscurridos);
    void pasarDelNivelUnoAlNivelDos();
    RectanguloVision armarVistaDeScooby() const;
    bool estaFueraDeVista(CoordenadaCasilla casilla) const;
    void evaluarReglasDeFinDePartida();
    void terminarPartida(bool fueVictoria, const QString& motivo);
    void cambiarEtapa(EtapaDelJuego nuevaEtapa);
    void publicarRecursosSiCambiaron(bool forzar = false);
    void sincronizarMomentoDelDia();
    void manejarError(const std::exception& error);
    bool probarBloqueoSeguro(CoordenadaCasilla casilla);
    std::vector<CoordenadaCasilla> crearPuntosDePatrulla(CoordenadaCasilla origen);
    bool estaCercaDeScooby(double posicionX,double posicionY,double distancia) const;
    void abrirConversacion(PersonajeNoJugable& personaje, const QString& mensaje);
};

#endif
