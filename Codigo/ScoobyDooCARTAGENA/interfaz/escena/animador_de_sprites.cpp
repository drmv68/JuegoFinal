#include "animador_de_sprites.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>

void AnimadorDeSprites::precargarYRecortarHojasDeSprites()
{
    const std::array<QString,cantidadDeFamilias> nombres{
        QStringLiteral("scooby"),QStringLiteral("velma"),QStringLiteral("fred"),QStringLiteral("shaggy"),
        QStringLiteral("daphne"),QStringLiteral("cantinero"),QStringLiteral("ciudadano"),QStringLiteral("enemigos"),
        QStringLiteral("fantasma")};
    const QString raiz=QStringLiteral(":/recursos_estaticos/imagenes/personajes/");
    for (std::size_t indice=0; indice<nombres.size(); ++indice) {
        if (tieneAtlas(static_cast<FamiliaDeSprite>(indice))) continue;
        const QString base=raiz+nombres[indice]+QStringLiteral("_atlas");
        QFile archivo(base+QStringLiteral(".json"));
        if (!archivo.open(QIODevice::ReadOnly)) continue;
        QJsonParseError error;
        const auto documento=QJsonDocument::fromJson(archivo.readAll(),&error);
        if (error.error!=QJsonParseError::NoError || !documento.isObject()) continue;
        const auto datos=documento.object();
        const auto anclaje=datos.value(QStringLiteral("anclaje")).toObject();
        if (datos.value(QStringLiteral("anchoDeCuadro")).toInt()!=anchoDeCuadro
            || datos.value(QStringLiteral("altoDeCuadro")).toInt()!=altoDeCuadro
            || anclaje.value(QStringLiteral("x")).toInt()!=anclajeX
            || anclaje.value(QStringLiteral("y")).toInt()!=anclajeY) continue;
        const QPixmap hoja(base+QStringLiteral(".png"));
        if (hoja.width()!=anchoDeCuadro*static_cast<int>(SecuenciaDeAnimacion::capacidadDeCuadros)
            || hoja.height()!=altoDeCuadro*cantidadDeFilas) continue;
        const auto animaciones=datos.value(QStringLiteral("animaciones")).toArray();
        if (animaciones.size()!=cantidadDeFilas) continue;
        std::array<SecuenciaDeAnimacion,cantidadDeFilas> secuencias;
        bool valida=true;
        for (const auto& valor : animaciones) {
            const auto entrada=valor.toObject();
            const int fila=entrada.value(QStringLiteral("fila")).toInt(-1);
            const int cantidad=entrada.value(QStringLiteral("cantidadDeCuadros")).toInt();
            if (fila<0 || fila>=cantidadDeFilas || cantidad<=0
                || cantidad>static_cast<int>(SecuenciaDeAnimacion::capacidadDeCuadros)
                || secuencias[fila].cantidadDeCuadros!=0) { valida=false; break; }
            auto& secuencia=secuencias[fila];
            secuencia.cantidadDeCuadros=cantidad;
            secuencia.repetirEnBucle=entrada.value(QStringLiteral("repetirEnBucle")).toBool();
            for (int cuadro=0; cuadro<cantidad; ++cuadro)
                secuencia.cuadrosRecortados[cuadro]=hoja.copy(cuadro*anchoDeCuadro,fila*altoDeCuadro,anchoDeCuadro,altoDeCuadro);
        }
        if (valida) cacheDeAnimacionesRecortadas[indice]=std::move(secuencias);
    }
}

bool AnimadorDeSprites::tieneAtlas(FamiliaDeSprite familia) const
{
    const auto indice=static_cast<std::size_t>(familia);
    return indice<cantidadDeFamilias && cacheDeAnimacionesRecortadas[indice][0].cantidadDeCuadros>0;
}

int AnimadorDeSprites::filaSegunDireccion(DireccionMirada direccion)
{
    switch (direccion) {
    case DireccionMirada::Este: return 0;
    case DireccionMirada::Sur: return 1;
    case DireccionMirada::Norte: return 2;
    case DireccionMirada::Oeste: return 3;
    }
    return 0;
}

const QPixmap& AnimadorDeSprites::obtenerCuadro(FamiliaDeSprite familia,DireccionMirada direccion,
    bool camina,bool corre,double tiempo) const
{
    if (!tieneAtlas(familia)) return cuadroVacio;
    const int fila=!camina && direccion==DireccionMirada::Este?filaDeReposo:filaSegunDireccion(direccion);
    const auto& secuencia=cacheDeAnimacionesRecortadas[static_cast<std::size_t>(familia)][fila];
    if (secuencia.cantidadDeCuadros<=0) return cuadroVacio;
    if ((!camina && fila!=filaDeReposo) || secuencia.cantidadDeCuadros==1 || !std::isfinite(tiempo) || tiempo<0.0)
        return secuencia.cuadrosRecortados[0];
    const double duracion=duracionPredeterminadaDeCuadro*(corre?factorDuracionSprint:1.0);
    const double cantidad=secuencia.cantidadDeCuadros;
    const double fase=std::floor(std::fmod(tiempo,duracion*cantidad)/duracion);
    return secuencia.cuadrosRecortados[static_cast<std::size_t>(fase)];
}

const QPixmap& AnimadorDeSprites::obtenerCuadroActualDeScooby(DireccionMirada direccion,bool camina,bool corre,double tiempo) const
{
    return obtenerCuadro(FamiliaDeSprite::Scooby,direccion,camina,corre,tiempo);
}

const QPixmap& AnimadorDeSprites::obtenerCuadroActualDePersonaje(TipoRolDelPersonaje rol,DireccionMirada direccion,
    bool camina,bool corre,double tiempo,bool cantinero) const
{
    FamiliaDeSprite familia=FamiliaDeSprite::Ciudadano;
    switch (rol) {
    case TipoRolDelPersonaje::AmigoVelma: familia=FamiliaDeSprite::Velma; break;
    case TipoRolDelPersonaje::AmigoFred: familia=FamiliaDeSprite::Fred; break;
    case TipoRolDelPersonaje::AmigoShaggy: familia=FamiliaDeSprite::Shaggy; break;
    case TipoRolDelPersonaje::AmigoDaphne: familia=FamiliaDeSprite::Daphne; break;
    case TipoRolDelPersonaje::SecuazVigilante:
    case TipoRolDelPersonaje::CentinelaAlmacen: familia=FamiliaDeSprite::Vigilante; break;
    case TipoRolDelPersonaje::VillanoFantasma: familia=FamiliaDeSprite::Fantasma; break;
    case TipoRolDelPersonaje::CiudadanoInformativo: familia=cantinero?FamiliaDeSprite::Cantinero:FamiliaDeSprite::Ciudadano; break;
    }
    return obtenerCuadro(familia,direccion,camina,corre,tiempo);
}

void AnimadorDeSprites::precargarTextura(const QString& clave,const QString& ruta)
{
    if (!cacheDeTexturasEstaticas.contains(clave))
        cacheDeTexturasEstaticas.insert(clave,QPixmap(ruta));
}

const QPixmap& AnimadorDeSprites::obtenerTextura(const QString& clave) const
{
    const auto encontrada=cacheDeTexturasEstaticas.constFind(clave);
    return encontrada!=cacheDeTexturasEstaticas.constEnd()?encontrada.value():cuadroVacio;
}
