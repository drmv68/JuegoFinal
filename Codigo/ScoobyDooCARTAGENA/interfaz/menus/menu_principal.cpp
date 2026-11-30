#include "menu_principal.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFrame>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QResizeEvent>
#include <QFont>
#include <QFontMetricsF>

namespace {
class LetreroDelJuego final : public QWidget {
public:
    explicit LetreroDelJuego(QWidget* padre) : QWidget(padre)
    {
        setFixedSize(560,178);
        setAccessibleName(QStringLiteral("Scooby-Doo en Cartagena: El misterio de la ciudad amurallada"));
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter pintor(this);
        pintor.setRenderHint(QPainter::Antialiasing);
        QPainterPath placa;
        placa.moveTo(39,12);
        placa.lineTo(521,12);
        placa.lineTo(548,39);
        placa.lineTo(548,139);
        placa.lineTo(521,166);
        placa.lineTo(39,166);
        placa.lineTo(12,139);
        placa.lineTo(12,39);
        placa.closeSubpath();

        pintor.fillPath(placa.translated(0,5),QColor(0,0,0,155));
        QLinearGradient madera(0,12,0,166);
        madera.setColorAt(0,QColor("#344c46"));
        madera.setColorAt(1,QColor("#17282d"));
        pintor.fillPath(placa,madera);
        pintor.setPen(QPen(QColor("#d3ad67"),3));
        pintor.drawPath(placa);
        pintor.setPen(QPen(QColor("#8c7147"),1));
        pintor.drawRoundedRect(QRectF(22,22,516,134),8,8);

        pintor.setPen(QPen(QColor("#d3ad67"),1.5));
        pintor.drawLine(QPointF(74,30),QPointF(486,30));
        pintor.drawLine(QPointF(74,145),QPointF(486,145));
        for (int extremo : {42,518}) {
            pintor.setBrush(QColor("#d3ad67"));
            pintor.drawEllipse(QPointF(extremo,32),3,3);
            pintor.drawEllipse(QPointF(extremo,146),3,3);
        }

        QFont fuente(QStringLiteral("Arial Black"));
        fuente.setBold(true);
        fuente.setPixelSize(57);
        QPainterPath nombre;
        nombre.addText(QPointF(0,0),fuente,QStringLiteral("SCOOBY-DOO"));
        const auto limites=nombre.boundingRect();
        nombre.translate(280-limites.center().x(),72-limites.center().y());
        pintor.setPen(QPen(QColor("#10191b"),7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        pintor.setBrush(QColor("#eab64f"));
        pintor.drawPath(nombre);
        pintor.setPen(QPen(QColor("#ffe0a2"),1));
        pintor.drawPath(nombre);

        QFont fuenteCiudad(QStringLiteral("Georgia"));
        fuenteCiudad.setBold(true);
        fuenteCiudad.setPixelSize(27);
        pintor.setFont(fuenteCiudad);
        pintor.setPen(QColor("#f4ead0"));
        pintor.drawText(QRectF(42,94,476,36),Qt::AlignCenter,QStringLiteral("EN CARTAGENA"));

        QFont fuenteSubtitulo;
        fuenteSubtitulo.setPixelSize(13);
        fuenteSubtitulo.setItalic(true);
        pintor.setFont(fuenteSubtitulo);
        pintor.setPen(QColor("#e4cba2"));
        pintor.drawText(QRectF(45,130,470,15),Qt::AlignCenter,QStringLiteral("El misterio de la ciudad amurallada"));

        pintor.setBrush(Qt::NoBrush);
        pintor.setPen(QPen(QColor("#dab778"),3,Qt::SolidLine,Qt::RoundCap));
        pintor.drawEllipse(QPointF(47,113),10,10);
        pintor.drawLine(QPointF(54,121),QPointF(62,129));
        QPainterPath fantasma;
        fantasma.moveTo(502,129);
        fantasma.lineTo(502,113);
        fantasma.cubicTo(502,97,526,97,526,113);
        fantasma.lineTo(526,129);
        fantasma.lineTo(518,124);
        fantasma.lineTo(514,129);
        fantasma.lineTo(510,124);
        fantasma.closeSubpath();
        pintor.setPen(QPen(QColor("#cdbb98"),1.5));
        pintor.setBrush(QColor("#e4d8bd"));
        pintor.drawPath(fantasma);
        pintor.setPen(Qt::NoPen);
        pintor.setBrush(QColor("#26373a"));
        pintor.drawEllipse(QPointF(510,111),2,3);
        pintor.drawEllipse(QPointF(518,111),2,3);
    }
};
}

MenuPrincipal::MenuPrincipal(QWidget* padre)
    : QWidget(padre), campoNombreDelUsuario(new QLineEdit(this)),
      etiquetaRangoDelDetective(new QLabel(this))
{
    fondoOriginal.load(QStringLiteral(":/recursos_estaticos/imagenes/interfaz/fondo_menu_principal.jpg"));
    auto* distribucion = new QVBoxLayout(this);
    distribucion->setContentsMargins(18,16,18,16);
    distribucion->setSpacing(10);
    setStyleSheet(QStringLiteral(
        "QFrame#panelDetective { background: rgba(20,34,40,232); border: 1px solid #a78a55; border-radius: 12px; }"
        "QLabel { color: #f4ead6; background: transparent; }"
        "QLabel#etiquetaPerfil { font-size: 12px; color: #d4bd91; font-weight: bold; }"
        "QLabel#rangoDetective { font-size: 12px; color: #d4bd91; }"
        "QLineEdit { color: #fff5df; background: #101e25; border: 1px solid #a78a55; border-radius: 6px; padding: 8px 12px; font-size: 15px; }"
        "QLineEdit:focus { border: 2px solid #edc678; }"
        "QPushButton { color: #f4ead6; background: #293e43; border: 1px solid #92774e; border-radius: 6px; padding: 8px; font-size: 15px; font-weight: bold; }"
        "QPushButton:hover { background: #3b5556; border-color: #e9c580; }"
        "QPushButton:focus { border: 2px solid #f4d48a; }"
        "QPushButton:pressed { background: #233139; }"
        "QPushButton#botonJugar { background: #d8ac59; color: #192a30; border: 1px solid #ffe0a0; font-size: 18px; }"
        "QPushButton#botonJugar:hover { background: #f4d084; }"
        "QPushButton#botonSalir { background: transparent; color: #d1c5af; border-color: #627174; }"
        "QPushButton#botonSalir:hover { background: #493638; color: #fff5df; }"));

    auto* letrero = new LetreroDelJuego(this);
    auto* panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("panelDetective"));
    panel->setFixedWidth(420);
    auto* controles = new QVBoxLayout(panel);
    controles->setContentsMargins(28,16,28,16);
    controles->setSpacing(8);
    auto* etiquetaNombre = new QLabel(QStringLiteral("PERFIL DEL DETECTIVE"),panel);
    etiquetaNombre->setObjectName(QStringLiteral("etiquetaPerfil"));
    etiquetaNombre->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setObjectName(QStringLiteral("rangoDetective"));
    etiquetaRangoDelDetective->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setTextFormat(Qt::PlainText);
    campoNombreDelUsuario->setMaxLength(longitudMaximaDelNombre);
    campoNombreDelUsuario->setPlaceholderText(QStringLiteral("Nombre del detective"));
    campoNombreDelUsuario->setAccessibleName(QStringLiteral("Nombre del detective"));

