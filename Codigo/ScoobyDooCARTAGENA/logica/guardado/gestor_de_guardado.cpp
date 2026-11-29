#include "gestor_de_guardado.h"
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <cmath>
#include <stdexcept>

namespace {
int leerEntero(const QHash<QString, QString>& campos, const QString& clave, int minimo, int maximo)
{
    bool valido = false;
    const int numero = campos.value(clave).toInt(&valido);
    if (!valido || numero < minimo || numero > maximo)
        throw std::runtime_error("Campo entero invalido en perfil.");
    return numero;
}
constexpr int maximoEnteroDePerfil = 2147483647;
constexpr int cantidadDeCampos = 8;
constexpr int cantidadDeDificultades = 4;
}

void GestorDeGuardado::inicializarRutasEnElDirectorioDelSistema()
{
    inicializarRutasEnDirectorio(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
}

void GestorDeGuardado::inicializarRutasEnDirectorio(const QString& directorio)
{
    if (directorio.isEmpty() || !QDir().mkpath(directorio))
        throw std::runtime_error("No se pudo crear el directorio de perfiles.");
    const QDir carpeta(directorio);
    rutaDelArchivoPrincipalDePerfiles = carpeta.filePath(QStringLiteral("perfiles.txt"));
    rutaDelArchivoDeRespaldo = carpeta.filePath(QStringLiteral("perfiles.txt.bak"));
}

QByteArray GestorDeGuardado::serializarPerfil(const PerfilDeUsuario& perfil) const
{
    const int dificultad = static_cast<int>(perfil.ultimaDificultadSeleccionada);
    if (perfil.nombreDelDetective.size() > longitudMaximaDelNombre
        || perfil.nombreDelDetective.contains(QLatin1Char('\n'))
        || perfil.nombreDelDetective.contains(QLatin1Char('\r'))
        || perfil.mejorTiempoEnSegundos < 0 || perfil.casosResueltosTotales < 0
        || dificultad < 0 || dificultad >= cantidadDeDificultades
        || !std::isfinite(perfil.volumenGuardado) || perfil.volumenGuardado < 0.0
        || perfil.volumenGuardado > 1.0
        || perfil.ultimasMisionesJugadas.size() > PerfilDeUsuario::cantidadMaximaDeMisionesRecientes)
        throw std::invalid_argument("Perfil invalido.");
    QStringList villanos;
    for (bool estado : perfil.villanosDesenmascarados) villanos.append(estado ? QStringLiteral("1") : QStringLiteral("0"));
    QStringList misiones;
    for (int codigo : perfil.ultimasMisionesJugadas) {
        if (codigo <= 0) throw std::invalid_argument("Codigo de mision invalido.");
        misiones.append(QString::number(codigo));
    }
    QString contenido;
    contenido += QStringLiteral("NOMBRE=") + perfil.nombreDelDetective + QLatin1Char('\n');
    contenido += QStringLiteral("NIVEL1_COMPLETADO=") + QString::number(static_cast<int>(perfil.nivelUnoTutorialSuperado)) + QLatin1Char('\n');
    contenido += QStringLiteral("DIFICULTAD=") + QString::number(dificultad) + QLatin1Char('\n');
    contenido += QStringLiteral("MEJOR_TIEMPO=") + QString::number(perfil.mejorTiempoEnSegundos) + QLatin1Char('\n');
    contenido += QStringLiteral("CASOS_RESUELTOS=") + QString::number(perfil.casosResueltosTotales) + QLatin1Char('\n');
    contenido += QStringLiteral("VILLANOS=") + villanos.join(QLatin1Char(',')) + QLatin1Char('\n');
    contenido += QStringLiteral("ULTIMAS_MISIONES=") + misiones.join(QLatin1Char(',')) + QLatin1Char('\n');
    contenido += QStringLiteral("VOLUMEN=") + QString::number(perfil.volumenGuardado, 'g', 16) + QLatin1Char('\n');
    return contenido.toUtf8();
}

PerfilDeUsuario GestorDeGuardado::leerPerfil(const QString& ruta) const
{
    QFile archivo(ruta);
    if (!archivo.open(QIODevice::ReadOnly) || archivo.size() > tamanoMaximoDelArchivo)
        throw std::runtime_error("No se pudo leer el perfil.");
    QHash<QString, QString> campos;
    campos.reserve(cantidadDeCampos);
    const QStringList lineas = QString::fromUtf8(archivo.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (QString linea : lineas) {
        if (linea.endsWith(QLatin1Char('\r'))) linea.chop(1);
        const qsizetype separador = linea.indexOf(QLatin1Char('='));
        if (separador <= 0 || campos.contains(linea.left(separador)))
            throw std::runtime_error("Linea de perfil invalida o duplicada.");
        campos.insert(linea.left(separador), linea.mid(separador + 1));
    }
    if (campos.size() != cantidadDeCampos || !campos.contains(QStringLiteral("NOMBRE"))
        || !campos.contains(QStringLiteral("VILLANOS")) || !campos.contains(QStringLiteral("ULTIMAS_MISIONES")))
        throw std::runtime_error("Perfil incompleto.");
    PerfilDeUsuario perfil;
    perfil.nombreDelDetective = campos.value(QStringLiteral("NOMBRE"));
    perfil.nivelUnoTutorialSuperado = leerEntero(campos, QStringLiteral("NIVEL1_COMPLETADO"), 0, 1) != 0;
    perfil.ultimaDificultadSeleccionada = static_cast<NivelDeDificultad>(leerEntero(campos, QStringLiteral("DIFICULTAD"), 0, cantidadDeDificultades - 1));
    perfil.mejorTiempoEnSegundos = leerEntero(campos, QStringLiteral("MEJOR_TIEMPO"), 0, maximoEnteroDePerfil);
    perfil.casosResueltosTotales = leerEntero(campos, QStringLiteral("CASOS_RESUELTOS"), 0, maximoEnteroDePerfil);
    const auto villanos = campos.value(QStringLiteral("VILLANOS")).split(QLatin1Char(','));
    if (villanos.size() != static_cast<qsizetype>(PerfilDeUsuario::cantidadDeIdentidades))
        throw std::runtime_error("Cantidad de identidades invalida.");
    for (qsizetype indice = 0; indice < villanos.size(); ++indice) {
        if (villanos[indice] != QStringLiteral("0") && villanos[indice] != QStringLiteral("1"))
            throw std::runtime_error("Estado de identidad invalido.");
        perfil.villanosDesenmascarados[static_cast<std::size_t>(indice)] = villanos[indice] == QStringLiteral("1");
    }
    const QString textoMisiones = campos.value(QStringLiteral("ULTIMAS_MISIONES"));
    if (!textoMisiones.isEmpty()) {
        const auto misiones = textoMisiones.split(QLatin1Char(','));
        if (misiones.size() > static_cast<qsizetype>(PerfilDeUsuario::cantidadMaximaDeMisionesRecientes))
            throw std::runtime_error("Demasiadas misiones recientes.");
        perfil.ultimasMisionesJugadas.reserve(static_cast<std::size_t>(misiones.size()));
        for (const auto& texto : misiones) {
            bool valido = false;
            const int codigo = texto.toInt(&valido);
            if (!valido || codigo <= 0) throw std::runtime_error("Codigo de mision invalido.");
            perfil.ultimasMisionesJugadas.push_back(codigo);
        }
    }
    bool volumenValido = false;
    perfil.volumenGuardado = campos.value(QStringLiteral("VOLUMEN")).toDouble(&volumenValido);
    if (!volumenValido) throw std::runtime_error("Volumen invalido.");
    serializarPerfil(perfil);
    return perfil;
}

void GestorDeGuardado::escribirArchivoAtomico(const QString& ruta, const QByteArray& contenido) const
{
    QSaveFile archivo(ruta);
    if (!archivo.open(QIODevice::WriteOnly) || archivo.write(contenido) != contenido.size() || !archivo.commit())
        throw std::runtime_error("No se pudo guardar el perfil de forma atomica.");
}

bool GestorDeGuardado::recuperarPerfilDesdeElRespaldo(PerfilDeUsuario& perfilDestino)
{
    PerfilDeUsuario recuperado;
    try {
        recuperado = leerPerfil(rutaDelArchivoDeRespaldo);
    } catch (const std::exception&) {
        return false;
    }
    escribirArchivoAtomico(rutaDelArchivoPrincipalDePerfiles, serializarPerfil(recuperado));
    perfilDestino = std::move(recuperado);
    return true;
}

void GestorDeGuardado::cargarPerfilDesdeDisco(PerfilDeUsuario& perfilDestino)
{
    if (rutaDelArchivoPrincipalDePerfiles.isEmpty()) inicializarRutasEnElDirectorioDelSistema();
    try {
        perfilDestino = leerPerfil(rutaDelArchivoPrincipalDePerfiles);
        return;
    } catch (const std::exception&) {}
    if (!recuperarPerfilDesdeElRespaldo(perfilDestino)) perfilDestino = PerfilDeUsuario{};
}

void GestorDeGuardado::guardarPerfilEnDisco(const PerfilDeUsuario& perfilActual)
{
    if (rutaDelArchivoPrincipalDePerfiles.isEmpty()) inicializarRutasEnElDirectorioDelSistema();
    const QByteArray contenidoNuevo = serializarPerfil(perfilActual);
    if (QFile::exists(rutaDelArchivoPrincipalDePerfiles)) {
        QByteArray respaldo;
        try {
            respaldo = serializarPerfil(leerPerfil(rutaDelArchivoPrincipalDePerfiles));
        } catch (const std::exception&) {}
        if (!respaldo.isEmpty()) escribirArchivoAtomico(rutaDelArchivoDeRespaldo, respaldo);
    }
    escribirArchivoAtomico(rutaDelArchivoPrincipalDePerfiles, contenidoNuevo);
}
