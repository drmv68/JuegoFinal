#ifndef MENU_PRINCIPAL_H
#define MENU_PRINCIPAL_H
#include <QWidget>
#include <QString>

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
    void alSolicitarSalida();
private:
    static constexpr int longitudMaximaDelNombre = 40;
    QLineEdit* campoNombreDelUsuario;
    QLabel* etiquetaRangoDelDetective;
};
#endif
