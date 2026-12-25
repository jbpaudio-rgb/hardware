.include opa.lib
Vcc va 0 DC 3.3
R17 va vdiv 10k
R18 vdiv 0 10k
C5 vdiv 0 10u
Xb vdiv vref vref va 0 mcp6002
Xa vref inv ain va 0 mcp6002
R28 inj 0 100k
C6 inj inc 10u
R20 inc inv 47k
R19 inv ain 22k
* entree du Seed3 : L et R en parallele, 5 kohm chacune selon la fiche (pire cas), couplage AC
Cs ain sa 10u
Rs sa 0 2.5k
