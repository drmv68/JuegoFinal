#ifndef SELECTOR_DE_NIVEL_Y_DIFICULTAD_H
#define SELECTOR_DE_NIVEL_Y_DIFICULTAD_H
#include <QWidget>
#include <QString>
#include <array>

class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;

class SelectorDeNivelYDificultad final : public QWidget {
    Q_OBJECT
public:
    explicit SelectorDeNivelYDificultad(QWidget* padre = nullptr);
    void actualizarEstadoDeDesbloqueoDelNivelDos(bool nivelUnoYaSuperado);
    void establecerDescripcionDeDificultad(int indice, const QString& descripcion);
    void habilitarInicioDePartida(bool habilitado);
signals:
    void alSolicitarInicioDePartida(int numeroDeNivel, int indiceDeDificultad, unsigned int semillaManual);
    void alSolicitarVolver();
    void alSolicitarDemostracion();
private:
    static constexpr int cantidadDeDificultades = 4;
    static constexpr int nivelUno = 1;
    static constexpr int nivelDos = 2;
    static constexpr int longitudMaximaDeSemilla = 10;
    QButtonGroup* grupoDeNiveles;
    QButtonGroup* grupoDeDificultades;
    QLabel* descripcionDeLasReglasDeLaDificultad;
    QLineEdit* campoDeSemillaManual;
    QPushButton* botonConfirmar;
    std::array<QString, cantidadDeDificultades> descripciones;
    void actualizarDescripcionSegunDificultad(int indice);
    void alConfirmarInicioDePartida();
};
#endif
