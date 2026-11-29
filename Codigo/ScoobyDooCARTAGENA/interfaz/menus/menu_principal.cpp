#include "menu_principal.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QFont>

MenuPrincipal::MenuPrincipal(QWidget* padre)
    : QWidget(padre), campoNombreDelUsuario(new QLineEdit(this)),
      etiquetaRangoDelDetective(new QLabel(this))
{
    fondoOriginal.load(QStringLiteral(":/recursos_estaticos/imagenes/interfaz/fondo_menu_principal.jpg"));
    auto* distribucion = new QVBoxLayout(this);
    distribucion->setAlignment(Qt::AlignHCenter);
    distribucion->setSpacing(12);
    setStyleSheet(QStringLiteral("QLabel { color: #fff5da; } QLineEdit { color: #f9eed5; background: #182630; border: 1px solid #bda77a; border-radius: 7px; padding: 10px; } QPushButton { color: #f9eed5; background: #293a42; border: 1px solid #bda77a; border-radius: 7px; padding: 12px; font-weight: bold; } QPushButton:hover { background: #45525a; } QPushButton:pressed { background: #6d5238; }"));
    auto* titulo = new QLabel(QStringLiteral("SCOOBY-DOO EN CARTAGENA"), this);
    auto* subtitulo = new QLabel(QStringLiteral("El misterio de la ciudad amurallada"), this);
    QFont fuenteTitulo = titulo->font();
    fuenteTitulo.setPointSize(26);
    fuenteTitulo.setBold(true);
    titulo->setFont(fuenteTitulo);
    titulo->setAlignment(Qt::AlignCenter);
    subtitulo->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setTextFormat(Qt::PlainText);
    campoNombreDelUsuario->setMaxLength(longitudMaximaDelNombre);
    campoNombreDelUsuario->setPlaceholderText(QStringLiteral("Nombre del detective"));
    auto* jugar = new QPushButton(QStringLiteral("Jugar"), this);
    auto* galeria = new QPushButton(QStringLiteral("Galería de villanos"), this);
    auto* salir = new QPushButton(QStringLiteral("Salir"), this);
    auto* ayuda = new QPushButton(QStringLiteral("Cómo jugar"), this);
    for (auto* control : {static_cast<QWidget*>(campoNombreDelUsuario),static_cast<QWidget*>(jugar),
                           static_cast<QWidget*>(galeria),static_cast<QWidget*>(ayuda),static_cast<QWidget*>(salir)})
        control->setFixedWidth(anchoDeControles);
    distribucion->addStretch();
    distribucion->addWidget(titulo);
    distribucion->addWidget(subtitulo);
    distribucion->addWidget(campoNombreDelUsuario,0,Qt::AlignHCenter);
    distribucion->addWidget(etiquetaRangoDelDetective);
    distribucion->addWidget(jugar,0,Qt::AlignHCenter);
    distribucion->addWidget(galeria,0,Qt::AlignHCenter);
    distribucion->addWidget(ayuda,0,Qt::AlignHCenter);
    distribucion->addWidget(salir,0,Qt::AlignHCenter);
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
