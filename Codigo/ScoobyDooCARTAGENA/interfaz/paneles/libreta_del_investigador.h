#ifndef LIBRETA_DEL_INVESTIGADOR_H
#define LIBRETA_DEL_INVESTIGADOR_H
#include <QDialog>
#include <QHash>
#include <QString>
#include <QVector>
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QStackedWidget;

struct FichaVisualDeSospechoso {
    int identificador = 0;
    QString nombre;
    QString oficio;
    QString rasgos;
    bool descartado = false;
    bool resuelto = false;
};

class LibretaDelInvestigador final : public QDialog {
    Q_OBJECT
public:
    explicit LibretaDelInvestigador(QWidget* padre = nullptr);
    void agregarAnotacionDePista(const QString& texto, bool esRumorSinConfirmar);
    void establecerSospechosos(const QVector<FichaVisualDeSospechoso>& fichas);
    void marcarSospechosoComoDescartado(int identificador);
    void marcarSospechosoComoResuelto(int identificador);
    void limpiarLibreta();
signals:
    void alSolicitarAcusacion(int identificador);
private:
    QStackedWidget* paginas;
    QListWidget* pistas;
    QListWidget* sospechosos;
    QPushButton* acusar;
    QHash<int, FichaVisualDeSospechoso> fichasPorIdentificador;
    void actualizarFicha(int identificador);
    void actualizarDisponibilidadDeAcusacion();
    void confirmarAcusacion();
};
#endif
