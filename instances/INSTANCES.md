# Test suite of cl2: instance catalogue

The test suite has 280 graphs: 117 in the
evaluation set and 163 held out (see the technical report, section "The test suite"). File names are kept as in their
source collections, so that every graph can be found again; the **origin** column says what the graph is.

- **family**: the classification used in the report (PACE graphs are counted by their origin).
- **omega**: clique number, proved by at least one solver; `>= k` = best clique found, optimality not proved.
- **PACE graphs** (`vc-exact_NNN`): complements of the PACE 2019 vertex-cover instances; the origin is taken from the
  organisers' selection table (github.com/daajoe/pace2019_vc_instances).  `vc-old_NNN` follow the numbering of the first
  selection round, whose table gives no deeper origin.

- **decisive technique** (evaluation set only): the technique(s) that solve the graph, from the per-technique measurements
  of the technical report (section "Which technique helps which graph"); "search core of phase 1" = colouring bound, MaxSAT
  absorption, re-colouring and compaction, present from the first version.  The held-out graphs have no development history.

## Evaluation set (117)

| graph | set | family | origin | omega | source collection | decisive technique |
|---|---|---|---|---|---|---|
| `2dc.1024-c` | evaluation | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 2dc) | 16 | provided test set | orbit pruning (v4); not reached in the final program (sequential root) |
| `2dc.2048-c` | evaluation | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 2dc) | >= 24 | provided test set | none |
| `aim-100-2-0-unsat-3` | evaluation | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 192 | CliSAT repository, aim_A | the k-partite search (v10); later also solved without them |
| `aim-50-2-0-unsat-1` | evaluation | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 96 | CliSAT repository, aim_A | racing: colour-sorted order (v8) |
| `aim-50-2-0-unsat-4` | evaluation | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 94 | CliSAT repository, aim_A | racing: colour-sorted order (v8) |
| `brock400_1` | evaluation | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 27 | CliSAT repository, dimacs | search core of phase 1 |
| `brock400_4` | evaluation | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 33 | CliSAT repository, dimacs | search core of phase 1 |
| `brock800_3` | evaluation | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 25 | provided test set | search core of phase 1 |
| `brock800_4` | evaluation | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 26 | provided test set | search core of phase 1 |
| `C250.9` | evaluation | G(n,p) | G(n,p) random graph (DIMACS C) | 44 | CliSAT repository, dimacs | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `composed-25-01-25-6` | evaluation | CSP / SAT | composed random CSP | 31 | CliSAT repository, comp | order from sequential maximum independent sets (v23) |
| `composed-75-01-02-0` | evaluation | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp | racing: colour-sorted order (v8) |
| `dsjc1000.5` | evaluation | G(n,p) | G(n,p) random graph (DIMACS DSJC) | 15 | CliSAT repository, dimacs | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `ehi-85-297-00` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-85-297-60` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-85-297-68` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-90-315-00` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-90-315-24` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-90-315-32` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `ehi-90-315-40` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B | colour-improvement stage (v20), the k-partite search (v10) |
| `ehi-90-315-60` | evaluation | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B | racing: colour-sorted order (v8), then the k-partite search (v10) |
| `evil-N138-p98-myc23x6` | evaluation | EVIL | EVIL (evil2 repository): 6 copies of myc23 | 12 | CliSAT repository, evil | partition bound from density 0.8 (v17) |
| `evil-N150-p98-s3m25x6` | evaluation | EVIL | EVIL (evil2 repository): 6 copies of s3m25 | 24 | CliSAT repository, evil | partition bound (v10) |
| `evil-N154-p98-myc11x14` | evaluation | EVIL | EVIL (evil2 repository): 14 copies of myc11 | 28 | CliSAT repository, evil | partition bound (v10) |
| `evil-N180-p98-chv12x15` | evaluation | EVIL | EVIL (evil2 repository): 15 copies of chv12 | 30 | CliSAT repository, evil | partition bound (v10) |
| `evil-N184-p98-myc23x8` | evaluation | EVIL | EVIL (evil2 repository): 8 copies of myc23 | 16 | CliSAT repository, evil | partition bound from density 0.8 (v17) |
| `evil-N200-p98-s3m25x8` | evaluation | EVIL | EVIL (evil2 repository): 8 copies of s3m25 | 32 | CliSAT repository, evil | partition bound (v10) |
| `evil-N230-p98-myc23x10` | evaluation | EVIL | EVIL (evil2 repository): 10 copies of myc23 | 20 | CliSAT repository, evil | partition bound (v10) |
| `evil-N330-p98-myc11x30` | evaluation | EVIL | EVIL (evil2 repository): 30 copies of myc11 | 60 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N345-p98-myc23x15` | evaluation | EVIL | EVIL (evil2 repository): 15 copies of myc23 | 30 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N360-p98-chv12x30` | evaluation | EVIL | EVIL (evil2 repository): 30 copies of chv12 | 60 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N375-p98-s3m25x15` | evaluation | EVIL | EVIL (evil2 repository): 15 copies of s3m25 | 60 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N440-p98-myc11x40` | evaluation | EVIL | EVIL (evil2 repository): 40 copies of myc11 | 80 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N460-p98-myc23x20` | evaluation | EVIL | EVIL (evil2 repository): 20 copies of myc23 | 40 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N480-p98-chv12x40` | evaluation | EVIL | EVIL (evil2 repository): 40 copies of chv12 | 80 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N500-p98-s3m25x20` | evaluation | EVIL | EVIL (evil2 repository): 20 copies of s3m25 | 80 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N550-p98-myc11x50` | evaluation | EVIL | EVIL (evil2 repository): 50 copies of myc11 | 100 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N575-p98-myc23x25` | evaluation | EVIL | EVIL (evil2 repository): 25 copies of myc23 | 50 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N625-p98-s3m25x25` | evaluation | EVIL | EVIL (evil2 repository): 25 copies of s3m25 | 100 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N660-p98-myc11x60` | evaluation | EVIL | EVIL (evil2 repository): 60 copies of myc11 | 120 | evil-big (evil2 repository) | partition bound with refinement (v10) |
| `evil-N690-p98-myc23x30` | evaluation | EVIL | EVIL (evil2 repository): 30 copies of myc23 | 60 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N720-p98-chv12x60` | evaluation | EVIL | EVIL (evil2 repository): 60 copies of chv12 | 120 | evil-big (evil2 repository) | partition bound (v10) |
| `evil-N750-p98-s3m25x30` | evaluation | EVIL | EVIL (evil2 repository): 30 copies of s3m25 | 120 | evil-big (evil2 repository) | partition bound (v10) and partition local search (v19) |
| `geometric-50-20-d4-75-52` | evaluation | CSP / SAT | geometric random CSP | 49 | CliSAT repository, geom | unary nogoods of the finder (v33) |
| `keller5` | evaluation | symmetric / codes / designs | Keller graph | 27 | provided test set | colour-sorted initial order and orbit pruning |
| `keller6` | evaluation | symmetric / codes / designs | Keller graph | >= 59 | provided test set |  |
| `latin_square_10` | evaluation | symmetric / codes / designs | latin square graph | 90 | provided test set | colour-sorted initial order and orbit pruning |
| `MANN_a27` | evaluation | symmetric / codes / designs | Steiner triple problem (DIMACS MANN) | 126 | provided test set | search core of phase 1 (MaxSAT absorption, re-colouring) |
| `MANN_a45` | evaluation | symmetric / codes / designs | Steiner triple problem (DIMACS MANN) | 345 | CliSAT repository, dimacs | search core of phase 1 (MaxSAT absorption, re-colouring) |
| `MANN_a81` | evaluation | symmetric / codes / designs | Steiner triple problem (DIMACS MANN) | 1100 | provided test set | none |
| `matr-del-8` | evaluation | symmetric / codes / designs | matr-del graph (provided test set) | 30 | provided test set | search core of phase 1 (MaxSAT absorption, re-colouring) |
| `matr-del-9` | evaluation | symmetric / codes / designs | matr-del graph (provided test set) | >= 52 | provided test set | none |
| `monoton-7` | evaluation | symmetric / codes / designs | monoton graph (provided test set) | 19 | provided test set | colour-sorted initial order and orbit pruning |
| `monoton-8` | evaluation | symmetric / codes / designs | monoton graph (provided test set) | 23 | provided test set | colour-sorted initial order and orbit pruning |
| `monoton-9` | evaluation | symmetric / codes / designs | monoton graph (provided test set) | >= 28 | provided test set | none |
| `p_hat1000-1` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 10 | provided test set | search core of phase 1 |
| `p_hat1000-2` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 46 | CliSAT repository, dimacs | search core of phase 1 + sequential root (v32) |
| `p_hat1000-3` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | >= 68 | provided test set | none |
| `p_hat1500-1` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 12 | provided test set | search core of phase 1 |
| `p_hat1500-2` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 65 | provided test set | search core of phase 1 + sequential root (v32) |
| `p_hat1500-3` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | >= 94 | provided test set | none |
| `p_hat300-3` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 36 | provided test set | search core of phase 1 |
| `p_hat500-2` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 36 | provided test set | search core of phase 1 |
| `p_hat500-3` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 50 | CliSAT repository, dimacs | search core of phase 1 |
| `p_hat700-2` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 44 | provided test set | search core of phase 1 |
| `p_hat700-3` | evaluation | random, planted / generalised | generalised random graph (DIMACS p_hat) | 62 | provided test set | search core of phase 1 + sequential root (v32) |
| `qcp-15-120-13_X2` | evaluation | CSP / SAT | quasigroup completion, order 15 | 224 | CliSAT repository, lat_A | class families and matching propagation (v26) |
| `rand-2-23-23-253-131-0` | evaluation | CSP / SAT | random binary CSP, model RB: 23 variables, domain 23 | 22 | CliSAT repository, B | the k-partite search (v10) |
| `rand-2-24-24-276-139-4` | evaluation | CSP / SAT | random binary CSP, model RB: 24 variables, domain 24 | 23 | CliSAT repository, B | the k-partite search (v10) |
| `rand-2-25-25-300-147-0` | evaluation | CSP / SAT | random binary CSP, model RB: 25 variables, domain 25 | 24 | CliSAT repository, B | the k-partite search (v10) |
| `rand-2-30-15-306-230-49` | evaluation | CSP / SAT | random binary CSP, model RB: 30 variables, domain 15 | 29 | CliSAT repository, RB2 | the k-partite search (v10) |
| `rand-2-40-16-250-035-68` | evaluation | CSP / SAT | random binary CSP, model RB: 40 variables, domain 16 | 39 | CliSAT repository, D_A | the k-partite search (v10) |
| `rand-2-40-19-443-230-09` | evaluation | CSP / SAT | random binary CSP, model RB: 40 variables, domain 19 | 39 | CliSAT repository, RB2 | the k-partite search (v10) |
| `rand-2-40-8-753-010-04` | evaluation | CSP / SAT | random binary CSP, model RB: 40 variables, domain 8 | 39 | CliSAT repository, D_A | the k-partite search (v10) |
| `rand-n1000-p0.2` | evaluation | G(n,p) | G(n,p) random graph | 7 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n1000-p0.3` | evaluation | G(n,p) | G(n,p) random graph | 10 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n1000-p0.4` | evaluation | G(n,p) | G(n,p) random graph | 12 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n1000-p0.5` | evaluation | G(n,p) | G(n,p) random graph | 15 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n1000-p0.6` | evaluation | G(n,p) | G(n,p) random graph | 19 | provided test set | none |
| `rand-n200-p0.9` | evaluation | G(n,p) | G(n,p) random graph | 44 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n300-p0.7` | evaluation | G(n,p) | G(n,p) random graph | 20 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n300-p0.8` | evaluation | G(n,p) | G(n,p) random graph | 28 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n300-p0.9` | evaluation | G(n,p) | G(n,p) random graph | 48 | provided test set | none |
| `rand-n500-p0.5` | evaluation | G(n,p) | G(n,p) random graph | 13 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n500-p0.6` | evaluation | G(n,p) | G(n,p) random graph | 17 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n500-p0.7` | evaluation | G(n,p) | G(n,p) random graph | 23 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n500-p0.8` | evaluation | G(n,p) | G(n,p) random graph | >= 32 | provided test set | none |
| `rand-n800-p0.3` | evaluation | G(n,p) | G(n,p) random graph | 9 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n800-p0.4` | evaluation | G(n,p) | G(n,p) random graph | 12 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n800-p0.5` | evaluation | G(n,p) | G(n,p) random graph | 14 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n800-p0.6` | evaluation | G(n,p) | G(n,p) random graph | 19 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n800-p0.7` | evaluation | G(n,p) | G(n,p) random graph | >= 25 | provided test set | none |
| `rand-n900-p0.3` | evaluation | G(n,p) | G(n,p) random graph | 9 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n900-p0.4` | evaluation | G(n,p) | G(n,p) random graph | 12 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n900-p0.5` | evaluation | G(n,p) | G(n,p) random graph | 15 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `rand-n900-p0.6` | evaluation | G(n,p) | G(n,p) random graph | 19 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `san1000` | evaluation | random, planted / generalised | random graph with a planted clique (DIMACS san) | 15 | CliSAT repository, dimacs | search core of phase 1 |
| `sanr200_0.9` | evaluation | G(n,p) | G(n,p) random graph (DIMACS sanr) | 42 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `sanr400_0.7` | evaluation | G(n,p) | G(n,p) random graph (DIMACS sanr) | 21 | provided test set | search core of phase 1 (colouring bound, MaxSAT absorption, re-colouring, compaction); nothing later |
| `vc-exact_016` | evaluation | CSP / SAT | PACE 2019 no. 016: SAT formula as independent set (gario: urqh5x5) | 25 | CliSAT repository, vc | search core of phase 1 (1.6 times faster from phase 2) |
| `vc-exact_033` | evaluation | CSP / SAT | PACE 2019 no. 033: graph colouring as SAT (SATLIB flat graph flat50-606), SAT to vertex cover | 1685 | CliSAT repository, vc_B2 | complement kernel (v34); before: sparse mode of the k-partite search (v27) |
| `vc-exact_038` | evaluation | real networks | PACE 2019 no. 038: Facebook ego network | 181 | CliSAT repository, vc | complement kernel (v34) |
| `vc-exact_039` | evaluation | CSP / SAT | PACE 2019 no. 039: graph colouring as SAT (SATLIB flat graph flat75-52), SAT to vertex cover | 2595 | CliSAT repository, vc_B1 | complement kernel (v34) |
| `vc-exact_041` | evaluation | CSP / SAT | PACE 2019 no. 041: ASP horn backdoor of a random logic program (lp.200.01400.1) | 61 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_043` | evaluation | CSP / SAT | PACE 2019 no. 043: SAT formula as independent set (gario: aim-200-6_0-yes1-2) | 61 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_046` | evaluation | CSP / SAT | PACE 2019 no. 046: SAT formula as independent set (gario: aim-200-6_0-yes1-3) | 63 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_050` | evaluation | CSP / SAT | PACE 2019 no. 050: ASP horn backdoor of a random logic program (lp.200.01400.15) | 60 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_051` | evaluation | CSP / SAT | PACE 2019 no. 051: ASP horn backdoor of a random logic program (lp.200.01500.17) | 60 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_054` | evaluation | CSP / SAT | PACE 2019 no. 054: ASP horn backdoor of a random logic program (lp.200.01300.11) | 63 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_060` | evaluation | CSP / SAT | PACE 2019 no. 060: ASP horn backdoor of a random logic program (lp.200.01500.18) | 59 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_062` | evaluation | CSP / SAT | PACE 2019 no. 062: ASP horn backdoor of a random logic program (lp.200.01600.19) | 58 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_067` | evaluation | CSP / SAT | PACE 2019 no. 067: ASP horn backdoor of a random logic program (lp.200.01600.27) | 57 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_081` | evaluation | CSP / SAT | PACE 2019 no. 081: ASP horn backdoor of a random logic program (lp.200.01500.14) | 58 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_083` | evaluation | CSP / SAT | PACE 2019 no. 083: ASP horn backdoor of a random logic program (lp.200.01600.14) | 56 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_091` | evaluation | CSP / SAT | PACE 2019 no. 091: ASP horn backdoor of a random logic program (lp.200.01600.11) | 55 | CliSAT repository, vc | search core of phase 1; later versions add only their start-up |
| `vc-exact_094` | evaluation | CSP / SAT | PACE 2019 no. 094: random 3-SAT, SAT competition 2018 (fla-barthel-400-3), SAT to vertex cover | 2120 | CliSAT repository, vc_B1 | none |
| `vc-exact_142` | evaluation | CSP / SAT | PACE 2019 no. 142: uniform random 3-SAT (SATLIB uf200-012), SAT to vertex cover | 1060 | CliSAT repository, vc | finder budget 20 % of the limit (v29) |

