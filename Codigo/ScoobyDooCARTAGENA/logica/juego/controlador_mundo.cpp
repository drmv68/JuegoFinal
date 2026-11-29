#include "juego/controlador_del_juego.h"
#include "inteligencia/cerebro_secuaz.h"
#include "inteligencia/cerebro_villano.h"
#include "fisicas/tiro_parabolico.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <limits>

RectanguloVision ControladorDelJuego::armarVistaDeScooby() const
{
    return {scooby->obtenerPosicionX()-mitadDeVistaHorizontal,scooby->obtenerPosicionY()-mitadDeVistaVertical,
        scooby->obtenerPosicionX()+mitadDeVistaHorizontal,scooby->obtenerPosicionY()+mitadDeVistaVertical};
}

bool ControladorDelJuego::estaFueraDeVista(CoordenadaCasilla casilla) const
{
    const auto vista=armarVistaDeScooby();
    const double posicionX=casilla.columna+centroDeCasilla;
    const double posicionY=casilla.fila+centroDeCasilla;
    return posicionX<vista.limiteIzquierdoX || posicionX>vista.limiteDerechoX
        || posicionY<vista.limiteSuperiorY || posicionY>vista.limiteInferiorY;
}

void ControladorDelJuego::generarComodinCercanoAScooby()
{
    segundosParaElProximoComodin=azar.generarDecimalEnRango(intervaloMinimoDeComodin,intervaloMaximoDeComodin);
    candidatasDeGeneracion.clear();
    const auto centro=scooby->obtenerCasillaActual();
    const int radio=static_cast<int>(distanciaMaximaDeComodin);
    for (int fila=centro.fila-radio; fila<=centro.fila+radio; ++fila)
        for (int columna=centro.columna-radio; columna<=centro.columna+radio; ++columna) {
            const CoordenadaCasilla casilla{columna,fila};
            const double posicionX=columna+centroDeCasilla;
            const double posicionY=fila+centroDeCasilla;
            if (!mapa->esCasillaValida(columna,fila) || estaFueraDeVista(casilla)
                || !mapa->obtenerCasilla(columna,fila).esAlcanzableDesdeElInicio
                || !mapa->esPosicionTransitable(posicionX,posicionY,true)
                || estaCercaDeScooby(posicionX,posicionY,distanciaMinimaDeComodin)
                || !estaCercaDeScooby(posicionX,posicionY,distanciaMaximaDeComodin)) continue;
            if (trampa && trampa->obtenerEstadoActual()==EstadoDeLaTrampa::ArmadaInvisible && trampa->contienePosicion(posicionX,posicionY)) continue;
            bool ocupada=false;
            for (const auto& objeto : objetos)
                if (objeto->obtenerEstaActivo() && objeto->obtenerCasillaActual()==casilla) { ocupada=true; break; }
            if (!ocupada) candidatasDeGeneracion.push_back(casilla);
        }
    if (candidatasDeGeneracion.empty()) return;
    azar.barajarListaDeCasillas(candidatasDeGeneracion);
    const auto casilla=candidatasDeGeneracion.front();
    const double sorteo=azar.generarDecimalEnRango(0.0,100.0);
    const auto categoria=sorteo<probabilidadDeReloj?CategoriaDeObjeto::RelojTiempoExtra:
        sorteo<probabilidadAcumuladaDeFruta?CategoriaDeObjeto::FrutaSprintInfinito:CategoriaDeObjeto::ProvisionDeSuministro;
    objetos.push_back(std::make_unique<ObjetoDelEscenario>(categoria,casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla));
}

