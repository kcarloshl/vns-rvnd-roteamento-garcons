// Uso: ./experimentos [pasta_instancias] [tMax_s] [numSementes] [filtro_nome]
//  ex.: ./experimentos instancias/ 10 10          (experimento completo do artigo)
//       ./experimentos instancias/ 1 2 A-n32      (teste rapido em uma instancia)
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include "comum/vns.hpp"

using namespace std;

struct ResumoVersao {
    double melhor = 1e18;
    double soma = 0.0;
    double somaTempoMelhor = 0.0;
    double tempoTotalMax = 0.0;
    int rotasMax = 0;
    int execucoesAcimaK = 0;
    Solucao melhorSol;
};

static ResumoVersao rodarVersao(const Instancia& I, VersaoProblema versao, const string& nomeVersao,
                                int kMax, double tMax, int numSementes, double alpha, ofstream& csvExec) {
    ResumoVersao R;
    for (int sem = 1; sem <= numSementes; sem++) {
        definirSemente(static_cast<unsigned int>(sem));
        ResultadoVNS r = executarVNS(I, kMax, tMax, versao, alpha);

        string erro = verificarViabilidade(I, r.melhorSolucao);
        if (!erro.empty()) {
            cerr << "[ERRO " << nomeVersao << "] " << I.nome << " semente=" << sem << ": " << erro << "\n";
        }

        int rotas = contarRotasUsadas(r.melhorSolucao);
        if (I.numGarcons > 0 && rotas > I.numGarcons) {
            R.execucoesAcimaK++;
            cerr << "[AVISO " << nomeVersao << "] " << I.nome << " semente=" << sem
                 << ": " << rotas << " rotas > K=" << I.numGarcons << "\n";
        }

        R.rotasMax = max(R.rotasMax, rotas);
        R.soma += r.melhorCusto;
        R.somaTempoMelhor += r.tempoMelhorSolucao;
        R.tempoTotalMax = max(R.tempoTotalMax, r.tempoTotal);
        if (r.melhorCusto < R.melhor) {
            R.melhor = r.melhorCusto;
            R.melhorSol = r.melhorSolucao;
        }

        csvExec << nomeVersao << ";" << I.nome << ";" << sem << ";" << r.melhorCusto << ";"
                << r.tempoMelhorSolucao << ";" << r.tempoTotal << ";" << rotas << "\n";
    }
    return R;
}

static void gravarSolucao(ofstream& out, const string& rotulo, const Instancia& I, const Solucao& s) {
    out << rotulo << " " << I.nome << " (K=" << I.numGarcons << ", rotas=" << contarRotasUsadas(s) << ")\n";
    for (size_t r = 0; r < s.rotas.size(); r++) {
        if (s.rotas[r].empty()) {
            continue;
        }
        out << "  rota " << r + 1 << " (carga " << cargaRota(I, s.rotas[r]) << "/" << I.capacidade << "): 0";
        for (int mesa : s.rotas[r]) {
            out << " " << mesa;
        }
        out << " 0\n";
    }
}