## Held-out set (163)

| graph | set | family | origin | omega | source collection |
|---|---|---|---|---|---|
| `1-FullIns_3.col-3c4-col` | held-out | colouring reduction | colouring of 1-FullIns_3 with 3 colours as a clique problem, type 4 | 25 | commissioner's collection, col |
| `1-FullIns_4.col-4c4-col` | held-out | colouring reduction | colouring of 1-FullIns_4 with 4 colours as a clique problem, type 4 | 89 | commissioner's collection, col |
| `1-FullIns_5.col-5c4-col.clqx` | held-out | colouring reduction | colouring of 1-FullIns_5 with 5 colours as a clique problem, type 4, reduced | 63 | commissioner's collection, col |
| `1-Insertions_4.col-4c4-col` | held-out | colouring reduction | colouring of 1-Insertions_4 with 4 colours as a clique problem, type 4 | 66 | commissioner's collection, col |
| `1-Insertions_4.col-4c4-col.clqx` | held-out | colouring reduction | colouring of 1-Insertions_4 with 4 colours as a clique problem, type 4, reduced | 34 | commissioner's collection, col |
| `1-Insertions_5.col-5c4-col.clqx` | held-out | colouring reduction | colouring of 1-Insertions_5 with 5 colours as a clique problem, type 4, reduced | >= 124 | commissioner's collection, col |
| `1dc.1024-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1dc) | >= 94 | commissioner's collection, oeis |
| `1dc.128-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1dc) | 16 | commissioner's collection, oeis |
| `1dc.64-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1dc) | 10 | commissioner's collection, oeis |
| `1et.1024-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1et) | >= 171 | commissioner's collection, oeis |
| `1et.128-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1et) | 28 | commissioner's collection, oeis |
| `1et.256-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1et) | 50 | commissioner's collection, oeis |
| `1tc.1024-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1tc) | >= 196 | commissioner's collection, oeis |
| `1tc.256-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1tc) | 63 | commissioner's collection, oeis |
| `1tc.512-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1tc) | 110 | commissioner's collection, oeis |
| `1zc.256-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1zc) | 36 | commissioner's collection, oeis |
| `1zc.512-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 1zc) | >= 62 | commissioner's collection, oeis |
| `2-FullIns_5.col-6c4-col.clqx` | held-out | colouring reduction | colouring of 2-FullIns_5 with 6 colours as a clique problem, type 4, reduced | >= 199 | commissioner's collection, col |
| `2dc.256-c` | held-out | symmetric / codes / designs | error-correcting code graph (OEIS A265032 family 2dc) | 7 | commissioner's collection, oeis |
| `3-FullIns_3.col-5c4-col` | held-out | colouring reduction | colouring of 3-FullIns_3 with 5 colours as a clique problem, type 4 | 74 | commissioner's collection, col |
| `3-FullIns_4.col-6c4-col.clqx` | held-out | colouring reduction | colouring of 3-FullIns_4 with 6 colours as a clique problem, type 4, reduced | 50 | commissioner's collection, col |
| `3-Insertions_3.col-3c4-col` | held-out | colouring reduction | colouring of 3-Insertions_3 with 3 colours as a clique problem, type 4 | 54 | commissioner's collection, col |
| `3-Insertions_4.col-4c4-col.clqx` | held-out | colouring reduction | colouring of 3-Insertions_4 with 4 colours as a clique problem, type 4, reduced | >= 217 | commissioner's collection, col |
| `4-FullIns_3.col-6c4-col` | held-out | colouring reduction | colouring of 4-FullIns_3 with 6 colours as a clique problem, type 4 | 107 | commissioner's collection, col |
| `4-FullIns_4.col-7c4-col.clqx` | held-out | colouring reduction | colouring of 4-FullIns_4 with 7 colours as a clique problem, type 4, reduced | 89 | commissioner's collection, col |
| `4-Insertions_3.col-3c4-col` | held-out | colouring reduction | colouring of 4-Insertions_3 with 3 colours as a clique problem, type 4 | 77 | commissioner's collection, col |
| `4-Insertions_4.col-4c4-col.clqx` | held-out | colouring reduction | colouring of 4-Insertions_4 with 4 colours as a clique problem, type 4, reduced | >= 381 | commissioner's collection, col |
| `5-FullIns_3.col-7c4-col` | held-out | colouring reduction | colouring of 5-FullIns_3 with 7 colours as a clique problem, type 4 | 146 | commissioner's collection, col |
| `5-FullIns_4.col-8c4-col.clqx` | held-out | colouring reduction | colouring of 5-FullIns_4 with 8 colours as a clique problem, type 4, reduced | 130 | commissioner's collection, col |
| `aim-100-1-6-unsat-1` | held-out | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 156 | CliSAT repository, aim_A |
| `aim-100-1-6-unsat-3` | held-out | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 151 | CliSAT repository, aim_A |
| `aim-100-2-0-unsat-2` | held-out | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 191 | CliSAT repository, aim_A |
| `brick-42` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 7x7x7 box | >= 41 | commissioner's collection, brick |
| `brick-5x5x5` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x5x5 box | 14 | commissioner's collection, brick |
| `brick-5x5x6` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x5x6 box | 18 | commissioner's collection, brick |
| `brick-5x5x7` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x5x7 box | 20 | commissioner's collection, brick |
| `brick-5x6x6` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x6x6 box | 22 | commissioner's collection, brick |
| `brick-5x6x7` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x6x7 box | 25 | commissioner's collection, brick |
| `brick-5x7x7` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 5x7x7 box | 29 | commissioner's collection, brick |
| `brick-6x6x7` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 6x6x7 box | 31 | commissioner's collection, brick |
| `brick-6x7x7` | held-out | symmetric / codes / designs | packing of 1x2x4 bricks into a 6x7x7 box | 36 | commissioner's collection, brick |
| `brock400_2` | held-out | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 29 | CliSAT repository, dimacs |
| `brock400_3` | held-out | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 31 | CliSAT repository, dimacs |
| `brock800_1` | held-out | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 23 | CliSAT repository, dimacs |
| `brock800_2` | held-out | random, planted / generalised | random graph with a hidden clique (DIMACS brock) | 24 | CliSAT repository, dimacs |
| `C1000.9` | held-out | G(n,p) | G(n,p) random graph (DIMACS C) | >= 68 | CliSAT repository, dimacs |
| `C2000.5` | held-out | G(n,p) | G(n,p) random graph (DIMACS C) | >= 16 | CliSAT repository, dimacs |
| `C2000.9` | held-out | G(n,p) | G(n,p) random graph (DIMACS C) | >= 76 | CliSAT repository, dimacs |
| `C4000.5` | held-out | G(n,p) | G(n,p) random graph (DIMACS C) | >= 18 | CliSAT repository, dimacs |
| `C500.9` | held-out | G(n,p) | G(n,p) random graph (DIMACS C) | >= 57 | CliSAT repository, dimacs |
| `composed-25-01-40-6` | held-out | CSP / SAT | composed random CSP | 31 | CliSAT repository, comp |
| `dsjc1000.1` | held-out | G(n,p) | G(n,p) random graph (DIMACS DSJC) | 6 | CliSAT repository, dimacs |
| `dsjc1000.9` | held-out | G(n,p) | G(n,p) random graph (DIMACS DSJC) | >= 67 | CliSAT repository, dimacs |
| `dsjc500.5` | held-out | G(n,p) | G(n,p) random graph (DIMACS DSJC) | 13 | CliSAT repository, dimacs |
| `dsjc500.9` | held-out | G(n,p) | G(n,p) random graph (DIMACS DSJC) | >= 56 | CliSAT repository, dimacs |
| `ehi-85-297-12` | held-out | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-44` | held-out | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-76` | held-out | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-90-315-76` | held-out | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-84` | held-out | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `evil-N120-p98-chv12x10` | held-out | EVIL | EVIL (evil2 repository): 10 copies of chv12 | 20 | CliSAT repository, evil |
| `evil-N121-p98-myc11x11` | held-out | EVIL | EVIL (evil2 repository): 11 copies of myc11 | 22 | CliSAT repository, evil |
| `evil-N125-p98-s3m25x5` | held-out | EVIL | EVIL (evil2 repository): 5 copies of s3m25 | 20 | CliSAT repository, evil |
| `evil-N187-p98-myc11x17` | held-out | EVIL | EVIL (evil2 repository): 17 copies of myc11 | 34 | CliSAT repository, evil |
| `evil-N220-p98-myc11x20` | held-out | EVIL | EVIL (evil2 repository): 20 copies of myc11 | 40 | CliSAT repository, evil |
| `evil-N240-p98-chv12x20` | held-out | EVIL | EVIL (evil2 repository): 20 copies of chv12 | 40 | CliSAT repository, evil |
| `evil-N250-p98-s3m25x10` | held-out | EVIL | EVIL (evil2 repository): 10 copies of s3m25 | 40 | CliSAT repository, evil |
| `evil-N253-p98-myc11x23` | held-out | EVIL | EVIL (evil2 repository): 23 copies of myc11 | 46 | CliSAT repository, evil |
| `evil3-N170-p98-pal17x10` | held-out | EVIL | EVIL 3.0: 10 copies of pal17 | 30 | EVIL 3.0 (author) |
| `evil3-N187-p98-pal17x11` | held-out | EVIL | EVIL 3.0: 11 copies of pal17 | 33 | EVIL 3.0 (author) |
| `evil3-N192-p98-chv12x16` | held-out | EVIL | EVIL 3.0: 16 copies of chv12 | 32 | EVIL 3.0 (author) |
| `evil3-N200-p98-s3m25x8` | held-out | EVIL | EVIL 3.0: 8 copies of s3m25 | 32 | EVIL 3.0 (author) |
| `evil3-N204-p98-pal17x12` | held-out | EVIL | EVIL 3.0: 12 copies of pal17 | 36 | EVIL 3.0 (author) |
| `evil3-N209-p98-myc11x19` | held-out | EVIL | EVIL 3.0: 19 copies of myc11 | 38 | EVIL 3.0 (author) |
| `evil3-N216-p98-chv12x18` | held-out | EVIL | EVIL 3.0: 18 copies of chv12 | 36 | EVIL 3.0 (author) |
| `evil3-N221-p98-pal17x13` | held-out | EVIL | EVIL 3.0: 13 copies of pal17 | >= 39 | EVIL 3.0 (author) |
| `evil3-N225-p98-s3m25x9` | held-out | EVIL | EVIL 3.0: 9 copies of s3m25 | 36 | EVIL 3.0 (author) |
| `evil3-N231-p98-myc11x21` | held-out | EVIL | EVIL 3.0: 21 copies of myc11 | 42 | EVIL 3.0 (author) |
| `evil3-N240-p98-chv12x20` | held-out | EVIL | EVIL 3.0: 20 copies of chv12 | 40 | EVIL 3.0 (author) |
| `evil3-N250-p98-s3m25x10` | held-out | EVIL | EVIL 3.0: 10 copies of s3m25 | 40 | EVIL 3.0 (author) |
| `evil3-N253-p98-myc11x23` | held-out | EVIL | EVIL 3.0: 23 copies of myc11 | 46 | EVIL 3.0 (author) |
| `evil3-N264-p98-chv12x22` | held-out | EVIL | EVIL 3.0: 22 copies of chv12 | >= 44 | EVIL 3.0 (author) |
| `evil3-N275-p98-myc11x25` | held-out | EVIL | EVIL 3.0: 25 copies of myc11 | >= 50 | EVIL 3.0 (author) |
| `evil3-N275-p98-s3m25x11` | held-out | EVIL | EVIL 3.0: 11 copies of s3m25 | >= 44 | EVIL 3.0 (author) |
| `games120.col-8c4-col` | held-out | colouring reduction | colouring of games120 with 8 colours as a clique problem, type 4 | 112 | commissioner's collection, col |
| `games120.col-8c4-col.clqx` | held-out | colouring reduction | colouring of games120 with 8 colours as a clique problem, type 4, reduced | 110 | commissioner's collection, col |
| `hamming10-4` | held-out | symmetric / codes / designs | Hamming code graph (DIMACS) | >= 40 | CliSAT repository, dimacs |
| `hamming6-4` | held-out | symmetric / codes / designs | Hamming code graph (DIMACS) | 4 | CliSAT repository, dimacs |
| `huck.col-10c4-col` | held-out | colouring reduction | colouring of huck with 10 colours as a clique problem, type 4 | 63 | commissioner's collection, col |
| `jean.col-9c4-col` | held-out | colouring reduction | colouring of jean with 9 colours as a clique problem, type 4 | 74 | commissioner's collection, col |
| `johnson-10-4-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 10, weight 4, Hamming distance at least 3 (i.e. 4) | 30 | commissioner's collection, johnson |
| `johnson-11-3-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 11, weight 3, Hamming distance at least 3 (i.e. 4) | 17 | commissioner's collection, johnson |
| `johnson-11-4-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 11, weight 4, Hamming distance at least 3 (i.e. 4) | >= 35 | CliSAT repository, dimacs |
| `johnson-11-5-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 11, weight 5, Hamming distance at least 3 (i.e. 4) | 66 | commissioner's collection, johnson |
| `johnson-12-4-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 12, weight 4, Hamming distance at least 3 (i.e. 4) | >= 51 | commissioner's collection, johnson |
| `johnson-12-5-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 12, weight 5, Hamming distance at least 3 (i.e. 4) | >= 80 | commissioner's collection, johnson |
| `johnson-12-6-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 12, weight 6, Hamming distance at least 3 (i.e. 4) | >= 132 | commissioner's collection, johnson |
| `johnson-13-4-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 13, weight 4, Hamming distance at least 3 (i.e. 4) | >= 63 | commissioner's collection, johnson |
| `johnson-13-5-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 13, weight 5, Hamming distance at least 3 (i.e. 4) | >= 123 | commissioner's collection, johnson |
| `johnson-13-6-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 13, weight 6, Hamming distance at least 3 (i.e. 4) | >= 160 | commissioner's collection, johnson |
| `johnson-14-6-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 14, weight 6, Hamming distance at least 3 (i.e. 4) | >= 249 | commissioner's collection, johnson |
| `johnson-7-4-3` | held-out | symmetric / codes / designs | constant-weight binary code: length 7, weight 4, Hamming distance at least 3 (i.e. 4) | 7 | commissioner's collection, johnson |
| `johnson-9-6-5` | held-out | symmetric / codes / designs | constant-weight binary code: length 9, weight 6, Hamming distance at least 5 (i.e. 6) | 3 | commissioner's collection, johnson |
| `johnson32-2-4` | held-out | symmetric / codes / designs | Johnson graph (DIMACS) | 16 | CliSAT repository, dimacs |
| `johnson8-2-4` | held-out | symmetric / codes / designs | Johnson graph (DIMACS) | 4 | CliSAT repository, dimacs |
| `keller3.clq-4c1-col` | held-out | colouring reduction | colouring of keller3 with 4 colours as a clique problem, type 1 | 32 | colouring encodings, second set (commissioner) |
| `keller3.clq-4c3-col` | held-out | colouring reduction | colouring of keller3 with 4 colours as a clique problem, type 3 | 36 | colouring encodings, second set (commissioner) |
| `keller4` | held-out | symmetric / codes / designs | Keller graph | 11 | CliSAT repository, dimacs |
| `keller4.clq-4c1-col` | held-out | colouring reduction | colouring of keller4 with 4 colours as a clique problem, type 1 | 57 | colouring encodings, second set (commissioner) |
| `keller4.clq-4c3-col` | held-out | colouring reduction | colouring of keller4 with 4 colours as a clique problem, type 3 | 61 | colouring encodings, second set (commissioner) |
| `keller4.clq-5c1-col` | held-out | colouring reduction | colouring of keller4 with 5 colours as a clique problem, type 1 | 71 | colouring encodings, second set (commissioner) |
| `keller4.clq-5c3-col` | held-out | colouring reduction | colouring of keller4 with 5 colours as a clique problem, type 3 | >= 76 | colouring encodings, second set (commissioner) |
| `keller4.clq-6c1-col` | held-out | colouring reduction | colouring of keller4 with 6 colours as a clique problem, type 1 | >= 83 | colouring encodings, second set (commissioner) |
| `keller4.clq-6c3-col` | held-out | colouring reduction | colouring of keller4 with 6 colours as a clique problem, type 3 | >= 88 | colouring encodings, second set (commissioner) |
| `MANN_a9` | held-out | symmetric / codes / designs | Steiner triple problem (DIMACS MANN) | 16 | CliSAT repository, dimacs |
| `mug88_1.col-3c4-col` | held-out | colouring reduction | colouring of mug88_1 with 3 colours as a clique problem, type 4 | 84 | commissioner's collection, col |
| `myciel5.col-5c4-col` | held-out | colouring reduction | colouring of myciel5 with 5 colours as a clique problem, type 4 | 47 | commissioner's collection, col |
| `myciel6.col-4c1-col` | held-out | colouring reduction | colouring of myciel6 with 4 colours as a clique problem, type 1 | 89 | colouring encodings, second set (commissioner) |
| `myciel6.col-4c3-col` | held-out | colouring reduction | colouring of myciel6 with 4 colours as a clique problem, type 3 | 93 | colouring encodings, second set (commissioner) |
| `myciel6.col-6c4-col` | held-out | colouring reduction | colouring of myciel6 with 6 colours as a clique problem, type 4 | >= 96 | commissioner's collection, col |
| `myciel6.col-6c4-col.clqx` | held-out | colouring reduction | colouring of myciel6 with 6 colours as a clique problem, type 4, reduced | 51 | commissioner's collection, col |
| `myciel7.col-3c1-col` | held-out | colouring reduction | colouring of myciel7 with 3 colours as a clique problem, type 1 | 167 | colouring encodings, second set (commissioner) |
| `myciel7.col-3c3-col` | held-out | colouring reduction | colouring of myciel7 with 3 colours as a clique problem, type 3 | 170 | colouring encodings, second set (commissioner) |
| `myciel7.col-4c1-col` | held-out | colouring reduction | colouring of myciel7 with 4 colours as a clique problem, type 1 | 179 | colouring encodings, second set (commissioner) |
| `myciel7.col-4c3-col` | held-out | colouring reduction | colouring of myciel7 with 4 colours as a clique problem, type 3 | 183 | colouring encodings, second set (commissioner) |
| `myciel7.col-5c1-col` | held-out | colouring reduction | colouring of myciel7 with 5 colours as a clique problem, type 1 | >= 185 | colouring encodings, second set (commissioner) |
| `myciel7.col-5c3-col` | held-out | colouring reduction | colouring of myciel7 with 5 colours as a clique problem, type 3 | >= 189 | colouring encodings, second set (commissioner) |
| `myciel7.col-6c4-col` | held-out | colouring reduction | colouring of myciel7 with 6 colours as a clique problem, type 4 | >= 190 | commissioner's collection, col |
| `p_hat700-1` | held-out | random, planted / generalised | generalised random graph (DIMACS p_hat) | 11 | CliSAT repository, dimacs |
| `qcp-20-187-14_X2` | held-out | CSP / SAT | quasigroup completion, order 20 | 399 | CliSAT repository, lat_B3 |
| `queen8_8.col-8c4-col` | held-out | colouring reduction | colouring of queen8_8 with 8 colours as a clique problem, type 4 | 54 | commissioner's collection, col |
| `queen8_8.col-8c4-col.clqx` | held-out | colouring reduction | colouring of queen8_8 with 8 colours as a clique problem, type 4, reduced | 54 | commissioner's collection, col |
| `queen9_9.col-9c4-col.clqx` | held-out | colouring reduction | colouring of queen9_9 with 9 colours as a clique problem, type 4, reduced | >= 69 | commissioner's collection, col |
| `rand-2-26-26-325-155-0` | held-out | CSP / SAT | random binary CSP, model RB: 26 variables, domain 26 | 25 | CliSAT repository, B |
| `rand-2-26-26-325-155-6` | held-out | CSP / SAT | random binary CSP, model RB: 26 variables, domain 26 | 25 | CliSAT repository, B |
| `rand-2-27-27-351-163-8` | held-out | CSP / SAT | random binary CSP, model RB: 27 variables, domain 27 | 26 | CliSAT repository, B |
| `rand-2-40-11-414-020-28` | held-out | CSP / SAT | random binary CSP, model RB: 40 variables, domain 11 | 39 | CliSAT repository, D_A |
| `rand-2-40-25-180-050-64` | held-out | CSP / SAT | random binary CSP, model RB: 40 variables, domain 25 | 39 | CliSAT repository, D_A |
| `rand-2-40-40-135-065-76` | held-out | CSP / SAT | random binary CSP, model RB: 40 variables, domain 40 | 39 | CliSAT repository, D_A |
| `san400_0.7_3` | held-out | random, planted / generalised | random graph with a planted clique (DIMACS san) | 22 | CliSAT repository, dimacs |
| `vc-exact_007` | held-out | real networks | PACE 2019 no. 007: transit network (TransLink, Vancouver) | 4397 | commissioner's collection, vc-pace |
| `vc-exact_011` | held-out | real networks | PACE 2019 no. 011: co-authorship network (ca-HepTh) | 4896 | commissioner's collection, vc-pace |
| `vc-exact_034` | held-out | CSP / SAT | PACE 2019 no. 034: uniform random 3-SAT (SATLIB uf100-0270), SAT to vertex cover | 530 | CliSAT repository, vc |
| `vc-exact_131` | held-out | CSP / SAT | PACE 2019 no. 131: uniform random 3-SAT (SATLIB uf200-04), SAT to vertex cover | 1060 | CliSAT repository, vc |
| `vc-exact_168` | held-out | CSP / SAT | PACE 2019 no. 168: uniform random 3-SAT (SATLIB uf200-089), SAT to vertex cover | 1060 | CliSAT repository, vc |
| `vc-exact_175` | held-out | CSP / SAT | PACE 2019 no. 175: random 3-SAT, SAT competition 2018 (fla-komb-200-1), SAT to vertex cover | 1241 | commissioner's collection, vc-pace |
| `vc-exact_177` | held-out | CSP / SAT | PACE 2019 no. 177: random 3-SAT, SAT competition 2018 (fla-barthel-340-5), SAT to vertex cover | 1802 | commissioner's collection, vc-pace |
| `vc-exact_189` | held-out | CSP / SAT | PACE 2019 no. 189: random 3-SAT, SAT competition 2018 (fla-qhid-400-2), SAT to vertex cover | >= 2589 | commissioner's collection, vc-pace |
| `vc-exact_191` | held-out | CSP / SAT | PACE 2019 no. 191: random 3-SAT, SAT competition 2018 (fla-komb-260-2), SAT to vertex cover | 1613 | commissioner's collection, vc-pace |
| `vc-old_017` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 34 | commissioner's collection, vc-pace |
| `vc-old_019` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 36 | commissioner's collection, vc-pace |
| `vc-old_027` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 63 | commissioner's collection, vc-pace |
| `vc-old_033` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 28 | commissioner's collection, vc-pace |
| `vc-old_035` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 36 | commissioner's collection, vc-pace |
| `vc-old_051` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 64 | commissioner's collection, vc-pace |
| `vc-old_053` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 55 | commissioner's collection, vc-pace |
| `vc-old_055` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | >= 71 | commissioner's collection, vc-pace |
| `vc-old_057` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 64 | commissioner's collection, vc-pace |
| `vc-old_059` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 55 | commissioner's collection, vc-pace |
| `vc-old_061` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 72 | commissioner's collection, vc-pace |
| `vc-old_187` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 1636 | commissioner's collection, vc-pace |
| `vc-old_193` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 762 | commissioner's collection, vc-pace |
| `vc-old_197` | held-out | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 895 | commissioner's collection, vc-pace |

