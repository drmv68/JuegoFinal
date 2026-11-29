#include "pantalla_de_fin.h"
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>

PantallaDeFin::PantallaDeFin(QWidget* padre)
    : QWidget(padre), tituloDelResultado(new QLabel(this)), retratoDelCulpableSinSabana(new QLabel(this)),
      fraseDelVillano(new QLabel(this)), resumenDeTiempoYRango(new QLabel(this)), motivoExactoDeLaDerrota(new QLabel(this))
{
    auto* distribucion = new QVBoxLayout(this);
    for (auto* etiqueta : {tituloDelResultado, retratoDelCulpableSinSabana, fraseDelVillano,
                           resumenDeTiempoYRango, motivoExactoDeLaDerrota}) {
        etiqueta->setAlignment(Qt::AlignCenter);
        etiqueta->setWordWrap(true);
        etiqueta->setTextFormat(Qt::PlainText);
        distribucion->addWidget(etiqueta);
    }
    auto* reintentar = new QPushButton(QStringLiteral("Seleccionar nivel y dificultad"), this);
    auto* volver = new QPushButton(QStringLiteral("Volver al menú"), this);
    distribucion->addWidget(reintentar);
    distribucion->addWidget(volver);
    distribucion->addStretch();
    connect(reintentar, &QPushButton::clicked, this, &PantallaDeFin::alSolicitarReintentar);
    connect(volver, &QPushButton::clicked, this, &PantallaDeFin::alSolicitarVolverAlMenu);
}

void PantallaDeFin::mostrarResultadoDeVictoria(const QString& nombre, const QString& frase,
        const QPixmap& retrato, int segundosEmpleados, int oportunidadesSobrantes, const QString& rangoObtenido)
{
    tituloDelResultado->setText(QStringLiteral("Misterio resuelto: %1").arg(nombre));
    retratoDelCulpableSinSabana->clear();
    if (!retrato.isNull())
        retratoDelCulpableSinSabana->setPixmap(retrato.scaled(ladoDelRetrato, ladoDelRetrato,
                                                   Qt::KeepAspectRatio, Qt::SmoothTransformation));
    fraseDelVillano->setText(frase);
    const int segundos = std::max(0, segundosEmpleados);
    resumenDeTiempoYRango->setText(QStringLiteral("Resuelto en %1:%2\nOportunidades restantes: %3\n%4")
        .arg(segundos / segundosPorMinuto).arg(segundos % segundosPorMinuto, longitudDeSegundos, baseDecimal, QLatin1Char('0'))
        .arg(oportunidadesSobrantes).arg(rangoObtenido));
    motivoExactoDeLaDerrota->clear();
}

void PantallaDeFin::mostrarResultadoDeDerrota(const QString& motivoDelFallo)
{
    tituloDelResultado->setText(QStringLiteral("Investigación fallida"));
    retratoDelCulpableSinSabana->clear();
    fraseDelVillano->clear();
    resumenDeTiempoYRango->clear();
    motivoExactoDeLaDerrota->setText(motivoDelFallo);
}
