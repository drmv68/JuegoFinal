#ifndef RELOJ_DIA_NOCHE_H
#define RELOJ_DIA_NOCHE_H

#include <cstdint>

enum class MomentoDelDia : uint8_t { Dia, Noche };

class RelojDiaNoche final {
public:
    static constexpr double segundosDeTransicion = 5.0;
    void reiniciar(double totalSegundos, double segundosDeDia, double segundosDeNoche);
    bool avanzarTiempo(double segundosTranscurridos);
    void aplicarBonoDeTiempo(double segundosExtra);
    void aplicarDescuentoDeTiempo(double segundosMenos);
    bool esDeNoche() const { return momentoActual == MomentoDelDia::Noche; }
    double obtenerFactorDeOscuridad() const { return factorDeOscuridad; }
    double obtenerSegundosRestantes() const { return segundosRestantesTotales; }
    bool seAcaboElTiempo() const { return segundosRestantesTotales <= 0.0; }

private:
    double segundosIniciales = 0.0;
    double segundosRestantesTotales = 0.0;
    double duracionDelCicloDeDia = 0.0;
    double duracionDelCicloDeNoche = 0.0;
    double tiempoEnElCicloActual = 0.0;
    MomentoDelDia momentoActual = MomentoDelDia::Dia;
    double factorDeOscuridad = 0.0;
    void actualizarFase();
};

#endif
