#include "gestor_de_sonido.h"

#include <QAudioOutput>
#include <QFile>
#include <QMediaPlayer>
#include <QSoundEffect>
#include <QUrl>
#include <algorithm>
#include <array>
#include <cmath>

GestorDeSonido::GestorDeSonido(QObject* padre)
    : QObject(padre), reproductorDeMusicaDeFondo(new QMediaPlayer(this)),
      salidaDeAudioDeLaMusica(new QAudioOutput(this))
{
    reproductorDeMusicaDeFondo->setAudioOutput(salidaDeAudioDeLaMusica);
    reproductorDeMusicaDeFondo->setLoops(QMediaPlayer::Infinite);
    precargarEfectosDeSonido();
    aplicarVolumen();
}

void GestorDeSonido::precargarEfectosDeSonido()
{
    const std::array<QString, cantidadDeEfectos> claves = {
        QStringLiteral("alerta_guardia"), QStringLiteral("paso_hojas"),
        QStringLiteral("engranajes_trampa"), QStringLiteral("redoble_acusacion"),
        QStringLiteral("explosion_canon"), QStringLiteral("recoger_objeto"),
        QStringLiteral("pulso_sensor")
    };
    bancoDeEfectosCortos.reserve(cantidadDeEfectos);
    for (const auto& clave : claves) {
        if (bancoDeEfectosCortos.contains(clave)) continue;
        const QString ruta = QStringLiteral(":/recursos_estaticos/sonidos/efectos/") + clave + QStringLiteral(".wav");
        if (!QFile::exists(ruta)) continue;
        auto* efecto = new QSoundEffect(this);
        efecto->setSource(QUrl(QStringLiteral("qrc") + ruta));
        efecto->setVolume(static_cast<float>(volumenGeneralNormalizado));
        efecto->setMuted(estaSilenciado);
        bancoDeEfectosCortos.insert(clave, efecto);
    }
}

void GestorDeSonido::cambiarMusica(const QString& claveDeMusica)
{
    if (claveDeMusica == musicaActual) return;
    if (claveDeMusica != QStringLiteral("menu") && claveDeMusica != QStringLiteral("exploracion")
        && claveDeMusica != QStringLiteral("persecucion")) return;
    const QString ruta = QStringLiteral(":/recursos_estaticos/sonidos/musica/") + claveDeMusica + QStringLiteral(".wav");
    if (!QFile::exists(ruta)) return;
    reproductorDeMusicaDeFondo->stop();
    musicaActual = claveDeMusica;
    reproductorDeMusicaDeFondo->setSource(QUrl(QStringLiteral("qrc") + ruta));
    reproductorDeMusicaDeFondo->play();
}

void GestorDeSonido::reproducirEfectoPuntual(const QString& claveDelEfecto)
{
    if (estaSilenciado) return;
    const auto encontrado = bancoDeEfectosCortos.constFind(claveDelEfecto);
    if (encontrado == bancoDeEfectosCortos.cend()) return;
    auto* efecto = encontrado.value();
    if (efecto->status() == QSoundEffect::Ready && !efecto->isPlaying())
        efecto->play();
}

void GestorDeSonido::establecerVolumenGeneral(double nuevoVolumen)
{
    if (!std::isfinite(nuevoVolumen)) return;
    const double volumen = std::clamp(nuevoVolumen, 0.0, 1.0);
    if (volumen == volumenGeneralNormalizado) return;
    volumenGeneralNormalizado = volumen;
    aplicarVolumen();
}

void GestorDeSonido::establecerSilencio(bool silenciar)
{
    if (estaSilenciado == silenciar) return;
    estaSilenciado = silenciar;
    aplicarVolumen();
}

void GestorDeSonido::detenerMusica()
{
    reproductorDeMusicaDeFondo->stop();
    musicaActual.clear();
}

void GestorDeSonido::aplicarVolumen()
{
    salidaDeAudioDeLaMusica->setMuted(estaSilenciado);
    salidaDeAudioDeLaMusica->setVolume(static_cast<float>(volumenGeneralNormalizado * factorDeVolumenDeMusica));
    for (auto* efecto : bancoDeEfectosCortos) {
        efecto->setMuted(estaSilenciado);
        efecto->setVolume(static_cast<float>(volumenGeneralNormalizado));
    }
}
