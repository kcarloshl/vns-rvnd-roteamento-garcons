#pragma once
#include <iostream>
#include <cctype>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>

using namespace std;

struct Instancia
{
    string nome;
    int numMesas = 0; //N no artigo
    int numGarcons = 0; //K no artigo
    int capacidade = 0; //Q no artigo

    vector<double> coordX, coordY; //coordenadas de cada ponto
    vector<int> demanda;       //q_h no artigo
    vector<vector<double>> dist; //matriz de distâncias, d_gh no artigo
};

inline string valorDepoisDeDoisPontos(const string& linha) {
    size_t pos = linha.find(':');
    if (pos == string::npos) {
        return "";
    }

    string v = linha.substr(pos + 1);
    size_t ini = v.find_first_not_of(" \t\r\n");
    size_t fim = v.find_last_not_of(" \t\r\n");

    if (ini == string::npos) {
        return "";
    }

    return v.substr(ini, fim - ini + 1);
}

inline int kDoNome(const string& nome) {
    for(size_t i = 0; i + 1 < nome.size(); i++) {
        if(nome[i] == '-' && (nome[i + 1] == 'k' || nome[i + 1] == 'K')) {
            int valor = 0;
            size_t j = i + 2;
            while(j < nome.size() && isdigit(static_cast<unsigned char>(nome[j]))) {
                valor = valor * 10 + (nome[j] - '0');
                j++;
            }
            return valor;
        }
    }
    return 0;
}

inline void calcularDistancias(Instancia& I, bool arredondar) {
    int total = I.numMesas + 1; // a cozinha mais as mesas
    I.dist.assign(total, vector<double>(total, 0.0));

    for (int i = 0; i < total; i++) {
        for (int j = 0; j < total; j++) {
            double dx = I.coordX[i] - I.coordX[j];
            double dy = I.coordY[i] - I.coordY[j];
            double distancia = sqrt((dx * dx) + (dy * dy));
            if (arredondar) {
                distancia = floor(distancia + 0.5);
            }
            I.dist[i][j] = distancia;
        }
    }
}

inline Instancia lerInstancia(const string& caminho, bool arredondar = true) {
    ifstream arquivo (caminho);
    if (!arquivo) {
        throw runtime_error("Nao foi possivel abrir: " + caminho);
    }

    Instancia I;
    int dimensao = 0;
    int secao = 0; //0 = cabecalho, 1 = coordenadas, 2 = demandas, 3 = deposito

    string linha;
    while (getline(arquivo, linha)) {
        if (linha.find("NAME") == 0) {
            I.nome = valorDepoisDeDoisPontos(linha);
        } else if (linha.find("DIMENSION") == 0) {
            dimensao = stoi(valorDepoisDeDoisPontos(linha));
        } else if (linha.find("CAPACITY") == 0) {
            I.capacidade = stoi(valorDepoisDeDoisPontos(linha));
        } else if (linha.find("NODE_COORD_SECTION") == 0) {
            secao = 1;
            I.coordX.assign(dimensao, 0.0);
            I.coordY.assign(dimensao, 0.0);
            I.demanda.assign(dimensao, 0);
        } else if ( linha.find("DEMAND_SECTION") == 0) {
            secao = 2;
        } else if (linha.find("DEPOT_SECTION") == 0) {
            secao = 3;
        } else if (secao == 1) {
            istringstream ss(linha);
            int id;
            double xx, yy;
            if (ss >> id >> xx >> yy) {
                I.coordX[id - 1] = xx;
                I.coordY[id - 1] = yy;
            }
        } else if (secao == 2) {
            istringstream ss(linha);
            int id, demanda;
            if (ss >> id >> demanda) {
                I.demanda[id - 1] = demanda;
            }
        }
    }

    I.numMesas = dimensao - 1;
    I.numGarcons = kDoNome(I.nome);
    calcularDistancias(I, arredondar);
    return I;
}
