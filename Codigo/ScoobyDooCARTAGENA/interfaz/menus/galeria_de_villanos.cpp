#include "galeria_de_villanos.h"
#include <QLabel>
#include <QFrame>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QProgressBar>
#include <QPlainTextEdit>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QResizeEvent>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QStyle>
#include <QFont>
#include <algorithm>

namespace {
QPixmap crearRetratoOculto(int lado)
{
    QPixmap imagen(lado,lado);
    imagen.fill(Qt::transparent);
    QPainter pintor(&imagen);
    pintor.setRenderHint(QPainter::Antialiasing);
    pintor.scale(lado/112.0,lado/112.0);
    QLinearGradient fondo(0,0,112,112);
    fondo.setColorAt(0,QColor("#34454b"));
    fondo.setColorAt(1,QColor("#111d24"));
    pintor.setBrush(fondo);
    pintor.setPen(QPen(QColor("#75664b"),1.5));
    pintor.drawRoundedRect(QRectF(1,1,110,110),9,9);
    pintor.setPen(Qt::NoPen);
    pintor.setBrush(QColor("#53616a"));
    pintor.drawEllipse(QPointF(56,36),19,23);
    QPainterPath silueta;
    silueta.moveTo(17,98);
    silueta.cubicTo(19,73,35,62,56,62);
    silueta.cubicTo(77,62,93,73,95,98);
    silueta.closeSubpath();
    pintor.drawPath(silueta);
    QFont fuente;
    fuente.setPixelSize(46);
    fuente.setBold(true);
    pintor.setFont(fuente);
    pintor.setPen(QColor("#e6c88f"));
    pintor.drawText(QRectF(0,18,112,72),Qt::AlignCenter,QStringLiteral("?"));
    return imagen;
}
}

