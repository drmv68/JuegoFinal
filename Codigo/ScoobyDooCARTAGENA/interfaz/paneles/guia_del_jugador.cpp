#include "paneles/guia_del_jugador.h"
#include "juego/controlador_del_juego.h"
#include "investigacion/misiones/mision_hablar.h"
#include "investigacion/misiones/mision_traer.h"
#include "investigacion/misiones/mision_examinar.h"

namespace {
enum class CodigoDeMision : int {
    ParteDelCentinela=1, SombraQueBaila=2, TestigoConMiedo=11, DosVersiones=12,
    HuellasDeLodo=13, Contrabando=21, AcertijoDelVigia=22, ReciboDelAlmacen=23,
    TintaNocturna=31, SombraDeLampara=32, CalienteOFrio=33
};

QString nombreDeInterlocutor(const QString& clave)
{
    if (clave==QLatin1String("CENTINELA_ALMACEN")) return QStringLiteral("Centinela");
    if (clave==QLatin1String("CANTINERO")) return QStringLiteral("Cantinero");
    if (clave==QLatin1String("INFORMANTE")) return QStringLiteral("Informante");
    if (clave==QLatin1String("VELMA")) return QStringLiteral("Velma");
    return QStringLiteral("Interlocutor");
}

ObjetivoDeGuia personaje(const QString& clave)
{
    return {TipoObjetivoDeGuia::Personaje,clave,nombreDeInterlocutor(clave),{-1,-1}};
}
}

