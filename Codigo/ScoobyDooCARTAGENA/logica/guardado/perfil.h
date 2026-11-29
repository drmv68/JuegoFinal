#ifndef PERFIL_H
#define PERFIL_H

#include <QString>
#include <array>
#include <vector>
#include "juego/dificultad.h"

struct PerfilDeUsuario {
    static constexpr std::size_t cantidadDeIdentidades = 5;
    static constexpr std::size_t cantidadMaximaDeMisionesRecientes = 9;
    QString nombreDelDetective;
    bool nivelUnoTutorialSuperado = false;
    NivelDeDificultad ultimaDificultadSeleccionada = NivelDeDificultad::Medio;
    int mejorTiempoEnSegundos = 0;
    int casosResueltosTotales = 0;
    std::array<bool, cantidadDeIdentidades> villanosDesenmascarados{};
    std::vector<int> ultimasMisionesJugadas;
    double volumenGuardado = 0.8;
};

#endif
