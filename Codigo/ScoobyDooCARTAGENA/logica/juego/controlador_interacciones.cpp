#include "juego/controlador_del_juego.h"
#include "inteligencia/cerebro_ciudadano_y_amigo.h"
#include "inteligencia/cerebro_villano.h"
#include "investigacion/misiones/mision_hablar.h"
#include "herramientas/calculos_espaciales.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

bool ControladorDelJuego::estaCercaDeScooby(double posicionX,double posicionY,double distancia) const
{
    return CalculosEspaciales::calcularDistanciaAlCuadrado(scooby->obtenerPosicionX(),scooby->obtenerPosicionY(),
        posicionX,posicionY)<=distancia*distancia;
}

void ControladorDelJuego::resolverColisiones()
{
    const bool climax=etapaActual==EtapaDelJuego::ClimaxTrampaArmada;
    std::size_t indice=0;
    while (indice<objetos.size()) {
        auto& objeto=*objetos[indice];
        const int serie=objeto.obtenerNumeroDeSerie();
        if (objeto.obtenerCategoria()==CategoriaDeObjeto::BalaDeCanon && objeto.obtuvoImpactoDeCanon()) {
            const bool impactoCercano=estaCercaDeScooby(objeto.obtenerPosicionX(),objeto.obtenerPosicionY(),radioDeImpactoDeCanon);
            objeto.establecerActivo(false);
            if (impactoCercano) {
                emit alOcurrirEventoVisual(TipoDeEventoVisual::CanonImpactoCercano,serie);
                if (climax) {
                    terminarPartida(false,QStringLiteral("Impacto de cañón."));
                    return;
                }
            }
        }
        if (objeto.esRecolectablePorScooby() && scooby->colisionaCon(objeto)) {
            const auto categoria=objeto.obtenerCategoria();
            const bool esProvisionNormal=categoria==CategoriaDeObjeto::ProvisionDeSuministro
                && objeto.obtenerCodigoDeLaMisionAsociada()<0;
            if ((!esProvisionNormal || scooby->cargarProvision()) && objeto.marcarComoRecolectado()) {
                if (objeto.obtenerCodigoDeLaMisionAsociada()>=0)
                    aplicarEfectosDeMision(casoActivo->registrarRecoleccion(objeto));
                else {
                    switch (categoria) {
                    case CategoriaDeObjeto::EvidenciaDeSospechoso:
                        scooby->agregarEvidencia(objeto.obtenerCodigoDeEvidencia());
                        emit alAnotarEnLibreta(QStringLiteral("Evidencia recogida. Llévala a Velma."),false);
                        break;
                    case CategoriaDeObjeto::FrutaSprintInfinito: scooby->activarSprintInfinitoPorFruta(); break;
                    case CategoriaDeObjeto::GemaDeIntercambio: recursos.agregarGemas(1); break;
                    case CategoriaDeObjeto::RelojTiempoExtra: relojDiaNoche.aplicarBonoDeTiempo(segundosDeBonoDelReloj); break;
                    default: break;
                    }
                }
                emit alOcurrirEventoVisual(TipoDeEventoVisual::ObjetoRecogido,serie);
            }
        }
        if (!objetos[indice]->obtenerEstaActivo()) {
            if (indice+1!=objetos.size()) std::swap(objetos[indice],objetos.back());
            objetos.pop_back();
        } else ++indice;
    }
    if (numeroDelNivelActual==1) return;
    for (const auto& personaje : personajes) {
        if (!personaje->obtenerEstaActivo() || !scooby->colisionaCon(*personaje)) continue;
        const int serie=personaje->obtenerNumeroDeSerie();
        if (personaje->obtenerRol()==TipoRolDelPersonaje::VillanoFantasma) {
            const auto* cerebro=dynamic_cast<const CerebroVillano*>(personaje->obtenerCerebroObservador());
            if (climax && cerebro && cerebro->estaEnFuria()) {
                emit alOcurrirEventoVisual(TipoDeEventoVisual::ScoobyCapturado,serie);
                terminarPartida(false,QStringLiteral("El fantasma atrapó a Scooby durante la furia."));
                return;
            }
            if (climax) scooby->aplicarEmpujeDeFantasma(personaje->obtenerPosicionX(),personaje->obtenerPosicionY());
        } else if (personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante
            || personaje->obtenerRol()==TipoRolDelPersonaje::CentinelaAlmacen) {
            const auto consecuencia=scooby->recibirToqueDeSecuaz(climax);
            if (consecuencia==ConsecuenciaDelToque::Captura) {
                emit alOcurrirEventoVisual(TipoDeEventoVisual::ScoobyCapturado,serie);
                terminarPartida(false,QStringLiteral("Scooby fue capturado por un vigilante."));
                return;
            }
            if (consecuencia==ConsecuenciaDelToque::SoloRalentizado || consecuencia==ConsecuenciaDelToque::ActivarAlertaGlobal)
                emit alOcurrirEventoVisual(TipoDeEventoVisual::ScoobyRalentizado,serie);
            if (consecuencia==ConsecuenciaDelToque::ActivarAlertaGlobal) {
                buzonDeAvisos.activarAlertaGlobal(Acusacion::segundosDeAlerta);
                buzonDeAvisos.publicarNuevoAviso({serie,scooby->obtenerCasillaActual(),Acusacion::segundosDeAlerta,false});
                emit alOcurrirEventoVisual(TipoDeEventoVisual::AlertaGlobalActivada,serie);
            }
        }
    }
}

