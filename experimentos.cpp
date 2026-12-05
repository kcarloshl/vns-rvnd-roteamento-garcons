#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include "comum/vns.hpp"

using namespace std;

int main() {
    string pastaSetA = "instancias/"; // ajuste para o caminho dos arquivos .vrp do Set A
    vector<string> arquivosSetA = {
        "A-n32-k5.vrp", "A-n33-k5.vrp", "A-n33-k6.vrp", "A-n34-k5.vrp", "A-n36-k5.vrp",
        "A-n37-k5.vrp", "A-n37-k6.vrp", "A-n38-k5.vrp", "A-n39-k5.vrp", "A-n39-k6.vrp",
        "A-n44-k6.vrp", "A-n45-k6.vrp", "A-n45-k7.vrp", "A-n46-k7.vrp", "A-n48-k7.vrp",
        "A-n53-k7.vrp", "A-n54-k7.vrp", "A-n55-k9.vrp", "A-n60-k9.vrp", "A-n61-k9.vrp",
        "A-n62-k8.vrp", "A-n63-k9.vrp", "A-n63-k10.vrp", "A-n64-k9.vrp", "A-n65-k9.vrp",
        "A-n69-k9.vrp", "A-n80-k10.vrp"
    };

    int kMax = 4;
    double tMax = 10.0;      // segundos por execucao (ajuste se precisar rodar mais rapido)
    int numSementes = 10;
    double alpha = 1.0;      // intensidade da prioridade na Versao B
    double limiteL = 100.0;  // limite T_h para contagem de pratos atrasados

    ofstream csvA("resultados_versao_a.csv");
    ofstream csvB("resultados_versao_b.csv");

    csvA << "instancia;custo_vmp;melhor_vns;media_vns;tempo_medio_melhor_s;atrasos_L\n";
    csvB << "instancia;custo_B_vmp;custo_B_na_sol_A;melhor_vns_B;media_vns_B;dist_A_na_melhor_B;atrasos_L_sol_A;atrasos_L_melhor_B\n";

    auto pesosB = calcularPesosPrioridade(Instancia{}, alpha); // placeholder, recalculado por instancia

    for (const string& arq : arquivosSetA) {
        Instancia I = lerInstancia(pastaSetA + arq, true);
        pesosB = calcularPesosPrioridade(I, alpha);

        // Solucao inicial VMP
        Solucao solVmpA = vizinhoMaisProximo(I, false);
        double custoVmpA = custoA(I, solVmpA);

        Solucao solVmpB = vizinhoMaisProximo(I, true);
        double custoVmpB = custoB(I, solVmpB, pesosB);

        // --- VERSAO A ---
        double somaMelhorA = 0.0, somaTempoA = 0.0;
        double melhorGlobalA = 1e18;
        Solucao melhorSolGlobalA;

        for (unsigned int semente = 1; semente <= static_cast<unsigned int>(numSementes); semente++) {
            definirSemente(semente);
            ResultadoVNS rA = executarVNS(I, kMax, tMax, VersaoProblema::A_CLASSICA, alpha);

            string erro = verificarViabilidade(I, rA.melhorSolucao);
            if (!erro.empty()) {
                cerr << "[ERRO A] " << I.nome << " sem=" << semente << ": " << erro << "\n";
            }

            somaMelhorA += rA.melhorCusto;
            somaTempoA += rA.tempoMelhorSolucao;
            if (rA.melhorCusto < melhorGlobalA) {
                melhorGlobalA = rA.melhorCusto;
                melhorSolGlobalA = rA.melhorSolucao;
            }
        }
        double mediaA = somaMelhorA / numSementes;
        double tempoMedioA = somaTempoA / numSementes;
        int atrasosSolA = contarMesasAtrasadas(I, melhorSolGlobalA, limiteL);

        csvA << fixed << setprecision(2)
             << I.nome << ";" << custoVmpA << ";" << melhorGlobalA << ";"
             << mediaA << ";" << tempoMedioA << ";" << atrasosSolA << "\n";

        // --- VERSAO B ---
        double somaMelhorB = 0.0;
        double melhorGlobalB = 1e18;
        Solucao melhorSolGlobalB;

        for (unsigned int semente = 1; semente <= static_cast<unsigned int>(numSementes); semente++) {
            definirSemente(semente);
            ResultadoVNS rB = executarVNS(I, kMax, tMax, VersaoProblema::B_PRIORIDADE, alpha);

            string erro = verificarViabilidade(I, rB.melhorSolucao);
            if (!erro.empty()) {
                cerr << "[ERRO B] " << I.nome << " sem=" << semente << ": " << erro << "\n";
            }

            somaMelhorB += rB.melhorCusto;
            if (rB.melhorCusto < melhorGlobalB) {
                melhorGlobalB = rB.melhorCusto;
                melhorSolGlobalB = rB.melhorSolucao;
            }
        }
        double mediaB = somaMelhorB / numSementes;
        double custoBnaSolA = custoB(I, melhorSolGlobalA, pesosB);
        double distAnaMelhorB = custoA(I, melhorSolGlobalB);
        int atrasosSolB = contarMesasAtrasadas(I, melhorSolGlobalB, limiteL);

        csvB << fixed << setprecision(2)
             << I.nome << ";" << custoVmpB << ";" << custoBnaSolA << ";"
             << melhorGlobalB << ";" << mediaB << ";" << distAnaMelhorB << ";"
             << atrasosSolA << ";" << atrasosSolB << "\n";

        cout << I.nome << " | A: " << melhorGlobalA << " (med " << mediaA << ")"
             << " | B: " << melhorGlobalB << " (med " << mediaB << ")\n";
    }

    cout << "Experimentos concluidos. Arquivos CSV gerados.\n";
    return 0;
}