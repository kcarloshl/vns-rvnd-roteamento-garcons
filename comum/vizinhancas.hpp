#pragma once
#include <utility>
#include "solucao.hpp"

enum class TipoVizinhanca {
    TROCA_1_1 = 0,
    TROCA_1_2 = 1,
    TROCA_2_2 = 2,
    REALOCACAO = 3,
    OR_OPT = 4,
    OR_OPT2 = 5,
    TROCA_INTRA = 6
};

constexpr int TOTAL_VIZINHANCAS = 7;

inline void limparRotasVazias(Solucao& s, bool manterNumGarcons = false, int numGarcons = 0) {
    vector<vector<int>> novas;
    novas.reserve(s.rotas.size());
    for (auto& rota : s.rotas) {
        if (!rota.empty()) {
            novas.push_back(std::move(rota));
        }
    }
    if (manterNumGarcons && numGarcons > 0) {
        while (static_cast<int>(novas.size()) < numGarcons) {
            novas.push_back({});
        }
    }
    s.rotas = std::move(novas);
}

// --- INTER-ROTA ---

inline Solucao melhorVizinhoTroca1_1(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;
    int numRotas = static_cast<int>(s.rotas.size());

    for (int r1 = 0; r1 < numRotas; r1++) {
        for (int r2 = r1 + 1; r2 < numRotas; r2++) {
            int carga1 = cargaRota(I, s.rotas[r1]);
            int carga2 = cargaRota(I, s.rotas[r2]);

            for (size_t i = 0; i < s.rotas[r1].size(); i++) {
                int m1 = s.rotas[r1][i];
                for (size_t j = 0; j < s.rotas[r2].size(); j++) {
                    int m2 = s.rotas[r2][j];

                    int novaCarga1 = carga1 - I.demanda[m1] + I.demanda[m2];
                    int novaCarga2 = carga2 - I.demanda[m2] + I.demanda[m1];
                    if (novaCarga1 > I.capacidade || novaCarga2 > I.capacidade) {
                        continue;
                    }

                    Solucao cand = s;
                    cand.rotas[r1][i] = m2;
                    cand.rotas[r2][j] = m1;

                    double custoCand = avaliarCusto(I, cand, versao, pesos);
                    if (custoCand < melhorCusto - 1e-9) {
                        melhorCusto = custoCand;
                        melhorSol = std::move(cand);
                        melhorou = true;
                    }
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao melhorVizinhoTroca1_2(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;
    int numRotas = static_cast<int>(s.rotas.size());

    for (int r1 = 0; r1 < numRotas; r1++) {
        for (int r2 = 0; r2 < numRotas; r2++) {
            if (r1 == r2 || s.rotas[r2].size() < 2) {
                continue;
            }
            int carga1 = cargaRota(I, s.rotas[r1]);
            int carga2 = cargaRota(I, s.rotas[r2]);

            for (size_t i = 0; i < s.rotas[r1].size(); i++) {
                int m1 = s.rotas[r1][i];
                for (size_t j = 0; j + 1 < s.rotas[r2].size(); j++) {
                    int m2a = s.rotas[r2][j];
                    int m2b = s.rotas[r2][j + 1];

                    int novaCarga1 = carga1 - I.demanda[m1] + I.demanda[m2a] + I.demanda[m2b];
                    int novaCarga2 = carga2 - I.demanda[m2a] - I.demanda[m2b] + I.demanda[m1];
                    if (novaCarga1 > I.capacidade || novaCarga2 > I.capacidade) {
                        continue;
                    }

                    Solucao cand = s;
                    cand.rotas[r1][i] = m2a;
                    cand.rotas[r1].insert(cand.rotas[r1].begin() + i + 1, m2b);
                    cand.rotas[r2].erase(cand.rotas[r2].begin() + j, cand.rotas[r2].begin() + j + 2);
                    cand.rotas[r2].insert(cand.rotas[r2].begin() + j, m1);

                    double custoCand = avaliarCusto(I, cand, versao, pesos);
                    if (custoCand < melhorCusto - 1e-9) {
                        melhorCusto = custoCand;
                        melhorSol = std::move(cand);
                        melhorou = true;
                    }
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao melhorVizinhoTroca2_2(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;
    int numRotas = static_cast<int>(s.rotas.size());

    for (int r1 = 0; r1 < numRotas; r1++) {
        if (s.rotas[r1].size() < 2) {
            continue;
        }
        for (int r2 = r1 + 1; r2 < numRotas; r2++) {
            if (s.rotas[r2].size() < 2) {
                continue;
            }
            int carga1 = cargaRota(I, s.rotas[r1]);
            int carga2 = cargaRota(I, s.rotas[r2]);

            for (size_t i = 0; i + 1 < s.rotas[r1].size(); i++) {
                int m1a = s.rotas[r1][i];
                int m1b = s.rotas[r1][i + 1];
                for (size_t j = 0; j + 1 < s.rotas[r2].size(); j++) {
                    int m2a = s.rotas[r2][j];
                    int m2b = s.rotas[r2][j + 1];

                    int novaCarga1 = carga1 - I.demanda[m1a] - I.demanda[m1b] + I.demanda[m2a] + I.demanda[m2b];
                    int novaCarga2 = carga2 - I.demanda[m2a] - I.demanda[m2b] + I.demanda[m1a] + I.demanda[m1b];
                    if (novaCarga1 > I.capacidade || novaCarga2 > I.capacidade) {
                        continue;
                    }

                    Solucao cand = s;
                    cand.rotas[r1][i] = m2a;
                    cand.rotas[r1][i + 1] = m2b;
                    cand.rotas[r2][j] = m1a;
                    cand.rotas[r2][j + 1] = m1b;

                    double custoCand = avaliarCusto(I, cand, versao, pesos);
                    if (custoCand < melhorCusto - 1e-9) {
                        melhorCusto = custoCand;
                        melhorSol = std::move(cand);
                        melhorou = true;
                    }
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao melhorVizinhoRealocacao(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;
    int numRotas = static_cast<int>(s.rotas.size());
    bool manterK = (versao == VersaoProblema::B_PRIORIDADE);

    for (int rOrigem = 0; rOrigem < numRotas; rOrigem++) {
        if (s.rotas[rOrigem].empty()) {
            continue;
        }
        for (size_t i = 0; i < s.rotas[rOrigem].size(); i++) {
            int mesa = s.rotas[rOrigem][i];
            for (int rDestino = 0; rDestino < numRotas; rDestino++) {
                if (rOrigem == rDestino) {
                    continue;
                }
                if (cargaRota(I, s.rotas[rDestino]) + I.demanda[mesa] > I.capacidade) {
                    continue;
                }

                for (size_t pos = 0; pos <= s.rotas[rDestino].size(); pos++) {
                    Solucao cand = s;
                    cand.rotas[rOrigem].erase(cand.rotas[rOrigem].begin() + i);
                    cand.rotas[rDestino].insert(cand.rotas[rDestino].begin() + pos, mesa);
                    limparRotasVazias(cand, manterK, I.numGarcons);

                    double custoCand = avaliarCusto(I, cand, versao, pesos);
                    if (custoCand < melhorCusto - 1e-9) {
                        melhorCusto = custoCand;
                        melhorSol = std::move(cand);
                        melhorou = true;
                    }
                }
            }
        }
    }
    return melhorSol;
}

// --- INTRARROTA ---

inline Solucao melhorVizinhoOrOpt(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;

    for (size_t r = 0; r < s.rotas.size(); r++) {
        size_t tam = s.rotas[r].size();
        if (tam < 2) {
            continue;
        }
        for (size_t i = 0; i < tam; i++) {
            int mesa = s.rotas[r][i];
            vector<int> semMesa = s.rotas[r];
            semMesa.erase(semMesa.begin() + i);

            for (size_t pos = 0; pos <= semMesa.size(); pos++) {
                if (pos == i) {
                    continue;
                }
                Solucao cand = s;
                cand.rotas[r] = semMesa;
                cand.rotas[r].insert(cand.rotas[r].begin() + pos, mesa);

                double custoCand = avaliarCusto(I, cand, versao, pesos);
                if (custoCand < melhorCusto - 1e-9) {
                    melhorCusto = custoCand;
                    melhorSol = std::move(cand);
                    melhorou = true;
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao melhorVizinhoOrOpt2(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;

    for (size_t r = 0; r < s.rotas.size(); r++) {
        size_t tam = s.rotas[r].size();
        if (tam < 3) {
            continue;
        }
        for (size_t i = 0; i + 1 < tam; i++) {
            int m1 = s.rotas[r][i];
            int m2 = s.rotas[r][i + 1];
            vector<int> semPar = s.rotas[r];
            semPar.erase(semPar.begin() + i, semPar.begin() + i + 2);

            for (size_t pos = 0; pos <= semPar.size(); pos++) {
                if (pos == i) {
                    continue;
                }
                Solucao cand = s;
                cand.rotas[r] = semPar;
                cand.rotas[r].insert(cand.rotas[r].begin() + pos, {m1, m2});

                double custoCand = avaliarCusto(I, cand, versao, pesos);
                if (custoCand < melhorCusto - 1e-9) {
                    melhorCusto = custoCand;
                    melhorSol = std::move(cand);
                    melhorou = true;
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao melhorVizinhoTrocaIntra(const Instancia& I, const Solucao& s, VersaoProblema versao, const vector<double>& pesos, double melhorCustoAtual, bool& melhorou) {
    melhorou = false;
    Solucao melhorSol = s;
    double melhorCusto = melhorCustoAtual;

    for (size_t r = 0; r < s.rotas.size(); r++) {
        size_t tam = s.rotas[r].size();
        for (size_t i = 0; i < tam; i++) {
            for (size_t j = i + 1; j < tam; j++) {
                Solucao cand = s;
                swap(cand.rotas[r][i], cand.rotas[r][j]);

                double custoCand = avaliarCusto(I, cand, versao, pesos);
                if (custoCand < melhorCusto - 1e-9) {
                    melhorCusto = custoCand;
                    melhorSol = std::move(cand);
                    melhorou = true;
                }
            }
        }
    }
    return melhorSol;
}

inline Solucao explorarVizinhanca(const Instancia& I, const Solucao& s, TipoVizinhanca viz, VersaoProblema versao, const vector<double>& pesos, bool& melhorou) {
    double custoAtual = avaliarCusto(I, s, versao, pesos);
    switch (viz) {
        case TipoVizinhanca::TROCA_1_1:
            return melhorVizinhoTroca1_1(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::TROCA_1_2:
            return melhorVizinhoTroca1_2(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::TROCA_2_2:
            return melhorVizinhoTroca2_2(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::REALOCACAO:
            return melhorVizinhoRealocacao(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::OR_OPT:
            return melhorVizinhoOrOpt(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::OR_OPT2:
            return melhorVizinhoOrOpt2(I, s, versao, pesos, custoAtual, melhorou);
        case TipoVizinhanca::TROCA_INTRA:
            return melhorVizinhoTrocaIntra(I, s, versao, pesos, custoAtual, melhorou);
    }
    melhorou = false;
    return s;
}