void ControladorDelJuego::dispararCanonSiCorresponde(double segundos)
{
    segundosParaElProximoDisparoDeCanon-=segundos;
    if (segundosParaElProximoDisparoDeCanon>0.0 || datosDelNivel.casillasCanones.empty()) return;
    segundosParaElProximoDisparoDeCanon=parametros.segundosEntreDisparosDeCanon;
    if (relojDiaNoche.esDeNoche() && casoActivo->obtenerGiroSorpresa()==TipoDeGiroSorpresa::BombardeoIngles)
        segundosParaElProximoDisparoDeCanon*=casoActivo->obtenerParametrosDelGiro().value(QStringLiteral("factorDeAceleracionDeCanones")).toDouble(0.6);
    const auto origen=datosDelNivel.casillasCanones[azar.generarEnteroEnRango(0,static_cast<int>(datosDelNivel.casillasCanones.size())-1)];
    double destinoX=origen.columna+centroDeCasilla;
    double destinoY=origen.fila+centroDeCasilla;
    if (etapaActual==EtapaDelJuego::ClimaxTrampaArmada) {
        candidatasDeGeneracion.clear();
        const auto centro=scooby->obtenerCasillaActual();
        const int radio=static_cast<int>(distanciaMaximaDeImpacto);
        for (int fila=centro.fila-radio; fila<=centro.fila+radio; ++fila)
            for (int columna=centro.columna-radio; columna<=centro.columna+radio; ++columna) {
                if (!mapa->esCasillaValida(columna,fila) || !mapa->esPosicionTransitable(columna+centroDeCasilla,fila+centroDeCasilla,true)) continue;
                if (!estaCercaDeScooby(columna+centroDeCasilla,fila+centroDeCasilla,distanciaMinimaDeImpacto)
                    && estaCercaDeScooby(columna+centroDeCasilla,fila+centroDeCasilla,distanciaMaximaDeImpacto))
                    candidatasDeGeneracion.push_back({columna,fila});
            }
        if (candidatasDeGeneracion.empty()) return;
        azar.barajarListaDeCasillas(candidatasDeGeneracion);
        destinoX=candidatasDeGeneracion.front().columna+centroDeCasilla;
        destinoY=candidatasDeGeneracion.front().fila+centroDeCasilla;
    } else {
        constexpr double anguloMinimo=0.75;
        constexpr double anguloMaximo=2.4;
        constexpr double alcanceMinimo=12.0;
        constexpr double alcanceMaximo=25.0;
        const double direccion=azar.generarDecimalEnRango(anguloMinimo,anguloMaximo);
        const double alcance=azar.generarDecimalEnRango(alcanceMinimo,alcanceMaximo);
        destinoX+=alcance*std::cos(direccion);
        destinoY+=alcance*std::sin(direccion);
    }
    auto bala=std::make_unique<ObjetoDelEscenario>(CategoriaDeObjeto::BalaDeCanon,origen.columna+centroDeCasilla,origen.fila+centroDeCasilla);
    auto tiro=std::make_unique<TiroParabolico>();
    tiro->configurarDisparoHaciaUnPunto(origen.columna+centroDeCasilla,origen.fila+centroDeCasilla,alturaDelCanon,
        destinoX,destinoY,azar.generarDecimalEnRango(vueloMinimoDeCanon,vueloMaximoDeCanon),TiroParabolico::gravedadTerrestreSimulada);
    bala->asignarMovimientoMatematico(std::move(tiro));
    const int serie=bala->obtenerNumeroDeSerie();
    objetos.push_back(std::move(bala));
    emit alOcurrirEventoVisual(TipoDeEventoVisual::CanonDisparado,serie);
}

