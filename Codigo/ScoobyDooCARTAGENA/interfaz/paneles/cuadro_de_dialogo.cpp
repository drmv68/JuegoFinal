#include "cuadro_de_dialogo.h"
#include <QLabel>
#include <QKeyEvent>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
constexpr int anchoDeDialogo = 520;
constexpr int altoDeDialogo = 280;
constexpr int ladoDeRetrato = 96;
}

CuadroDeDialogo::CuadroDeDialogo(QWidget* padre)
    : QDialog(padre), retrato(new QLabel(this)), interlocutor(new QLabel(this)),
      texto(new QLabel(this)), continuar(new QPushButton(QStringLiteral("Continuar"), this)),
      gastarGema(new QPushButton(QStringLiteral("Gastar una gema"), this))
{
    setWindowTitle(QStringLiteral("Conversación"));
    resize(anchoDeDialogo, altoDeDialogo);
    setModal(true);
    auto* distribucion = new QVBoxLayout(this);
    texto->setWordWrap(true);
    texto->setTextFormat(Qt::PlainText);
    interlocutor->setTextFormat(Qt::PlainText);
    retrato->setFixedSize(ladoDeRetrato, ladoDeRetrato);
    distribucion->addWidget(retrato);
    distribucion->addWidget(interlocutor);
    distribucion->addWidget(texto, 1);
    for (int indice = 0; indice < cantidadDeOpciones; ++indice) {
        auto* boton = new QPushButton(this);
        botonesDeRespuesta[indice] = boton;
        distribucion->addWidget(boton);
        connect(boton, &QPushButton::clicked, this, [this, indice] {
            if (!esAcertijo || temporizadorDeTexto.isActive() || indice==opcionDescartada) return;
            const int codigo = misionActual;
            accept();
            emit alResponderAcertijo(codigo, indice);
        });
    }
    distribucion->addWidget(gastarGema);
    distribucion->addWidget(continuar);
    temporizadorDeTexto.setInterval(intervaloEntreLetras);
    connect(&temporizadorDeTexto, &QTimer::timeout, this, [this] {
        ++letrasVisibles;
        texto->setText(mensajeCompleto.left(letrasVisibles));
        if (letrasVisibles >= mensajeCompleto.size()) completarTexto();
    });
    connect(continuar, &QPushButton::clicked, this, [this] {
        if (temporizadorDeTexto.isActive()) completarTexto();
        else if (!esAcertijo) accept();
    });
    connect(gastarGema, &QPushButton::clicked, this, [this] {
        if (!esAcertijo || !gemaDisponible || temporizadorDeTexto.isActive()) return;
        gemaDisponible = false;
        actualizarControles();
        emit alSolicitarGastarGema(misionActual);
    });
    actualizarControles();
}

void CuadroDeDialogo::mostrarConversacionSimple(const QString& nombre, const QString& claveDeRetrato,
                                               const QString& mensaje)
{
    esAcertijo = false;
    gemaDisponible = false;
    interlocutor->setText(nombre);
    QPixmap imagen(claveDeRetrato);
    retrato->setVisible(!imagen.isNull());
    retrato->setPixmap(imagen.isNull() ? QPixmap()
                      : imagen.scaled(retrato->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    iniciarTexto(mensaje);
    open();
}

bool CuadroDeDialogo::mostrarAcertijoConTresOpciones(int codigoDeMision, const QString& nombre,
                                                     const QString& pregunta, const QStringList& opciones,
                                                     bool puedeGastarGema)
{
    if (opciones.size() != cantidadDeOpciones) return false;
    esAcertijo = true;
    opcionDescartada = -1;
    misionActual = codigoDeMision;
    gemaDisponible = puedeGastarGema;
    retrato->hide();
    interlocutor->setText(nombre);
    for (int indice = 0; indice < cantidadDeOpciones; ++indice)
        botonesDeRespuesta[indice]->setText(opciones.at(indice));
    iniciarTexto(pregunta);
    open();
    return true;
}

void CuadroDeDialogo::iniciarTexto(const QString& mensaje)
{
    temporizadorDeTexto.stop();
    mensajeCompleto = mensaje;
    letrasVisibles = 0;
    texto->clear();
    if (!mensajeCompleto.isEmpty()) temporizadorDeTexto.start();
    actualizarControles();
}

void CuadroDeDialogo::completarTexto()
{
    temporizadorDeTexto.stop();
    letrasVisibles = mensajeCompleto.size();
    texto->setText(mensajeCompleto);
    actualizarControles();
}

void CuadroDeDialogo::actualizarControles()
{
    const bool escribiendo = temporizadorDeTexto.isActive();
    continuar->setVisible(!esAcertijo || escribiendo);
    continuar->setText(escribiendo ? QStringLiteral("Mostrar todo") : QStringLiteral("Continuar"));
    gastarGema->setVisible(esAcertijo);
    gastarGema->setEnabled(gemaDisponible && !escribiendo);
    for (int indice=0;indice<cantidadDeOpciones;++indice) {
        auto* boton=botonesDeRespuesta[indice];
        boton->setVisible(esAcertijo);
        boton->setEnabled(esAcertijo && !escribiendo && indice!=opcionDescartada);
    }
}

void CuadroDeDialogo::done(int resultado)
{
    if (esAcertijo && resultado!=QDialog::Accepted) return;
    temporizadorDeTexto.stop();
    QDialog::done(resultado);
}

void CuadroDeDialogo::descartarOpcion(int indice)
{
    if (!esAcertijo || indice<0 || indice>=cantidadDeOpciones) return;
    opcionDescartada=indice;
    gemaDisponible=false;
    botonesDeRespuesta[indice]->setText(QStringLiteral("Opción descartada"));
    actualizarControles();
}

void CuadroDeDialogo::keyPressEvent(QKeyEvent* evento)
{
    if (evento->key()==Qt::Key_E && !evento->isAutoRepeat()) {
        if (temporizadorDeTexto.isActive()) completarTexto();
        else if (!esAcertijo) accept();
        evento->accept();
        return;
    }
    QDialog::keyPressEvent(evento);
}
