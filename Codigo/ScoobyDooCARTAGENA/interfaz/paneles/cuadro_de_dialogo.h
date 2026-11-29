#ifndef CUADRO_DE_DIALOGO_H
#define CUADRO_DE_DIALOGO_H
#include <QDialog>
#include <QTimer>
#include <QStringList>
#include <array>
class QLabel;
class QKeyEvent;
class QPushButton;

class CuadroDeDialogo final : public QDialog {
    Q_OBJECT
public:
    explicit CuadroDeDialogo(QWidget* padre = nullptr);
    void mostrarConversacionSimple(const QString& nombre, const QString& claveDeRetrato,
                                    const QString& mensaje);
    bool mostrarAcertijoConTresOpciones(int codigoDeMision, const QString& nombre,
                                        const QString& pregunta, const QStringList& opciones,
                                        bool puedeGastarGema);
    void done(int resultado) override;
    void descartarOpcion(int indice);
protected:
    void keyPressEvent(QKeyEvent* evento) override;
signals:
    void alResponderAcertijo(int codigoDeMision, int indiceDeRespuesta);
    void alSolicitarGastarGema(int codigoDeMision);
private:
    static constexpr int cantidadDeOpciones = 3;
    static constexpr int intervaloEntreLetras = 25;
    QLabel* retrato;
    QLabel* interlocutor;
    QLabel* texto;
    QPushButton* continuar;
    QPushButton* gastarGema;
    std::array<QPushButton*, cantidadDeOpciones> botonesDeRespuesta;
    QTimer temporizadorDeTexto;
    QString mensajeCompleto;
    qsizetype letrasVisibles = 0;
    int misionActual = 0;
    bool esAcertijo = false;
    bool gemaDisponible = false;
    int opcionDescartada = -1;
    void iniciarTexto(const QString& mensaje);
    void completarTexto();
    void actualizarControles();
};
#endif