GaleriaDeVillanos::GaleriaDeVillanos(QWidget* padre)
    : QWidget(padre), retratoOculto(crearRetratoOculto(ladoDelRetrato)),
      etiquetaDeProgreso(new QLabel(this)), barraDeProgreso(new QProgressBar(this)),
      tituloDeLaCarta(new QLabel(this)), etiquetaDelEstadoDelAsedio(new QPlainTextEdit(this))
{
    fondoOriginal.load(QStringLiteral(":/recursos_estaticos/imagenes/interfaz/fondo_menu_principal.jpg"));
    setStyleSheet(QStringLiteral(
        "QLabel { color: #f3e8d0; background: transparent; }"
        "QLabel#tituloArchivo { font-family: Georgia; font-size: 31px; font-weight: bold; color: #f0ce8d; }"
        "QLabel#subtituloArchivo { font-size: 13px; color: #ded0b7; }"
        "QFrame#tarjetaVillano { background: rgba(22,36,43,239); border: 1px solid #76684f; border-radius: 10px; }"
        "QFrame#tarjetaVillano[descubierta=\"true\"] { border: 2px solid #d5ae66; }"
        "QLabel#numeroExpediente { font-size: 11px; font-weight: bold; color: #c3ac7f; }"
        "QLabel#nombreVillano { font-size: 14px; font-weight: bold; color: #f2e6cc; }"
        "QLabel#fragmentoVillano { font-size: 12px; color: #d6ccb7; }"
        "QLabel#progresoVillanos { font-size: 13px; font-weight: bold; color: #f0ce8d; }"
        "QProgressBar { background: #14232a; border: 1px solid #88734f; border-radius: 5px; }"
        "QProgressBar::chunk { background: #d8ac59; border-radius: 4px; }"
        "QFrame#cartaSecreta { background: #e8d4ad; border: 1px solid #b49762; border-radius: 9px; }"
        "QLabel#tituloCarta { font-family: Georgia; font-size: 19px; font-weight: bold; color: #513c25; }"
        "QPlainTextEdit#textoCarta { background: #f1e3c6; color: #483724; border: 1px solid #c5ac7c; border-radius: 4px; padding: 4px; font-size: 13px; selection-background-color: #bca16b; }"
        "QPushButton { color: #f5e7cb; background: #293e43; border: 1px solid #b49660; border-radius: 6px; padding: 8px 24px; font-size: 14px; font-weight: bold; }"
        "QPushButton:hover { background: #3c5558; border-color: #f4d084; }"
        "QPushButton:focus { border: 2px solid #f4d084; }"
        "QPushButton:pressed { background: #1a2c31; }"));

    auto* distribucion = new QVBoxLayout(this);
    distribucion->setContentsMargins(34,20,34,18);
    distribucion->setSpacing(10);
    auto* titulo = new QLabel(QStringLiteral("ARCHIVO DE VILLANOS"),this);
    titulo->setObjectName(QStringLiteral("tituloArchivo"));
    titulo->setAlignment(Qt::AlignCenter);
    auto* subtitulo = new QLabel(QStringLiteral("Resuelve casos, desenmascara a los culpables y reúne los cinco fragmentos de la carta."),this);
    subtitulo->setObjectName(QStringLiteral("subtituloArchivo"));
    subtitulo->setAlignment(Qt::AlignCenter);
    subtitulo->setWordWrap(true);
    distribucion->addWidget(titulo);
    distribucion->addWidget(subtitulo);

    auto* filaDeTarjetas = new QHBoxLayout;
    filaDeTarjetas->setSpacing(9);
    for (int indice=0; indice<cantidadDeIdentidades; ++indice) {
        auto* marco = new QFrame(this);
        marco->setObjectName(QStringLiteral("tarjetaVillano"));
        marco->setProperty("descubierta",false);
        auto* columna = new QVBoxLayout(marco);
        columna->setContentsMargins(7,10,7,8);
        columna->setSpacing(5);
        auto* numero = new QLabel(QStringLiteral("EXPEDIENTE %1").arg(indice+1,2,10,QLatin1Char('0')),marco);
        numero->setObjectName(QStringLiteral("numeroExpediente"));
        numero->setAlignment(Qt::AlignCenter);
        auto* retrato = new QLabel(marco);
        retrato->setFixedSize(ladoDelRetrato,ladoDelRetrato);
        retrato->setAlignment(Qt::AlignCenter);
        auto* efecto = new QGraphicsOpacityEffect(retrato);
        efecto->setOpacity(1.0);
        retrato->setGraphicsEffect(efecto);
        auto* animacion = new QPropertyAnimation(efecto,"opacity",retrato);
        animacion->setDuration(duracionDelDesvanecimiento);
        auto* nombre = new QLabel(marco);
        nombre->setObjectName(QStringLiteral("nombreVillano"));
        nombre->setAlignment(Qt::AlignCenter);
        nombre->setTextFormat(Qt::PlainText);
        nombre->setWordWrap(true);
        auto* estado = new QLabel(marco);
        estado->setAlignment(Qt::AlignCenter);
        auto* fragmento = new QLabel(marco);
        fragmento->setObjectName(QStringLiteral("fragmentoVillano"));
        fragmento->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
        fragmento->setWordWrap(true);
        fragmento->setTextFormat(Qt::PlainText);
        fragmento->setMinimumHeight(75);
        tarjetas[indice] = marco;
        tarjetasDeRetratosDeSospechosos[indice] = retrato;
        nombres[indice] = nombre;
        estados[indice] = estado;
        fragmentosDeLaCartaSecreta[indice] = fragmento;
        efectos[indice] = efecto;
        animaciones[indice] = animacion;
        columna->addWidget(numero);
        columna->addWidget(retrato,0,Qt::AlignHCenter);
        columna->addWidget(nombre);
        columna->addWidget(estado);
        columna->addWidget(fragmento,1);
        filaDeTarjetas->addWidget(marco,1);
    }
    distribucion->addLayout(filaDeTarjetas,1);

    etiquetaDeProgreso->setObjectName(QStringLiteral("progresoVillanos"));
    barraDeProgreso->setObjectName(QStringLiteral("barraProgresoVillanos"));
    barraDeProgreso->setAccessibleName(QStringLiteral("Identidades descubiertas"));
    barraDeProgreso->setRange(0,cantidadDeIdentidades);
    barraDeProgreso->setTextVisible(false);
    barraDeProgreso->setFixedHeight(10);
    distribucion->addWidget(etiquetaDeProgreso);
    distribucion->addWidget(barraDeProgreso);

    auto* carta = new QFrame(this);
    carta->setObjectName(QStringLiteral("cartaSecreta"));
    auto* distribucionCarta = new QVBoxLayout(carta);
    distribucionCarta->setContentsMargins(14,8,14,10);
    distribucionCarta->setSpacing(5);
    tituloDeLaCarta->setObjectName(QStringLiteral("tituloCarta"));
    etiquetaDelEstadoDelAsedio->setObjectName(QStringLiteral("textoCarta"));
    etiquetaDelEstadoDelAsedio->setReadOnly(true);
    etiquetaDelEstadoDelAsedio->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    etiquetaDelEstadoDelAsedio->setFixedHeight(78);
    distribucionCarta->addWidget(tituloDeLaCarta);
    distribucionCarta->addWidget(etiquetaDelEstadoDelAsedio);
    distribucion->addWidget(carta);

    auto* volver = new QPushButton(QStringLiteral("Volver al menú"),this);
    volver->setObjectName(QStringLiteral("botonVolverArchivo"));
    volver->setCursor(Qt::PointingHandCursor);
    volver->setMinimumWidth(210);
    distribucion->addWidget(volver,0,Qt::AlignHCenter);
    connect(volver,&QPushButton::clicked,this,&GaleriaDeVillanos::alSolicitarVolver);

    for (int indice=0; indice<cantidadDeIdentidades; ++indice)
        actualizarIdentidad(indice,false,{},{},{});
    actualizarEstadoDelAsedio(false,{});
}

