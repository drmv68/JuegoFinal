#include "juego/controlador_del_juego.h"
#include "inteligencia/cerebro_ciudadano_y_amigo.h"
#include "inteligencia/cerebro_secuaz.h"
#include "inteligencia/cerebro_villano.h"
#include "fisicas/pendulo_amortiguado.h"
#include "fisicas/movimiento_circular.h"
#include "herramientas/calculos_espaciales.h"
#include "investigacion/misiones/mision_hablar.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace {
TipoRolDelPersonaje obtenerRolDeAmigo(const QString& clave)
{
    if (clave == QStringLiteral("VELMA")) return TipoRolDelPersonaje::AmigoVelma;
    if (clave == QStringLiteral("FRED")) return TipoRolDelPersonaje::AmigoFred;
    if (clave == QStringLiteral("SHAGGY")) return TipoRolDelPersonaje::AmigoShaggy;
    if (clave == QStringLiteral("DAPHNE")) return TipoRolDelPersonaje::AmigoDaphne;
    throw std::runtime_error("Rol de amigo desconocido.");
}
}

ControladorDelJuego::ControladorDelJuego(QObject* padre) : QObject(padre)
{
    relojDeCuadros.setInterval(intervaloDeCuadrosEnMilisegundos);
    relojDeCuadros.setTimerType(Qt::PreciseTimer);
    connect(&relojDeCuadros,&QTimer::timeout,this,&ControladorDelJuego::ejecutarPasoDeSimulacion);
    personajes.reserve(capacidadInicialDePersonajes);
    objetos.reserve(capacidadInicialDeObjetos);
    gestorDeGuardado.cargarPerfilDesdeDisco(perfil);
    cargarBancos();
}

bool ControladorDelJuego::etapaPermiteSimular() const
{
    return etapaActual == EtapaDelJuego::TutorialNivelUno
        || etapaActual == EtapaDelJuego::ExploracionNivelDos
        || etapaActual == EtapaDelJuego::ClimaxTrampaArmada;
}

void ControladorDelJuego::cambiarEtapa(EtapaDelJuego nuevaEtapa)
{
    if (etapaActual == nuevaEtapa) return;
    etapaActual = nuevaEtapa;
    if (etapaPermiteSimular()) {
        cronometroDeCuadros.start();
        if (!relojDeCuadros.isActive()) relojDeCuadros.start();
    } else relojDeCuadros.stop();
    emit alCambiarEtapa(etapaActual);
}

void ControladorDelJuego::manejarError(const std::exception& error)
{
    relojDeCuadros.stop();
    conversacionAbierta = acertijoAbierto = false;
    ultimoEstadoDeTeclado = {};
    cambiarEtapa(EtapaDelJuego::MenuPrincipal);
    emit alOcurrirErrorCritico(QString::fromUtf8(error.what()));
}

void ControladorDelJuego::limpiarNivel()
{
    villanoObservado = nullptr;
    centinelaObservado = nullptr;
    objetos.clear();
    personajes.clear();
    trampa.reset();
    scooby.reset();
    casoActivo.reset();
    mapa.reset();
    datosDelNivel = {};
    buzonDeAvisos = {};
    casillasAlcanzables.clear();
    candidatasDeGeneracion.clear();
    candidatasDePatrulla.clear();
    ultimoEstadoDeTeclado = {};
    conversacionAbierta = acertijoAbierto = false;
    casillaBloqueada = {-1,-1};
    segundosDeBloqueoRestantes = 0.0;
    cambioDeGuardiaAplicado = cambioDeGuardiaRestaurado = false;
    ultimosRecursosMostrados.fill(-1);
    segundosJugados = 0.0;
}

