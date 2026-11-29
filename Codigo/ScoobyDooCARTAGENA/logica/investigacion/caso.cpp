#include "investigacion/caso.h"
#include "investigacion/misiones/mision_hablar.h"
#include "investigacion/misiones/mision_traer.h"
#include "investigacion/misiones/mision_examinar.h"
#include "investigacion/misiones/mision_pendulo.h"
#include "herramientas/azar_con_semilla.h"
#include "herramientas/calculos_espaciales.h"
#include "mapa/mapa.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {
QString textoObligatorio(const QJsonObject& objeto, const char* clave)
{
    const QString texto = objeto.value(QLatin1String(clave)).toString().trimmed();
    if (texto.isEmpty()) throw std::runtime_error("Texto obligatorio ausente en banco.");
    return texto;
}

int enteroObligatorio(const QJsonObject& objeto, const char* clave, int minimo, int maximo)
{
    const auto valor = objeto.value(QLatin1String(clave));
    if (!valor.isDouble() || valor.toDouble() < minimo || valor.toDouble() > maximo
        || std::floor(valor.toDouble()) != valor.toDouble()) throw std::runtime_error("Entero invalido en banco.");
    return valor.toInt();
}

TipoRolDelPersonaje convertirRol(const QString& texto)
{
    if (texto == QStringLiteral("CiudadanoInformativo")) return TipoRolDelPersonaje::CiudadanoInformativo;
    if (texto == QStringLiteral("CentinelaAlmacen")) return TipoRolDelPersonaje::CentinelaAlmacen;
    if (texto == QStringLiteral("SecuazVigilante")) return TipoRolDelPersonaje::SecuazVigilante;
    if (texto == QStringLiteral("AmigoVelma")) return TipoRolDelPersonaje::AmigoVelma;
    if (texto == QStringLiteral("AmigoFred")) return TipoRolDelPersonaje::AmigoFred;
    if (texto == QStringLiteral("AmigoShaggy")) return TipoRolDelPersonaje::AmigoShaggy;
    if (texto == QStringLiteral("AmigoDaphne")) return TipoRolDelPersonaje::AmigoDaphne;
    throw std::runtime_error("Rol de mision desconocido.");
}

CategoriaDeObjeto convertirCategoria(const QString& texto)
{
    if (texto == QStringLiteral("PistaDeLugar")) return CategoriaDeObjeto::PistaDeLugar;
    if (texto == QStringLiteral("ProvisionDeSuministro")) return CategoriaDeObjeto::ProvisionDeSuministro;
    if (texto == QStringLiteral("GemaDeIntercambio")) return CategoriaDeObjeto::GemaDeIntercambio;
    throw std::runtime_error("Categoria de entrega desconocida.");
}

bool esAlcanzable(const Mapa& mapa, CoordenadaCasilla casilla)
{
    return mapa.esCasillaValida(casilla.columna, casilla.fila)
        && mapa.obtenerCasilla(casilla.columna, casilla.fila).esAlcanzableDesdeElInicio
        && mapa.esPosicionTransitable(casilla.columna + MisionBase::centroDeCasilla,
            casilla.fila + MisionBase::centroDeCasilla, true);
}

const std::array<QString, Caso::cantidadDePasosDeUbicacion> clavesDePaso{
    QStringLiteral("sector"), QStringLiteral("referencia"), QStringLiteral("marca")
};
const std::array<QString, Caso::cantidadDeGiros> clavesDeGiro{
    QStringLiteral("CambioDeGuardia"), QStringLiteral("NieblaDelPuerto"),
    QStringLiteral("BombardeoIngles"), QStringLiteral("RumorFalso")
};
}

Caso::Caso()
{
    listaDeMisionesActivas.reserve(cantidadDePasosDeUbicacion);
    codigosDeMisiones.reserve(cantidadDePasosDeUbicacion);
    anotacionesDeLaLibreta.reserve(cantidadMaximaDeEfectosPorCuadro);
    efectosDelCuadro.reserve(cantidadMaximaDeEfectosPorCuadro);
    efectosInicialesDelCaso.reserve(cantidadMaximaDeEfectosPorCuadro);
}

