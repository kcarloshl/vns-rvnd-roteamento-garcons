#!/usr/bin/env python3
"""Gera as linhas das Tabelas 1 e 2 do artigo (LaTeX) e as estatisticas citadas no texto,
a partir de resultados_versao_a.csv e resultados_versao_b.csv.
Uso: python3 gerar_tabelas.py [pasta_dos_csv]   (cria tabela1_linhas.tex e tabela2_linhas.tex)"""
import csv, sys, os, statistics as st

pasta = sys.argv[1] if len(sys.argv) > 1 else "."
BKS = dict(zip("A-n32-k5 A-n33-k5 A-n33-k6 A-n34-k5 A-n36-k5 A-n37-k5 A-n37-k6 A-n38-k5 A-n39-k5 A-n39-k6 A-n44-k6 A-n45-k6 A-n45-k7 A-n46-k7 A-n48-k7 A-n53-k7 A-n54-k7 A-n55-k9 A-n60-k9 A-n61-k9 A-n62-k8 A-n63-k9 A-n63-k10 A-n64-k9 A-n65-k9 A-n69-k9 A-n80-k10".split(),
    [784,661,742,778,799,669,949,730,822,833,937,944,1146,914,1073,1010,1167,1073,1354,1034,1288,1616,1314,1401,1174,1159,1763]))
# AG com seis ilhas (Oliveira e Resendo, 2024, Tabela 3): (melhor, media)
AG = {"A-n34-k5": (778, 788.4), "A-n39-k5": (822, 842.7), "A-n45-k6": (1010, 1073.4)}

def v(x, d=2):  # numero com virgula decimal
    return f"{x:.{d}f}".replace(".", ",")

ler = lambda f: list(csv.DictReader(open(os.path.join(pasta, f), encoding="utf8"), delimiter=";"))
A, B = ler("resultados_versao_a.csv"), ler("resultados_versao_b.csv")

t1, t2 = [], []
gv, gb, ga, tt = [], [], [], []
for a in A:
    n = a["instancia"]; b = BKS[n]
    vmp, best, med, t = float(a["custo_vmp"]), float(a["melhor_vns"]), float(a["media_vns"]), float(a["tempo_medio_melhor_s"])
    g1, g2, g3 = 100*(vmp-b)/b, 100*(best-b)/b, 100*(med-b)/b
    gv.append(g1); gb.append(g2); ga.append(g3); tt.append(t)
    bs = f"{best:.0f}" if best != b else f"\\textbf{{{best:.0f}}}"
    ag = " & ".join(v(x, 1) if i else f"{x:.0f}" for i, x in enumerate(AG[n])) if n in AG else "-- & --"
    t1.append(f"{n} & {b} & {vmp:.0f} & {v(g1)} & {bs} & {v(g2)} & {v(med,1)} & {v(g3)} & {v(t)} & {ag} \\\\")

bestA = {a["instancia"]: float(a["melhor_vns"]) for a in A}
gvB, gaB, gmB, df, red = [], [], [], [], []
atA = atB = 0
for r in B:
    n = r["instancia"]
    fv, fa, sb, mb, dA = (float(r[k]) for k in ["custo_B_vmp","custo_B_na_sol_A","melhor_vns_B","media_vns_B","dist_A_na_melhor_B"])
    a1, a2 = int(r["atrasos_L_sol_A"]), int(r["atrasos_L_melhor_B"]); atA += a1; atB += a2
    g_v, g_a, g_m, d = 100*(fv-sb)/sb, 100*(fa-sb)/sb, 100*(mb-sb)/sb, 100*(dA-bestA[n])/bestA[n]
    gvB.append(g_v); gaB.append(g_a); gmB.append(g_m); df.append(d); red.append(100*(fa-sb)/fa)
    t2.append(f"{n} & {v(fv)} & {v(g_v)} & {v(fa)} & {v(g_a)} & {v(sb)} & {v(mb)} & {v(g_m)} & {dA:.0f} & {v(d)} & {a1} $\\to$ {a2} \\\\")

open("tabela1_linhas.tex", "w", encoding="utf8").write("\n".join(t1) + "\n")
open("tabela2_linhas.tex", "w", encoding="utf8").write("\n".join(t2) + "\n")
m = st.mean
print("== Versao A ==")
print("instancias no BKS:", sum(1 for g in gb if g == 0), "de", len(gb))
print("gap medio VMP %.2f | gap medio melhor %.2f (max %.2f) | gap medio das medias %.2f | t medio %.2f" % (m(gv), m(gb), max(gb), m(ga), m(tt)))
print("== Versao B ==")
print("gap medio VMP %.2f | gap medio sol A %.2f | gap medio das medias %.2f | aumento medio dist %.2f (min %.2f, max %.2f)" % (m(gvB), m(gaB), m(gmB), m(df), min(df), max(df)))
print("reducao media %.2f (max %.2f) | atrasos A->B: %d -> %d (reducao %.2f%%)" % (m(red), max(red), atA, atB, 100*(atA-atB)/atA))
if "K" in A[0]:
    print("== Rotas x K ==")
    for nome, lst, col in (("A", A, "rotas_melhor"), ("B", B, "rotas_melhor_B")):
        acima = [r["instancia"] for r in lst if int(r[col]) > int(r["K"])]
        abaixo = [r["instancia"] for r in lst if int(r[col]) < int(r["K"])]
        print(f"versao {nome}: melhor solucao com mais de K rotas em {len(acima)} instancias {acima}; com menos de K em {len(abaixo)} {abaixo}")
        print(f"  execucoes com mais de K rotas: {sum(int(r['execucoes_acima_K' + ('_B' if nome=='B' else '')]) for r in lst)}")
    print("tempo total maximo observado: %.2f s" % max(max(float(r["tempo_total_max_s"]) for r in A), max(float(r["tempo_total_max_B_s"]) for r in B)))