void ControladorDelJuego::cargarBancos()
{
    if (!bancoDeMisiones.isEmpty()) return;
    const QString raiz = QStringLiteral(":/recursos_estaticos/datos/");
    auto misiones = CargadorDeNiveles::leerBancoDeDatos(raiz+QStringLiteral("banco_de_misiones.txt"));
    auto identidades = CargadorDeNiveles::leerBancoDeDatos(raiz+QStringLiteral("banco_de_identidades.txt"));
    auto trampas = CargadorDeNiveles::leerBancoDeDatos(raiz+QStringLiteral("banco_de_trampas.txt"));
    auto giros = CargadorDeNiveles::leerBancoDeDatos(raiz+QStringLiteral("banco_de_giros.txt"));
    const auto dialogos = CargadorDeNiveles::leerBancoDeDatos(raiz+QStringLiteral("banco_de_dialogos.txt"));
    dialogosPorPersonaje.clear();
    dialogosPorPersonaje.reserve(dialogos.size());
    for (auto iterador=dialogos.constBegin(); iterador!=dialogos.constEnd(); ++iterador)
        dialogosPorPersonaje.insert(iterador.key(),iterador.value().toObject());
    bancoDeMisiones = std::move(misiones);
    bancoDeIdentidades = std::move(identidades);
    bancoDeTrampas = std::move(trampas);
    bancoDeGiros = std::move(giros);
}

void ControladorDelJuego::iniciarPartida(int numeroDeNivel, NivelDeDificultad dificultad, unsigned int semillaManual)
{
    relojDeCuadros.stop();
    try {
        if (numeroDeNivel != 1 && numeroDeNivel != 2) throw std::invalid_argument("Nivel inexistente.");
        if (numeroDeNivel == 2 && !perfil.nivelUnoTutorialSuperado) throw std::logic_error("Primero debe superar el tutorial.");
        dificultadActual = dificultad;
        parametros = Dificultad::obtenerParametros(dificultad);
        Dificultad::aplicarAsistenciaPorDerrotas(parametros,derrotasSeguidas);
        if (semillaManual == 0) azar.inicializarConSemillaDelSistema();
        else azar.inicializarConSemillaFija(semillaManual);
        perfil.ultimaDificultadSeleccionada = dificultad;
        cargarBancos();
        cargarNivel(numeroDeNivel);
    } catch (const std::exception& error) {
        manejarError(error);
    }
}

