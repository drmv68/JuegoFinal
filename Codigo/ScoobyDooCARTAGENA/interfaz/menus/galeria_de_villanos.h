#ifndef GALERIA_DE_VILLANOS_H
#define GALERIA_DE_VILLANOS_H
#include <QWidget>
#include <QString>
#include <array>
class QLabel;
class QPixmap;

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
private:
    static constexpr int ladoDelRetrato = 84;
    std::array<QLabel*, cantidadDeIdentidades> tarjetasDeRetratosDeSospechosos;
    std::array<QLabel*, cantidadDeIdentidades> fragmentosDeLaCartaSecreta;
    QLabel* etiquetaDelEstadoDelAsedio;
};
#endif
