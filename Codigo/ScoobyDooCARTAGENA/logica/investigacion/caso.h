#ifndef CASO_H
#define CASO_H

#include "investigacion/misiones/mision.h"
#include "guardado/perfil.h"
#include <QJsonObject>
#include <QJsonArray>
#include <array>

class MisionHablar;

struct FichaDeSospechoso {
    static constexpr std::size_t cantidadDeRasgos = 3;
    QString nombre;
    QString oficio;
    std::array<int, cantidadDeRasgos> codigosDeRasgo{};
    QString claveDelRetrato;
    QString fragmentoDeCarta;
    QString fraseAlSerDescubierto;
};

enum class TipoDeGiroSorpresa : uint8_t { CambioDeGuardia, NieblaDelPuerto, BombardeoIngles, RumorFalso };

struct VarianteDeTrampa {
    QString nombre;
    QString descripcionDeLaMarca;
    QString claveDelDibujo;
};

struct ContextoDeMisionesDelNivel {
    CoordenadaCasilla anclajeDeLampara{-1,-1};
    CoordenadaCasilla marcaDelTutorial{-1,-1};
    CoordenadaCasilla almacen{-1,-1};
    CoordenadaCasilla cantinero{-1,-1};
};

class Caso final {
public:
    static constexpr int cantidadDeSospechosos = 5;
    static constexpr int cantidadDeRasgosDisponibles = 5;
    static constexpr int cantidadDePasosDeUbicacion = 3;
    static constexpr int cantidadDeMisionesDelTutorial = 2;
    static constexpr int cantidadDeOpcionesPorPaso = 3;
    static constexpr int cantidadDeGiros = 4;
    static constexpr int cantidadMaximaDeEfectosPorCuadro = 64;

    Caso();
    void configurarBancos(const QJsonObject& misiones, const QJsonObject& identidades,
                          const QJsonObject& trampas, const QJsonObject& giros);
    void armarCasoFijoNivelUno(AzarConSemilla& azar, const Mapa& mapa, const ContextoDeMisionesDelNivel& contexto);
    void sortearCasoAleatorioNivelDos(AzarConSemilla& azar, const Mapa& mapa, const PerfilDeUsuario& perfil,
                                     const ContextoDeMisionesDelNivel& contexto);
    const std::vector<EfectoDeMisionEnElMundo>& iniciarMisiones();
    const std::vector<EfectoDeMisionEnElMundo>& evaluarProgresoDeMisionesEnCuadro(const SituacionActualDelMundo& situacion);
    const std::vector<EfectoDeMisionEnElMundo>& registrarRecoleccion(const ObjetoDelEscenario& objeto);
    std::vector<int> registrarEvidenciaYDescartarSospechosos(int codigoDeEvidencia);
    bool descartarSospechoso(int indice);
    bool estaSospechosoDescartado(int indice) const;
    bool marcarCulpableExpuesto(int indice);
    bool estaCulpableExpuesto() const { return culpableExpuesto; }
    bool estaTrampaListaParaSerArmada() const { return !esTutorial && iniciado && pasoActualDeUbicacion == cantidadDePasosDeUbicacion; }
    bool estaTutorialCompleto() const { return esTutorial && iniciado && pasoActualDeUbicacion == cantidadDeMisionesDelTutorial; }
    int obtenerIndiceDelCulpable() const { return indiceDelCulpable; }
    const FichaDeSospechoso& obtenerCulpable() const;
    const std::array<FichaDeSospechoso, cantidadDeSospechosos>& obtenerSospechosos() const { return listaDeCincoSospechosos; }
    const std::array<bool, cantidadDeSospechosos>& obtenerSospechososTachados() const { return sospechososTachados; }
    int obtenerPasoActualDeUbicacion() const { return pasoActualDeUbicacion; }
    TipoDeGiroSorpresa obtenerGiroSorpresa() const { return giroSorpresaDeLaPartida; }
    const QJsonObject& obtenerParametrosDelGiro() const { return parametrosDelGiro; }
    const VarianteDeTrampa& obtenerVarianteDeTrampa() const { return varianteDeTrampa; }
    CoordenadaCasilla obtenerCasillaCentralDeLaTrampa() const { return casillaCentralDeLaTrampa; }
    const std::vector<QString>& obtenerAnotacionesDeLaLibreta() const { return anotacionesDeLaLibreta; }
    const std::vector<int>& obtenerCodigosDeMisiones() const { return codigosDeMisiones; }
    int obtenerCantidadDeEvidenciasConfirmadas() const;
    const MisionBase* obtenerMisionActual() const;
    MisionHablar* modificarAcertijoActual();
    unsigned int obtenerSemilla() const { return semilla; }
    bool esCasoDeTutorial() const { return esTutorial; }

private:
    QJsonObject bancoDeMisiones;
    std::vector<VarianteDeTrampa> bancoDeTrampas;
    std::array<QJsonObject, cantidadDeGiros> bancoDeGiros;
    std::array<FichaDeSospechoso, cantidadDeSospechosos> listaDeCincoSospechosos{};
    std::array<bool, cantidadDeSospechosos> sospechososTachados{};
    std::array<bool, cantidadDeRasgosDisponibles> evidenciasConfirmadas{};
    std::vector<std::unique_ptr<MisionBase>> listaDeMisionesActivas;
    std::vector<QString> anotacionesDeLaLibreta;
    std::vector<int> codigosDeMisiones;
    std::vector<EfectoDeMisionEnElMundo> efectosInicialesDelCaso;
    std::vector<EfectoDeMisionEnElMundo> efectosDelCuadro;
    int indiceDelCulpable = -1;
    CoordenadaCasilla casillaCentralDeLaTrampa{-1,-1};
    CoordenadaCasilla casillaDeReferencia{-1,-1};
    CoordenadaCasilla casillaDelSector{-1,-1};
    TipoDeGiroSorpresa giroSorpresaDeLaPartida = TipoDeGiroSorpresa::CambioDeGuardia;
    QJsonObject parametrosDelGiro;
    VarianteDeTrampa varianteDeTrampa;
    int pasoActualDeUbicacion = 0;
    QString textoDelSector, textoDeLaReferencia, textoDeLaMarca;
    bool esTutorial = true;
    bool iniciado = false;
    bool configurado = false;
    bool culpableExpuesto = false;
    unsigned int semilla = 0;

    void reiniciar(bool tutorial, unsigned int semillaActual);
    void agregarMision(const QJsonObject& entrada, int paso, AzarConSemilla& azar, const Mapa& mapa,
                       const ContextoDeMisionesDelNivel& contexto);
    std::unique_ptr<MisionBase> crearMisionDesdeEntradaDelBanco(const QJsonObject& entrada, int paso,
                       const ContextoDeMisionesDelNivel& contexto) const;
    QString reemplazarEtiquetasDelTexto(QString texto) const;
    void registrarAnotacionesDeEfectos();
    MisionBase* modificarMisionActual();
};

#endif