void Caso::configurarBancos(const QJsonObject& misiones, const QJsonObject& identidades,
                            const QJsonObject& trampas, const QJsonObject& giros)
{
    if (iniciado) throw std::logic_error("No se pueden cambiar bancos durante un caso.");
    const auto fijas = misiones.value(QStringLiteral("fijas")).toArray();
    const auto porPaso = misiones.value(QStringLiteral("porPaso")).toObject();
    if (fijas.size() != cantidadDeMisionesDelTutorial) throw std::runtime_error("Banco de tutorial incompleto.");
    constexpr std::array<int, cantidadDeMisionesDelTutorial> codigosFijos{1,2};
    constexpr std::array<std::array<int,cantidadDeOpcionesPorPaso>,cantidadDePasosDeUbicacion> codigosPorPaso{{{{11,12,13}},{{21,22,23}},{{31,32,33}}}};
    for (int indice = 0; indice < cantidadDeMisionesDelTutorial; ++indice)
        if (enteroObligatorio(fijas[indice].toObject(), "codigo", 1, 99) != codigosFijos[indice])
            throw std::runtime_error("Orden de tutorial invalido.");
    for (int paso = 0; paso < cantidadDePasosDeUbicacion; ++paso) {
        const auto opciones = porPaso.value(clavesDePaso[paso]).toArray();
        if (opciones.size() != cantidadDeOpcionesPorPaso) throw std::runtime_error("Paso de misiones incompleto.");
        std::array<int,cantidadDeOpcionesPorPaso> codigos{};
        for (int indice = 0; indice < cantidadDeOpcionesPorPaso; ++indice)
            codigos[indice] = enteroObligatorio(opciones[indice].toObject(), "codigo", 1, 99);
        std::sort(codigos.begin(),codigos.end());
        if (codigos != codigosPorPaso[paso]) throw std::runtime_error("Codigos de misiones invalidos.");
    }
    const auto fichas = identidades.value(QStringLiteral("identidades")).toArray();
    if (fichas.size() != cantidadDeSospechosos) throw std::runtime_error("Se necesitan cinco identidades.");
    std::array<FichaDeSospechoso,cantidadDeSospechosos> fichasValidadas{};
    std::array<unsigned int,cantidadDeSospechosos> mascaras{};
    for (int indice = 0; indice < cantidadDeSospechosos; ++indice) {
        const auto entrada = fichas[indice].toObject();
        auto& ficha = fichasValidadas[indice];
        ficha.nombre = textoObligatorio(entrada,"nombre");
        ficha.oficio = textoObligatorio(entrada,"oficio");
        ficha.claveDelRetrato = textoObligatorio(entrada,"retrato");
        ficha.fragmentoDeCarta = textoObligatorio(entrada,"fragmentoDeCarta");
        ficha.fraseAlSerDescubierto = textoObligatorio(entrada,"fraseAlSerDescubierto");
        const auto rasgos = entrada.value(QStringLiteral("rasgos")).toArray();
        if (rasgos.size() != static_cast<qsizetype>(FichaDeSospechoso::cantidadDeRasgos)) throw std::runtime_error("Cantidad de rasgos invalida.");
        for (int posicion = 0; posicion < rasgos.size(); ++posicion) {
            const auto valor = rasgos[posicion];
            if (!valor.isDouble() || valor.toDouble() != valor.toInt(-1) || valor.toInt(-1) < 0
                || valor.toInt(-1) >= cantidadDeRasgosDisponibles) throw std::runtime_error("Codigo de rasgo invalido.");
            const int codigo = valor.toInt();
            const unsigned int mascara = 1u << codigo;
            if (mascaras[indice] & mascara) throw std::runtime_error("Rasgo repetido.");
            mascaras[indice] |= mascara;
            ficha.codigosDeRasgo[posicion] = codigo;
        }
        for (int anterior = 0; anterior < indice; ++anterior)
            if (mascaras[anterior] == mascaras[indice] || fichasValidadas[anterior].nombre == ficha.nombre
                || fichasValidadas[anterior].claveDelRetrato == ficha.claveDelRetrato)
                throw std::runtime_error("Identidades no distinguibles.");
    }
    const auto variantes = trampas.value(QStringLiteral("trampas")).toArray();
    if (variantes.isEmpty()) throw std::runtime_error("Banco de trampas vacio.");
    std::vector<VarianteDeTrampa> variantesValidadas;
    variantesValidadas.reserve(static_cast<std::size_t>(variantes.size()));
    for (const auto& valor : variantes) {
        const auto entrada = valor.toObject();
        variantesValidadas.push_back({textoObligatorio(entrada,"nombre"),textoObligatorio(entrada,"descripcionDeLaMarca"),textoObligatorio(entrada,"dibujo")});
    }
    const auto listaDeGiros = giros.value(QStringLiteral("giros")).toArray();
    if (listaDeGiros.size() != cantidadDeGiros) throw std::runtime_error("Banco de giros incompleto.");
    std::array<QJsonObject,cantidadDeGiros> girosValidados{};
    for (const auto& valor : listaDeGiros) {
        const auto entrada = valor.toObject();
        const auto tipo = textoObligatorio(entrada,"tipo");
        textoObligatorio(entrada,"descripcion");
        const auto encontrado = std::find(clavesDeGiro.begin(),clavesDeGiro.end(),tipo);
        if (encontrado == clavesDeGiro.end()) throw std::runtime_error("Giro desconocido.");
        const auto indice = static_cast<std::size_t>(encontrado - clavesDeGiro.begin());
        if (!girosValidados[indice].isEmpty()) throw std::runtime_error("Giro repetido.");
        girosValidados[indice] = entrada;
    }
    bancoDeMisiones = misiones;
    listaDeCincoSospechosos = std::move(fichasValidadas);
    bancoDeTrampas = std::move(variantesValidadas);
    bancoDeGiros = std::move(girosValidados);
    configurado = true;
}

