# VNS-RVND para roteamento de garçons

Implementação em C++ de um **VNS (Variable Neighborhood Search) com busca local RVND (Randomized Variable Neighborhood Descent)** para o problema de entrega de pratos por garçons em restaurantes, modelado como um **CVRP estático** em duas versões:

- **Versão A (clássica):** minimiza a distância total percorrida.
- **Versão B (com prioridade):** minimiza o tempo de espera ponderado, dando mais peso aos pedidos mais antigos.

O mesmo algoritmo resolve as duas versões; só muda a função de custo.

> Código e experimentos do artigo *"Roteamento de garçons para entrega de pedidos em restaurantes: versões clássica e com prioridade resolvidas por VNS"*, LVIII SBPO (2026).

## O problema em resumo

| No restaurante | No CVRP |
|---|---|
| Cozinha | Depósito (nó 0) |
| Mesa | Cliente com demanda `q_h` (itens a entregar) |
| Garçom | Veículo; são `K` garçons, cada um faz uma rota |
| Bandeja | Capacidade `Q` |

Versão B: cada mesa `h` recebe o peso `w_h = 1 + α (N − r_h) / (N − 1)`, em que `r_h` é a posição do pedido na fila de antiguidade (1 = mais antigo) e `α ≥ 0` é a intensidade da prioridade. O custo é `Σ w_h · T_h`, com `T_h` igual à distância acumulada do garçom até a mesa `h` (velocidade 1, atendimento instantâneo). Com `α = 0` a versão B vira o CVRP cumulativo.

## Algoritmo

- **Solução inicial:** vizinho mais próximo. Na versão B, divide-se a rota mais longa até usar `K` rotas.
- **Busca local (RVND):** 7 vizinhanças em ordem sorteada, com *Best Improvement*.
  - Inter-rotas: `Troca(1,1)`, `Troca(1,2)`, `Troca(2,2)` e `Realocação`.
  - Intrarrotas: `Or-opt`, `Or-opt2` e `Troca`.
- **Perturbação (shaking):** `k` movimentos aleatórios (realocação ou troca entre rotas), com `k = 1 … k_max`.
- **Limite de `K` garçons:** imposto por penalização no custo (soluções com mais de `K` rotas são fortemente penalizadas).
- **Parada:** apenas por tempo (`tMax`), verificado também dentro do RVND.

## Estrutura do repositório

```
.
├── comum/
│   ├── instancia.hpp      # leitura de instâncias .vrp e matriz de distâncias
│   ├── solucao.hpp        # solução, custos A e B, viabilidade, vizinho mais próximo
│   ├── vizinhancas.hpp    # as 7 vizinhanças
│   ├── vns.hpp            # shaking, RVND e VNS
│   └── utilidades.hpp     # gerador aleatório e cronômetro
├── experimentos.cpp       # roda as 27 instâncias do conjunto A e grava os CSVs
├── gerar_tabelas.py       # gera as linhas das tabelas do artigo a partir dos CSVs
├── instancias/            # conjunto A de Augerat (.vrp)
└── resultados/            # resultados finais que você quiser versionar
```

## Requisitos

- Compilador C++17 (g++/MinGW ou similar).
- Python 3 (apenas para `gerar_tabelas.py`).

## Instâncias

A pasta `instancias/` guarda o **conjunto A de Augerat** (27 instâncias, `A-n32-k5` a `A-n80-k10`), no formato `.vrp`. Os arquivos são do benchmark público de Augerat (1995), obtido no [CVRPLIB](http://vrp.galgos.inf.puc-rio.br/); os créditos pertencem aos autores originais. Se algum arquivo faltar, baixe-o de lá e salve com o nome original (por exemplo, `instancias/A-n32-k5.vrp`).

O número de garçons `K` é lido do nome do arquivo (`k5` = 5 garçons). As distâncias são arredondadas ao inteiro mais próximo.

## Como compilar e executar

```bash
g++ -O2 -std=c++17 experimentos.cpp -o experimentos
```

Uso:

```
experimentos [pasta_instancias] [tMax_s] [numSementes] [filtro_nome]
```

| Argumento | Padrão | Significado |
|---|---|---|
| `pasta_instancias` | `instancias/` | Pasta com os `.vrp` |
| `tMax_s` | `10` | Tempo limite por execução, em segundos |
| `numSementes` | `10` | Execuções por instância (sementes 1 a N) |
| `filtro_nome` | vazio | Roda só as instâncias cujo nome contém o texto |

Exemplos:

```bash
./experimentos instancias/ 10 10             # experimento completo do artigo (~1h30)
./experimentos instancias/ 1 2 A-n32         # teste rápido em uma instância
./experimentos instancias/ 10 10 A-n45-k6    # reexecuta uma instância (saídas com sufixo)
```

No Windows, use `experimentos.exe` (ou `.\experimentos.exe` no PowerShell).

Parâmetros fixos no código: `kMax = 4`, `α = 1,0` (versão B) e `L = 100` (limite para contar mesas atrasadas). O `L` é só uma régua de avaliação: não influencia a busca.

## Saídas

| Arquivo | Conteúdo |
|---|---|
| `resultados_versao_a.csv` | Por instância: custo do VMP, melhor e média do VNS, tempo médio até a melhor solução, atrasos, `K`, número de rotas e tempo total máximo |
| `resultados_versao_b.csv` | Custos ponderados (VMP, solução A, VNS), distância da melhor solução B, atrasos A e B, `K`, rotas e tempos |
| `execucoes.csv` | Uma linha por (versão, instância, semente) |
| `melhores_solucoes.txt` | Rotas das melhores soluções, para conferência |

Com `filtro_nome`, os arquivos recebem o sufixo `_<filtro>`, sem sobrescrever o experimento completo.

## Gerando as tabelas do artigo

```bash
python3 gerar_tabelas.py .
```

Lê os dois CSVs e cria `tabela1_linhas.tex` e `tabela2_linhas.tex` (linhas prontas para o LaTeX), além de imprimir as estatísticas citadas no texto. Os valores de BKS e os resultados de Oliveira e Resendo (2024) e Wink (2011) usados na comparação estão dentro do próprio script.

## Resultados do artigo (conjunto A, 10 execuções de 10 s)

| | Resultado |
|---|---|
| Versão A | Melhor solução conhecida em 18 de 27 instâncias; desvio médio de 0,20%; 2,86 s até a melhor solução |
| Versão B | Espera ponderada −23,70%; distância +16,73%; mesas atrasadas de 350 para 135 (−61,43%) |

Observação: o algoritmo é estocástico e limitado por tempo, então rodar em outra máquina pode dar valores um pouco diferentes.

## Limites conhecidos

A antiguidade dos pedidos na versão B é **sintética** (ordem numérica das mesas), porque as instâncias da literatura não trazem essa informação. A comparação com outros trabalhos é apenas indicativa (máquinas, linguagens e tempos diferentes).

## Autores

- Carlos Henrique Lima
- Suzane Gomes Estremadoiro

Instituto Federal de Minas Gerais, Campus São João Evangelista.

## Como citar

```
LIMA, C. H.; ESTREMADOIRO, S. G. Roteamento de garçons para entrega de pedidos em
restaurantes: versões clássica e com prioridade resolvidas por VNS. In: Simpósio
Brasileiro de Pesquisa Operacional (SBPO), 58., 2026, Belo Horizonte.
```

> Confira os dados da citação (edição, local e páginas) quando os anais forem publicados.

## Licença

Escolha uma licença antes de tornar o repositório público (por exemplo, MIT) e adicione o arquivo `LICENSE`.
