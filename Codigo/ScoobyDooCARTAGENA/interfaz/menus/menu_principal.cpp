#include "menu_principal.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

MenuPrincipal::MenuPrincipal(QWidget* padre)
    : QWidget(padre), campoNombreDelUsuario(new QLineEdit(this)),
      etiquetaRangoDelDetective(new QLabel(this))
{
    auto* distribucion = new QVBoxLayout(this);
    auto* titulo = new QLabel(QStringLiteral("SCOOBY-DOO EN CARTAGENA"), this);
    auto* subtitulo = new QLabel(QStringLiteral("El misterio de la ciudad amurallada"), this);
    titulo->setAlignment(Qt::AlignCenter);
    subtitulo->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setAlignment(Qt::AlignCenter);
    etiquetaRangoDelDetective->setTextFormat(Qt::PlainText);
    campoNombreDelUsuario->setMaxLength(longitudMaximaDelNombre);
    campoNombreDelUsuario->setPlaceholderText(QStringLiteral("Nombre del detective"));
    auto* jugar = new QPushButton(QStringLiteral("Jugar"), this);
    auto* galeria = new QPushButton(QStringLiteral("Galería de villanos"), this);
    auto* salir = new QPushButton(QStringLiteral("Salir"), this);
    distribucion->addStretch();
    distribucion->addWidget(titulo);
    distribucion->addWidget(subtitulo);
    distribucion->addWidget(campoNombreDelUsuario);
    distribucion->addWidget(etiquetaRangoDelDetective);
    distribucion->addWidget(jugar);
    distribucion->addWidget(galeria);
    distribucion->addWidget(salir);
    distribucion->addStretch();
    connect(campoNombreDelUsuario, &QLineEdit::editingFinished, this, [this] {
        const QString nombre = campoNombreDelUsuario->text().trimmed();
        if (!nombre.isEmpty()) emit alSolicitarCambioDeNombre(nombre);
    });
    connect(jugar, &QPushButton::clicked, this, &MenuPrincipal::alPulsarBotonJugar);
    connect(galeria, &QPushButton::clicked, this, &MenuPrincipal::alSolicitarGaleria);
    connect(salir, &QPushButton::clicked, this, &MenuPrincipal::alSolicitarSalida);
}

void MenuPrincipal::cargarDatosDelPerfil(const QString& nombre, const QString& rango)
{
    campoNombreDelUsuario->setText(nombre);
    etiquetaRangoDelDetective->setText(rango);
}
