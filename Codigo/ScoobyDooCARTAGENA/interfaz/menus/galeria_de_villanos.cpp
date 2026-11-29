#include "galeria_de_villanos.h"
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>

GaleriaDeVillanos::GaleriaDeVillanos(QWidget* padre)
    : QWidget(padre), etiquetaDelEstadoDelAsedio(new QLabel(this))
{
    auto* distribucion = new QVBoxLayout(this);
    distribucion->addWidget(new QLabel(QStringLiteral("Galería de villanos y carta secreta"), this));
    auto* tarjetas = new QHBoxLayout;
    for (int indice = 0; indice < cantidadDeIdentidades; ++indice) {
        auto* columna = new QVBoxLayout;
        auto* retrato = new QLabel(this);
        auto* fragmento = new QLabel(this);
        retrato->setFixedSize(ladoDelRetrato, ladoDelRetrato);
        retrato->setAlignment(Qt::AlignCenter);
        fragmento->setWordWrap(true);
        fragmento->setTextFormat(Qt::PlainText);
        tarjetasDeRetratosDeSospechosos[indice] = retrato;
        fragmentosDeLaCartaSecreta[indice] = fragmento;
        columna->addWidget(retrato);
        columna->addWidget(fragmento);
        tarjetas->addLayout(columna);
        actualizarIdentidad(indice, false, {}, {}, {});
    }
    distribucion->addLayout(tarjetas);
    etiquetaDelEstadoDelAsedio->setWordWrap(true);
    etiquetaDelEstadoDelAsedio->setTextFormat(Qt::PlainText);
    distribucion->addWidget(etiquetaDelEstadoDelAsedio);
    actualizarEstadoDelAsedio(false, {});
    auto* volver = new QPushButton(QStringLiteral("Volver al menú"), this);
    distribucion->addWidget(volver);
    distribucion->addStretch();
    connect(volver, &QPushButton::clicked, this, &GaleriaDeVillanos::alSolicitarVolver);
}

void GaleriaDeVillanos::actualizarIdentidad(int indice, bool descubierta, const QString& nombre,
                                          const QString& fragmento, const QPixmap& retrato)
{
    if (indice < 0 || indice >= cantidadDeIdentidades) return;
    auto* tarjeta = tarjetasDeRetratosDeSospechosos[indice];
    if (descubierta && !retrato.isNull())
        tarjeta->setPixmap(retrato.scaled(tarjeta->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else tarjeta->setText(descubierta ? QStringLiteral("Revelado") : QStringLiteral("?"));
    fragmentosDeLaCartaSecreta[indice]->setText(descubierta
        ? nombre + QStringLiteral("\n") + fragmento : QStringLiteral("Identidad oculta"));
}

void GaleriaDeVillanos::actualizarEstadoDelAsedio(bool completado, const QString& textoRevelado)
{
    etiquetaDelEstadoDelAsedio->setText(completado ? textoRevelado
        : QStringLiteral("La carta aún está incompleta."));
}
