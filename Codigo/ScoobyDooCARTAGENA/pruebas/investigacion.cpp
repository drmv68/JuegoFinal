#include "investigacion/caso.h"
#include "investigacion/acusacion.h"
#include "investigacion/misiones/mision_hablar.h"
#include "investigacion/misiones/mision_traer.h"
#include "investigacion/misiones/mision_examinar.h"
#include "fisicas/pendulo_amortiguado.h"
#include "inteligencia/avisos_entre_agentes.h"
#include "herramientas/azar_con_semilla.h"
#include "mapa/mapa.h"
#include "personajes/scooby.h"
#include "juego/recursos_de_la_partida.h"
#include "juego/reloj_dia_noche.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

QJsonObject entrada(int codigo, const QString& tipo, const QJsonObject& parametros)
{
    return {{"codigo",codigo},{"tipo",tipo},{"titulo",QString::number(codigo)},
            {"textoDeLaPista",QStringLiteral("Pista {sector} {referencia} {marca}")},{"parametros",parametros}};
}

QJsonObject crearBancoDeMisiones()
{
    const auto hablar = QJsonObject{{"rol","CiudadanoInformativo"},{"claveObjetivo","guardia"}};
    const auto traer = QJsonObject{{"entrega","cantinero"},{"categoria","PistaDeLugar"},{"cantidad",1}};
    return {{"fijas",QJsonArray{entrada(1,"hablar",hablar),entrada(2,"pendulo",{})}},
        {"porPaso",QJsonObject{
            {"sector",QJsonArray{entrada(11,"traer",traer),entrada(12,"hablar",hablar),entrada(13,"examinar",{{"objetivo","sector"}})}},
            {"referencia",QJsonArray{entrada(21,"traer",traer),entrada(22,"hablar",hablar),entrada(23,"examinar",{{"objetivo","almacen"}})}},
            {"marca",QJsonArray{entrada(31,"examinar",{{"objetivo","trampa"},{"soloDeNoche",true}}),entrada(32,"pendulo",{}),
                entrada(33,"examinar",{{"objetivo","trampa"},{"sensorSonoro",true}})}}}}};
}

QJsonObject crearBancoDeIdentidades()
{
    constexpr std::array<std::array<int,3>,5> rasgos{{{{0,1,2}},{{0,1,3}},{{0,2,4}},{{1,3,4}},{{2,3,4}}}};
    QJsonArray fichas;
    for (int indice=0; indice<5; ++indice) {
        const QString clave = QString::number(indice);
        fichas.append(QJsonObject{{"nombre",QStringLiteral("Prueba ")+clave},{"oficio","Oficio"},
            {"retrato",clave},{"fragmentoDeCarta","Fragmento"},{"fraseAlSerDescubierto","Frase"},
            {"rasgos",QJsonArray{rasgos[indice][0],rasgos[indice][1],rasgos[indice][2]}}});
    }
    return {{"identidades",fichas}};
}