## Removed from the test suite (118)

Measured, but not counted; the reason is given in the set column.

| graph | set | family | origin | omega | source collection |
|---|---|---|---|---|---|
| `aim-100-1-6-unsat-2` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 149 | CliSAT repository, aim_A |
| `aim-100-1-6-unsat-4` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 156 | CliSAT repository, aim_A |
| `aim-100-2-0-unsat-1` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 195 | CliSAT repository, aim_A |
| `aim-100-2-0-unsat-4` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 100 variables, unsatisfiable (SATLIB), as a CSP | 190 | CliSAT repository, aim_A |
| `aim-100-6-0-sat-1` | evaluation set, BHOSLIB property | CSP / SAT | SAT instance aim, 100 variables, satisfiable (SATLIB), as a CSP | 559 | CliSAT repository, aim_B |
| `aim-100-6-0-sat-2` | evaluation set, BHOSLIB property | CSP / SAT | SAT instance aim, 100 variables, satisfiable (SATLIB), as a CSP | 559 | CliSAT repository, aim_B |
| `aim-100-6-0-sat-3` | evaluation set, BHOSLIB property | CSP / SAT | SAT instance aim, 100 variables, satisfiable (SATLIB), as a CSP | 561 | CliSAT repository, aim_B |
| `aim-50-1-6-unsat-1` | evaluation set, 2 s rule | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 68 | CliSAT repository, aim_A |
| `aim-50-1-6-unsat-2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 76 | CliSAT repository, aim_A |
| `aim-50-1-6-unsat-3` | evaluation set, 2 s rule | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 69 | CliSAT repository, aim_A |
| `aim-50-1-6-unsat-4` | evaluation set, 2 s rule | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 75 | CliSAT repository, aim_A |
| `aim-50-2-0-unsat-2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 93 | CliSAT repository, aim_A |
| `aim-50-2-0-unsat-3` | evaluation set, 2 s rule | CSP / SAT | SAT instance aim, 50 variables, unsatisfiable (SATLIB), as a CSP | 91 | CliSAT repository, aim_A |
| `composed-25-01-02-6` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | composed random CSP | 31 | CliSAT repository, comp |
| `composed-25-01-80-6` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | composed random CSP | 31 | CliSAT repository, comp |
| `composed-75-01-02-4` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-02-8` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-25-2` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-25-6` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-40-0` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-40-4` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-40-8` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-80-2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `composed-75-01-80-6` | evaluation set, 2 s rule | CSP / SAT | composed random CSP | 82 | CliSAT repository, comp |
| `ehi-85-297-23` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-28` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-36` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-52` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-84` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-85-297-92` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 296 | CliSAT repository, ehi_A |
| `ehi-90-315-08` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-16` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-48` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-56` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-68` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `ehi-90-315-92` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | CSP benchmark ehi (unsatisfiable) | 314 | CliSAT repository, ehi_B |
| `evil-N300-p98-myc5x60` | evaluation set, 2 s rule | EVIL | EVIL (evil2 repository): 60 copies of myc5 | 120 | evil-big (evil2 repository) |
| `evil-N400-p98-myc5x80` | evaluation set, evil-big reduced | EVIL | EVIL (evil2 repository): 80 copies of myc5 | 160 | evil-big (evil2 repository) |
| `evil-N500-p98-myc5x100` | evaluation set, evil-big reduced | EVIL | EVIL (evil2 repository): 100 copies of myc5 | 200 | evil-big (evil2 repository) |
| `evil-N600-p98-myc5x120` | evaluation set, evil-big reduced | EVIL | EVIL (evil2 repository): 120 copies of myc5 | 240 | evil-big (evil2 repository) |
| `evil-N700-p98-myc5x140` | evaluation set, evil-big reduced | EVIL | EVIL (evil2 repository): 140 copies of myc5 | 280 | evil-big (evil2 repository) |
| `gen400_p0.9_55` | evaluation set, 2 s rule | random, planted / generalised | random graph with a planted clique (DIMACS gen) | 55 | CliSAT repository, dimacs |
| `gen400_p0.9_65` | evaluation set, 2 s rule | random, planted / generalised | random graph with a planted clique (DIMACS gen) | 65 | CliSAT repository, dimacs |
| `gen400_p0.9_75` | evaluation set, 2 s rule | random, planted / generalised | random graph with a planted clique (DIMACS gen) | 75 | CliSAT repository, dimacs |
| `geometric-50-20-d4-75-12` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | geometric random CSP | 49 | CliSAT repository, geom |
| `monoton-6` | evaluation set, 2 s rule | symmetric / codes / designs | monoton graph (provided test set) | 14 | provided test set |
| `p_hat300-2` | evaluation set, 2 s rule | random, planted / generalised | generalised random graph (DIMACS p_hat) | 25 | provided test set |
| `qcp-10-67-12_X2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | quasigroup completion, order 10 | 99 | CliSAT repository, lat_A |
| `qcp-15-120-05_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup completion, order 15 | 225 | CliSAT repository, lat_A |
| `qcp-20-187-02_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup completion, order 20 | 400 | CliSAT repository, lat_B3 |
| `qcp-20-187-10_X2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | quasigroup completion, order 20 | >= 397 | CliSAT repository, lat_B3 |
| `qcp-25-264-03_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup completion, order 25 | 625 | CliSAT repository, lat_B1 |
| `qcp-25-264-07_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup completion, order 25 | 625 | CliSAT repository, lat_B2 |
| `qcp-25-264-11_X2` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | quasigroup completion, order 25 | 624 | CliSAT repository, lat_B4 |
| `qwh-20-166-0_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup with holes, order 20 | 400 | CliSAT repository, lat_B3 |
| `qwh-25-235-2_X2` | evaluation set, BHOSLIB property | CSP / SAT | quasigroup with holes, order 25 | 625 | CliSAT repository, lat_B4 |
| `rand-2-23-23-253-131-6` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 23 variables, domain 23 | 22 | CliSAT repository, B |
| `rand-2-24-24-276-139-6` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 24 variables, domain 24 | 23 | CliSAT repository, B |
| `rand-2-24-24-276-139-8` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 24 variables, domain 24 | 23 | CliSAT repository, B |
| `rand-2-25-25-300-147-8` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 25 variables, domain 25 | 24 | CliSAT repository, B |
| `rand-2-26-26-325-155-4` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 26 variables, domain 26 | 25 | CliSAT repository, B |
| `rand-2-26-26-325-155-8` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 26 variables, domain 26 | 25 | CliSAT repository, B |
| `rand-2-27-27-351-163-4` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 27 variables, domain 27 | 26 | CliSAT repository, B |
| `rand-2-30-15-306-230-13` | evaluation set, 2 s rule | CSP / SAT | random binary CSP, model RB: 30 variables, domain 15 | 29 | CliSAT repository, RB2 |
| `rand-2-40-11-414-020-00` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 11 | 39 | CliSAT repository, D_A |
| `rand-2-40-16-250-035-40` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 16 | 39 | CliSAT repository, D_A |
| `rand-2-40-16-250-035-96` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 16 | 39 | CliSAT repository, D_A |
| `rand-2-40-180-84-090-52` | evaluation set, BHOSLIB property | CSP / SAT | random binary CSP, model RB: 40 variables, domain 180 | 40 | CliSAT repository, D_B2 |
| `rand-2-40-180-84-090-80` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 180 | 39 | CliSAT repository, D_B3 |
| `rand-2-40-19-443-230-33` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 19 | 39 | CliSAT repository, RB2 |
| `rand-2-40-8-753-010-60` | evaluation set, 2 s rule | CSP / SAT | random binary CSP, model RB: 40 variables, domain 8 | 39 | CliSAT repository, D_A |
| `rand-2-40-8-753-010-88` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 8 | 39 | CliSAT repository, D_A |
| `rand-2-40-80-103-080-16` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | random binary CSP, model RB: 40 variables, domain 80 | 39 | CliSAT repository, D_A |
| `rand-2-50-23-587-230-05` | held-out set, BHOSLIB property | CSP / SAT | random binary CSP, model RB: 50 variables, domain 23 | 50 | CliSAT repository, RB2 |
| `rand-2-50-23-587-230-29` | evaluation set, BHOSLIB property | CSP / SAT | random binary CSP, model RB: 50 variables, domain 23 | 50 | CliSAT repository, RB2 |
| `rand-2-50-23-587-230f-27` | held-out set, BHOSLIB property | CSP / SAT | random binary CSP, model RB: 50 variables, domain 23 | >= 49 | CliSAT repository, RB2 |
| `vc-exact_001` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 001: SAT horn backdoor (fremont) | 3574 | commissioner's collection, vc-pace |
| `vc-exact_032` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 032: uniform random 3-SAT (SATLIB uf100-0567), SAT to vertex cover | 530 | CliSAT repository, vc |
| `vc-exact_037` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 037: ASP horn backdoor of a random logic program (lp.200.01100.15) | 67 | CliSAT repository, vc |
| `vc-exact_040` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 040: SAT formula as independent set (gario: mod2-rand3bip-sat-210-2) | 65 | CliSAT repository, vc |
| `vc-exact_044` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 044: ASP horn backdoor of a random logic program (lp.200.01600.26) | 58 | CliSAT repository, vc |
| `vc-exact_045` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 045: ASP horn backdoor of a random logic program (lp.200.01400.25) | 63 | CliSAT repository, vc |
| `vc-exact_047` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 047: ASP horn backdoor of a random logic program (lp.200.01500.12) | 60 | CliSAT repository, vc |
| `vc-exact_048` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 048: ASP horn backdoor of a random logic program (lp.200.01400.24) | 62 | CliSAT repository, vc |
| `vc-exact_049` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 049: ASP horn backdoor of a random logic program (lp.200.01300.8) | 64 | CliSAT repository, vc |
| `vc-exact_052` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 052: ASP horn backdoor of a random logic program (lp.200.01400.23) | 62 | CliSAT repository, vc |
| `vc-exact_053` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 053: ASP horn backdoor of a random logic program (lp.200.01400.10) | 61 | CliSAT repository, vc |
| `vc-exact_056` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 056: ASP horn backdoor of a random logic program (lp.200.01500.16) | 59 | CliSAT repository, vc |
| `vc-exact_057` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 057: ASP horn backdoor of a random logic program (lp.200.01600.9) | 58 | CliSAT repository, vc |
| `vc-exact_058` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 058: ASP horn backdoor of a random logic program (lp.200.01600.24) | 58 | CliSAT repository, vc |
| `vc-exact_059` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 059: ASP horn backdoor of a random logic program (lp.200.01300.19) | 63 | CliSAT repository, vc |
| `vc-exact_063` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 063: ASP horn backdoor of a random logic program (lp.200.01400.16) | 62 | CliSAT repository, vc |
| `vc-exact_064` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 064: ASP horn backdoor of a random logic program (lp.200.01400.7) | 62 | CliSAT repository, vc |
| `vc-exact_065` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 065: ASP horn backdoor of a random logic program (lp.200.01400.3) | 62 | CliSAT repository, vc |
| `vc-exact_066` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 066: ASP horn backdoor of a random logic program (lp.200.01200.6) | 66 | CliSAT repository, vc |
| `vc-exact_069` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 069: ASP horn backdoor of a random logic program (lp.200.01500.21) | 60 | CliSAT repository, vc |
| `vc-exact_070` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 070: ASP horn backdoor of a random logic program (lp.200.01200.2) | 67 | CliSAT repository, vc |
| `vc-exact_071` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 071: ASP horn backdoor of a random logic program (lp.200.01300.13) | 64 | CliSAT repository, vc |
| `vc-exact_073` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 073: ASP horn backdoor of a random logic program (lp.200.01500.1) | 61 | CliSAT repository, vc |
| `vc-exact_074` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 074: ASP horn backdoor of a random logic program (lp.200.01100.6) | 68 | CliSAT repository, vc |
| `vc-exact_077` | evaluation set, 2 s rule | CSP / SAT | PACE 2019 no. 077: ASP horn backdoor of a random logic program (lp.200.01300.18) | 63 | CliSAT repository, vc |
| `vc-exact_082` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 082: ASP horn backdoor of a random logic program (lp.200.01300.2) | 62 | CliSAT repository, vc |
| `vc-exact_093` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 093: ASP horn backdoor of a random logic program (lp.200.01600.3) | 57 | CliSAT repository, vc |
| `vc-exact_106` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 106: uniform random 3-SAT (SATLIB uf200-068), SAT to vertex cover | 1060 | CliSAT repository, vc |
| `vc-exact_157` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 157: uniform random 3-SAT (SATLIB uf200-087), SAT to vertex cover | 1060 | CliSAT repository, vc |
| `vc-exact_166` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 166: random 3-SAT, SAT competition 2018 (fla-barthel-220-1), SAT to vertex cover | 1166 | CliSAT repository, vc |
| `vc-exact_169` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 169: random 3-SAT, SAT competition 2018 (fla-barthel-320-4), SAT to vertex cover | 1696 | CliSAT repository, vc_B2 |
| `vc-exact_172` | evaluation set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 172: SAT instance aim-200-6_0-yes1-3 (SATLIB), SAT to vertex cover | 1410 | CliSAT repository, vc_B2 |
| `vc-exact_185` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 185: random 3-SAT, SAT competition 2018 (fla-komb-200-5), SAT to vertex cover | 1241 | commissioner's collection, vc-pace |
| `vc-exact_187` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 187: random 3-SAT, SAT competition 2018 (fla-komb-240-5), SAT to vertex cover | 1489 | commissioner's collection, vc-pace |
| `vc-exact_193` | held-out set, balance cut of the CSP/SAT family | CSP / SAT | PACE 2019 no. 193: random 3-SAT, SAT competition 2018 (fla-qhid-380-4), SAT to vertex cover | >= 2458 | commissioner's collection, vc-pace |
| `vc-exact_195` | held-out set, BHOSLIB graph (frb) | BHOSLIB (must not occur) | PACE 2019 no. 195: frb/frb50-23-3 | >= 49 | commissioner's collection, vc-pace |
| `vc-exact_197` | held-out set, BHOSLIB graph (frb) | BHOSLIB (must not occur) | PACE 2019 no. 197: frb/frb59-26-4 | >= 58 | commissioner's collection, vc-pace |
| `vc-exact_199` | held-out set, BHOSLIB graph (frb) | BHOSLIB (must not occur) | PACE 2019 no. 199: frb/frb59-26-2 | >= 57 | commissioner's collection, vc-pace |
| `vc-old_009` | held-out set, relabelled copy of an evaluation graph | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 63 | commissioner's collection, vc-pace |
| `vc-old_025` | held-out set, relabelled copy of an evaluation graph | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 65 | commissioner's collection, vc-pace |
| `vc-old_049` | held-out set, relabelled copy of an evaluation graph | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | 25 | commissioner's collection, vc-pace |
| `vc-old_175` | held-out set, BHOSLIB graph (frb) | PACE vc-old, origin unknown | PACE 2019, first selection round (deeper origin unknown) | >= 93 | commissioner's collection, vc-pace |