EstadoDeGuia GuiaDelJugador::consultarEstado(const ControladorDelJuego& controlador)
{
    EstadoDeGuia estado;
    const auto* caso=controlador.obtenerCaso();
    const auto* scooby=controlador.obtenerScooby();
    if (!caso || !scooby) {
        estado.titulo=QStringLiteral("Preparando la aventura");
        estado.instruccion=QStringLiteral("Selecciona un nivel para comenzar.");
        return estado;
    }
    const auto* mision=caso->obtenerMisionActual();
    const auto* trampa=controlador.obtenerTrampa();
    const int confirmadas=caso->obtenerCantidadDeEvidenciasConfirmadas();
    const int enMano=static_cast<int>(scooby->obtenerEvidenciasEnLaMano().size());
    constexpr int evidenciasNecesarias=static_cast<int>(FichaDeSospechoso::cantidadDeRasgos);
    if (caso->esCasoDeTutorial()) {
        estado.progreso=QStringLiteral("TUTORIAL %1/%2 · WASD mover · Espacio correr · E interactuar")
            .arg(caso->obtenerPasoActualDeUbicacion()).arg(Caso::cantidadDeMisionesDelTutorial);
    } else {
        estado.progreso=QStringLiteral("INVESTIGACIÓN %1/%2 · Evidencias confirmadas %3/%4 · En mano %5 · Tab: libreta")
            .arg(caso->obtenerPasoActualDeUbicacion()).arg(Caso::cantidadDePasosDeUbicacion)
            .arg(confirmadas).arg(evidenciasNecesarias).arg(enMano);
    }
    if (trampa && trampa->obtenerEstadoActual()==EstadoDeLaTrampa::ArmadaInvisible) {
        estado.titulo=QStringLiteral("CLÍMAX · Captura al fantasma");
        estado.instruccion=QStringLiteral("Sal de la zona marcada, atrae al fantasma hacia ella y no vuelvas a pisarla. Evita a los guardias y los impactos.");
        estado.objetivo={TipoObjetivoDeGuia::Trampa,{},QStringLiteral("Trampa"),trampa->obtenerCasillaActual()};
        return estado;
    }
    if (mision) {
        estado.titulo=mision->obtenerTituloParaLaLibreta();
        switch (static_cast<CodigoDeMision>(mision->obtenerCodigoDeLaMision())) {
        case CodigoDeMision::ParteDelCentinela:
            estado.instruccion=QStringLiteral("Busca al guardia señalado como Centinela. Acércate a él y pulsa E para hablar.");
            estado.objetivo=personaje(QStringLiteral("CENTINELA_ALMACEN"));
            break;
        case CodigoDeMision::SombraQueBaila:
        case CodigoDeMision::SombraDeLampara:
            estado.instruccion=QStringLiteral("Acércate a la lámpara colgante. Espera a que llegue a un extremo de su oscilación y pulsa E cuando el aviso diga ¡AHORA!");
            estado.objetivo={TipoObjetivoDeGuia::Lampara,{},QStringLiteral("Lámpara"),{-1,-1}};
            break;
        case CodigoDeMision::TestigoConMiedo:
        case CodigoDeMision::Contrabando:
            if (const auto* entrega=dynamic_cast<const MisionTraer*>(mision)) {
                const int recogidas=entrega->obtenerCantidadRecolectadaHastaAhora();
                const int total=entrega->obtenerCantidadRequerida();
                if (recogidas>=total) {
                    estado.instruccion=QStringLiteral("Ya tienes los objetos (%1/%2). Regresa al cantinero señalado y pulsa E.").arg(recogidas).arg(total);
                    estado.objetivo=personaje(QStringLiteral("CANTINERO"));
                } else if (mision->obtenerCodigoDeLaMision()==static_cast<int>(CodigoDeMision::Contrabando)) {
                    estado.instruccion=QStringLiteral("Busca los objetos de contrabando junto a los arbustos y pasa sobre ellos (%1/%2). Después vuelve al cantinero.").arg(recogidas).arg(total);
                } else {
                    estado.instruccion=QStringLiteral("Explora y recoge el objeto de misión pasando sobre él (%1/%2). Después vuelve al cantinero.").arg(recogidas).arg(total);
                }
            }
            break;
        case CodigoDeMision::DosVersiones:
        case CodigoDeMision::AcertijoDelVigia:
            if (const auto* hablar=dynamic_cast<const MisionHablar*>(mision)) {
                const auto& clave=hablar->obtenerClaveDelSiguienteInterlocutor();
                estado.instruccion=QStringLiteral("Busca a %1, acércate y pulsa E. Escucha su testimonio y responde el acertijo cuando aparezca.")
                    .arg(nombreDeInterlocutor(clave));
                estado.objetivo=personaje(clave);
            }
            break;
        case CodigoDeMision::HuellasDeLodo:
            if (const auto* examen=dynamic_cast<const MisionExaminar*>(mision)) {
                const auto casilla=examen->obtenerCasillaDeLaMarca();
                const auto* mapa=controlador.obtenerMapa();
                const QString vertical=mapa && casilla.fila<mapa->obtenerAltoEnCasillas()/2?QStringLiteral("norte"):QStringLiteral("sur");
                const QString horizontal=mapa && casilla.columna<mapa->obtenerAnchoEnCasillas()/2?QStringLiteral("oeste"):QStringLiteral("este");
                estado.instruccion=QStringLiteral("Busca huellas en la zona aproximada %1-%2 del mapa. Explora hasta ver una marca y pulsa E cerca de ella.")
                    .arg(vertical,horizontal);
            }
            break;
        case CodigoDeMision::ReciboDelAlmacen:
            if (const auto* examen=dynamic_cast<const MisionExaminar*>(mision)) {
                estado.instruccion=QStringLiteral("Ve al almacén señalado y pulsa E cerca del recibo en el suelo.");
                estado.objetivo={TipoObjetivoDeGuia::Almacen,{},QStringLiteral("Almacén"),examen->obtenerCasillaDeLaMarca()};
            }
            break;
        case CodigoDeMision::TintaNocturna:
            estado.instruccion=controlador.obtenerReloj().esDeNoche()
                ?QStringLiteral("Consulta la referencia de la libreta (Tab). Acércate con la linterna a la marca y pulsa E.")
                :QStringLiteral("La tinta solo aparece de noche. Consulta la libreta (Tab) y explora la zona mientras llega la oscuridad.");
            break;
        case CodigoDeMision::CalienteOFrio:
            estado.instruccion=QStringLiteral("Consulta las pistas de la libreta y escucha el sensor. Los pulsos se aceleran al acercarte a la marca; pulsa E al encontrarla.");
            break;
        }
        if (estado.instruccion.isEmpty()) estado.instruccion=QStringLiteral("Consulta la libreta y continúa la investigación.");
        return estado;
    }
    if (caso->estaTrampaListaParaSerArmada() && trampa) {
        if (!caso->estaCulpableExpuesto() && confirmadas<evidenciasNecesarias) {
            if (enMano>0) {
                estado.titulo=QStringLiteral("Entrega las evidencias a Velma");
                estado.instruccion=QStringLiteral("Ve a Velma, pulsa E y comprueba qué sospechosos descarta. Sigue recogiendo las evidencias que falten.");
                estado.objetivo=personaje(QStringLiteral("VELMA"));
            } else {
                estado.titulo=QStringLiteral("Completa la investigación del culpable");
                estado.instruccion=QStringLiteral("Recoge las evidencias que faltan explorando la ciudad y llévalas a Velma. Abre Tab para comparar los rasgos.");
            }
        } else if (!caso->estaCulpableExpuesto()) {
            estado.titulo=QStringLiteral("Formula una acusación");
            estado.instruccion=QStringLiteral("Abre la libreta (Tab), revisa las evidencias confirmadas y selecciona al sospechoso compatible. Acusar mal tiene penalización.");
        } else {
            estado.titulo=QStringLiteral("Arma la trampa");
            estado.instruccion=QStringLiteral("Ve a la zona de la trampa señalada. Cerca del centro, mantén E durante %1 segundos para armarla.")
                .arg(Trampa::segundosNecesariosParaArmar,0,'f',1);
            estado.objetivo={TipoObjetivoDeGuia::Trampa,{},QStringLiteral("Armar trampa"),trampa->obtenerCasillaActual()};
        }
    } else {
        estado.titulo=QStringLiteral("Continúa la aventura");
        estado.instruccion=QStringLiteral("Consulta las pistas y el progreso en la libreta.");
    }
    return estado;
}

QString GuiaDelJugador::textoDeAyuda()
{
    return QStringLiteral(
        "TU MISIÓN: investigar las apariciones de Cartagena, reunir pistas y atrapar al falso fantasma.\n\n"
        "CONTROLES: WASD para moverte; Espacio para correr; E para interactuar. "
        "Tab abre la libreta y Esc pausa. F1 vuelve a abrir esta ayuda.\n\n"
        "TUTORIAL: sigue el objetivo de la parte superior. Habla con el centinela señalado y examina la lámpara en el momento indicado.\n\n"
        "NIVEL 2: completa tres misiones de ubicación. Recoge evidencias pasando sobre ellas y entrégaselas a Velma con E. "
        "Consulta la libreta para descartar sospechosos; no acuses al azar.\n\n"
        "SUPERVIVENCIA: controla el tiempo, las provisiones y el aliento. Lleva provisiones al almacén; Fred intercambia gemas por provisiones, "
        "Daphne puede esconderte y Shaggy ofrece indicios. Evita guardias y avisos rojos de impacto.\n\n"
        "FINAL: cuando termines las misiones y deduzcas al culpable, acúsalo desde la libreta. "
        "Mantén E cerca del centro de la trampa para armarla, sal de su zona y atrae al fantasma sin regresar a ella.");
}