PersonajeNoJugable* ControladorDelJuego::resolverInteracciones(double segundos)
{
    if (trampa && casoActivo->estaTrampaListaParaSerArmada()
        && trampa->obtenerEstadoActual()==EstadoDeLaTrampa::OcultaSinArmar) {
        if (trampa->armarSiScoobyMantieneLaInteraccion(*scooby,ultimoEstadoDeTeclado.interactuarPresionado,segundos)) {
            emit alOcurrirEventoVisual(TipoDeEventoVisual::TrampaArmada,trampa->obtenerNumeroDeSerie());
            iniciarClimax();
        }
        if (ultimoEstadoDeTeclado.interactuarPresionado && estaCercaDeScooby(trampa->obtenerPosicionX(),
                trampa->obtenerPosicionY(),Trampa::distanciaMaximaParaIniciarArmado))
            return nullptr;
    }
    if (!ultimoEstadoDeTeclado.interactuarRecienPulsado) return nullptr;
    const auto almacen=datosDelNivel.casillaAlmacen;
    if (scooby->obtenerProvisionesCargadas()>0 && estaCercaDeScooby(almacen.columna+centroDeCasilla,
            almacen.fila+centroDeCasilla,radioDeInteraccion))
        recursos.sumarProvisiones(scooby->descargarProvisionesCompletas()*RecursosDeLaPartida::provisionesPorCarga);
    PersonajeNoJugable* elegido=nullptr;
    double menorDistancia=radioDeInteraccion*radioDeInteraccion;
    for (const auto& personaje : personajes) {
        if (!personaje->obtenerEstaActivo() || personaje->obtenerRol()==TipoRolDelPersonaje::VillanoFantasma
            || personaje->obtenerRol()==TipoRolDelPersonaje::SecuazVigilante) continue;
        const double distancia=CalculosEspaciales::calcularDistanciaAlCuadrado(scooby->obtenerPosicionX(),scooby->obtenerPosicionY(),
            personaje->obtenerPosicionX(),personaje->obtenerPosicionY());
        if (distancia>menorDistancia || !mapa->tieneLineaDeVista(scooby->obtenerCasillaActual(),personaje->obtenerCasillaActual())) continue;
        elegido=personaje.get();
        menorDistancia=distancia;
    }
    return elegido;
}

void ControladorDelJuego::abrirConversacion(PersonajeNoJugable& personaje,const QString& mensaje)
{
    if (!etapaPermiteSimular() || mensaje.isEmpty()) return;
    const QString clave=personaje.obtenerClaveDeDialogo();
    conversacionAbierta=true;
    pausarPartida();
    emit alIniciarConversacion(clave,clave.toLower(),mensaje);
}