void ControladorDelJuego::actualizarPresenciaDelVillano()
{
    if (!villanoObservado || !casoActivo) return;
    const bool climax=etapaActual==EtapaDelJuego::ClimaxTrampaArmada
        || (etapaActual==EtapaDelJuego::Pausa && etapaAntesDeLaPausa==EtapaDelJuego::ClimaxTrampaArmada);
    const bool debeEstarPresente=climax || relojDiaNoche.esDeNoche();
    if (debeEstarPresente && !villanoObservado->obtenerEstaActivo()) {
        candidatasDeGeneracion.clear();
        for (const auto casilla : casillasAlcanzables) {
            const double posicionX=casilla.columna+centroDeCasilla;
            const double posicionY=casilla.fila+centroDeCasilla;
            if (!estaFueraDeVista(casilla) || !villanoObservado->cabeEnPosicion(posicionX,posicionY,*mapa,true)
                || (trampa && trampa->contienePosicion(posicionX,posicionY))) continue;
            candidatasDeGeneracion.push_back(casilla);
        }
        if (candidatasDeGeneracion.empty()) return;
        azar.barajarListaDeCasillas(candidatasDeGeneracion);
        const auto casilla=candidatasDeGeneracion.front();
        villanoObservado->establecerPosicion(casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla);
        if (auto* cerebro=villanoObservado->modificarCerebro()) cerebro->configurarPatrulla(crearPuntosDePatrulla(casilla),true);
        villanoObservado->establecerPresencia(true);
    } else if (!debeEstarPresente && villanoObservado->obtenerEstaActivo() && estaFueraDeVista(villanoObservado->obtenerCasillaActual())) {
        villanoObservado->establecerPresencia(false);
    }
}

bool ControladorDelJuego::probarBloqueoSeguro(CoordenadaCasilla casilla)
{
    if (segundosDeBloqueoRestantes>0.0 || !mapa->esCasillaValida(casilla.columna,casilla.fila)
        || !estaFueraDeVista(casilla)) return false;
    const auto terreno=mapa->obtenerCasilla(casilla.columna,casilla.fila);
    if (!terreno.esAlcanzableDesdeElInicio || !terreno.esTransitable || terreno.tienePasoBloqueado
        || casilla==datosDelNivel.casillaAlmacen || casilla==datosDelNivel.casillaLampara
        || (trampa && trampa->contienePosicion(casilla.columna+centroDeCasilla,casilla.fila+centroDeCasilla))) return false;
    for (const auto& personaje : personajes)
        if (personaje->obtenerEstaActivo() && personaje->obtenerCasillaActual()==casilla) return false;
    for (const auto& objeto : objetos)
        if (objeto->obtenerEstaActivo() && objeto->obtenerCasillaActual()==casilla) return false;
    const auto origen=scooby->obtenerCasillaActual();
    if (origen==casilla) return false;
    const int ancho=mapa->obtenerAnchoEnCasillas();
    const auto indice=[ancho](CoordenadaCasilla punto){ return static_cast<std::size_t>(punto.fila)*ancho+punto.columna; };
    std::fill(marcasDePruebaDeBloqueo.begin(),marcasDePruebaDeBloqueo.end(),uint8_t{0});
    rutaDePruebaDeBloqueo.clear();
    rutaDePruebaDeBloqueo.push_back(origen);
    marcasDePruebaDeBloqueo[indice(origen)]=1;
    constexpr std::array<CoordenadaCasilla,4> vecinos{{{1,0},{-1,0},{0,1},{0,-1}}};
    for (std::size_t posicion=0; posicion<rutaDePruebaDeBloqueo.size(); ++posicion) {
        const auto actual=rutaDePruebaDeBloqueo[posicion];
        for (const auto desplazamiento : vecinos) {
            const CoordenadaCasilla vecino{actual.columna+desplazamiento.columna,actual.fila+desplazamiento.fila};
            if (!mapa->esCasillaValida(vecino.columna,vecino.fila) || vecino==casilla
                || marcasDePruebaDeBloqueo[indice(vecino)] || !mapa->esPosicionTransitable(vecino.columna+centroDeCasilla,vecino.fila+centroDeCasilla,true)) continue;
            marcasDePruebaDeBloqueo[indice(vecino)]=1;
            rutaDePruebaDeBloqueo.push_back(vecino);
        }
    }
    for (const auto accesible : casillasAlcanzables)
        if (accesible!=casilla && !marcasDePruebaDeBloqueo[indice(accesible)]) return false;
    mapa->cambiarBloqueoDeCasilla(casilla.columna,casilla.fila,true);
    return true;
}

