#include "selector_de_nivel_y_dificultad.h"
#include <QButtonGroup>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>
#include <limits>

SelectorDeNivelYDificultad::SelectorDeNivelYDificultad(QWidget* padre)
    : QWidget(padre), grupoDeNiveles(new QButtonGroup(this)),
      grupoDeDificultades(new QButtonGroup(this)),
      descripcionDeLasReglasDeLaDificultad(new QLabel(this)),
      campoDeSemillaManual(new QLineEdit(this)),
      botonConfirmar(new QPushButton(QStringLiteral("Comenzar partida"), this))
{
    auto* distribucion = new QVBoxLayout(this);
    distribucion->addWidget(new QLabel(QStringLiteral("Selecciona el caso"), this));
    auto* tutorial = new QRadioButton(QStringLiteral("Nivel 1 — La primera noche"), this);
    auto* casoAbierto = new QRadioButton(QStringLiteral("Nivel 2 — Caso abierto"), this);
    grupoDeNiveles->addButton(tutorial, nivelUno);
    grupoDeNiveles->addButton(casoAbierto, nivelDos);
    tutorial->setChecked(true);
    distribucion->addWidget(tutorial);
    distribucion->addWidget(casoAbierto);
    const std::array<QString, cantidadDeDificultades> nombres = {
        QStringLiteral("Fácil"), QStringLiteral("Medio"), QStringLiteral("Difícil"), QStringLiteral("Leyenda")
    };
    for (int indice = 0; indice < cantidadDeDificultades; ++indice) {
        auto* boton = new QRadioButton(nombres[indice], this);
        grupoDeDificultades->addButton(boton, indice);
        distribucion->addWidget(boton);
        if (indice == 0) boton->setChecked(true);
    }
    descripcionDeLasReglasDeLaDificultad->setWordWrap(true);
    descripcionDeLasReglasDeLaDificultad->setTextFormat(Qt::PlainText);
    distribucion->addWidget(descripcionDeLasReglasDeLaDificultad);
    campoDeSemillaManual->setMaxLength(longitudMaximaDeSemilla);
    campoDeSemillaManual->setPlaceholderText(QStringLiteral("Semilla opcional (0 = automática)"));
    distribucion->addWidget(campoDeSemillaManual);
    distribucion->addWidget(botonConfirmar);
    auto* demostracion = new QPushButton(QStringLiteral("Abrir demostración técnica"), this);
    auto* volver = new QPushButton(QStringLiteral("Volver"), this);
    distribucion->addWidget(demostracion);
    distribucion->addWidget(volver);
    distribucion->addStretch();
    connect(grupoDeDificultades, &QButtonGroup::idClicked, this, &SelectorDeNivelYDificultad::actualizarDescripcionSegunDificultad);
    connect(botonConfirmar, &QPushButton::clicked, this, &SelectorDeNivelYDificultad::alConfirmarInicioDePartida);
    connect(demostracion, &QPushButton::clicked, this, &SelectorDeNivelYDificultad::alSolicitarDemostracion);
    connect(volver, &QPushButton::clicked, this, &SelectorDeNivelYDificultad::alSolicitarVolver);
    actualizarEstadoDeDesbloqueoDelNivelDos(false);
    actualizarDescripcionSegunDificultad(0);
    habilitarInicioDePartida(false);
}

void SelectorDeNivelYDificultad::actualizarEstadoDeDesbloqueoDelNivelDos(bool nivelUnoYaSuperado)
{
    if (!nivelUnoYaSuperado && grupoDeNiveles->checkedId() == nivelDos)
        grupoDeNiveles->button(nivelUno)->setChecked(true);
    grupoDeNiveles->button(nivelDos)->setEnabled(nivelUnoYaSuperado);
}

void SelectorDeNivelYDificultad::establecerDescripcionDeDificultad(int indice, const QString& descripcion)
{
    if (indice < 0 || indice >= cantidadDeDificultades) return;
    descripciones[indice] = descripcion;
    if (grupoDeDificultades->checkedId() == indice) actualizarDescripcionSegunDificultad(indice);
}

void SelectorDeNivelYDificultad::actualizarDescripcionSegunDificultad(int indice)
{
    if (indice < 0 || indice >= cantidadDeDificultades) return;
    descripcionDeLasReglasDeLaDificultad->setText(descripciones[indice].isEmpty()
        ? QStringLiteral("Parámetros pendientes de conexión con la lógica.") : descripciones[indice]);
}

void SelectorDeNivelYDificultad::habilitarInicioDePartida(bool habilitado)
{
    botonConfirmar->setEnabled(habilitado);
}

void SelectorDeNivelYDificultad::alConfirmarInicioDePartida()
{
    if (!botonConfirmar->isEnabled()) return;
    const QString entrada = campoDeSemillaManual->text().trimmed();
    bool conversionValida = false;
    const qulonglong semilla = entrada.isEmpty() ? 0 : entrada.toULongLong(&conversionValida);
    if ((!entrada.isEmpty() && !conversionValida) || semilla > std::numeric_limits<unsigned int>::max()) {
        QMessageBox::warning(this, QStringLiteral("Semilla inválida"), QStringLiteral("Escribe un entero sin signo válido."));
        return;
    }
    emit alSolicitarInicioDePartida(grupoDeNiveles->checkedId(), grupoDeDificultades->checkedId(),
                                  static_cast<unsigned int>(semilla));
}