int main(int argc, char* argv[]) {
    string pastaSetA = (argc > 1) ? argv[1] : "instancias/";
    double tMax = (argc > 2) ? stod(argv[2]) : 10.0;      // segundos por execucao
    int numSementes = (argc > 3) ? stoi(argv[3]) : 10;
    string filtro = (argc > 4) ? argv[4] : "";

    vector<string> arquivosSetA = {
        "A-n32-k5.vrp", "A-n33-k5.vrp", "A-n33-k6.vrp", "A-n34-k5.vrp", "A-n36-k5.vrp",
        "A-n37-k5.vrp", "A-n37-k6.vrp", "A-n38-k5.vrp", "A-n39-k5.vrp", "A-n39-k6.vrp",
        "A-n44-k6.vrp", "A-n45-k6.vrp", "A-n45-k7.vrp", "A-n46-k7.vrp", "A-n48-k7.vrp",
        "A-n53-k7.vrp", "A-n54-k7.vrp", "A-n55-k9.vrp", "A-n60-k9.vrp", "A-n61-k9.vrp",
        "A-n62-k8.vrp", "A-n63-k9.vrp", "A-n63-k10.vrp", "A-n64-k9.vrp", "A-n65-k9.vrp",
        "A-n69-k9.vrp", "A-n80-k10.vrp"
    };

    int kMax = 4;
    double alpha = 1.0;      // intensidade da prioridade na Versao B
    double limiteL = 100.0;  // limite T_h para contagem de pratos atrasados

    // Com filtro, os arquivos recebem o sufixo "_<filtro>" para nao sobrescrever o experimento completo.
    string sufixo = filtro.empty() ? "" : "_" + filtro;
    ofstream csvA("resultados_versao_a" + sufixo + ".csv");
    ofstream csvB("resultados_versao_b" + sufixo + ".csv");
    ofstream csvExec("execucoes" + sufixo + ".csv");        // uma linha por (versao, instancia, semente)
    ofstream txtSol("melhores_solucoes" + sufixo + ".txt"); // rotas das melhores solucoes, para conferencia

    csvA << "instancia;custo_vmp;melhor_vns;media_vns;tempo_medio_melhor_s;atrasos_L;"
            "K;rotas_vmp;rotas_melhor;rotas_max_execucoes;execucoes_acima_K;tempo_total_max_s\n";
    csvB << "instancia;custo_B_vmp;custo_B_na_sol_A;melhor_vns_B;media_vns_B;dist_A_na_melhor_B;"
            "atrasos_L_sol_A;atrasos_L_melhor_B;"
            "K;rotas_vmp_B;rotas_melhor_B;rotas_max_execucoes_B;execucoes_acima_K_B;tempo_medio_melhor_B_s;tempo_total_max_B_s\n";
    csvExec << "versao;instancia;semente;custo;tempo_melhor_s;tempo_total_s;rotas\n";

    csvA << fixed << setprecision(2);
    csvB << fixed << setprecision(2);
    csvExec << fixed << setprecision(4);

    for (const string& arq : arquivosSetA) {
        if (!filtro.empty() && arq.find(filtro) == string::npos) {
            continue;
        }

        Instancia I = lerInstancia(pastaSetA + arq, true);
        auto pesosB = calcularPesosPrioridade(I, alpha);

        // Solucoes iniciais (vizinho mais proximo). Na versao B, a solucao e dividida para usar K rotas.
        Solucao solVmpA = vizinhoMaisProximo(I, false);
        double custoVmpA = custoA(I, solVmpA);
        Solucao solVmpB = vizinhoMaisProximo(I, true);
        double custoVmpB = custoB(I, solVmpB, pesosB);

        // --- VERSAO A ---
        ResumoVersao RA = rodarVersao(I, VersaoProblema::A_CLASSICA, "A", kMax, tMax, numSementes, alpha, csvExec);
        double mediaA = RA.soma / numSementes;
        double tempoMedioA = RA.somaTempoMelhor / numSementes;
        int atrasosSolA = contarMesasAtrasadas(I, RA.melhorSol, limiteL);

        csvA << I.nome << ";" << custoVmpA << ";" << RA.melhor << ";" << mediaA << ";"
             << tempoMedioA << ";" << atrasosSolA << ";"
             << I.numGarcons << ";" << contarRotasUsadas(solVmpA) << ";" << contarRotasUsadas(RA.melhorSol) << ";"
             << RA.rotasMax << ";" << RA.execucoesAcimaK << ";" << RA.tempoTotalMax << endl;

        // --- VERSAO B ---
        ResumoVersao RB = rodarVersao(I, VersaoProblema::B_PRIORIDADE, "B", kMax, tMax, numSementes, alpha, csvExec);
        double mediaB = RB.soma / numSementes;
        double tempoMedioB = RB.somaTempoMelhor / numSementes;
        double custoBnaSolA = custoB(I, RA.melhorSol, pesosB);
        double distAnaMelhorB = custoA(I, RB.melhorSol);
        int atrasosSolB = contarMesasAtrasadas(I, RB.melhorSol, limiteL);

        csvB << I.nome << ";" << custoVmpB << ";" << custoBnaSolA << ";"
             << RB.melhor << ";" << mediaB << ";" << distAnaMelhorB << ";"
             << atrasosSolA << ";" << atrasosSolB << ";"
             << I.numGarcons << ";" << contarRotasUsadas(solVmpB) << ";" << contarRotasUsadas(RB.melhorSol) << ";"
             << RB.rotasMax << ";" << RB.execucoesAcimaK << ";" << tempoMedioB << ";" << RB.tempoTotalMax << endl;

        gravarSolucao(txtSol, "A", I, RA.melhorSol);
        gravarSolucao(txtSol, "B", I, RB.melhorSol);
        txtSol.flush();
        csvExec.flush();

        cout << I.nome << " (K=" << I.numGarcons << ") | A: " << RA.melhor << " (med " << mediaA << ", rotas " << contarRotasUsadas(RA.melhorSol) << ")"
             << " | B: " << RB.melhor << " (med " << mediaB << ", rotas " << contarRotasUsadas(RB.melhorSol) << ")"
             << " | tempo total max: " << max(RA.tempoTotalMax, RB.tempoTotalMax) << " s" << endl;
    }

    cout << "Experimentos concluidos. Arquivos gerados: resultados_versao_a.csv, resultados_versao_b.csv, execucoes.csv, melhores_solucoes.txt\n";
    return 0;
}