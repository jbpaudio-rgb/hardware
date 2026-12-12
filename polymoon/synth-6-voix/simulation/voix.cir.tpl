* Polycraft - une voix : filtre KHN 2 poles avec SSI2164 (modele comportemental)
.param G={G} G3={G3}
Vin in 0 AC 1
* U1 sommateur (HP)
Rin in n1 60k
Rlp lp n1 30k
Rf n1 hp 30k
E1 hp 0 0 n1 1e5
* VCA1 + integrateur U2 (BP inverse)
R1 hp a1 30k
Vs1 a1 0 0
F1 0 n2 Vs1 {G}
C1 n2 bp 2.7n
E2 bp 0 0 n2 1e5
* VCA2 + integrateur U3 (LP)
R2 bp a2 30k
Vs2 a2 0 0
F2 0 n3 Vs2 {G}
C2 n3 lp 2.7n
E3 lp 0 0 n3 1e5
* U4 inverseur (BP)
R4 bp n4 30k
R5 n4 bpi 30k
E4 bpi 0 0 n4 1e5
* VCA3 amortissement (resonance) vers le sommateur
R3 bpi a3 30k
Vs3 a3 0 0
F3 0 n1 Vs3 {G3}
.control
ac dec 60 10 40k
wrdata {OUT} vdb(lp) vdb(bpi)
quit
.endc
.end