void ControladorDelJuego::cargarNivel(int numeroDeNivel)
{
    relojDeCuadros.stop();
    limpiarNivel();
    numeroDelNivelActual = numeroDeNivel;
    const bool tutorial = numeroDeNivel == 1;
    const QString carpeta = tutorial ? QStringLiteral(":/recursos_estaticos/mapas/nivel1_patio/")
        : QStringLiteral(":/recursos_estaticos/mapas/nivel2_ampliado/");
    mapa = std::make_unique<Mapa>();
    CargadorDeNiveles::cargarNivelDesdeArchivos(carpeta+QStringLiteral("terreno.txt"),
        carpeta+QStringLiteral("detalles.txt"),numeroDeNivel,*mapa,datosDelNivel);
    const auto inicio = datosDelNivel.casillaInicialScooby;
    scooby = std::make_unique<Scooby>(inicio.columna+centroDeCasilla,inicio.fila+centroDeCasilla,parametros.segundosDeRalentizacion);
    const auto capacidad = static_cast<std::size_t>(mapa->obtenerAnchoEnCasillas())*mapa->obtenerAltoEnCasillas();
    casillasAlcanzables.reserve(capacidad);
    candidatasDeGeneracion.reserve(capacidad);
    candidatasDePatrulla.reserve(capacidad);
    rutaDePruebaDeBloqueo.reserve(capacidad);
    marcasDePruebaDeBloqueo.resize(capacidad);
    for (int fila=0; fila<mapa->obtenerAltoEnCasillas(); ++fila)
        for (int columna=0; columna<mapa->obtenerAnchoEnCasillas(); ++columna)
            if (mapa->obtenerCasilla(columna,fila).esAlcanzableDesdeElInicio)
                casillasAlcanzables.push_back({columna,fila});
    crearPersonajesDelNivel();
    crearLampara();
    casoActivo = std::make_unique<Caso>();
    casoActivo->configurarBancos(bancoDeMisiones,bancoDeIdentidades,bancoDeTrampas,bancoDeGiros);
    ContextoDeMisionesDelNivel contexto;
    contexto.anclajeDeLampara = datosDelNivel.casillaLampara;
    contexto.marcaDelTutorial = datosDelNivel.casillaLampara;
    contexto.almacen = datosDelNivel.casillaAlmacen;
    for (const auto& ciudadano : datosDelNivel.ciudadanos)
        if (ciudadano.claveDialogo == QStringLiteral("CANTINERO")) contexto.cantinero = ciudadano.casilla;
    if (tutorial) casoActivo->armarCasoFijoNivelUno(azar,*mapa,contexto);
    else {
        casoActivo->sortearCasoAleatorioNivelDos(azar,*mapa,perfil,contexto);
        const auto centro = casoActivo->obtenerCasillaCentralDeLaTrampa();
        trampa = std::make_unique<Trampa>(centro.columna+centroDeCasilla,centro.fila+centroDeCasilla);
    }
    recursos.reiniciar(parametros,tutorial);
    relojDiaNoche.reiniciar(parametros.segundosIniciales,parametros.segundosDelDia,tutorial?0.0:parametros.segundosDeLaNoche);
    ultimaFaseNocturna = false;
    segundosParaElProximoComodin = azar.generarDecimalEnRango(intervaloMinimoDeComodin,intervaloMaximoDeComodin);
    segundosParaElProximoDisparoDeCanon = parametros.segundosEntreDisparosDeCanon;
    segundosParaRetirarSecuaz = intervaloDeRetiroDeSecuaz;
    instanteDeCambioDeGuardia = azar.generarDecimalEnRango(intervaloMinimoDeComodin,intervaloMaximoDeComodin);
    etapaAntesDeLaPausa = tutorial?EtapaDelJuego::TutorialNivelUno:EtapaDelJuego::ExploracionNivelDos;
    cambiarEtapa(etapaAntesDeLaPausa);
    emit alCargarNivel(numeroDeNivel);
    aplicarEfectosDeMision(casoActivo->iniciarMisiones());
    if (const auto* mision=casoActivo->obtenerMisionActual())
        emit alAnotarEnLibreta(QStringLiteral("Objetivo: ")+mision->obtenerTituloParaLaLibreta(),false);
    publicarRecursosSiCambiaron(true);
    cronometroDeCuadros.start();
    relojDeCuadros.start();
}

std::vector<CoordenadaCasilla> ControladorDelJuego::crearPuntosDePatrulla(CoordenadaCasilla origen)
{
    constexpr int radioDePatrulla = 8;
    constexpr std::size_t maximoDePuntos = 8;
    candidatasDePatrulla.clear();
    for (const auto casilla : casillasAlcanzables)
        if (std::abs(casilla.columna-origen.columna)<=radioDePatrulla && std::abs(casilla.fila-origen.fila)<=radioDePatrulla)
            candidatasDePatrulla.push_back(casilla);
    azar.barajarListaDeCasillas(candidatasDePatrulla);
    const auto cantidad = std::min(maximoDePuntos,candidatasDePatrulla.size());
    return std::vector<CoordenadaCasilla>(candidatasDePatrulla.begin(),candidatasDePatrulla.begin()+cantidad);
}

