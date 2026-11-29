#include "panel_de_datos.h"
#include <QLabel>
#include <QProgressBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <algorithm>

PanelDeDatos::PanelDeDatos(QWidget* padre)
    : QWidget(padre), tiempo(new QLabel(this)), momentoDelDia(new QLabel(this)), gemas(new QLabel(this)),
      oportunidades(new QLabel(this)), semilla(new QLabel(this)),
      provisiones(new QProgressBar(this)), aliento(new QProgressBar(this))
{
    auto* distribucion = new QHBoxLayout(this);
    const QString raiz = QStringLiteral(":/recursos_estaticos/imagenes/interfaz/iconos/");
    iconoSol.load(raiz+QStringLiteral("sol.png"));
    iconoLuna.load(raiz+QStringLiteral("luna.png"));
    momentoDelDia->setFixedSize(32,32);
    distribucion->addWidget(momentoDelDia);
    distribucion->addWidget(tiempo);
    for (auto* barra : {provisiones, aliento}) {
        barra->setMinimumWidth(anchoMinimoDeBarra);
        barra->setRange(0, porcentajeMaximo);
        auto* columna = new QVBoxLayout;
        columna->addWidget(new QLabel(barra == provisiones ? QStringLiteral("Provisiones")
                                                          : QStringLiteral("Aliento"), this));
        columna->addWidget(barra);
        distribucion->addLayout(columna);
    }
    distribucion->addWidget(gemas);
    distribucion->addWidget(oportunidades);
    distribucion->addStretch();
    distribucion->addWidget(semilla);
    temporizadorDeAlerta.setInterval(intervaloDeParpadeo);
    connect(&temporizadorDeAlerta, &QTimer::timeout, this, [this] {
        alertaVisible = !alertaVisible;
        actualizarAlerta();
    });
    actualizarDatosEnPantalla({});
}

void PanelDeDatos::actualizarDatosEnPantalla(const DatosVisualesDePartida& datos)
{
    if (!datosInicializados || datos.esDeNoche != ultimosDatosMostrados.esDeNoche) {
        const auto& icono = datos.esDeNoche ? iconoLuna : iconoSol;
        momentoDelDia->setPixmap(icono);
        momentoDelDia->setVisible(!icono.isNull());
    }
    const int segundos = std::max(0, datos.segundosRestantes);
    if (!datosInicializados || segundos != ultimosDatosMostrados.segundosRestantes
        || datos.esDeNoche != ultimosDatosMostrados.esDeNoche) {
        tiempo->setText(QStringLiteral("%1 %2:%3")
                 .arg(datos.esDeNoche ? QStringLiteral("Noche") : QStringLiteral("Día"))
                 .arg(segundos / segundosPorMinuto)
                 .arg(segundos % segundosPorMinuto, longitudDeSegundos, baseDecimal, QLatin1Char('0')));
    }
    if (!datosInicializados || datos.gemas != ultimosDatosMostrados.gemas)
        gemas->setText(QStringLiteral("Gemas: %1").arg(datos.gemas));
    if (!datosInicializados || datos.oportunidades != ultimosDatosMostrados.oportunidades)
        oportunidades->setText(QStringLiteral("Acusaciones: %1").arg(datos.oportunidades));
    if (!datosInicializados || datos.semilla != ultimosDatosMostrados.semilla)
        semilla->setText(QStringLiteral("JUEGO #%1").arg(datos.semilla));
    ultimosDatosMostrados = datos;
    ultimosDatosMostrados.segundosRestantes = segundos;
    datosInicializados = true;
    const int maximo = std::max(1, datos.provisionesMaximas);
    if (provisiones->maximum() != maximo) provisiones->setMaximum(maximo);
    const int cantidad = std::clamp(datos.provisiones, 0, maximo);
    if (provisiones->value() != cantidad) provisiones->setValue(cantidad);
    const int porcentaje = std::clamp(datos.alientoPorcentual, 0, porcentajeMaximo);
    if (aliento->value() != porcentaje) aliento->setValue(porcentaje);
    const bool necesitaAlerta = static_cast<double>(cantidad) * porcentajeMaximo / maximo < umbralDeAlerta;
    if (necesitaAlerta && !temporizadorDeAlerta.isActive()) {
        alertaVisible = true;
        temporizadorDeAlerta.start();
        actualizarAlerta();
    } else if (!necesitaAlerta && temporizadorDeAlerta.isActive()) {
        temporizadorDeAlerta.stop();
        alertaVisible = false;
        actualizarAlerta();
    }
}

void PanelDeDatos::actualizarAlerta()
{
    provisiones->setStyleSheet(alertaVisible
        ? QStringLiteral("QProgressBar::chunk { background: #c0392b; }")
        : QString());
}