void ControladorDelJuego::actualizarGiroYBloqueo(double segundos)
{
    if (numeroDelNivelActual!=2) return;
    if (segundosDeBloqueoRestantes>0.0) {
        segundosDeBloqueoRestantes=std::max(0.0,segundosDeBloqueoRestantes-segundos);
        if (segundosDeBloqueoRestantes<=0.0 && mapa->esCasillaValida(casillaBloqueada.columna,casillaBloqueada.fila)) {
            mapa->cambiarBloqueoDeCasilla(casillaBloqueada.columna,casillaBloqueada.fila,false);
            casillaBloqueada={-1,-1};
        }
    }
    if (villanoObservado && villanoObservado->obtenerEstaActivo()) {
        auto* cerebro=dynamic_cast<CerebroVillano*>(villanoObservado->modificarCerebro());
        CoordenadaCasilla objetivo;
        if (cerebro && cerebro->consumirSolicitudDeBloqueo(objetivo) && segundosDeBloqueoRestantes<=0.0) {
            constexpr std::array<CoordenadaCasilla,4> vecinos{{{1,0},{-1,0},{0,1},{0,-1}}};
            for (const auto desplazamiento : vecinos) {
                const CoordenadaCasilla candidata{objetivo.columna+desplazamiento.columna,objetivo.fila+desplazamiento.fila};
                if (probarBloqueoSeguro(candidata)) {
                    casillaBloqueada=candidata;
                    segundosDeBloqueoRestantes=segundosDeBloqueoDePasillo;
                    break;
                }
            }
        }
    }
    if (casoActivo->obtenerGiroSorpresa()!=TipoDeGiroSorpresa::CambioDeGuardia || cambioDeGuardiaRestaurado
        || etapaActual==EtapaDelJuego::ClimaxTrampaArmada) return;
    const double duracion=casoActivo->obtenerParametrosDelGiro().value(QStringLiteral("duracionEnSegundos")).toDouble(20.0);
    if (!cambioDeGuardiaAplicado && segundosJugados>=instanteDeCambioDeGuardia) {
        for (auto& personaje : personajes)
            if (personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante && personaje->modificarCerebro())
                personaje->modificarCerebro()->configurarPatrulla(crearPuntosDePatrulla(personaje->obtenerCasillaActual()),true);
        cambioDeGuardiaAplicado=true;
        emit alAnotarEnLibreta(QStringLiteral("Cambio de guardia: los recorridos han cambiado."),false);
    }
    if (cambioDeGuardiaAplicado && segundosJugados>=instanteDeCambioDeGuardia+duracion) {
        std::size_t indice=0;
        for (auto& personaje : personajes) {
            if (personaje->obtenerRol()!=TipoRolDelPersonaje::SecuazVigilante) continue;
            if (indice>=datosDelNivel.secuaces.size()) break;
            const auto& inicial=datosDelNivel.secuaces[indice++];
            if (personaje->modificarCerebro()) personaje->modificarCerebro()->configurarPatrulla(
                inicial.esRutaFija?inicial.puntosDeControl:crearPuntosDePatrulla(inicial.puntosDeControl.front()),!inicial.esRutaFija);
        }
        cambioDeGuardiaRestaurado=true;
    }
}

void ControladorDelJuego::iniciarClimax()
{
    if (numeroDelNivelActual!=2 || !villanoObservado) return;
    const bool pausado=etapaActual==EtapaDelJuego::Pausa;
    if (etapaActual==EtapaDelJuego::ClimaxTrampaArmada || (pausado && etapaAntesDeLaPausa==EtapaDelJuego::ClimaxTrampaArmada)) return;
    if (pausado) etapaAntesDeLaPausa=EtapaDelJuego::ClimaxTrampaArmada;
    else cambiarEtapa(EtapaDelJuego::ClimaxTrampaArmada);
    actualizarPresenciaDelVillano();
    for (auto& personaje : personajes)
        if (personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante || personaje->obtenerRol()==TipoRolDelPersonaje::CentinelaAlmacen
            || personaje->obtenerRol()==TipoRolDelPersonaje::VillanoFantasma)
            personaje->activarEstadoDePanico();
    segundosParaRetirarSecuaz=intervaloDeRetiroDeSecuaz;
}