void ControladorDelJuego::crearPersonajesDelNivel()
{
    const auto crear = [this](TipoRolDelPersonaje rol,CoordenadaCasilla casilla,const QString& clave){
        auto personaje = std::make_unique<PersonajeNoJugable>(rol,casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla);
        personaje->establecerClaveDeDialogo(clave);
        auto* observador = personaje.get();
        personajes.push_back(std::move(personaje));
        return observador;
    };
    for (const auto& amigo : datosDelNivel.amigos) {
        auto* personaje = crear(obtenerRolDeAmigo(amigo.rolTexto),amigo.casilla,amigo.rolTexto);
        const bool camina = personaje->obtenerRol()==TipoRolDelPersonaje::AmigoShaggy;
        auto cerebro = std::make_unique<CerebroCiudadanoYAmigo>(camina);
        if (camina) cerebro->configurarPatrulla(crearPuntosDePatrulla(amigo.casilla),false);
        personaje->asignarCerebro(std::move(cerebro));
    }
    for (const auto& ciudadano : datosDelNivel.ciudadanos) {
        auto* personaje = crear(TipoRolDelPersonaje::CiudadanoInformativo,ciudadano.casilla,ciudadano.claveDialogo);
        personaje->asignarCerebro(std::make_unique<CerebroCiudadanoYAmigo>(false));
    }
    const auto cantidad = numeroDelNivelActual==1?datosDelNivel.secuaces.size():
        std::min(datosDelNivel.secuaces.size(),static_cast<std::size_t>(parametros.cantidadDeSecuaces));
    for (std::size_t indice=0; indice<cantidad; ++indice) {
        const auto& inicial=datosDelNivel.secuaces[indice];
        if (inicial.puntosDeControl.empty()) throw std::runtime_error("Secuaz sin punto inicial.");
        auto* personaje = crear(TipoRolDelPersonaje::SecuazVigilante,inicial.puntosDeControl.front(),QStringLiteral("SECUAZ"));
        const double desfase = CerebroBase::intervaloEntrePensamientos*static_cast<double>(indice)/std::max<std::size_t>(1,cantidad);
        auto cerebro = std::make_unique<CerebroSecuaz>(parametros,false,desfase);
        cerebro->configurarPatrulla(inicial.esRutaFija?inicial.puntosDeControl:crearPuntosDePatrulla(inicial.puntosDeControl.front()),!inicial.esRutaFija);
        personaje->asignarCerebro(std::move(cerebro));
    }
    const auto centro=datosDelNivel.casillaCentinelaAlmacen;
    centinelaObservado=crear(TipoRolDelPersonaje::CentinelaAlmacen,centro,QStringLiteral("CENTINELA_ALMACEN"));
    auto movimiento=std::make_unique<MovimientoCircular>();
    movimiento->configurarParametrosCirculares(centro.columna+centroDeCasilla,centro.fila+centroDeCasilla,
        parametros.radioDelCentinelaEnCasillas,parametros.velocidadAngularDelCentinela);
    centinelaObservado->asignarMovimientoDeRecorrido(std::move(movimiento));
    centinelaObservado->asignarCerebro(std::make_unique<CerebroSecuaz>(parametros,true));
    if (numeroDelNivelActual==2) {
        villanoObservado=crear(TipoRolDelPersonaje::VillanoFantasma,datosDelNivel.casillaInicialScooby,QStringLiteral("FANTASMA"));
        auto cerebro=std::make_unique<CerebroVillano>(parametros);
        villanoObservado->asignarCerebro(std::move(cerebro));
    }
}

void ControladorDelJuego::crearLampara()
{
    const auto casilla=datosDelNivel.casillaLampara;
    auto lampara=std::make_unique<ObjetoDelEscenario>(CategoriaDeObjeto::LamparaOscilante,
        casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla);
    auto pendulo=std::make_unique<PenduloAmortiguado>();
    pendulo->configurarParametrosPendulo(casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla,
        longitudDelPendulo,parametros.amplitudDelPenduloEnRadianes,parametros.frecuenciaDelPenduloEnHertz,amortiguamientoDelPendulo);
    lampara->asignarMovimientoMatematico(std::move(pendulo));
    objetos.push_back(std::move(lampara));
}

void ControladorDelJuego::procesarEntradaTeclado(const EstadoDeTeclado& teclado)
{
    if (!etapaPermiteSimular()) return;
    const bool pulsacion = ultimoEstadoDeTeclado.interactuarRecienPulsado
        || teclado.interactuarRecienPulsado
        || (teclado.interactuarPresionado && !ultimoEstadoDeTeclado.interactuarPresionado);
    ultimoEstadoDeTeclado = teclado;
    ultimoEstadoDeTeclado.interactuarRecienPulsado = pulsacion;
}

