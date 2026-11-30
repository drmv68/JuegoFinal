#ifndef GALERIA_DE_VILLANOS_H
#define GALERIA_DE_VILLANOS_H
#include <QWidget>
#include <QString>
#include <QPixmap>
#include <array>

class QLabel;
class QFrame;
class QProgressBar;
class QPlainTextEdit;
class QGraphicsOpacityEffect;
class QPropertyAnimation;

class GaleriaDeVillanos final : public QWidget {
    Q_OBJECT
public:
    static constexpr int cantidadDeIdentidades = 5;
    explicit GaleriaDeVillanos(QWidget* padre = nullptr);
    void actualizarIdentidad(int indice, bool descubierta, const QString& nombre,
                            const QString& fragmento, const QPixmap& retrato);
    void actualizarEstadoDelAsedio(bool completado, const QString& textoRevelado);
signals:
    void alSolicitarVolver();
protected:
    void paintEvent(QPaintEvent* evento) override;
    void resizeEvent(QResizeEvent* evento) override;
private:
    static constexpr int ladoDelRetrato = 112;
    static constexpr int duracionDelDesvanecimiento = 420;
    std::array<QFrame*, cantidadDeIdentidades> tarjetas{};
    std::array<QLabel*, cantidadDeIdentidades> tarjetasDeRetratosDeSospechosos{};
    std::array<QLabel*, cantidadDeIdentidades> nombres{};
    std::array<QLabel*, cantidadDeIdentidades> estados{};
    std::array<QLabel*, cantidadDeIdentidades> fragmentosDeLaCartaSecreta{};
    std::array<QGraphicsOpacityEffect*, cantidadDeIdentidades> efectos{};
    std::array<QPropertyAnimation*, cantidadDeIdentidades> animaciones{};
    std::array<bool, cantidadDeIdentidades> identidadesDescubiertas{};
    QPixmap fondoOriginal;
    QPixmap fondoAjustado;
    QPixmap retratoOculto;
    QLabel* etiquetaDeProgreso;
    QProgressBar* barraDeProgreso;
    QLabel* tituloDeLaCarta;
    QPlainTextEdit* etiquetaDelEstadoDelAsedio;
    void actualizarProgreso();
};
#endif