void ControladorDelJuego::retirarSecuazFueraDeVista(double segundos)
{
    segundosParaRetirarSecuaz-=segundos;
    if (segundosParaRetirarSecuaz>0.0) return;
    segundosParaRetirarSecuaz=intervaloDeRetiroDeSecuaz;
    for (auto& personaje : personajes)
        if (personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante && personaje->obtenerEstaActivo()
            && estaFueraDeVista(personaje->obtenerCasillaActual())) {
            personaje->establecerPresencia(false);
            return;
        }
}

void ControladorDelJuego::evaluarReglasDeFinDePartida()
{
    const auto etapa=etapaActual==EtapaDelJuego::Pausa?etapaAntesDeLaPausa:etapaActual;
    if (!casoActivo || (etapa!=EtapaDelJuego::TutorialNivelUno && etapa!=EtapaDelJuego::ExploracionNivelDos
        && etapa!=EtapaDelJuego::ClimaxTrampaArmada)) return;
    if (trampa && trampa->obtenerVillanoCayoEnLaTrampa()) {
        emit alOcurrirEventoVisual(TipoDeEventoVisual::VillanoAtrapado,villanoObservado?villanoObservado->obtenerNumeroDeSerie():0);
        terminarPartida(true,QStringLiteral("El misterio ha sido resuelto."));
    } else if (trampa && trampa->obtenerScoobyCayoEnLaTrampa()) terminarPartida(false,QStringLiteral("Scooby cayó en su propia trampa."));
    else if (relojDiaNoche.seAcaboElTiempo()) terminarPartida(false,QStringLiteral("Se agotó el tiempo."));
    else if (recursos.estanProvisionesAgotadas()) terminarPartida(false,QStringLiteral("Se agotaron las provisiones."));
    else if (numeroDelNivelActual==2 && recursos.obtenerOportunidadesDeAcusacionRestantes()<=0)
        terminarPartida(false,QStringLiteral("Se agotaron las oportunidades de acusación."));
}

void ControladorDelJuego::terminarPartida(bool fueVictoria,const QString& motivo)
{
    if (etapaActual==EtapaDelJuego::Victoria || etapaActual==EtapaDelJuego::Derrota || etapaActual==EtapaDelJuego::MenuPrincipal) return;
    relojDeCuadros.stop();
    conversacionAbierta=acertijoAbierto=false;
    ultimoEstadoDeTeclado={};
    if (casoActivo) perfil.ultimasMisionesJugadas=casoActivo->obtenerCodigosDeMisiones();
    if (fueVictoria) {
        derrotasSeguidas=0;
        if (numeroDelNivelActual==2 && casoActivo) {
            if (perfil.casosResueltosTotales<std::numeric_limits<int>::max()) ++perfil.casosResueltosTotales;
            const int culpable=casoActivo->obtenerIndiceDelCulpable();
            if (culpable>=0 && culpable<Caso::cantidadDeSospechosos) perfil.villanosDesenmascarados[culpable]=true;
            const int tiempo=std::max(1,static_cast<int>(std::ceil(segundosJugados)));
            if (perfil.mejorTiempoEnSegundos==0 || tiempo<perfil.mejorTiempoEnSegundos) perfil.mejorTiempoEnSegundos=tiempo;
        }
    } else if (derrotasSeguidas<Dificultad::derrotasParaAsistencia) ++derrotasSeguidas;
    cambiarEtapa(fueVictoria?EtapaDelJuego::Victoria:EtapaDelJuego::Derrota);
    try { gestorDeGuardado.guardarPerfilEnDisco(perfil); }
    catch (const std::exception& error) { emit alOcurrirErrorCritico(QString::fromUtf8(error.what())); }
    emit alTerminarPartida(fueVictoria,motivo);
}