void ControladorDelJuego::atenderConversacion(PersonajeNoJugable& personaje)
{
    auto* cerebro=dynamic_cast<CerebroCiudadanoYAmigo*>(personaje.modificarCerebro());
    QString mensaje;
    switch (personaje.obtenerServicioDisponible()) {
    case ServicioDeAmigo::RecibirEvidenciasDeVelma: {
        const auto& evidencias=scooby->obtenerEvidenciasEnLaMano();
        if (!evidencias.empty()) {
            for (int codigo : evidencias) {
                const int anteriores=casoActivo->obtenerCantidadDeEvidenciasConfirmadas();
                const auto descartados=casoActivo->registrarEvidenciaYDescartarSospechosos(codigo);
                for (int indice : descartados) emit alTacharSospechoso(indice);
                if (casoActivo->obtenerCantidadDeEvidenciasConfirmadas()!=anteriores) {
                    const auto rasgos=bancoDeIdentidades.value(QStringLiteral("rasgos")).toArray();
                    for (const auto& rasgo : rasgos)
                        if (rasgo.toObject().value(QStringLiteral("codigo")).toInt(-1)==codigo)
                            emit alAnotarEnLibreta(QStringLiteral("Velma confirmó: ")+rasgo.toObject().value(QStringLiteral("nombre")).toString(),false);
                }
            }
            scooby->entregarEvidencias();
            mensaje=QStringLiteral("He comparado las evidencias con las fichas. Revisa los sospechosos descartados.");
            emit alOcurrirEventoVisual(TipoDeEventoVisual::PistaDescubierta,personaje.obtenerNumeroDeSerie());
        }
        break;
    }
    case ServicioDeAmigo::CambiarGemaPorProvisiones:
        if (cerebro && !cerebro->puedePrestarServicio()) mensaje=QStringLiteral("Todavía no puedo preparar más provisiones.");
        else if (recursos.obtenerProvisionesActuales()>=RecursosDeLaPartida::provisionesMaximas) mensaje=QStringLiteral("La reserva está llena.");
        else if (recursos.consumirGemas(1)) {
            recursos.sumarProvisiones(RecursosDeLaPartida::provisionesPorIntercambioConFred);
            if (cerebro) cerebro->registrarServicioPrestado(CerebroCiudadanoYAmigo::segundosDeEsperaDeFred);
            mensaje=QStringLiteral("Aquí tienes 25 unidades de provisiones.");
        } else mensaje=QStringLiteral("Necesitas una gema para el intercambio.");
        break;
    case ServicioDeAmigo::OcultarAScooby:
        if (etapaActual==EtapaDelJuego::ClimaxTrampaArmada) mensaje=QStringLiteral("¡Ahora debes atraer al fantasma a la trampa!");
        else if (cerebro && !cerebro->puedePrestarServicio()) mensaje=QStringLiteral("Espera un momento antes de volver a esconderte.");
        else {
            scooby->activarEsconditeDeDaphne(CerebroCiudadanoYAmigo::segundosDeEsconditeDeDaphne);
            if (cerebro) cerebro->registrarServicioPrestado(CerebroCiudadanoYAmigo::segundosDeEsperaDeDaphne);
            mensaje=QStringLiteral("Quédate cerca, Scooby. Estás oculto durante unos segundos.");
        }
        break;
    case ServicioDeAmigo::DarIndicioSutil:
        if (const auto* mision=casoActivo->obtenerMisionActual())
            mensaje=QStringLiteral("¡Scooby! Tu objetivo es: ")+mision->obtenerTituloParaLaLibreta();
        else mensaje=QStringLiteral("¡Es hora de preparar la trampa!");
        break;
    default: break;
    }
    if (mensaje.isEmpty()) {
        const auto encontrado=dialogosPorPersonaje.constFind(personaje.obtenerClaveDeDialogo());
        const auto generico=dialogosPorPersonaje.constFind(QStringLiteral("CIUDADANO"));
        const auto entrada=encontrado!=dialogosPorPersonaje.constEnd()?encontrado.value():
            (generico!=dialogosPorPersonaje.constEnd()?generico.value():QJsonObject{});
        const QString variante=cerebro?cerebro->obtenerVarianteDeDialogo(casoActivo->obtenerPasoActualDeUbicacion()):
            QStringLiteral("sinPistas");
        const auto opciones=entrada.value(variante).toArray();
        if (!opciones.isEmpty()) mensaje=opciones[azar.generarEnteroEnRango(0,static_cast<int>(opciones.size())-1)].toString();
    }
    if (cerebro) cerebro->registrarDialogoEntregado(casoActivo->obtenerPasoActualDeUbicacion());
    abrirConversacion(personaje,mensaje);
}

