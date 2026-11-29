#include "dificultad.h"
#include <array>
#include <stdexcept>

namespace {
constexpr std::array<ParametrosDeDificultad, 4> parametrosPorNivel{{
    {0.30, 0.40, 3.0, 0.7, 14.0, 3, 4.0, 2.0, 4, 15.0, 0.50, 1080.0, 0.10, 1.4, 270.0, 135.0, 3, true},
    {0.40, 0.50, 3.0, 0.9, 11.0, 5, 5.0, 3.0, 3, 12.0, 0.40, 900.0, 0.12, 1.6, 270.0, 135.0, 2, false},
    {0.50, 0.60, 3.0, 1.1, 8.0, 7, 6.0, 3.5, 3, 10.0, 0.30, 780.0, 0.15, 1.8, 240.0, 150.0, 2, false},
    {0.60, 0.70, 3.0, 1.3, 6.0, 9, 7.0, 4.0, 2, 8.0, 0.25, 600.0, 0.18, 2.0, 210.0, 180.0, 2, false}
}};
}

ParametrosDeDificultad Dificultad::obtenerParametros(NivelDeDificultad nivel)
{
    const auto indice = static_cast<std::size_t>(nivel);
    if (indice >= parametrosPorNivel.size())
        throw std::invalid_argument("Nivel de dificultad desconocido.");
    return parametrosPorNivel[indice];
}

void Dificultad::aplicarAsistenciaPorDerrotas(ParametrosDeDificultad& parametros, int derrotasSeguidas)
{
    if (derrotasSeguidas >= derrotasParaAsistencia)
        parametros.rangoDeVisionDeSecuacesEnCasillas *= factorDeVisionConAsistencia;
}
