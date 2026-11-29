#ifndef PANTALLA_DE_FIN_H
#define PANTALLA_DE_FIN_H
#include <QWidget>
#include <QString>
class QLabel;
class QPixmap;

class PantallaDeFin final : public QWidget {
    Q_OBJECT
public:
    explicit PantallaDeFin(QWidget* padre = nullptr);
    void mostrarResultadoDeVictoria(const QString& nombre, const QString& frase,
        const QPixmap& retrato, int segundosEmpleados, int oportunidadesSobrantes, const QString& rangoObtenido);
    void mostrarResultadoDeDerrota(const QString& motivoDelFallo);
signals:
    void alSolicitarReintentar();
    void alSolicitarVolverAlMenu();
private:
    static constexpr int segundosPorMinuto = 60;
    static constexpr int longitudDeSegundos = 2;
    static constexpr int baseDecimal = 10;
    static constexpr int ladoDelRetrato = 128;
    QLabel* tituloDelResultado;
    QLabel* retratoDelCulpableSinSabana;
    QLabel* fraseDelVillano;
    QLabel* resumenDeTiempoYRango;
    QLabel* motivoExactoDeLaDerrota;
};
#endif