void ControladorDelJuego::pausarPartida()
{
    if (!etapaPermiteSimular()) return;
    etapaAntesDeLaPausa=etapaActual;
    ultimoEstadoDeTeclado={};
    cambiarEtapa(EtapaDelJuego::Pausa);
}

void ControladorDelJuego::reanudarPartida()
{
    if (etapaActual!=EtapaDelJuego::Pausa || conversacionAbierta) return;
    ultimoEstadoDeTeclado={};
    cambiarEtapa(etapaAntesDeLaPausa);
}

void ControladorDelJuego::regresarAlMenu()
{
    relojDeCuadros.stop();
    limpiarNivel();
    cambiarEtapa(EtapaDelJuego::MenuPrincipal);
}

void ControladorDelJuego::guardarPerfilAlSalir()
{
    relojDeCuadros.stop();
    gestorDeGuardado.guardarPerfilEnDisco(perfil);
}

void ControladorDelJuego::establecerNombreDelDetective(const QString& nombre)
{
    const QString limpio=nombre.trimmed();
    constexpr qsizetype longitudMaxima=80;
    if (limpio.isEmpty() || limpio.size()>longitudMaxima || limpio.contains(QLatin1Char('\n')) || limpio.contains(QLatin1Char('\r')))
        throw std::invalid_argument("Nombre de detective invalido.");
    perfil.nombreDelDetective=limpio;
}

void ControladorDelJuego::establecerVolumenDelPerfil(double volumen)
{
    if (std::isfinite(volumen)) perfil.volumenGuardado=std::clamp(volumen,0.0,1.0);
}

void ControladorDelJuego::ejecutarPasoDeSimulacion()
{
    if (!etapaPermiteSimular()) return;
    const double segundos=cronometroDeCuadros.nsecsElapsed()/nanosegundosPorSegundo;
    cronometroDeCuadros.restart();
    try { actualizarCuadro(segundos); }
    catch (const std::exception& error) { manejarError(error); }
}

bool ControladorDelJuego::obtenerNieblaActiva() const
{
    return numeroDelNivelActual==2 && casoActivo && relojDiaNoche.esDeNoche()
        && casoActivo->obtenerGiroSorpresa()==TipoDeGiroSorpresa::NieblaDelPuerto;
}

void ControladorDelJuego::publicarRecursosSiCambiaron(bool forzar)
{
    if (!scooby) return;
    const std::array<int,6> valores{{static_cast<int>(std::ceil(relojDiaNoche.obtenerSegundosRestantes())),
        static_cast<int>(recursos.obtenerProvisionesActuales()),recursos.obtenerGemasDisponibles(),
        recursos.obtenerOportunidadesDeAcusacionRestantes(),static_cast<int>(scooby->obtenerAlientoActual()*escalaDeAlientoParaAviso),
        static_cast<int>(relojDiaNoche.esDeNoche())}};
    if (forzar || valores!=ultimosRecursosMostrados) {
        ultimosRecursosMostrados=valores;
        emit alActualizarRecursos();
    }
}

void ControladorDelJuego::sincronizarMomentoDelDia()
{
    const bool noche=relojDiaNoche.esDeNoche();
    if (noche!=ultimaFaseNocturna) {
        ultimaFaseNocturna=noche;
        emit alCambiarMomentoDelDia(noche);
        emit alOcurrirEventoVisual(TipoDeEventoVisual::CambioDeMomentoDelDia,0);
    }
}

void ControladorDelJuego::pasarDelNivelUnoAlNivelDos()
{
    mapa->desbloquearZonaCompleta(zonaDelTutorialPorDesbloquear);
    perfil.nivelUnoTutorialSuperado=true;
    cargarNivel(2);
}

