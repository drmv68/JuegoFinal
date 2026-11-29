#include "ventana_principal.h"
#include "juego/controlador_del_juego.h"
#include "escena/vista_del_juego.h"
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEvent>
#include <QEventLoop>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
constexpr int cuadrosDeCalentamiento = 30;
constexpr int cuadrosMedidos = 240;
constexpr int cuadrosPorDireccion = 60;
constexpr double segundosPorCuadro = 1.0 / 60.0;
constexpr double presupuestoEnMilisegundos = 1000.0 / 60.0;
constexpr double nanosegundosPorMilisegundo = 1000000.0;
constexpr unsigned int semillaDePrueba = 12345;
constexpr int esperaDeTransicion = 500;
constexpr int intervaloDeMedicionReal = 2000;
constexpr int cantidadDeDificultades = 4;

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

void esperarEventos(int milisegundos)
{
    QEventLoop ciclo;
    QTimer::singleShot(milisegundos, &ciclo, &QEventLoop::quit);
    ciclo.exec();
}

struct Estadistica {
    double promedio;
    double percentil95;
    double maximo;
};

Estadistica resumir(std::vector<double> valores)
{
    comprobar(!valores.empty(), "Sin muestras");
    const double promedio = std::accumulate(valores.begin(), valores.end(), 0.0) / valores.size();
    std::sort(valores.begin(), valores.end());
    const auto indice = static_cast<std::size_t>(std::ceil(0.95 * valores.size())) - 1;
    return {promedio, valores[indice], valores.back()};
}

class ContadorDePinturas final : public QObject {
public:
    int cantidad = 0;
    bool eventFilter(QObject* observado, QEvent* evento) override
    {
        if (evento->type() == QEvent::Paint) ++cantidad;
        return QObject::eventFilter(observado, evento);
    }
};

void guardarCaptura(VentanaPrincipal& ventana, const QDir& salida, const QString& nombre)
{
    comprobar(ventana.grab().save(salida.filePath(nombre + QStringLiteral(".png"))), "No se pudo guardar captura");
}
}