void Caso::reiniciar(bool tutorial, unsigned int semillaActual)
{
    if (!configurado) throw std::logic_error("Bancos no configurados.");
    listaDeMisionesActivas.clear();
    codigosDeMisiones.clear();
    anotacionesDeLaLibreta.clear();
    efectosDelCuadro.clear();
    efectosInicialesDelCaso.clear();
    sospechososTachados.fill(false);
    evidenciasConfirmadas.fill(false);
    pasoActualDeUbicacion = 0;
    indiceDelCulpable = -1;
    casillaCentralDeLaTrampa = casillaDeReferencia = casillaDelSector = {-1,-1};
    textoDelSector.clear();
    textoDeLaReferencia.clear();
    textoDeLaMarca.clear();
    parametrosDelGiro = QJsonObject{};
    varianteDeTrampa = VarianteDeTrampa{};
    culpableExpuesto = iniciado = false;
    esTutorial = tutorial;
    semilla = semillaActual;
}

QString Caso::reemplazarEtiquetasDelTexto(QString texto) const
{
    return texto.replace(QStringLiteral("{sector}"),textoDelSector)
        .replace(QStringLiteral("{referencia}"),textoDeLaReferencia).replace(QStringLiteral("{marca}"),textoDeLaMarca);
}

std::unique_ptr<MisionBase> Caso::crearMisionDesdeEntradaDelBanco(const QJsonObject& entrada, int paso,
    const ContextoDeMisionesDelNivel& contexto) const
{
    const int codigo = enteroObligatorio(entrada,"codigo",1,99);
    const auto tipo = textoObligatorio(entrada,"tipo");
    const auto titulo = textoObligatorio(entrada,"titulo");
    const auto pista = reemplazarEtiquetasDelTexto(textoObligatorio(entrada,"textoDeLaPista"));
    const auto parametros = entrada.value(QStringLiteral("parametros")).toObject();
    if (tipo == QStringLiteral("hablar")) {
        auto mision = std::make_unique<MisionHablar>(codigo,paso,titulo,pista,convertirRol(textoObligatorio(parametros,"rol")),
            parametros.value(QStringLiteral("claveObjetivo")).toString());
        const auto testigos = parametros.value(QStringLiteral("testigos")).toArray();
        std::vector<QString> claves;
        claves.reserve(static_cast<std::size_t>(testigos.size()));
        for (const auto& testigo : testigos) claves.push_back(testigo.toString());
        mision->configurarTestigos(std::move(claves));
        if (parametros.contains(QStringLiteral("pregunta"))) {
            const auto opciones = parametros.value(QStringLiteral("opciones")).toArray();
            if (opciones.size() != MisionHablar::cantidadDeOpciones) throw std::runtime_error("Opciones de acertijo invalidas.");
            mision->configurarAcertijo(reemplazarEtiquetasDelTexto(textoObligatorio(parametros,"pregunta")),
                {reemplazarEtiquetasDelTexto(opciones[0].toString()),reemplazarEtiquetasDelTexto(opciones[1].toString()),
                 reemplazarEtiquetasDelTexto(opciones[2].toString())},
                enteroObligatorio(parametros,"respuestaCorrecta",0,MisionHablar::cantidadDeOpciones-1));
        }
        return mision;
    }
    if (tipo == QStringLiteral("traer")) {
        const auto destino = textoObligatorio(parametros,"entrega");
        CoordenadaCasilla entrega{-1,-1};
        if (destino == QStringLiteral("cantinero")) entrega = contexto.cantinero;
        else if (destino == QStringLiteral("almacen")) entrega = contexto.almacen;
        else if (destino == QStringLiteral("referencia")) entrega = casillaDeReferencia;
        else throw std::runtime_error("Destino de entrega desconocido.");
        return std::make_unique<MisionTraer>(codigo,paso,titulo,pista,convertirCategoria(textoObligatorio(parametros,"categoria")),
            enteroObligatorio(parametros,"cantidad",1,MisionTraer::cantidadMaximaDeObjetos),entrega,
            parametros.value(QStringLiteral("generaAlerta")).toBool(),parametros.value(QStringLiteral("usarArbustos")).toBool());
    }
    if (tipo == QStringLiteral("examinar")) {
        const auto objetivo = textoObligatorio(parametros,"objetivo");
        CoordenadaCasilla marca{-1,-1};
        if (objetivo == QStringLiteral("sector")) marca = casillaDelSector;
        else if (objetivo == QStringLiteral("referencia")) marca = casillaDeReferencia;
        else if (objetivo == QStringLiteral("almacen")) marca = contexto.almacen;
        else if (objetivo == QStringLiteral("trampa")) marca = casillaCentralDeLaTrampa;
        else throw std::runtime_error("Objetivo de examen desconocido.");
        return std::make_unique<MisionExaminar>(codigo,paso,titulo,pista,marca,
            parametros.value(QStringLiteral("soloDeNoche")).toBool(),parametros.value(QStringLiteral("sensorSonoro")).toBool());
    }
    if (tipo == QStringLiteral("pendulo"))
        return std::make_unique<MisionPendulo>(codigo,paso,titulo,pista,contexto.anclajeDeLampara,
            esTutorial ? contexto.marcaDelTutorial : casillaCentralDeLaTrampa);
    throw std::runtime_error("Tipo de mision desconocido.");
}