void ControladorDelJuego::aplicarEfectosDeMision(const std::vector<EfectoDeMisionEnElMundo>& efectos)
{
    for (const auto& efecto : efectos) aplicarEfectoDeMision(efecto);
}

void ControladorDelJuego::aplicarEfectoDeMision(const EfectoDeMisionEnElMundo& efecto)
{
    switch (efecto.tipo) {
    case TipoDeEfectoDeMision::AbrirPuerta:
        mapa->cambiarBloqueoDeCasilla(efecto.casilla.columna,efecto.casilla.fila,false);
        break;
    case TipoDeEfectoDeMision::CerrarPuerta:
        if (probarBloqueoSeguro(efecto.casilla)) {
            casillaBloqueada=efecto.casilla;
            segundosDeBloqueoRestantes=segundosDeBloqueoDePasillo;
        }
        break;
    case TipoDeEfectoDeMision::CrearObjetoEnElMapa:
    case TipoDeEfectoDeMision::MostrarMarcaEnSuelo: {
        if (!mapa->esCasillaValida(efecto.casilla.columna,efecto.casilla.fila)) throw std::runtime_error("Objeto de mision fuera del mapa.");
        const auto categoria=efecto.tipo==TipoDeEfectoDeMision::MostrarMarcaEnSuelo?CategoriaDeObjeto::MarcaEnSuelo:efecto.categoria;
        auto objeto=std::make_unique<ObjetoDelEscenario>(categoria,efecto.casilla.columna+centroDeCasilla,
            efecto.casilla.fila+centroDeCasilla);
        objeto->establecerCodigoDeEvidencia(efecto.codigoDeEvidencia);
        objeto->establecerCodigoDeLaMisionAsociada(efecto.codigoDeLaMision);
        if (efecto.objetoPermanente) objeto->establecerSegundosDeVidaRestante(ObjetoDelEscenario::segundosDeVidaPermanente);
        if (categoria==CategoriaDeObjeto::MarcaEnSuelo) {
            objeto->establecerMarcaRequiereLinterna(efecto.marcaRequiereLinterna);
            double radio=radioDeLinterna;
            if (obtenerNieblaActiva()) radio*=1.0-casoActivo->obtenerParametrosDelGiro().value(QStringLiteral("reduccionDeLaLinterna")).toDouble(0.3);
            objeto->revelarSiScoobyEstaCerca(*scooby,relojDiaNoche.esDeNoche(),radio);
        }
        objetos.push_back(std::move(objeto));
        break;
    }
    case TipoDeEfectoDeMision::CambiarDialogoDePersonaje:
        for (auto& personaje : personajes)
            if (personaje->obtenerClaveDeDialogo()==efecto.claveDePersonaje)
                personaje->establecerClaveDeDialogo(efecto.texto);
        break;
    case TipoDeEfectoDeMision::EntregarProvisiones: recursos.sumarProvisiones(efecto.cantidad); break;
    case TipoDeEfectoDeMision::EntregarGemas: recursos.agregarGemas(efecto.cantidad); break;
    case TipoDeEfectoDeMision::AlertarZona:
        buzonDeAvisos.publicarNuevoAviso({scooby->obtenerNumeroDeSerie(),efecto.casilla,segundosDeAlertaPorPista,false});
        emit alOcurrirEventoVisual(TipoDeEventoVisual::AlertaGlobalActivada,scooby->obtenerNumeroDeSerie());
        break;
    case TipoDeEfectoDeMision::TacharSospechoso:
        if (casoActivo->descartarSospechoso(efecto.cantidad)) emit alTacharSospechoso(efecto.cantidad);
        break;
    case TipoDeEfectoDeMision::EscribirEnLibreta:
        emit alAnotarEnLibreta(efecto.texto,efecto.esRumorSinConfirmar);
        if (!efecto.esRumorSinConfirmar) emit alOcurrirEventoVisual(TipoDeEventoVisual::PistaDescubierta,0);
        break;
    case TipoDeEfectoDeMision::SolicitarAcertijo:
        conversacionAbierta=acertijoAbierto=true;
        pausarPartida();
        emit alIniciarAcertijo(efecto.codigoDeLaMision);
        break;
    case TipoDeEfectoDeMision::PulsoSensor: emit alEmitirPulsoSensor(); break;
    }
}

