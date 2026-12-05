#pragma once
#include <algorithm>
#include "instancia.hpp"

enum class VersaoProblema {
    A_CLASSICA,
    B_PRIORIDADE
};

struct Solucao {
    vector<vector<int>> rotas; // cada rota: sequencia de mesas (sem a cozinha 0)
};

inline int cargaRota(const Instancia& I, const vector<int>& rota) {
    int carga = 0;
    for (int mesa : rota) {
        carga += I.demanda[mesa];
    }
    return carga;
}

// Numero de rotas nao vazias (= garcons efetivamente utilizados)
inline int contarRotasUsadas(const Solucao& s) {
    int c = 0;
    for (const vector<int>& rota : s.rotas) {
        if (!rota.empty()) {
            c++;
        }
    }
    return c;
}

inline double custoRotaA(const Instancia& I, const vector<int>& rota) {
    if (rota.empty()) {
        return 0.0;
    }

    double custo = I.dist[0][rota.front()];
    for (size_t i = 0; i + 1 < rota.size(); i++) {
        custo += I.dist[rota[i]][rota[i + 1]];
    }
    custo += I.dist[rota.back()][0];
    return custo;
}

inline double custoA(const Instancia& I, const Solucao& s) {
    double total = 0.0;
    for (const vector<int>& rota : s.rotas) {
        total += custoRotaA(I, rota);
    }
    return total;
}

// r_h: posicao na fila de antiguidade (1 = mais antigo, N = mais recente).
// Por padrao, usa o proprio indice da mesa (1..N).
inline vector<double> calcularPesosPrioridade(const Instancia& I, double alpha, const vector<int>& ordemAntiguidade = {}) {
    int N = I.numMesas;
    vector<double> pesos(N + 1, 1.0);
    if (N <= 1 || alpha == 0.0) {
        return pesos;
    }

    for (int h = 1; h <= N; h++) {
        int r_h = ordemAntiguidade.empty() ? h : ordemAntiguidade[h];
        pesos[h] = 1.0 + alpha * (static_cast<double>(N - r_h) / static_cast<double>(N - 1));
    }
    return pesos;
}

// Calcula o custo da Versao B (soma de w_h * T_h) em uma rota.
// Se 'instantesSaida' for informado, preenche T_h de cada mesa atendida.
inline double custoRotaB(const Instancia& I, const vector<int>& rota, const vector<double>& pesos, vector<double>* instantesSaida = nullptr) {
    if (rota.empty()) {
        return 0.0;
    }

    double custo = 0.0;
    double tempoAtual = 0.0;
    int anterior = 0;

    for (int mesa : rota) {
        tempoAtual += I.dist[anterior][mesa];
        if (instantesSaida != nullptr && mesa >= 0 && mesa < static_cast<int>(instantesSaida->size())) {
            (*instantesSaida)[mesa] = tempoAtual;
        }
        custo += pesos[mesa] * tempoAtual;
        anterior = mesa;
    }

    return custo;
}

inline double custoB(const Instancia& I, const Solucao& s, const vector<double>& pesos, vector<double>* instantesSaida = nullptr) {
    double total = 0.0;
    for (const vector<int>& rota : s.rotas) {
        total += custoRotaB(I, rota, pesos, instantesSaida);
    }
    return total;
}

// Penalidade para solucoes com mais de K rotas (mais garcons do que a frota disponivel).
// Enquanto houver rotas em excesso, o custo cresce com o excesso (PENALIDADE_ROTA) e com a carga da rota
// mais leve (PENALIDADE_CARGA), o que guia a busca a esvaziar a rota mais leve ate caber em K rotas.
// Quando a solucao respeita K, a penalidade e zero e o custo e o da versao A ou B.
constexpr double PENALIDADE_ROTA = 1e6;
constexpr double PENALIDADE_CARGA = 1e3;

inline double penalidadeRotas(const Instancia& I, const Solucao& s) {
    if (I.numGarcons <= 0) {
        return 0.0;
    }
    int usadas = 0;
    int menorCarga = 1 << 30;
    for (const vector<int>& rota : s.rotas) {
        if (!rota.empty()) {
            usadas++;
            menorCarga = min(menorCarga, cargaRota(I, rota));
        }
    }
    if (usadas <= I.numGarcons) {
        return 0.0;
    }
    return PENALIDADE_ROTA * (usadas - I.numGarcons) + PENALIDADE_CARGA * menorCarga;
}

