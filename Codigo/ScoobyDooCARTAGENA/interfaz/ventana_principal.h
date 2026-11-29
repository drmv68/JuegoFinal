#ifndef VENTANA_PRINCIPAL_H
#define VENTANA_PRINCIPAL_H

#include <QMainWindow>
#include <QSet>

class QCloseEvent;
class QEvent;
class QKeyEvent;
class QStackedWidget;

class VentanaPrincipal final : public QMainWindow {
    Q_OBJECT

public:
    explicit VentanaPrincipal(QWidget* padre = nullptr);
    int agregarPantalla(QWidget* pantalla);
    void cambiarPantallaActiva(int indice);
    void habilitarEntradaDePartida(bool habilitada);

signals:
    void alPresionarTecla(int codigoDeTeclaQt);
    void alLiberarTecla(int codigoDeTeclaQt);
    void alSolicitarPausaOReanudacion();
    void alSolicitarLibreta();
    void alSolicitarGuardarPerfil();

protected:
    bool event(QEvent* evento) override;
    void keyPressEvent(QKeyEvent* evento) override;
    void keyReleaseEvent(QKeyEvent* evento) override;
    void closeEvent(QCloseEvent* evento) override;

private:
    QStackedWidget* pantallas;
    QSet<int> teclasPresionadas;
    bool entradaDePartidaHabilitada = false;

    void liberarTeclasPresionadas();
};

#endif