int main()
{
    try {
        Mapa mapa;
        mapa.inicializarDimensiones(20,20);
        for (int fila=1; fila<19; ++fila)
            for (int columna=1; columna<19; ++columna)
                mapa.modificarCasilla(columna,fila).esTransitable = 1;
        mapa.agregarSector({QStringLiteral("Plaza"),{1,1},{9,18}});
        mapa.agregarSector({QStringLiteral("Taberna"),{10,1},{18,18}});
        mapa.agregarReferencia({QStringLiteral("Fuente"),{5,5}});
        mapa.agregarReferencia({QStringLiteral("Pozo"),{15,15}});
        mapa.marcarCasillasAlcanzablesDesde({5,5});
        AzarConSemilla azar(12345);
        Scooby scooby(5.5,5.5,3.0);
        EstadoDeTeclado teclado;
        teclado.interactuarRecienPulsado = true;
        std::vector<std::unique_ptr<PersonajeNoJugable>> personajes;
        std::vector<std::unique_ptr<ObjetoDelEscenario>> objetos;
        personajes.push_back(std::make_unique<PersonajeNoJugable>(TipoRolDelPersonaje::CiudadanoInformativo,5.5,6.5));
        personajes.back()->establecerClaveDeDialogo(QStringLiteral("guardia"));
        auto lampara = std::make_unique<ObjetoDelEscenario>(CategoriaDeObjeto::LamparaOscilante,5.5,5.5);
        auto pendulo = std::make_unique<PenduloAmortiguado>();
        pendulo->configurarParametrosPendulo(5.5,5.5,1.0,0.4,0.3,0.01);
        lampara->asignarMovimientoMatematico(std::move(pendulo));
        objetos.push_back(std::move(lampara));
        SituacionActualDelMundo situacion{scooby,mapa,teclado,personajes,objetos};
        situacion.numeroDeSerieDelPersonajeInteractuado = personajes.front()->obtenerNumeroDeSerie();
        situacion.segundosTranscurridos = 0.05;
        std::vector<EfectoDeMisionEnElMundo> efectos;
        efectos.reserve(64);

        MisionHablar acertijo(22,1,QStringLiteral("Acertijo"),QStringLiteral("Pista"),TipoRolDelPersonaje::CiudadanoInformativo,QStringLiteral("guardia"));
        acertijo.configurarAcertijo(QStringLiteral("Pregunta"),{QStringLiteral("A"),QStringLiteral("B"),QStringLiteral("C")},1);
        acertijo.prepararMision(azar,mapa);
        acertijo.activar(efectos);
        comprobar(!acertijo.evaluarCumplimientoEnCuadro(situacion,efectos) && acertijo.esperaRespuesta(),"Inicio de acertijo");
        comprobar(acertijo.descartarOpcionPorGema()==0 && acertijo.descartarOpcionPorGema()==-1,"Una sola ayuda");
        comprobar(!acertijo.responderAcertijo(0) && acertijo.responderAcertijo(1),"Respuesta correcta");
        comprobar(acertijo.evaluarCumplimientoEnCuadro(situacion,efectos),"Acertijo completado");

        MisionTraer traer(11,0,QStringLiteral("Entrega"),QStringLiteral("Pista"),CategoriaDeObjeto::PistaDeLugar,1,{5,5},true,false);
        traer.prepararMision(azar,mapa);
        efectos.clear();
        traer.activar(efectos);
        comprobar(efectos.size()==1 && efectos.front().objetoPermanente,"Objeto de mision permanente");
        ObjetoDelEscenario jarra(CategoriaDeObjeto::PistaDeLugar,6.5,6.5);
        jarra.establecerCodigoDeLaMisionAsociada(11);
        comprobar(jarra.marcarComoRecolectado() && traer.registrarRecoleccion(jarra,efectos)
            && !traer.registrarRecoleccion(jarra,efectos),"Recoleccion sin duplicacion");
        comprobar(traer.evaluarCumplimientoEnCuadro(situacion,efectos),"Entrega de objeto");
        MisionExaminar examinar(31,2,QStringLiteral("Marca"),QStringLiteral("Pista"),{5,5},true,false);
        examinar.prepararMision(azar,mapa);
        efectos.clear();
        examinar.activar(efectos);
        comprobar(efectos.size()==1 && efectos.front().tipo==TipoDeEfectoDeMision::MostrarMarcaEnSuelo
            && efectos.front().marcaRequiereLinterna,"Marca presente antes de resolver mision");
        ObjetoDelEscenario marca(CategoriaDeObjeto::MarcaEnSuelo,5.5,5.5);
        marca.establecerMarcaRequiereLinterna(true);
        marca.revelarSiScoobyEstaCerca(scooby,false,4.0);
        comprobar(!marca.obtenerEsVisible(),"Marca oculta de dia");
        marca.revelarSiScoobyEstaCerca(scooby,true,3.0);
        comprobar(marca.obtenerEsVisible(),"Marca iluminada de noche");
        marca.revelarSiScoobyEstaCerca(scooby,false,4.0);
        comprobar(!marca.obtenerEsVisible(),"Marca vuelve a ocultarse de dia");
        comprobar(!examinar.evaluarCumplimientoEnCuadro(situacion,efectos),"Marca no visible de dia");
        situacion.esDeNoche=true;
        situacion.radioDeLinternaEnCasillas=3.0;
        comprobar(examinar.evaluarCumplimientoEnCuadro(situacion,efectos) && efectos.size()==1,"Marca nocturna sin duplicado");

        const QJsonObject misiones=crearBancoDeMisiones();
        const QJsonObject identidades=crearBancoDeIdentidades();
        const QJsonObject trampas{{"trampas",QJsonArray{QJsonObject{{"nombre","Jaula"},{"descripcionDeLaMarca","Tierra removida"},{"dibujo","jaula"}}}}};
        const QJsonObject giros{{"giros",QJsonArray{QJsonObject{{"tipo","CambioDeGuardia"},{"descripcion","Cambio"}},
            QJsonObject{{"tipo","NieblaDelPuerto"},{"descripcion","Niebla"}},QJsonObject{{"tipo","BombardeoIngles"},{"descripcion","Bombardeo"}},
            QJsonObject{{"tipo","RumorFalso"},{"descripcion","Rumor"}}}}};
        Caso caso;
        caso.configurarBancos(misiones,identidades,trampas,giros);
        const ContextoDeMisionesDelNivel contexto{{5,5},{5,5},{6,6},{7,7}};
        caso.armarCasoFijoNivelUno(azar,mapa,contexto);
        caso.iniciarMisiones();
        caso.evaluarProgresoDeMisionesEnCuadro(situacion);
        comprobar(caso.obtenerPasoActualDeUbicacion()==1,"Primera mision tutorial");
        caso.evaluarProgresoDeMisionesEnCuadro(situacion);
        comprobar(caso.estaTutorialCompleto(),"Tutorial y pendulo");

        PerfilDeUsuario perfil;
        perfil.villanosDesenmascarados = {true,true,true,true,false};
        perfil.ultimasMisionesJugadas = {11,12,21,22,31,32};
        azar.inicializarConSemillaFija(12345);
        caso.sortearCasoAleatorioNivelDos(azar,mapa,perfil,contexto);
        const auto centro = caso.obtenerCasillaCentralDeLaTrampa();
        const auto giro = caso.obtenerGiroSorpresa();
        comprobar(caso.obtenerIndiceDelCulpable()==4,"Prioridad de identidades nuevas");
        comprobar(caso.obtenerCodigosDeMisiones()==std::vector<int>{13,23,33},"Evitar misiones recientes");
        const auto iniciales = caso.iniciarMisiones();
        comprobar(std::count_if(iniciales.begin(),iniciales.end(),[](const auto& efecto){return efecto.categoria==CategoriaDeObjeto::EvidenciaDeSospechoso;})==3,"Tres evidencias");
        comprobar(caso.iniciarMisiones().empty(),"Inicio unico");
        Caso repetido;
        repetido.configurarBancos(misiones,identidades,trampas,giros);
        azar.inicializarConSemillaFija(12345);
        repetido.sortearCasoAleatorioNivelDos(azar,mapa,perfil,contexto);
        comprobar(repetido.obtenerCasillaCentralDeLaTrampa()==centro && repetido.obtenerGiroSorpresa()==giro
            && repetido.obtenerCodigosDeMisiones()==caso.obtenerCodigosDeMisiones(),"Semilla reproducible");
        repetido.iniciarMisiones();

        RecursosDeLaPartida recursos;
        recursos.reiniciar(Dificultad::obtenerParametros(NivelDeDificultad::Medio),false);
        RelojDiaNoche reloj;
        reloj.reiniciar(900,270,135);
        BuzonCompartidoDeAvisos buzon;
        Acusacion acusacion;
        comprobar(acusacion.procesarAcusacionContraSospechoso(0,EtapaDelJuego::ExploracionNivelDos,repetido,recursos,reloj,buzon)
            ==ResultadoDeAcusacion::ErrorInocenteTachado && reloj.obtenerSegundosRestantes()==720.0
            && recursos.obtenerOportunidadesDeAcusacionRestantes()==1 && buzon.segundosDeAlertaGlobalRestantes==15.0,"Penalizacion");
        comprobar(acusacion.procesarAcusacionContraSospechoso(0,EtapaDelJuego::ExploracionNivelDos,repetido,recursos,reloj,buzon)
            ==ResultadoDeAcusacion::AcusacionNoPermitida,"No repetir acusacion");
        comprobar(acusacion.procesarAcusacionContraSospechoso(1,EtapaDelJuego::ExploracionNivelDos,repetido,recursos,reloj,buzon)
            ==ResultadoDeAcusacion::ErrorSinOportunidadesDerrota,"Derrota por acusaciones");
        for (int rasgo : caso.obtenerCulpable().codigosDeRasgo) caso.registrarEvidenciaYDescartarSospechosos(rasgo);
        comprobar(caso.obtenerCantidadDeEvidenciasConfirmadas()==3
            && std::count(caso.obtenerSospechososTachados().begin(),caso.obtenerSospechososTachados().end(),true)==4,"Deduccion unica");
        recursos.reiniciar(Dificultad::obtenerParametros(NivelDeDificultad::Medio),false);
        reloj.reiniciar(900,270,135);
        comprobar(acusacion.procesarAcusacionContraSospechoso(4,EtapaDelJuego::ExploracionNivelDos,caso,recursos,reloj,buzon)
            ==ResultadoDeAcusacion::AciertoVillanoExpuesto && reloj.obtenerSegundosRestantes()==930.0
            && recursos.obtenerGemasDisponibles()==1,"Bono de acierto");
        for (int paso=0; paso<3; ++paso) {
            const auto* mision=dynamic_cast<const MisionExaminar*>(caso.obtenerMisionActual());
            comprobar(mision!=nullptr,"Solo mision activa");
            const auto marca=mision->obtenerCasillaDeLaMarca();
            scooby.establecerPosicion(marca.columna+0.5,marca.fila+0.5);
            caso.evaluarProgresoDeMisionesEnCuadro(situacion);
        }
        comprobar(caso.estaTrampaListaParaSerArmada(),"Tres pasos de ubicacion");
        std::cout<<"Investigacion: pruebas superadas.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
