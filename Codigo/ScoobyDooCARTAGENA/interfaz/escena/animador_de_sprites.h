#ifndef ANIMADOR_DE_SPRITES_H
#define ANIMADOR_DE_SPRITES_H

#include "personajes/personaje_no_jugable.h"
#include <QPixmap>
#include <QHash>
#include <QPoint>
#include <array>

enum class FamiliaDeSprite : uint8_t { Scooby, Velma, Fred, Shaggy, Daphne, Cantinero, Ciudadano, Vigilante, Fantasma, Cantidad };

struct SecuenciaDeAnimacion {
    static constexpr std::size_t capacidadDeCuadros = 3;
    std::array<QPixmap,capacidadDeCuadros> cuadrosRecortados;
    int cantidadDeCuadros = 0;
    bool repetirEnBucle = true;
};

class AnimadorDeSprites final {
public:
    static constexpr double duracionPredeterminadaDeCuadro = 0.12;
    static constexpr double factorDuracionSprint = 0.5;
    static constexpr int anchoDeCuadro = 96;
    static constexpr int altoDeCuadro = 96;
    static constexpr int anclajeX = 48;
    static constexpr int anclajeY = 88;
    static constexpr int cantidadDeFilas = 5;
    static constexpr int filaDeReposo = 4;

    void precargarYRecortarHojasDeSprites();
    const QPixmap& obtenerCuadroActualDePersonaje(TipoRolDelPersonaje rol,DireccionMirada direccion,
        bool camina,bool corre,double tiempo,bool cantinero=false) const;
    const QPixmap& obtenerCuadroActualDeScooby(DireccionMirada direccion,bool camina,bool corre,double tiempo) const;
    const QPixmap& obtenerTextura(const QString& clave) const;
    void precargarTextura(const QString& clave,const QString& ruta);
    bool tieneAtlas(FamiliaDeSprite familia) const;

private:
    static constexpr std::size_t cantidadDeFamilias = static_cast<std::size_t>(FamiliaDeSprite::Cantidad);
    std::array<std::array<SecuenciaDeAnimacion,cantidadDeFilas>,cantidadDeFamilias> cacheDeAnimacionesRecortadas;
    QHash<QString,QPixmap> cacheDeTexturasEstaticas;
    QPixmap cuadroVacio;
    static int filaSegunDireccion(DireccionMirada direccion);
    const QPixmap& obtenerCuadro(FamiliaDeSprite familia,DireccionMirada direccion,bool camina,bool corre,double tiempo) const;
};

#endif