inline double avaliarCusto(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos) {
    double base = (versao == VersaoProblema::A_CLASSICA) ? custoA(I, s) : custoB(I, s, pesos);
    return base + penalidadeRotas(I, s);
}

// Conta quantas mesas tiveram tempo de entrega T_h estritamente maior que o limite L
inline int contarMesasAtrasadas(const Instancia& I, const Solucao& s, double limiteL) {
    int atrasadas = 0;
    for (const vector<int>& rota : s.rotas) {
        double tempoAtual = 0.0;
        int anterior = 0;
        for (int mesa : rota) {
            tempoAtual += I.dist[anterior][mesa];
            if (tempoAtual > limiteL) {
                atrasadas++;
            }
            anterior = mesa;
        }
    }
    return atrasadas;
}

inline string verificarViabilidade(const Instancia& I, const Solucao& s) {
    vector<int> vezes(I.numMesas + 1, 0);

    for (const vector<int>& rota : s.rotas) {
        if (cargaRota(I, rota) > I.capacidade) {
            return "uma rota excede a capacidade";
        }

        for (int mesa : rota) {
            if (mesa < 1 || mesa > I.numMesas) {
                return "indice de mesa invalido";
            }
            vezes[mesa]++;
        }
    }

    for (int mesa = 1; mesa <= I.numMesas; mesa++) {
        if (vezes[mesa] == 0) {
            return "mesa " + to_string(mesa) + " nao atendida";
        }

        if (vezes[mesa] > 1) {
            return "mesa " + to_string(mesa) + " atendida mais de uma vez";
        }
    }
    return "";
}

// Na Versao B, o numero de garcons K e fixo; se houver menos de K rotas,
// divide a rota mais longa (quando possivel) para usar todos os K garcons.
inline Solucao vizinhoMaisProximo(const Instancia& I, bool fixarNumGarcons = false) {
    vector<bool> atendida(I.numMesas + 1, false);
    Solucao s;
    int restantes = I.numMesas;

    while (restantes > 0) {
        vector<int> rota;
        int carga = 0;
        int atual = 0;

        while (true) {
            int melhor = -1;
            double menorDist = 1e18;

            for (int mesa = 1; mesa <= I.numMesas; mesa++) {
                if (!atendida[mesa] && carga + I.demanda[mesa] <= I.capacidade && I.dist[atual][mesa] < menorDist) {
                    menorDist = I.dist[atual][mesa];
                    melhor = mesa;
                }
            }

            if (melhor == -1) {
                break;
            }

            rota.push_back(melhor);
            atendida[melhor] = true;
            carga += I.demanda[melhor];
            atual = melhor;
            restantes--;
        }

        if (rota.empty()) {
            throw runtime_error("Mesa com demanda maior que a capacidade");
        }
        s.rotas.push_back(rota);
    }

    if (fixarNumGarcons && I.numGarcons > 0) {
        while (static_cast<int>(s.rotas.size()) < I.numGarcons) {
            int idxMaior = -1;
            size_t maiorTam = 1;
            for (size_t r = 0; r < s.rotas.size(); r++) {
                if (s.rotas[r].size() > maiorTam) {
                    maiorTam = s.rotas[r].size();
                    idxMaior = static_cast<int>(r);
                }
            }
            if (idxMaior == -1) {
                break; // nao ha como dividir mais rotas sem criar rota vazia
            }
            int mesaMovida = s.rotas[idxMaior].back();
            s.rotas[idxMaior].pop_back();
            s.rotas.push_back({mesaMovida});
        }
    }

    return s;
}

inline void mostrarSolucao(const Instancia& I, const Solucao& s, VersaoProblema versao = VersaoProblema::A_CLASSICA, double alpha = 1.0) {
    for (size_t r = 0; r < s.rotas.size(); r++) {
        cout << " Rota " << r + 1 << " (carga " << cargaRota(I, s.rotas[r]) << "): 0";
        for (int mesa : s.rotas[r]) {
            cout << " -> " << mesa;
        }
        cout << " -> 0" << endl;
    }
    if (versao == VersaoProblema::A_CLASSICA) {
        cout << " Custo A = " << custoA(I, s) << endl;
    } else {
        auto pesos = calcularPesosPrioridade(I, alpha);
        cout << " Custo B (alpha=" << alpha << ") = " << custoB(I, s, pesos) << endl;
    }
}