    auto* jugar = new QPushButton(QStringLiteral("Jugar"),panel);
    jugar->setObjectName(QStringLiteral("botonJugar"));
    jugar->setMinimumHeight(44);
    auto* galeria = new QPushButton(QStringLiteral("Archivo de villanos"),panel);
    galeria->setObjectName(QStringLiteral("botonArchivoVillanos"));
    galeria->setToolTip(QStringLiteral("Consulta las identidades descubiertas y los fragmentos de la carta secreta."));
    auto* ayuda = new QPushButton(QStringLiteral("Cómo jugar"),panel);
    ayuda->setObjectName(QStringLiteral("botonComoJugar"));
    auto* salir = new QPushButton(QStringLiteral("Salir"),panel);
    salir->setObjectName(QStringLiteral("botonSalir"));
    for (auto* boton : {jugar,galeria,ayuda,salir}) boton->setCursor(Qt::PointingHandCursor);

    controles->addWidget(etiquetaNombre);
    controles->addWidget(campoNombreDelUsuario);
    controles->addWidget(etiquetaRangoDelDetective);
    controles->addSpacing(4);
    controles->addWidget(jugar);
    controles->addWidget(ayuda);
    controles->addWidget(galeria);
    controles->addWidget(salir);
    distribucion->addStretch();
    distribucion->addWidget(letrero,0,Qt::AlignHCenter);
    distribucion->addWidget(panel,0,Qt::AlignHCenter);
    distribucion->addStretch();

    connect(campoNombreDelUsuario, &QLineEdit::editingFinished, this, [this] {
        const QString nombre = campoNombreDelUsuario->text().trimmed();
        if (!nombre.isEmpty()) emit alSolicitarCambioDeNombre(nombre);
    });
    connect(jugar, &QPushButton::clicked, this, &MenuPrincipal::alPulsarBotonJugar);
    connect(galeria, &QPushButton::clicked, this, &MenuPrincipal::alSolicitarGaleria);
    connect(ayuda, &QPushButton::clicked, this, &MenuPrincipal::alSolicitarAyuda);
    connect(salir, &QPushButton::clicked, this, &MenuPrincipal::alSolicitarSalida);
}

void MenuPrincipal::cargarDatosDelPerfil(const QString& nombre, const QString& rango)
{
    campoNombreDelUsuario->setText(nombre);
    etiquetaRangoDelDetective->setText(rango);
}

void MenuPrincipal::resizeEvent(QResizeEvent* evento)
{
    QWidget::resizeEvent(evento);
    if (!fondoOriginal.isNull() && !evento->size().isEmpty())
        fondoAjustado = fondoOriginal.scaled(evento->size(),Qt::KeepAspectRatioByExpanding,Qt::SmoothTransformation);
}

void MenuPrincipal::paintEvent(QPaintEvent*)
{
    QPainter pintor(this);
    pintor.fillRect(rect(),QColor(20,31,40));
    if (!fondoAjustado.isNull()) {
        const QPoint origen((width()-fondoAjustado.width())/2,(height()-fondoAjustado.height())/2);
        pintor.drawPixmap(origen,fondoAjustado);
        pintor.fillRect(rect(),QColor(10,20,28,opacidadDelVelo));
    }
}
