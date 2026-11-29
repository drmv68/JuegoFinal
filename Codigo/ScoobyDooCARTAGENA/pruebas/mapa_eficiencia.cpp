#include "mapa/mapa.h"
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {
constexpr int lado=12;
constexpr int iteraciones=66000;
constexpr std::array<CoordenadaCasilla,4> vecinos{{{1,0},{-1,0},{0,1},{0,-1}}};

void comprobar(bool condicion,const char* mensaje)
{
    if (!condicion) throw std::runtime_error(mensaje);
}

int distanciaMinima(const Mapa& mapa,CoordenadaCasilla origen,CoordenadaCasilla destino)
{
    std::array<int,lado*lado> distancias;
    distancias.fill(-1);
    std::array<CoordenadaCasilla,lado*lado> cola{};
    int inicio=0,fin=0;
    cola[fin++]=origen;
    distancias[origen.fila*lado+origen.columna]=0;
    while (inicio<fin) {
        const auto actual=cola[inicio++];
        const int distancia=distancias[actual.fila*lado+actual.columna];
        if (actual==destino) return distancia;
        for (auto desplazamiento : vecinos) {
            const CoordenadaCasilla siguiente{actual.columna+desplazamiento.columna,actual.fila+desplazamiento.fila};
            if (!mapa.esCasillaValida(siguiente.columna,siguiente.fila)
                || !mapa.esPosicionTransitable(siguiente.columna+0.5,siguiente.fila+0.5,false)) continue;
            const int indice=siguiente.fila*lado+siguiente.columna;
            if (distancias[indice]>=0) continue;
            distancias[indice]=distancia+1;
            cola[fin++]=siguiente;
        }
    }
    return -1;
}
}

int main()
{
    try {
        Mapa mapa;
        mapa.inicializarDimensiones(lado,lado);
        for (int fila=0;fila<lado;++fila)
            for (int columna=0;columna<lado;++columna)
                mapa.modificarCasilla(columna,fila).esTransitable=(columna!=5 || fila==9);
        const auto capacidad=mapa.obtenerCapacidadDeColaDeBusqueda();
        comprobar(capacidad>=Mapa::capacidadMaximaColaAEstrella,"Reserva inicial");
        int rutas=0;
        for (int fila=0;fila<lado;++fila)
            for (int columna=0;columna<lado;++columna) {
                const CoordenadaCasilla origen{columna,fila},destino{10,2};
                if (!mapa.esPosicionTransitable(columna+0.5,fila+0.5,false) || origen==destino) continue;
                const auto paso=mapa.calcularSiguientePasoHacia(origen,destino,false);
                comprobar(std::abs(paso.columna-origen.columna)+std::abs(paso.fila-origen.fila)==1,"Paso ortogonal");
                comprobar(distanciaMinima(mapa,paso,destino)==distanciaMinima(mapa,origen,destino)-1,"Ruta optima frente a BFS");
                comprobar(mapa.obtenerUltimosNodosExplorados()<=Mapa::limiteMaximoNodosExploradosAEstrella,"Limite de nodos");
                ++rutas;
            }
        mapa.cambiarBloqueoDeCasilla(5,9,true);
        comprobar(distanciaMinima(mapa,{2,2},{10,2})==-1,"Bloqueo desconecta mapa de prueba");
        mapa.cambiarBloqueoDeCasilla(5,9,false);
        const auto esperado=mapa.calcularSiguientePasoHacia({2,2},{10,2},false);
        const auto inicio=std::chrono::steady_clock::now();
        for (int indice=0;indice<iteraciones;++indice) {
            comprobar(mapa.calcularSiguientePasoHacia({2,2},{10,2},false)==esperado,"Ruta reproducible despues de desbordamiento de identificador");
            comprobar(mapa.obtenerCapacidadDeColaDeBusqueda()==capacidad,"No crece la cola");
        }
        const auto duracion=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-inicio).count();
        std::cout<<"Mapa: "<<rutas<<" rutas optimas frente a BFS; "<<iteraciones
            <<" busquedas repetidas en "<<duracion<<" ms; capacidad fija "<<capacidad<<".\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