void Caso::agregarMision(const QJsonObject& entrada, int paso, AzarConSemilla& azar, const Mapa& mapa,
                          const ContextoDeMisionesDelNivel& contexto)
{
    auto mision = crearMisionDesdeEntradaDelBanco(entrada,paso,contexto);
    mision->prepararMision(azar,mapa);
    const auto efectos = entrada.value(QStringLiteral("efectosAlCompletar")).toArray();
    for (const auto& valor : efectos) {
        const auto datos = valor.toObject();
        EfectoDeMisionEnElMundo efecto;
        const auto tipo = textoObligatorio(datos,"tipo");
        if (tipo == QStringLiteral("EntregarGemas")) {
            efecto.tipo = TipoDeEfectoDeMision::EntregarGemas;
            efecto.cantidad = enteroObligatorio(datos,"cantidad",1,100);
        } else if (tipo == QStringLiteral("EntregarProvisiones")) {
            efecto.tipo = TipoDeEfectoDeMision::EntregarProvisiones;
            efecto.cantidad = enteroObligatorio(datos,"cantidad",1,100);
        } else if (tipo == QStringLiteral("EscribirEnLibreta")) {
            efecto.tipo = TipoDeEfectoDeMision::EscribirEnLibreta;
            efecto.texto = reemplazarEtiquetasDelTexto(textoObligatorio(datos,"texto"));
        } else throw std::runtime_error("Efecto de finalizacion desconocido.");
        mision->agregarEfectoAlCompletar(std::move(efecto));
    }
    if (!entrada.value(QStringLiteral("efectosAlIniciar")).toArray().isEmpty())
        throw std::runtime_error("Los efectos de inicio explicitos aun no estan soportados.");
    codigosDeMisiones.push_back(mision->obtenerCodigoDeLaMision());
    listaDeMisionesActivas.push_back(std::move(mision));
}

