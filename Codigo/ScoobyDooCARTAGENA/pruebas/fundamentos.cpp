#include "juego/dificultad.h"
#include "juego/recursos_de_la_partida.h"
#include "juego/reloj_dia_noche.h"
#include "guardado/gestor_de_guardado.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QFile>
#include <cmath>
#include <stdexcept>
#include <iostream>

void comprobar(bool condicion, const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

int main(int argc, char** argv)
{
    QCoreApplication aplicacion(argc, argv);
    try {
        auto facil = Dificultad::obtenerParametros(NivelDeDificultad::Facil);
        auto medio = Dificultad::obtenerParametros(NivelDeDificultad::Medio);
        auto dificil = Dificultad::obtenerParametros(NivelDeDificultad::Dificil);
        auto leyenda = Dificultad::obtenerParametros(NivelDeDificultad::Leyenda);
        comprobar(facil.cantidadDeSecuaces == 3 && medio.cantidadDeSecuaces == 5
            && dificil.cantidadDeSecuaces == 7 && leyenda.cantidadDeSecuaces == 9, "Cantidad de secuaces");
        comprobar(leyenda.frecuenciaDelPenduloEnHertz > facil.frecuenciaDelPenduloEnHertz, "Dificultad fisica");
        Dificultad::aplicarAsistenciaPorDerrotas(medio, 2);
        comprobar(std::abs(medio.rangoDeVisionDeSecuacesEnCasillas - 4.5) < 0.00001, "Asistencia por derrotas");
        bool rechazo = false;
        try { Dificultad::obtenerParametros(static_cast<NivelDeDificultad>(255)); } catch (const std::invalid_argument&) { rechazo = true; }
        comprobar(rechazo, "Dificultad invalida");

        RecursosDeLaPartida recursos;
        recursos.reiniciar(medio, true);
        recursos.actualizarConsumoDeProvisiones(100.0, true);
        comprobar(recursos.obtenerProvisionesActuales() == 100.0, "Tutorial sin drenaje");
        recursos.reiniciar(medio, false);
        recursos.actualizarConsumoDeProvisiones(10.0, true);
        comprobar(std::abs(recursos.obtenerProvisionesActuales() - (100.0 - 10.0 * medio.provisionesPerdidasPorSegundo * medio.multiplicadorDeRoboNocturno)) < 0.00001, "Drenaje nocturno");
        recursos.sumarProvisiones(500.0);
        comprobar(recursos.obtenerProvisionesActuales() == 100.0, "Limite superior");
        recursos.sumarProvisiones(-90.0);
        comprobar(recursos.estaEnReservaCritica(), "Reserva critica");
        recursos.actualizarConsumoDeProvisiones(10000.0, true);
        comprobar(recursos.estanProvisionesAgotadas(), "Limite inferior");
        recursos.agregarGemas(2);
        comprobar(!recursos.consumirGemas(3) && recursos.consumirGemas(1) && recursos.obtenerGemasDisponibles() == 1, "Consumo de gemas");
        recursos.descontarOportunidadDeAcusacion();
        recursos.descontarOportunidadDeAcusacion();
        recursos.descontarOportunidadDeAcusacion();
        comprobar(recursos.obtenerOportunidadesDeAcusacionRestantes() == 0, "Limite de acusaciones");

        RelojDiaNoche reloj;
        reloj.reiniciar(900.0, 270.0, 135.0);
        comprobar(!reloj.avanzarTiempo(267.5) && std::abs(reloj.obtenerFactorDeOscuridad() - 0.5) < 0.00001, "Fundido de dia");
        comprobar(reloj.avanzarTiempo(2.5) && reloj.esDeNoche(), "Cambio a noche");
        reloj.aplicarBonoDeTiempo(10.0);
        comprobar(!reloj.esDeNoche(), "Bono modifica fase");
        reloj.aplicarDescuentoDeTiempo(145.0);
        comprobar(!reloj.esDeNoche() && reloj.obtenerFactorDeOscuridad() == 0.0, "Nuevo dia");
        reloj.reiniciar(100.0, 100.0, 0.0);
        reloj.avanzarTiempo(100.0);
        comprobar(!reloj.esDeNoche() && reloj.seAcaboElTiempo(), "Tutorial y agotamiento");

        QTemporaryDir directorio;
        comprobar(directorio.isValid(), "Directorio temporal");
        GestorDeGuardado gestor;
        gestor.inicializarRutasEnDirectorio(directorio.path());
        PerfilDeUsuario perfil;
        gestor.cargarPerfilDesdeDisco(perfil);
        comprobar(perfil.casosResueltosTotales == 0, "Perfil nuevo");
        perfil.nombreDelDetective = QStringLiteral("Richi");
        perfil.villanosDesenmascarados[4] = true;
        perfil.ultimasMisionesJugadas = {1, 2, 33};
        gestor.guardarPerfilEnDisco(perfil);
        perfil.casosResueltosTotales = 1;
        gestor.guardarPerfilEnDisco(perfil);
        PerfilDeUsuario leido;
        gestor.cargarPerfilDesdeDisco(leido);
        comprobar(leido.casosResueltosTotales == 1 && leido.villanosDesenmascarados[4] && leido.ultimasMisionesJugadas.size() == 3, "Persistencia");
        QFile archivo(directorio.filePath(QStringLiteral("perfiles.txt")));
        comprobar(archivo.open(QIODevice::WriteOnly | QIODevice::Truncate), "Apertura prueba corrupcion");
        archivo.write("CORRUPTO");
        archivo.close();
        gestor.cargarPerfilDesdeDisco(leido);
        comprobar(leido.casosResueltosTotales == 0 && leido.nombreDelDetective == QStringLiteral("Richi"), "Recuperacion respaldo");
        std::cout << "Fundamentos: pruebas superadas.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
