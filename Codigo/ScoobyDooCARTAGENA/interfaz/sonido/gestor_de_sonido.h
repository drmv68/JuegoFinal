#ifndef GESTOR_DE_SONIDO_H
#define GESTOR_DE_SONIDO_H

#include <QObject>
#include <QHash>
#include <QString>

class QMediaPlayer;
class QAudioOutput;
class QSoundEffect;

class GestorDeSonido final : public QObject {
public:
    explicit GestorDeSonido(QObject* padre = nullptr);
    void precargarEfectosDeSonido();
    void cambiarMusica(const QString& claveDeMusica);
    void reproducirEfectoPuntual(const QString& claveDelEfecto);
    void establecerVolumenGeneral(double nuevoVolumen);
    void establecerSilencio(bool silenciar);
    void detenerMusica();

private:
    static constexpr double volumenInicial = 0.45;
    static constexpr double factorDeVolumenDeMusica = 0.55;
    static constexpr int cantidadDeEfectos = 7;
    QMediaPlayer* reproductorDeMusicaDeFondo;
    QAudioOutput* salidaDeAudioDeLaMusica;
    QHash<QString, QSoundEffect*> bancoDeEfectosCortos;
    QString musicaActual;
    double volumenGeneralNormalizado = volumenInicial;
    bool estaSilenciado = false;
    void aplicarVolumen();
};

#endif