void Caso::armarCasoFijoNivelUno(AzarConSemilla& azar, const Mapa& mapa, const ContextoDeMisionesDelNivel& contexto)
{
    reiniciar(true,azar.obtenerNumeroDeSemillaActiva());
    const auto fijas = bancoDeMisiones.value(QStringLiteral("fijas")).toArray();
    for (int indice = 0; indice < cantidadDeMisionesDelTutorial; ++indice)
        agregarMision(fijas[indice].toObject(),indice,azar,mapa,contexto);
}

void Caso::sortearCasoAleatorioNivelDos(AzarConSemilla& azar, const Mapa& mapa, const PerfilDeUsuario& perfil,
                                       const ContextoDeMisionesDelNivel& contexto)
{
    reiniciar(false,azar.obtenerNumeroDeSemillaActiva());
    std::array<int,cantidadDeSospechosos> candidatos{};
    int cantidad = 0;
    for (int indice = 0; indice < cantidadDeSospechosos; ++indice)
        if (!perfil.villanosDesenmascarados[indice]) candidatos[cantidad++] = indice;
    if (cantidad == 0)
        for (int indice = 0; indice < cantidadDeSospechosos; ++indice) candidatos[cantidad++] = indice;
    indiceDelCulpable = candidatos[azar.generarEnteroEnRango(0,cantidad-1)];

    std::vector<CoordenadaCasilla> centros;
    centros.reserve(mapa.obtenerCasillasAptasParaTrampa().size());
    for (const auto casilla : mapa.obtenerCasillasAptasParaTrampa())
        if (esAlcanzable(mapa,casilla) && !mapa.obtenerSectorEnCasilla(casilla).isEmpty()) centros.push_back(casilla);
    if (centros.empty()) throw std::runtime_error("No existe centro de trampa en un sector alcanzable.");
    azar.barajarListaDeCasillas(centros);
    casillaCentralDeLaTrampa = centros.front();
    textoDelSector = mapa.obtenerSectorEnCasilla(casillaCentralDeLaTrampa);
    casillaDelSector = casillaCentralDeLaTrampa;
    for (const auto centro : centros)
        if (mapa.obtenerSectorEnCasilla(centro) == textoDelSector
            && CalculosEspaciales::calcularDistanciaAlCuadrado(centro.columna,centro.fila,
                casillaCentralDeLaTrampa.columna,casillaCentralDeLaTrampa.fila) > 4.0) {
            casillaDelSector = centro;
            break;
        }
    double distanciaMinima = std::numeric_limits<double>::max();
    for (const auto& referencia : mapa.obtenerReferencias()) {
        if (!esAlcanzable(mapa,referencia.casilla)) continue;
        const double distancia = CalculosEspaciales::calcularDistanciaAlCuadrado(referencia.casilla.columna,referencia.casilla.fila,
            casillaCentralDeLaTrampa.columna,casillaCentralDeLaTrampa.fila);
        if (distancia < distanciaMinima) {
            distanciaMinima = distancia;
            textoDeLaReferencia = referencia.nombre;
            casillaDeReferencia = referencia.casilla;
        }
    }
    if (textoDeLaReferencia.isEmpty()) throw std::runtime_error("No hay referencias alcanzables.");
    const int diferenciaX = casillaCentralDeLaTrampa.columna - casillaDeReferencia.columna;
    const int diferenciaY = casillaCentralDeLaTrampa.fila - casillaDeReferencia.fila;
    textoDeLaReferencia += QStringLiteral(" (%1 casillas %2, %3 casillas %4)")
        .arg(std::abs(diferenciaX)).arg(diferenciaX >= 0 ? QStringLiteral("este") : QStringLiteral("oeste"))
        .arg(std::abs(diferenciaY)).arg(diferenciaY >= 0 ? QStringLiteral("sur") : QStringLiteral("norte"));
    varianteDeTrampa = bancoDeTrampas[static_cast<std::size_t>(azar.generarEnteroEnRango(0,static_cast<int>(bancoDeTrampas.size())-1))];
    textoDeLaMarca = varianteDeTrampa.descripcionDeLaMarca;
    const auto porPaso = bancoDeMisiones.value(QStringLiteral("porPaso")).toObject();
    for (int paso = 0; paso < cantidadDePasosDeUbicacion; ++paso) {
        const auto opciones = porPaso.value(clavesDePaso[paso]).toArray();
        std::array<int,cantidadDeOpcionesPorPaso> indices{};
        int disponibles = 0;
        for (int indice = 0; indice < opciones.size(); ++indice) {
            const int codigo = opciones[indice].toObject().value(QStringLiteral("codigo")).toInt();
            if (std::find(perfil.ultimasMisionesJugadas.begin(),perfil.ultimasMisionesJugadas.end(),codigo)
                == perfil.ultimasMisionesJugadas.end()) indices[disponibles++] = indice;
        }
        if (disponibles == 0)
            for (int indice = 0; indice < opciones.size(); ++indice) indices[disponibles++] = indice;
        agregarMision(opciones[indices[azar.generarEnteroEnRango(0,disponibles-1)]].toObject(),paso,azar,mapa,contexto);
    }
    std::vector<CoordenadaCasilla> casillasDeEvidencia;
    casillasDeEvidencia.reserve(static_cast<std::size_t>(mapa.obtenerAnchoEnCasillas())*mapa.obtenerAltoEnCasillas());
    for (int fila=0; fila<mapa.obtenerAltoEnCasillas(); ++fila)
        for (int columna=0; columna<mapa.obtenerAnchoEnCasillas(); ++columna)
            if (CoordenadaCasilla{columna,fila} != casillaCentralDeLaTrampa && esAlcanzable(mapa,{columna,fila}))
                casillasDeEvidencia.push_back({columna,fila});
    if (casillasDeEvidencia.size() < FichaDeSospechoso::cantidadDeRasgos) throw std::runtime_error("Sin espacio para evidencias.");
    azar.barajarListaDeCasillas(casillasDeEvidencia);
    for (std::size_t indice=0; indice<FichaDeSospechoso::cantidadDeRasgos; ++indice) {
        EfectoDeMisionEnElMundo efecto;
        efecto.tipo = TipoDeEfectoDeMision::CrearObjetoEnElMapa;
        efecto.categoria = CategoriaDeObjeto::EvidenciaDeSospechoso;
        efecto.casilla = casillasDeEvidencia[indice];
        efecto.codigoDeEvidencia = obtenerCulpable().codigosDeRasgo[indice];
        efecto.objetoPermanente = true;
        efectosInicialesDelCaso.push_back(std::move(efecto));
    }
    const int giro = azar.generarEnteroEnRango(0,cantidadDeGiros-1);
    giroSorpresaDeLaPartida = static_cast<TipoDeGiroSorpresa>(giro);
    parametrosDelGiro = bancoDeGiros[giro];
    if (giroSorpresaDeLaPartida == TipoDeGiroSorpresa::RumorFalso) {
        for (const auto& sector : mapa.obtenerSectores())
            if (sector.nombre != textoDelSector) {
                EfectoDeMisionEnElMundo rumor;
                rumor.tipo = TipoDeEfectoDeMision::EscribirEnLibreta;
                rumor.texto = QStringLiteral("Rumor: la trampa podria estar en %1.").arg(sector.nombre);
                rumor.esRumorSinConfirmar = true;
                efectosInicialesDelCaso.push_back(std::move(rumor));
                break;
            }
    }
}

