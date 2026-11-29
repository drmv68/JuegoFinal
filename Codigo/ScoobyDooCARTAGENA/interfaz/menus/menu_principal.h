#ifndef MENU_PRINCIPAL_H
#define MENU_PRINCIPAL_H
#include <QWidget>
#include <QString>
#include <QPixmap>

class QLineEdit;
class QLabel;
class QPushButton;

class MenuPrincipal final : public QWidget {
    Q_OBJECT
public:
    explicit MenuPrincipal(QWidget* padre = nullptr);
    void cargarDatosDelPerfil(const QString& nombre, const QString& rango);
signals:
    void alSolicitarCambioDeNombre(const QString& nombre);
    void alPulsarBotonJugar();
    void alSolicitarGaleria();
    void alSolicitarAyuda();
    void alSolicitarSalida();
protected:
    void paintEvent(QPaintEvent* evento) override;
    void resizeEvent(QResizeEvent* evento) override;
private:
    QPixmap fondoOriginal;
    QPixmap fondoAjustado;
    static constexpr int anchoDeControles = 360;
    static constexpr int opacidadDelVelo = 145;
    static constexpr int longitudMaximaDelNombre = 40;
    QLineEdit* campoNombreDelUsuario;
    QLabel* etiquetaRangoDelDetective;
};
#endif
