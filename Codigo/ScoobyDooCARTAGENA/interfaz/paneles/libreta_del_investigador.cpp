#include "libreta_del_investigador.h"
#include <QColor>
#include <QHBoxLayout>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {
constexpr int anchoDeLibreta = 600;
constexpr int altoDeLibreta = 430;
constexpr int paginaDePistas = 0;
constexpr int paginaDeFichas = 1;
}

LibretaDelInvestigador::LibretaDelInvestigador(QWidget* padre)
    : QDialog(padre), paginas(new QStackedWidget(this)), pistas(new QListWidget(this)),
      sospechosos(new QListWidget(this)), acusar(new QPushButton(QStringLiteral("Acusar"), this))
{
    setWindowTitle(QStringLiteral("Libreta del investigador"));
    resize(anchoDeLibreta, altoDeLibreta);
    setModal(true);
    auto* distribucion = new QVBoxLayout(this);
    auto* navegacion = new QHBoxLayout;
    auto* botonPistas = new QPushButton(QStringLiteral("Pistas"), this);
    auto* botonFichas = new QPushButton(QStringLiteral("Sospechosos"), this);
    navegacion->addWidget(botonPistas);
    navegacion->addWidget(botonFichas);
    paginas->addWidget(pistas);
    paginas->addWidget(sospechosos);
    pistas->setWordWrap(true);
    sospechosos->setWordWrap(true);
    distribucion->addLayout(navegacion);
    distribucion->addWidget(paginas);
    distribucion->addWidget(acusar);
    auto* cerrar = new QPushButton(QStringLiteral("Cerrar libreta"), this);
    distribucion->addWidget(cerrar);
    connect(botonPistas, &QPushButton::clicked, this, [this] { paginas->setCurrentIndex(paginaDePistas); });
    connect(botonFichas, &QPushButton::clicked, this, [this] { paginas->setCurrentIndex(paginaDeFichas); });
    connect(paginas, &QStackedWidget::currentChanged, this, [this] { actualizarDisponibilidadDeAcusacion(); });
    connect(sospechosos, &QListWidget::currentItemChanged, this, [this] { actualizarDisponibilidadDeAcusacion(); });
    connect(acusar, &QPushButton::clicked, this, &LibretaDelInvestigador::confirmarAcusacion);
    connect(cerrar, &QPushButton::clicked, this, &QDialog::reject);
    actualizarDisponibilidadDeAcusacion();
}

void LibretaDelInvestigador::agregarAnotacionDePista(const QString& texto, bool esRumorSinConfirmar)
{
    auto* anotacion = new QListWidgetItem(esRumorSinConfirmar
        ? QStringLiteral("RUMOR: %1").arg(texto) : texto, pistas);
    if (esRumorSinConfirmar) anotacion->setForeground(QColor("#b7832e"));
}

void LibretaDelInvestigador::establecerSospechosos(const QVector<FichaVisualDeSospechoso>& fichas)
{
    sospechosos->clear();
    fichasPorIdentificador.clear();
    for (const auto& ficha : fichas) {
        if (fichasPorIdentificador.contains(ficha.identificador)) continue;
        fichasPorIdentificador.insert(ficha.identificador, ficha);
        auto* elemento = new QListWidgetItem(sospechosos);
        elemento->setData(Qt::UserRole, ficha.identificador);
        actualizarFicha(ficha.identificador);
    }
    actualizarDisponibilidadDeAcusacion();
}

void LibretaDelInvestigador::actualizarFicha(int identificador)
{
    if (!fichasPorIdentificador.contains(identificador)) return;
    const auto ficha = fichasPorIdentificador.value(identificador);
    for (int indice = 0; indice < sospechosos->count(); ++indice) {
        auto* elemento = sospechosos->item(indice);
        if (elemento->data(Qt::UserRole).toInt() != identificador) continue;
        const QString sello = ficha.resuelto ? QStringLiteral("\nRESUELTO")
            : ficha.descartado ? QStringLiteral("\nDESCARTADO") : QString();
        elemento->setText(QStringLiteral("%1 — %2\n%3%4").arg(ficha.nombre, ficha.oficio, ficha.rasgos, sello));
        if (ficha.resuelto || ficha.descartado)
            elemento->setForeground(QColor(ficha.resuelto ? "#25834b" : "#c0392b"));
        break;
    }
    actualizarDisponibilidadDeAcusacion();
}

void LibretaDelInvestigador::marcarSospechosoComoDescartado(int identificador)
{
    auto ficha = fichasPorIdentificador.find(identificador);
    if (ficha == fichasPorIdentificador.end()) return;
    ficha->descartado = true;
    actualizarFicha(identificador);
}

void LibretaDelInvestigador::marcarSospechosoComoResuelto(int identificador)
{
    auto ficha = fichasPorIdentificador.find(identificador);
    if (ficha == fichasPorIdentificador.end()) return;
    ficha->resuelto = true;
    actualizarFicha(identificador);
}

void LibretaDelInvestigador::actualizarDisponibilidadDeAcusacion()
{
    const auto* elemento = sospechosos->currentItem();
    const bool paginaCorrecta = paginas->currentIndex() == paginaDeFichas;
    if (!elemento || !paginaCorrecta) { acusar->setEnabled(false); return; }
    const auto ficha = fichasPorIdentificador.value(elemento->data(Qt::UserRole).toInt());
    acusar->setEnabled(!ficha.descartado && !ficha.resuelto);
}

void LibretaDelInvestigador::confirmarAcusacion()
{
    if (!acusar->isEnabled() || !sospechosos->currentItem()) return;
    const int identificador = sospechosos->currentItem()->data(Qt::UserRole).toInt();
    const auto ficha = fichasPorIdentificador.value(identificador);
    if (QMessageBox::question(this, QStringLiteral("Confirmar acusación"),
        QStringLiteral("¿Acusar a %1?").arg(ficha.nombre),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
        emit alSolicitarAcusacion(identificador);
}

void LibretaDelInvestigador::limpiarLibreta()
{
    pistas->clear();
    sospechosos->clear();
    fichasPorIdentificador.clear();
    paginas->setCurrentIndex(paginaDePistas);
    actualizarDisponibilidadDeAcusacion();
}