MisionBase* Caso::modificarMisionActual()
{
    return pasoActualDeUbicacion < static_cast<int>(listaDeMisionesActivas.size())
        ? listaDeMisionesActivas[static_cast<std::size_t>(pasoActualDeUbicacion)].get() : nullptr;
}

const MisionBase* Caso::obtenerMisionActual() const
{
    return pasoActualDeUbicacion < static_cast<int>(listaDeMisionesActivas.size())
        ? listaDeMisionesActivas[static_cast<std::size_t>(pasoActualDeUbicacion)].get() : nullptr;
}

MisionHablar* Caso::modificarAcertijoActual()
{
    return dynamic_cast<MisionHablar*>(modificarMisionActual());
}

void Caso::registrarAnotacionesDeEfectos()
{
    for (const auto& efecto : efectosDelCuadro)
        if (efecto.tipo == TipoDeEfectoDeMision::EscribirEnLibreta) anotacionesDeLaLibreta.push_back(efecto.texto);
}

const std::vector<EfectoDeMisionEnElMundo>& Caso::iniciarMisiones()
{
    efectosDelCuadro.clear();
    if (iniciado || listaDeMisionesActivas.empty()) return efectosDelCuadro;
    iniciado = true;
    efectosDelCuadro.insert(efectosDelCuadro.end(),efectosInicialesDelCaso.begin(),efectosInicialesDelCaso.end());
    modificarMisionActual()->activar(efectosDelCuadro);
    registrarAnotacionesDeEfectos();
    return efectosDelCuadro;
}

