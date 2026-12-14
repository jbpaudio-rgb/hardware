// PolyProto : boutons et capuchons imprimés, dans le style du Sinecraft (OpenSCAD 2021)
// Boutons : stries, dessus chanfreiné, alésage en D pour l'axe plat de 6 mm des Alps RK09L, un creux dessous
// pour l'écrou M9 et sa rondelle, et une encoche de 1,2 mm sur le dessus pour le trait de position (blanc).
// Capuchons : pour la tige ronde des boutons 6 x 6 mm Kinghelm KH-6X6X13H-TJ.
// Tout s'imprime dessus contre le plateau (alésages vers le haut, sans support).
//
// openscad -D 'PART="plaque"' -D BORE=6.10 -o polyproto-boutons-6.10-plaque.stl polyproto-boutons.scad
// PART : "test" (un petit bouton), "plaque" (18 petits + 1 gros), "traits" (les 19 traits, pour la 2e couleur),
//        "capuchons" (6 capuchons, alésage CAP_BORE)

PART     = "plaque";
BORE     = 6.10;   // alésage de l'axe (essais 6.00 / 6.10 / 6.20 : garder celui qui tient sans forcer)
CAP_BORE = 3.50;   // alésage des capuchons (essais 3.40 / 3.50 / 3.60)

$fn = 96;
SMALL = [18, 16];  // diamètre, hauteur : les 18 boutons (même taille que ceux du Sinecraft)
BIG   = [26, 16];  // CUTOFF : dans le cercle de 28 mm sérigraphié sur la façade
CH    = 1.0;       // chanfrein du dessus
FLAT  = 4.5;       // axe plat : 4,5 mm au méplat
FLAT_L = 7;        // longueur du méplat au bout de l'axe ; plus bas, l'alésage est rond
NUT_D = 15;        // creux dessous : écrou M9 (12 mm sur plats, 13,9 mm sur angles) + rondelle
NUT_H = 3.8;       // le filet dépasse d'environ 3,4 mm de la façade
LINE_W = 1.2;      // le trait : 1,2 mm de large, 0,6 mm de profondeur
LINE_D = 0.6;

module knob(d, H, bore) {
    r = d / 2;
    n = d > 20 ? 30 : d > 16 ? 24 : 18;   // stries, comme le Sinecraft
    depth = H - 2;                        // l'alésage, depuis le dessous ; les 2 mm du haut restent pleins
    difference() {
        union() {
            cylinder(h = H - CH, r = r);
            translate([0, 0, H - CH]) cylinder(h = CH, r1 = r, r2 = r - CH);
        }
        for (i = [0 : n - 1]) rotate(360 * i / n)
            translate([r + 0.35, 0, 1.5]) cylinder(h = H - CH - 1.5, r = 0.7, $fn = 16);
        // alésage : rond en bas, en D sur les FLAT_L mm du haut (le bout plat de l'axe)
        translate([0, 0, -1]) cylinder(h = depth + 1, d = bore, $fn = 48);
        translate([0, 0, -0.01]) cylinder(h = 0.6, d1 = bore + 1.2, d2 = bore, $fn = 48);   // chanfrein à l'entrée
        translate([0, 0, -1]) cylinder(h = NUT_H + 1, d = NUT_D, $fn = 64);                // creux de l'écrou
        trait(d, H);
    }
    // le méplat : on remplit la partie au-delà de FLAT dans le haut de l'alésage
    intersection() {
        translate([0, 0, depth - FLAT_L]) cylinder(h = FLAT_L, d = bore + 0.01, $fn = 48);
        translate([-bore, FLAT - bore / 2 + (bore - 6) / 2, depth - FLAT_L]) cube([2 * bore, bore, FLAT_L]);
    }
}

// l'encoche du trait, du côté du méplat (à vérifier sur le premier potentiomètre : trait vers le haut au milieu de la course)
module trait(d, H) {
    r = d / 2;
    translate([-LINE_W / 2, r * 0.3, H - LINE_D]) cube([LINE_W, r - CH - r * 0.3, LINE_D + 1]);
}
module trait_insert(d, H) {   // la pièce blanche qui remplit l'encoche (2e couleur), un poil plus petite
    r = d / 2;
    translate([-LINE_W / 2 + 0.05, r * 0.3 + 0.05, H - LINE_D]) cube([LINE_W - 0.1, r - CH - r * 0.3 - 0.1, LINE_D]);
}

module cap(bore) {   // capuchon de 7 mm, 4,5 mm de haut : il reste ~0,8 mm entre lui et la façade
    H = 4.5;
    difference() {
        union() {
            cylinder(h = H - 0.6, d = 7);
            translate([0, 0, H - 0.6]) cylinder(h = 0.6, d1 = 7, d2 = 5.8);
        }
        translate([0, 0, -1]) cylinder(h = 3.2 + 1, d = bore, $fn = 40);
        translate([0, 0, -0.01]) cylinder(h = 0.4, d1 = bore + 0.8, d2 = bore, $fn = 40);
    }
}

// à plat pour l'impression : dessus contre le plateau
module flip(H) { translate([0, 0, H]) rotate([180, 0, 0]) children(); }

function pos(i) = [(i % 5) * 30, floor(i / 5) * 30];

if (PART == "test") flip(SMALL[1]) knob(SMALL[0], SMALL[1], BORE);
if (PART == "plaque") {
    for (i = [0 : 17]) translate(pos(i)) flip(SMALL[1]) knob(SMALL[0], SMALL[1], BORE);
    translate(pos(18) + [4, 4]) flip(BIG[1]) knob(BIG[0], BIG[1], BORE);
}
if (PART == "traits") {   // mêmes positions que la plaque, retournés pareil
    for (i = [0 : 17]) translate(pos(i)) flip(SMALL[1]) trait_insert(SMALL[0], SMALL[1]);
    translate(pos(18) + [4, 4]) flip(BIG[1]) trait_insert(BIG[0], BIG[1]);
}
if (PART == "capuchons") for (i = [0 : 5]) translate([(i % 3) * 11, floor(i / 3) * 11]) flip(4.5) cap(CAP_BORE);
