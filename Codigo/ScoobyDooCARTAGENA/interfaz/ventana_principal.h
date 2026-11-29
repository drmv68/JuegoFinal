#ifndef VENTANA_PRINCIPAL_H
#define VENTANA_PRINCIPAL_H

#include <QMainWindow>
#include "juego/teclado.h"
#include "juego/etapa_del_juego.h"

class QCloseEvent;
class QEvent;
class QKeyEvent;
class QStackedWidget;
class QLabel;
class QPushButton;
class ControladorDelJuego;
class VistaDelJuego;
class PanelDeDatos;
class LibretaDelInvestigador;
class CuadroDeDialogo;
class MenuPrincipal;
class SelectorDeNivelYDificultad;
class GaleriaDeVillanos;
class PantallaDeFin;
class GestorDeSonido;

class VentanaPrincipal final : public QMainWindow {
    Q_OBJECT
public:
    explicit VentanaPrincipal(QWidget* padre=nullptr);
    ~VentanaPrincipal() override;
    void cambiarPantallaActiva(EtapaDelJuego etapa);
protected:
    bool event(QEvent* evento) override;
    void keyPressEvent(QKeyEvent* evento) override;
    void keyReleaseEvent(QKeyEvent* evento) override;
    void closeEvent(QCloseEvent* evento) override;
private:
    static constexpr int anchoDeVentana=960;
    static constexpr int altoDeVentana=640;
    static constexpr int cantidadDeDificultades=4;
    static constexpr int porcentajeMaximo=100;
    bool interfazInicializada=false;
    ControladorDelJuego* controlador;
    QStackedWidget* pantallas;
    MenuPrincipal* menu;
    SelectorDeNivelYDificultad* selector;
    GaleriaDeVillanos* galeria;
    PantallaDeFin* pantallaDeFin;
    QWidget* pantallaDePartida;
    VistaDelJuego* vista;
    PanelDeDatos* panel;
    LibretaDelInvestigador* libreta;
    CuadroDeDialogo* dialogo;
    GestorDeSonido* sonido;
    QLabel* estadoVisible;
    QLabel* tituloDeGuia;
    QLabel* instruccionDeGuia;
    QLabel* progresoDeGuia;
    QPushButton* botonPausa;
    EstadoDeTeclado teclado;
    bool cerrando=false;
    void configurarConexionesEntreLogicaEInterfaz();
    void mostrarPerfil();
    void actualizarGaleria();
    void cargarNivelVisual(int numero);
    void actualizarPanel();
    void actualizarGuia();
    void mostrarAyuda();
    void abrirLibreta();
    void alternarPausa();
    void limpiarTeclas();
    void modificarTecla(int codigo,bool presionada);
    void mostrarAcertijo(int codigo);
    void alRecibirEventoVisualDesdeLogica(TipoDeEventoVisual evento,int numeroDeSerie);
    void mostrarResultado(bool victoria,const QString& motivo);
    bool esPantallaDePartida() const;
    bool etapaEsJugable() const;
};

#endif