const std::vector<EfectoDeMisionEnElMundo>& Caso::evaluarProgresoDeMisionesEnCuadro(const SituacionActualDelMundo& situacion)
{
    efectosDelCuadro.clear();
    if (!iniciado) return efectosDelCuadro;
    auto* mision = modificarMisionActual();
    if (mision && mision->evaluarCumplimientoEnCuadro(situacion,efectosDelCuadro)) {
        mision->finalizarYMarcarComoCompletada(efectosDelCuadro);
        ++pasoActualDeUbicacion;
        if (auto* siguiente = modificarMisionActual()) siguiente->activar(efectosDelCuadro);
    }
    registrarAnotacionesDeEfectos();
    return efectosDelCuadro;
}

const std::vector<EfectoDeMisionEnElMundo>& Caso::registrarRecoleccion(const ObjetoDelEscenario& objeto)
{
    efectosDelCuadro.clear();
    if (iniciado)
        if (auto* mision = modificarMisionActual()) mision->registrarRecoleccion(objeto,efectosDelCuadro);
    return efectosDelCuadro;
}

const FichaDeSospechoso& Caso::obtenerCulpable() const
{
    if (indiceDelCulpable < 0 || indiceDelCulpable >= cantidadDeSospechosos) throw std::logic_error("Caso sin culpable.");
    return listaDeCincoSospechosos[indiceDelCulpable];
}

bool Caso::estaSospechosoDescartado(int indice) const
{
    return indice < 0 || indice >= cantidadDeSospechosos || sospechososTachados[indice];
}

bool Caso::descartarSospechoso(int indice)
{
    if (estaSospechosoDescartado(indice) || indice == indiceDelCulpable) return false;
    sospechososTachados[indice] = true;
    return true;
}

bool Caso::marcarCulpableExpuesto(int indice)
{
    if (culpableExpuesto || esTutorial || !iniciado || indice != indiceDelCulpable) return false;
    culpableExpuesto = true;
    return true;
}

std::vector<int> Caso::registrarEvidenciaYDescartarSospechosos(int codigo)
{
    std::vector<int> descartados;
    if (esTutorial || !iniciado || codigo < 0 || codigo >= cantidadDeRasgosDisponibles || evidenciasConfirmadas[codigo]) return descartados;
    const auto& rasgosDelCulpable = obtenerCulpable().codigosDeRasgo;
    if (std::find(rasgosDelCulpable.begin(),rasgosDelCulpable.end(),codigo) == rasgosDelCulpable.end()) return descartados;
    evidenciasConfirmadas[codigo] = true;
    descartados.reserve(cantidadDeSospechosos-1);
    for (int indice=0; indice<cantidadDeSospechosos; ++indice) {
        const auto& rasgos = listaDeCincoSospechosos[indice].codigosDeRasgo;
        if (std::find(rasgos.begin(),rasgos.end(),codigo) == rasgos.end() && descartarSospechoso(indice))
            descartados.push_back(indice);
    }
    return descartados;
}

int Caso::obtenerCantidadDeEvidenciasConfirmadas() const
{
    return static_cast<int>(std::count(evidenciasConfirmadas.begin(),evidenciasConfirmadas.end(),true));
}