void ControladorDelJuego::actualizarCuadro(double segundosTranscurridos)
{
    if (!etapaPermiteSimular() || !scooby || !mapa || !casoActivo || !std::isfinite(segundosTranscurridos)) return;
    const double segundos=std::clamp(segundosTranscurridos,0.0,segundosMaximosPorCuadro);
    if (segundos<=0.0) return;
    segundosJugados+=segundos;
    scooby->avanzarUnCuadro(segundos);
    scooby->moverSegunTeclado(ultimoEstadoDeTeclado,segundos,*mapa);
    relojDiaNoche.avanzarTiempo(segundos);
    sincronizarMomentoDelDia();
    buzonDeAvisos.descontarTiempoDeVigencia(segundos);
    actualizarPresenciaDelVillano();
    recursos.actualizarConsumoDeProvisiones(segundos,relojDiaNoche.esDeNoche() && villanoObservado && villanoObservado->obtenerEstaActivo());
    actualizarGiroYBloqueo(segundos);
    for (auto& personaje : personajes) {
        if (!personaje->obtenerEstaActivo()) continue;
        personaje->pensarYActuar(*scooby,*mapa,buzonDeAvisos,azar,segundos);
        personaje->avanzarUnCuadro(segundos);
        if (personaje->obtenerCerebroObservador() && personaje->obtenerCerebroObservador()->obtuvoDeteccionDeEsconditeAprendido())
            scooby->revelarPorVigilanciaCercana();
    }
    double radio=radioDeLinterna;
    if (obtenerNieblaActiva()) radio*=1.0-casoActivo->obtenerParametrosDelGiro().value(QStringLiteral("reduccionDeLaLinterna")).toDouble(0.3);
    for (auto& objeto : objetos) {
        objeto->avanzarUnCuadro(segundos);
        objeto->revelarSiScoobyEstaCerca(*scooby,relojDiaNoche.esDeNoche(),radio);
    }
    resolverColisiones();
    if (!etapaPermiteSimular()) return;
    auto* interlocutor=resolverInteracciones(segundos);
    const SituacionActualDelMundo situacion{*scooby,*mapa,ultimoEstadoDeTeclado,personajes,objetos,relojDiaNoche.esDeNoche(),
        interlocutor?interlocutor->obtenerNumeroDeSerie():-1,segundos,radio};
    const int pasoAnterior=casoActivo->obtenerPasoActualDeUbicacion();
    aplicarEfectosDeMision(casoActivo->evaluarProgresoDeMisionesEnCuadro(situacion));
    if (pasoAnterior!=casoActivo->obtenerPasoActualDeUbicacion()) {
        emit alOcurrirEventoVisual(TipoDeEventoVisual::MisionCompletada,0);
        if (const auto* mision=casoActivo->obtenerMisionActual())
            emit alAnotarEnLibreta(QStringLiteral("Objetivo: ")+mision->obtenerTituloParaLaLibreta(),false);
    }
    if (casoActivo->estaTutorialCompleto()) {
        pasarDelNivelUnoAlNivelDos();
        return;
    }
    if (interlocutor && !conversacionAbierta) atenderConversacion(*interlocutor);
    ultimoEstadoDeTeclado.interactuarRecienPulsado=false;
    if (!etapaPermiteSimular()) { publicarRecursosSiCambiaron(); return; }
    if (numeroDelNivelActual==2) {
        segundosParaElProximoComodin-=segundos;
        if (segundosParaElProximoComodin<=0.0) generarComodinCercanoAScooby();
        dispararCanonSiCorresponde(segundos);
        if (etapaActual==EtapaDelJuego::ClimaxTrampaArmada) retirarSecuazFueraDeVista(segundos);
        if (trampa && villanoObservado) trampa->revisarSiScoobyOElVillanoPisanLaZona(*scooby,*villanoObservado);
    }
    sincronizarMomentoDelDia();
    evaluarReglasDeFinDePartida();
    publicarRecursosSiCambiaron();
}
