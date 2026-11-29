#include "mapa/cargador_de_niveles.h"
#include "investigacion/caso.h"
#include "herramientas/azar_con_semilla.h"
#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

ContextoDeMisionesDelNivel crearContexto(const DatosInicialesDelNivel& datos)
{
    ContextoDeMisionesDelNivel contexto;
    contexto.anclajeDeLampara = datos.casillaLampara;
    contexto.marcaDelTutorial = datos.casillaLampara;
    contexto.almacen = datos.casillaAlmacen;
    for (const auto& ciudadano : datos.ciudadanos)
        if (ciudadano.claveDialogo == QStringLiteral("CANTINERO")) contexto.cantinero = ciudadano.casilla;
    return contexto;
}

int main(int argc, char** argv)
{
    QCoreApplication aplicacion(argc, argv);
    try {
        const QString raiz = QStringLiteral(":/recursos_estaticos/");
        const QString carpetaDatos = raiz + QStringLiteral("datos/");
        const auto misiones = CargadorDeNiveles::leerBancoDeDatos(carpetaDatos + QStringLiteral("banco_de_misiones.txt"));
        const auto identidades = CargadorDeNiveles::leerBancoDeDatos(carpetaDatos + QStringLiteral("banco_de_identidades.txt"));
        const auto trampas = CargadorDeNiveles::leerBancoDeDatos(carpetaDatos + QStringLiteral("banco_de_trampas.txt"));
        const auto giros = CargadorDeNiveles::leerBancoDeDatos(carpetaDatos + QStringLiteral("banco_de_giros.txt"));
        const auto dialogos = CargadorDeNiveles::leerBancoDeDatos(carpetaDatos + QStringLiteral("banco_de_dialogos.txt"));
        comprobar(dialogos.size() == 14, "Cantidad de dialogos");
        for (auto iterador=dialogos.constBegin(); iterador!=dialogos.constEnd(); ++iterador) {
            const auto entrada = iterador.value().toObject();
            for (const auto& clave : {QStringLiteral("sinPistas"),QStringLiteral("conPistas"),
                     QStringLiteral("repetido"),QStringLiteral("reaccionAcusacion")})
                comprobar(!entrada.value(clave).toArray().isEmpty(),"Variante de dialogo ausente");
        }
        Mapa tutorial;
        DatosInicialesDelNivel datosTutorial;
        const QString carpetaTutorial=raiz+QStringLiteral("mapas/nivel1_patio/");
        CargadorDeNiveles::cargarNivelDesdeArchivos(carpetaTutorial+QStringLiteral("terreno.txt"),
            carpetaTutorial+QStringLiteral("detalles.txt"),1,tutorial,datosTutorial);
        comprobar(tutorial.obtenerAnchoEnCasillas()==36 && tutorial.obtenerAltoEnCasillas()==36,"Dimensiones tutorial");
        comprobar(datosTutorial.amigos.size()==4 && datosTutorial.ciudadanos.size()==2,"Personajes tutorial");
        Caso caso;
        caso.configurarBancos(misiones,identidades,trampas,giros);
        AzarConSemilla azar(12345);
        caso.armarCasoFijoNivelUno(azar,tutorial,crearContexto(datosTutorial));
        comprobar(caso.obtenerCodigosDeMisiones()==std::vector<int>{1,2},"Misiones tutorial");
        caso.iniciarMisiones();
        Mapa mapa;
        DatosInicialesDelNivel datos;
        const QString carpetaNivel=raiz+QStringLiteral("mapas/nivel2_ampliado/");
        CargadorDeNiveles::cargarNivelDesdeArchivos(carpetaNivel+QStringLiteral("terreno.txt"),
            carpetaNivel+QStringLiteral("detalles.txt"),2,mapa,datos);
        comprobar(mapa.obtenerAnchoEnCasillas()==60 && mapa.obtenerAltoEnCasillas()==60,"Dimensiones nivel dos");
        comprobar(datos.secuaces.size()==9 && datos.casillasCanones.size()==4,"Secuaces y canones");
        comprobar(mapa.obtenerSectores().size()==6 && !mapa.obtenerCasillasAptasParaTrampa().empty(),"Sectores y trampas");
        comprobar(dialogos.contains(QStringLiteral("CENTINELA_ALMACEN")),"Dialogo del centinela");
        for (const auto& ciudadano : datos.ciudadanos)
            comprobar(dialogos.contains(ciudadano.claveDialogo),"Dialogo de ciudadano");
        for (const auto& amigo : datos.amigos)
            comprobar(dialogos.contains(amigo.rolTexto),"Dialogo de amigo");

        const auto contexto=crearContexto(datos);
        constexpr std::array<std::array<int,3>,3> opciones{{{{11,12,13}},{{21,22,23}},{{31,32,33}}}};
        int combinacionesComprobadas=0;
        for (int identidad=0; identidad<Caso::cantidadDeSospechosos; ++identidad)
            for (int sector : opciones[0])
                for (int referencia : opciones[1])
                    for (int marca : opciones[2]) {
                        PerfilDeUsuario perfil;
                        perfil.villanosDesenmascarados.fill(true);
                        perfil.villanosDesenmascarados[identidad]=false;
                        const std::array<int,3> esperadas{sector,referencia,marca};
                        for (std::size_t paso=0; paso<opciones.size(); ++paso)
                            for (int codigo : opciones[paso])
                                if (codigo!=esperadas[paso]) perfil.ultimasMisionesJugadas.push_back(codigo);
                        azar.inicializarConSemillaFija(12345u+static_cast<unsigned int>(combinacionesComprobadas));
                        caso.sortearCasoAleatorioNivelDos(azar,mapa,perfil,contexto);
                        comprobar(caso.obtenerIndiceDelCulpable()==identidad,"Identidad no descubierta");
                        comprobar(caso.obtenerCodigosDeMisiones()==std::vector<int>{sector,referencia,marca},"Combinacion de misiones");
                        const auto centro=caso.obtenerCasillaCentralDeLaTrampa();
                        comprobar(mapa.obtenerCasilla(centro.columna,centro.fila).esAptaParaTrampa,"Trampa apta");
                        const auto& efectos=caso.iniciarMisiones();
                        int evidencias=0;
                        for (const auto& efecto : efectos) {
                            if (efecto.tipo!=TipoDeEfectoDeMision::CrearObjetoEnElMapa) continue;
                            comprobar(mapa.obtenerCasilla(efecto.casilla.columna,efecto.casilla.fila).esAlcanzableDesdeElInicio,"Objeto alcanzable");
                            if (efecto.categoria==CategoriaDeObjeto::EvidenciaDeSospechoso) ++evidencias;
                        }
                        comprobar(evidencias==3,"Tres evidencias");
                        for (int rasgo : caso.obtenerCulpable().codigosDeRasgo)
                            caso.registrarEvidenciaYDescartarSospechosos(rasgo);
                        comprobar(std::count(caso.obtenerSospechososTachados().begin(),caso.obtenerSospechososTachados().end(),true)==4,"Culpable unico");
                        ++combinacionesComprobadas;
                    }
        comprobar(combinacionesComprobadas==135,"Cantidad de combinaciones");
        QTemporaryDir carpetaTemporal;
        comprobar(carpetaTemporal.isValid(),"Directorio temporal");
        QFile archivo(carpetaTemporal.filePath(QStringLiteral("banco_corrupto.txt")));
        comprobar(archivo.open(QIODevice::WriteOnly),"Crear banco corrupto");
        archivo.write("{ JSON invalido");
        archivo.close();
        bool rechazo=false;
        try { CargadorDeNiveles::leerBancoDeDatos(archivo.fileName()); }
        catch (const std::runtime_error&) { rechazo=true; }
        comprobar(rechazo,"Rechazo de JSON corrupto");
        Caso invalido;
        rechazo=false;
        try { invalido.configurarBancos(misiones,QJsonObject{},trampas,giros); }
        catch (const std::runtime_error&) { rechazo=true; }
        comprobar(rechazo,"Rechazo de identidades incompletas");
        std::cout<<"Contenido: "<<combinacionesComprobadas<<" combinaciones preparadas correctamente.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
