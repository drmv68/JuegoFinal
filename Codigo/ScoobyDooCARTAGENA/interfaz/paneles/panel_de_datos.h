#ifndef PANEL_DE_DATOS_H
#define PANEL_DE_DATOS_H
#include <QWidget>
#include <QTimer>
#include <QPixmap>

class QLabel;
class QProgressBar;

struct DatosVisualesDePartida {
    int segundosRestantes = 0;
    int provisiones = 0;
    int provisionesMaximas = 100;
    int gemas = 0;
    int alientoPorcentual = 0;
    int oportunidades = 0;
    unsigned int semilla = 0;
    bool esDeNoche = false;
};

class PanelDeDatos final : public QWidget {
public:
    explicit PanelDeDatos(QWidget* padre = nullptr);
    void actualizarDatosEnPantalla(const DatosVisualesDePartida& datos);
private:
    static constexpr int segundosPorMinuto = 60;
    static constexpr int porcentajeMaximo = 100;
    static constexpr int umbralDeAlerta = 20;
    static constexpr int intervaloDeParpadeo = 450;
    static constexpr int anchoMinimoDeBarra = 105;
    static constexpr int longitudDeSegundos = 2;
    static constexpr int baseDecimal = 10;

    DatosVisualesDePartida ultimosDatosMostrados;
    bool datosInicializados = false;
    QLabel* tiempo;
    QLabel* momentoDelDia;
    QPixmap iconoSol, iconoLuna;
    QLabel* gemas;
    QLabel* oportunidades;
    QLabel* semilla;
    QProgressBar* provisiones;
    QProgressBar* aliento;
    QTimer temporizadorDeAlerta;
    bool alertaVisible = false;
    void actualizarAlerta();
};
#endif
