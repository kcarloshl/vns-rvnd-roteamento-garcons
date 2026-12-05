#pragma once
#include <random>
#include <chrono>

using namespace std;

inline mt19937& gerador() {
    static mt19937 g;
    return g;
}

inline void definirSemente(unsigned int semente) {
    gerador().seed(semente);
}

inline int sortearInteiro(int minimo, int maximo) {
    uniform_int_distribution<int> distribuicao(minimo, maximo);
    return distribuicao(gerador());
}

struct Cronometro {
    chrono::steady_clock::time_point inicio = chrono::steady_clock::now();

    void reiniciar() {
        inicio = chrono::steady_clock::now();
    }

    double segundos() const {
        return chrono::duration<double>(chrono::steady_clock::now() - inicio).count();
    }
};