class PruebasDelControlador {
public:
    static void ejecutar(const QDir& salida)
    {
        QTemporaryDir perfilTemporal;
        comprobar(perfilTemporal.isValid(), "Perfil temporal");
        VentanaPrincipal ventana;
        ventana.show();
        esperarEventos(esperaDeTransicion);
        auto* controlador = ventana.findChild<ControladorDelJuego*>();
        VistaDelJuego* vista = nullptr;
        for (auto* componente : ventana.findChildren<QWidget*>())
            if (auto* candidata = dynamic_cast<VistaDelJuego*>(componente)) vista = candidata;
        comprobar(controlador && vista && vista->tieneRecursosGraficos(), "Faltan recursos graficos reales");
        controlador->gestorDeGuardado.inicializarRutasEnDirectorio(perfilTemporal.path());
        controlador->perfil = PerfilDeUsuario{};
        guardarCaptura(ventana, salida, QStringLiteral("01_menu"));
        std::ofstream informe(salida.filePath(QStringLiteral("rendimiento.csv")).toStdString());
        comprobar(informe.good(), "No se pudo abrir informe");
        informe << "escenario,cuadros,logica_media_ms,logica_p95_ms,logica_max_ms,dibujo_media_ms,dibujo_p95_ms,dibujo_max_ms,total_media_ms,total_p95_ms,total_max_ms,superan_16_67ms,repintados_por_segundo\n";

        medirEscenario(ventana, *controlador, *vista, salida, informe, 1, NivelDeDificultad::Medio,
                       false, QStringLiteral("02_tutorial"));
        controlador->perfil.nivelUnoTutorialSuperado = true;
        constexpr std::array<NivelDeDificultad,cantidadDeDificultades> dificultades{
            NivelDeDificultad::Facil, NivelDeDificultad::Medio, NivelDeDificultad::Dificil, NivelDeDificultad::Leyenda};
        const std::array<QString,cantidadDeDificultades> nombres{
            QStringLiteral("facil"), QStringLiteral("medio"), QStringLiteral("dificil"), QStringLiteral("leyenda")};
        for (int indice = 0; indice < cantidadDeDificultades; ++indice)
            for (bool noche : {false,true})
                medirEscenario(ventana, *controlador, *vista, salida, informe, 2, dificultades[indice],
                    noche, QStringLiteral("nivel2_") + nombres[indice] + (noche ? QStringLiteral("_noche") : QStringLiteral("_dia")));
        controlador->regresarAlMenu();
        ventana.close();
        comprobar(informe.good(), "Error al escribir informe");
    }

private:
    static void medirEscenario(VentanaPrincipal& ventana, ControladorDelJuego& controlador, VistaDelJuego& vista,
                               const QDir& salida, std::ofstream& informe, int nivel,
                               NivelDeDificultad dificultad, bool noche, const QString& nombre)
    {
        controlador.iniciarPartida(nivel, dificultad, semillaDePrueba);
        comprobar(controlador.etapaPermiteSimular(), "No se pudo iniciar escenario");
        controlador.relojDeCuadros.stop();
        vista.establecerActividad(false);
        if (noche) {
            controlador.relojDiaNoche.aplicarDescuentoDeTiempo(controlador.parametros.segundosDelDia + 1.0);
            controlador.sincronizarMomentoDelDia();
            controlador.actualizarPresenciaDelVillano();
            comprobar(controlador.relojDiaNoche.esDeNoche(), "Escenario nocturno incorrecto");
        }
        esperarEventos(esperaDeTransicion);
        guardarCaptura(ventana, salida, nombre);
        QImage lienzo(ventana.size(), QImage::Format_ARGB32_Premultiplied);
        comprobar(!lienzo.isNull(), "Lienzo de prueba");
        std::vector<double> logica, dibujo, total;
        logica.reserve(cuadrosMedidos);
        dibujo.reserve(cuadrosMedidos);
        total.reserve(cuadrosMedidos);
        int cuadrosLentos = 0;
        QElapsedTimer cronometro;
        for (int cuadro = -cuadrosDeCalentamiento; cuadro < cuadrosMedidos; ++cuadro) {
            EstadoDeTeclado teclado;
            if (cuadro >= 0) {
                const int direccion = cuadro / cuadrosPorDireccion;
                teclado.derecha = direccion == 0;
                teclado.arriba = direccion == 1;
                teclado.izquierda = direccion == 2;
                teclado.abajo = direccion == 3;
            }
            controlador.procesarEntradaTeclado(teclado);
            cronometro.start();
            controlador.actualizarCuadro(segundosPorCuadro);
            const auto instanteLogica = cronometro.nsecsElapsed();
            comprobar(controlador.etapaPermiteSimular(), "El escenario termino durante la medicion");
            ventana.render(&lienzo);
            const auto instanteTotal = cronometro.nsecsElapsed();
            if (cuadro >= 0) {
                logica.push_back(instanteLogica / nanosegundosPorMilisegundo);
                dibujo.push_back((instanteTotal - instanteLogica) / nanosegundosPorMilisegundo);
                total.push_back(instanteTotal / nanosegundosPorMilisegundo);
                if (total.back() > presupuestoEnMilisegundos) ++cuadrosLentos;
            }
        }
        controlador.procesarEntradaTeclado({});
        guardarCaptura(ventana, salida, nombre + QStringLiteral("_movimiento"));
        const auto estadisticaLogica = resumir(logica);
        const auto estadisticaDibujo = resumir(dibujo);
        const auto estadisticaTotal = resumir(total);
        ContadorDePinturas contador;
        vista.installEventFilter(&contador);
        vista.establecerActividad(true);
        controlador.cronometroDeCuadros.restart();
        controlador.relojDeCuadros.start();
        cronometro.restart();
        esperarEventos(intervaloDeMedicionReal);
        const double duracion = cronometro.nsecsElapsed() / nanosegundosPorMilisegundo;
        controlador.relojDeCuadros.stop();
        vista.establecerActividad(false);
        vista.removeEventFilter(&contador);
        comprobar(controlador.etapaPermiteSimular(), "La partida termino durante la medicion de repintados");
        const double repintadosPorSegundo = contador.cantidad * 1000.0 / duracion;
        informe << nombre.toStdString() << ',' << cuadrosMedidos << ','
            << estadisticaLogica.promedio << ',' << estadisticaLogica.percentil95 << ',' << estadisticaLogica.maximo << ','
            << estadisticaDibujo.promedio << ',' << estadisticaDibujo.percentil95 << ',' << estadisticaDibujo.maximo << ','
            << estadisticaTotal.promedio << ',' << estadisticaTotal.percentil95 << ',' << estadisticaTotal.maximo << ','
            << cuadrosLentos << ',' << repintadosPorSegundo << '\n';
        informe.flush();
        std::cout << nombre.toStdString() << ": media " << estadisticaTotal.promedio << " ms, p95 "
            << estadisticaTotal.percentil95 << " ms, maximo " << estadisticaTotal.maximo
            << " ms, cuadros sobre presupuesto " << cuadrosLentos << '/' << cuadrosMedidos
            << ", repintados/s " << repintadosPorSegundo << std::endl;
    }
};

int main(int argc, char** argv)
{
    QApplication aplicacion(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("PruebasRendimientoScooby"));
    QStandardPaths::setTestModeEnabled(true);
    try {
        const QString carpeta = aplicacion.arguments().value(1, QStringLiteral("resultados"));
        comprobar(QDir().mkpath(carpeta), "No se pudo crear directorio de salida");
        PruebasDelControlador::ejecutar(QDir(carpeta));
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