void ControladorDelJuego::responderAcertijo(int indice)
{
    if (!acertijoAbierto || !casoActivo || etapaActual!=EtapaDelJuego::Pausa) return;
    auto* mision=casoActivo->modificarAcertijoActual();
    if (!mision || !mision->esperaRespuesta() || indice<0 || indice>=MisionHablar::cantidadDeOpciones
        || indice==mision->obtenerIndiceDeLaOpcionDescartadaPorGema()) return;
    const bool acertado=mision->responderAcertijo(indice);
    conversacionAbierta=acertijoAbierto=false;
    if (!acertado) emit alAnotarEnLibreta(QStringLiteral("Respuesta incorrecta. Puedes volver a intentar el acertijo."),true);
    reanudarPartida();
}

void ControladorDelJuego::gastarGemaEnAcertijo()
{
    if (!acertijoAbierto || !casoActivo || recursos.obtenerGemasDisponibles()<=0) return;
    if (auto* mision=casoActivo->modificarAcertijoActual()) {
        const int descartada=mision->descartarOpcionPorGema();
        if (descartada>=0 && recursos.consumirGemas(1)) {
            emit alDescartarOpcionDeAcertijo(descartada);
            publicarRecursosSiCambiaron();
        }
    }
}

void ControladorDelJuego::cerrarConversacion()
{
    if (!conversacionAbierta || acertijoAbierto) return;
    conversacionAbierta=false;
    reanudarPartida();
}

void ControladorDelJuego::acusarASospechoso(int indice)
{
    if (!casoActivo || conversacionAbierta) return;
    const auto etapa=etapaActual==EtapaDelJuego::Pausa?etapaAntesDeLaPausa:etapaActual;
    const auto resultado=acusacion.procesarAcusacionContraSospechoso(indice,etapa,*casoActivo,recursos,relojDiaNoche,buzonDeAvisos);
    if (resultado==ResultadoDeAcusacion::AcusacionNoPermitida) return;
    if (resultado==ResultadoDeAcusacion::AciertoVillanoExpuesto) {
        emit alOcurrirEventoVisual(TipoDeEventoVisual::AcusacionAcertada,indice);
        iniciarClimax();
    } else {
        emit alTacharSospechoso(indice);
        emit alOcurrirEventoVisual(TipoDeEventoVisual::AcusacionFallida,indice);
        buzonDeAvisos.publicarNuevoAviso({scooby->obtenerNumeroDeSerie(),scooby->obtenerCasillaActual(),Acusacion::segundosDeAlerta,false});
        if (resultado==ResultadoDeAcusacion::ErrorSinOportunidadesDerrota)
            terminarPartida(false,QStringLiteral("Se agotaron las oportunidades de acusación."));
    }
    sincronizarMomentoDelDia();
    evaluarReglasDeFinDePartida();
    publicarRecursosSiCambiaron();
}
