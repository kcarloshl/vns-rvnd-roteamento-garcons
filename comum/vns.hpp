#pragma once
#include <vector>
#include "vizinhancas.hpp"
#include "utilidades.hpp"

inline Solucao shaking(const Instancia& I, const Solucao& s, int k, bool manterNumGarcons = false) {
    Solucao atual = s;
    limparRotasVazias(atual, manterNumGarcons, I.numGarcons);

    for (int passo = 0; passo < k; passo++) {
        // Filtra rotas nao vazias para sorteio
        vector<int> rotasNaoVazias;
        for (int r = 0; r < static_cast<int>(atual.rotas.size()); r++) {
            if (!atual.rotas[r].empty()) {
                rotasNaoVazias.push_back(r);
            }
        }

        if (rotasNaoVazias.empty()) {
            break;
        }

        // Caso de rota unica nao vazia: troca intrarrota aleatoria
        if (rotasNaoVazias.size() == 1) {
            int r = rotasNaoVazias[0];
            if (atual.rotas[r].size() >= 2) {
                int idx1 = sortearInteiro(0, static_cast<int>(atual.rotas[r].size()) - 1);
                int idx2 = sortearInteiro(0, static_cast<int>(atual.rotas[r].size()) - 1);
                if (idx1 != idx2) {
                    swap(atual.rotas[r][idx1], atual.rotas[r][idx2]);
                }
            }
            continue;
        }

        // Tenta ate 20 sorteios para encontrar um movimento inter-rota viavel
        for (int tentativa = 0; tentativa < 20; tentativa++) {
            int p1 = sortearInteiro(0, static_cast<int>(rotasNaoVazias.size()) - 1);
            int p2 = sortearInteiro(0, static_cast<int>(rotasNaoVazias.size()) - 1);
            if (p1 == p2) {
                continue;
            }
            int r1 = rotasNaoVazias[p1];
            int r2 = rotasNaoVazias[p2];

            int tipoMov = sortearInteiro(0, 1); // 0 = Realocacao aleatoria, 1 = Troca(1,1) aleatoria
            if (tipoMov == 0) {
                int posMesa = sortearInteiro(0, static_cast<int>(atual.rotas[r1].size()) - 1);
                int mesa = atual.rotas[r1][posMesa];
                if (cargaRota(I, atual.rotas[r2]) + I.demanda[mesa] <= I.capacidade) {
                    int posIns = sortearInteiro(0, static_cast<int>(atual.rotas[r2].size()));
                    atual.rotas[r1].erase(atual.rotas[r1].begin() + posMesa);
                    atual.rotas[r2].insert(atual.rotas[r2].begin() + posIns, mesa);
                    limparRotasVazias(atual, manterNumGarcons, I.numGarcons);
                    break;
                }
            } else {
                int i = sortearInteiro(0, static_cast<int>(atual.rotas[r1].size()) - 1);
                int j = sortearInteiro(0, static_cast<int>(atual.rotas[r2].size()) - 1);
                int m1 = atual.rotas[r1][i];
                int m2 = atual.rotas[r2][j];

                int novaCarga1 = cargaRota(I, atual.rotas[r1]) - I.demanda[m1] + I.demanda[m2];
                int novaCarga2 = cargaRota(I, atual.rotas[r2]) - I.demanda[m2] + I.demanda[m1];
                if (novaCarga1 <= I.capacidade && novaCarga2 <= I.capacidade) {
                    swap(atual.rotas[r1][i], atual.rotas[r2][j]);
                    break;
                }
            }
        }
    }

    return atual;
}

// Se "cron" for informado, o RVND para assim que o tempo limite "tMax" for atingido,
// devolvendo a solucao corrente (sempre viavel). Assim o limite de tempo do VNS e respeitado.
inline Solucao rvnd(const Instancia& I, Solucao s, VersaoProblema versao, const vector<double>& pesos, const Cronometro* cron = nullptr, double tMax = 1e18) {
    vector<TipoVizinhanca> lv = {
        TipoVizinhanca::TROCA_1_1,
        TipoVizinhanca::TROCA_1_2,
        TipoVizinhanca::TROCA_2_2,
        TipoVizinhanca::REALOCACAO,
        TipoVizinhanca::OR_OPT,
        TipoVizinhanca::OR_OPT2,
        TipoVizinhanca::TROCA_INTRA
    };

    while (!lv.empty()) {
        if (cron != nullptr && cron->segundos() >= tMax) {
            break;
        }
        int idxSorteado = sortearInteiro(0, static_cast<int>(lv.size()) - 1);
        TipoVizinhanca viz = lv[idxSorteado];

        bool melhorou = false;
        Solucao candidata = explorarVizinhanca(I, s, viz, versao, pesos, melhorou);

        if (melhorou) {
            s = std::move(candidata);
            lv = {
                TipoVizinhanca::TROCA_1_1,
                TipoVizinhanca::TROCA_1_2,
                TipoVizinhanca::TROCA_2_2,
                TipoVizinhanca::REALOCACAO,
                TipoVizinhanca::OR_OPT,
                TipoVizinhanca::OR_OPT2,
                TipoVizinhanca::TROCA_INTRA
            };
        } else {
            lv.erase(lv.begin() + idxSorteado);
        }
    }

    return s;
}

struct ResultadoVNS {
    Solucao melhorSolucao;
    double custoInicial = 0.0;
    double melhorCusto = 0.0;
    double tempoMelhorSolucao = 0.0;
    double tempoTotal = 0.0;
};

inline ResultadoVNS executarVNS(const Instancia& I, int kMax, double tMax, VersaoProblema versao, double alpha = 1.0) {
    Cronometro cronometro;
    bool manterK = (versao == VersaoProblema::B_PRIORIDADE);
    auto pesos = calcularPesosPrioridade(I, alpha);

    Solucao s = vizinhoMaisProximo(I, manterK);
    s = rvnd(I, std::move(s), versao, pesos, &cronometro, tMax);

    double custoAtual = avaliarCusto(I, s, versao, pesos);
    ResultadoVNS res;
    res.melhorSolucao = s;
    res.custoInicial = custoAtual;
    res.melhorCusto = custoAtual;
    res.tempoMelhorSolucao = cronometro.segundos();

    while (cronometro.segundos() < tMax) {
        int k = 1;
        while (k <= kMax && cronometro.segundos() < tMax) {
            Solucao sLinha = shaking(I, s, k, manterK);
            Solucao sDuasLinhas = rvnd(I, std::move(sLinha), versao, pesos, &cronometro, tMax);
            double custoCand = avaliarCusto(I, sDuasLinhas, versao, pesos);

            if (custoCand < custoAtual - 1e-9) {
                s = std::move(sDuasLinhas);
                custoAtual = custoCand;
                k = 1;

                if (custoAtual < res.melhorCusto - 1e-9) {
                    res.melhorSolucao = s;
                    res.melhorCusto = custoAtual;
                    res.tempoMelhorSolucao = cronometro.segundos();
                }
            } else {
                k++;
            }
        }
    }

    res.tempoTotal = cronometro.segundos();
    return res;
}