void GaleriaDeVillanos::actualizarIdentidad(int indice, bool descubierta, const QString& nombre,
                                          const QString& fragmento, const QPixmap& retrato)
{
    if (indice<0 || indice>=cantidadDeIdentidades) return;
    const bool acabaDeRevelarse=descubierta && !identidadesDescubiertas[indice];
    identidadesDescubiertas[indice]=descubierta;
    auto* tarjeta=tarjetas[indice];
    tarjeta->setProperty("descubierta",descubierta);
    tarjeta->style()->unpolish(tarjeta);
    tarjeta->style()->polish(tarjeta);
    auto* imagen=tarjetasDeRetratosDeSospechosos[indice];
    if (descubierta && !retrato.isNull())
        imagen->setPixmap(retrato.scaled(imagen->size(),Qt::KeepAspectRatio,Qt::SmoothTransformation));
    else if (descubierta)
        imagen->setText(QStringLiteral("Revelado"));
    else
        imagen->setPixmap(retratoOculto);
    imagen->setAccessibleName(descubierta?nombre:QStringLiteral("Identidad oculta"));
    nombres[indice]->setText(descubierta?nombre:QStringLiteral("Identidad oculta"));
    estados[indice]->setText(descubierta?QStringLiteral("DESENMASCARADO"):QStringLiteral("BLOQUEADO"));
    estados[indice]->setStyleSheet(descubierta
        ? QStringLiteral("color: #e7c17b; font-size: 11px; font-weight: bold;")
        : QStringLiteral("color: #b6b9b7; font-size: 11px; font-weight: bold;"));
    fragmentosDeLaCartaSecreta[indice]->setText(descubierta?fragmento
        : QStringLiteral("Resuelve su caso para revelar este fragmento."));
    if (acabaDeRevelarse) {
        animaciones[indice]->stop();
        animaciones[indice]->setStartValue(0.2);
        animaciones[indice]->setEndValue(1.0);
        animaciones[indice]->start();
    } else if (!descubierta) {
        animaciones[indice]->stop();
        efectos[indice]->setOpacity(1.0);
    }
    actualizarProgreso();
}

void GaleriaDeVillanos::actualizarProgreso()
{
    const int cantidad=static_cast<int>(std::count(identidadesDescubiertas.begin(),identidadesDescubiertas.end(),true));
    etiquetaDeProgreso->setText(QStringLiteral("Identidades descubiertas: %1 de %2").arg(cantidad).arg(cantidadDeIdentidades));
    barraDeProgreso->setValue(cantidad);
}

void GaleriaDeVillanos::actualizarEstadoDelAsedio(bool completado, const QString& textoRevelado)
{
    const bool cartaCompleta=completado && barraDeProgreso->value()==cantidadDeIdentidades;
    tituloDeLaCarta->setText(cartaCompleta?QStringLiteral("La carta secreta revelada"):QStringLiteral("La carta secreta"));
    etiquetaDelEstadoDelAsedio->setPlainText(cartaCompleta?textoRevelado
        : QStringLiteral("Has reunido %1 de %2 fragmentos. Desenmascara a todos los villanos para leer la carta completa y descubrir el secreto del asedio.")
            .arg(barraDeProgreso->value()).arg(cantidadDeIdentidades));
}

void GaleriaDeVillanos::resizeEvent(QResizeEvent* evento)
{
    QWidget::resizeEvent(evento);
    if (!fondoOriginal.isNull() && !evento->size().isEmpty())
        fondoAjustado=fondoOriginal.scaled(evento->size(),Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
}

void GaleriaDeVillanos::paintEvent(QPaintEvent*)
{
    QPainter pintor(this);
    pintor.fillRect(rect(),QColor("#13232d"));
    if (!fondoAjustado.isNull())
        pintor.drawPixmap(QPoint((width()-fondoAjustado.width())/2,(height()-fondoAjustado.height())/2),fondoAjustado);
    QLinearGradient velo(0,0,0,height());
    velo.setColorAt(0,QColor(10,20,32,224));
    velo.setColorAt(1,QColor(12,27,39,205));
    pintor.fillRect(rect(),velo);
}
