// PolyProto : boîtier imprimé d'une seule pièce (OpenSCAD 2021)
// Repère : x de gauche à droite (vu de face), y de l'avant (0) vers l'arrière, z vers le haut. Unités : mm.
// La façade (PCB 204 x 147,6 x 1,6) se pose dans une feuillure en haut, encastrée de 2 mm, et se visse aux 4 coins.
include <logo.scad>

$fn = 48;

// ---------------------------------------------------------------- réglages
ANGLE  = 8;        // pente de la façade (degrés)
HF     = 28;       // hauteur à l'avant
WALL   = 4;        // épaisseur des murs
FLOOR  = 2.5;      // épaisseur du fond
PW     = 204;      // façade
PD     = 147.6;
CLR    = 0.4;      // jeu autour de la façade
PCB    = 1.6;
RIM    = 2;        // la façade est encastrée de 2 mm
LEDGE  = 2;        // largeur de la feuillure sous la façade

POCKW  = PW + CLR;
POCKD  = PD + CLR;
W      = POCKW + 2 * WALL;               // largeur extérieure
LS     = POCKD + 2 * WALL;               // longueur du dessus, le long de la pente
D      = LS * cos(ANGLE);                // profondeur au sol
HB     = HF + D * tan(ANGLE);            // hauteur à l'arrière
SEAT   = RIM + PCB;                      // profondeur de la feuillure sous le dessus

// trous de fixation de la façade (coordonnées façade : x depuis la gauche, y depuis l'arrière)
MOUNT  = [[5.4, 5.4], [198.6, 5.4], [5.4, 142.2], [198.6, 142.2]];
BOSS_D = 7.5;      // colonnette
SCREW  = 2.5;      // avant-trou pour vis M3 autotaraudeuse (ou 4,0 pour un insert à chaud M3)

// panneau arrière (x depuis la gauche vu de face, z depuis le sol)
USB_X  = WALL + CLR / 2 + 44.6;   USB_Z = 24.6;   USB_W = 13;  USB_H = 9;
MIDI_X = 88;                      MIDI_Z = 22;    MIDI_D = 6.2;      // jack 3,5 mm TRS (filetage M6)
CORNER_R = 4;     // rayon des coins verticaux
MIDI_SQ = 14.5;   // creux intérieur carré derrière le jack MIDI (mur de 1 mm)
OUT_X  = 118;                     OUT_Z = 22;     OUT_D  = 9.7;      // jack 6,35 mm (filetage 3/8")
LOGO_X = 168;                     LOGO_Z = 25;    LOGO_W = 70;

// ---------------------------------------------------------------- outils
// repère du dessus : u = x, v = le long de la pente depuis le bord avant, w = vers le haut, perpendiculaire à la façade
module top_frame() { translate([0, 0, HF]) rotate([ANGLE, 0, 0]) children(); }
// position d'un point de la façade dans le repère du dessus
function panel_uv(p) = [WALL + CLR / 2 + p[0], WALL + CLR / 2 + (PD - p[1])];

module outer() {
    intersection() {
        rotate([90, 0, 90]) linear_extrude(W)
            polygon([[0, 0], [D, 0], [D, HB], [0, HF]]);
        // les 4 coins verticaux arrondis (rayon = l'épaisseur du mur : le mur garde ses 4 mm dans les coins)
        translate([0, 0, -1]) linear_extrude(HB + 2) offset(r = CORNER_R) offset(delta = -CORNER_R) square([W, D]);
    }
}

module boss(p) {
    uv = panel_uv(p);
    top_frame() translate([uv[0], uv[1], -SEAT - 80]) cylinder(d = BOSS_D, h = 81);
}

// ---------------------------------------------------------------- boîtier
difference() {
    difference() {
        outer();
        // feuillure de la façade
        top_frame() translate([WALL, WALL, -SEAT]) cube([POCKW, POCKD, 50]);
        // volume intérieur sous la feuillure, jusqu'au fond, en gardant les 4 colonnettes de vis
        difference() {
            intersection() {
                translate([WALL + LEDGE, WALL + LEDGE, FLOOR]) cube([W - 2 * (WALL + LEDGE), D - 2 * (WALL + LEDGE), 200]);
                top_frame() translate([-50, -50, -SEAT - 200]) cube([W + 100, LS + 100, 201]);   // dépasse de 1 mm dans la feuillure : pas de face commune
            }
            for (p = MOUNT) boss(p);
        }
    }
    // avant-trous des vis
    for (p = MOUNT) { uv = panel_uv(p); top_frame() translate([uv[0], uv[1], -SEAT - 30]) cylinder(d = SCREW, h = 40); }

    // --- panneau arrière (mur en y = D) : sous la feuillure, il fait WALL + LEDGE = 6 mm d'épaisseur
    REAR = WALL + LEDGE;
    // USB-C de la Daisy Seed : découpe, plus un amincissement de 2 mm côté extérieur pour que la fiche entre à fond
    translate([USB_X - USB_W / 2, D - REAR - 1, USB_Z - USB_H / 2]) cube([USB_W, REAR + 2, USB_H]);
    translate([USB_X - (USB_W + 4) / 2, D - (REAR - 2), USB_Z - (USB_H + 4) / 2]) cube([USB_W + 4, REAR - 1, USB_H + 4]);   // il reste 2 mm de mur autour de la prise
    // MIDI IN (3,5 mm) et LINE OUT (6,35 mm), mur aminci côté intérieur pour les écrous
    // MIDI : jack Amphenol ACJS-MV35-3 (panneau de 1,15 mm max, corps carré d'environ 13 mm) -> mur de 1 mm
    // LINE OUT : Switchcraft 11 -> mur de 2,5 mm
    for (j = [[MIDI_X, MIDI_Z, MIDI_D], [OUT_X, OUT_Z, OUT_D]])
        translate([j[0], D + 1, j[1]]) rotate([90, 0, 0]) cylinder(d = j[2], h = REAR + 2);
    // MIDI : un creux carré de 14,5 mm (le corps carré du jack + 0,75 mm de jeu), pas plus grand : il ne doit pas
    // passer sous l'inscription gravée (JLC3DP : 0,4 mm de mur restant avec l'ancien creux rond de 20 mm, minimum 0,8 mm)
    translate([MIDI_X - MIDI_SQ / 2, D - 1.0 - (REAR - 1.0 + 1), MIDI_Z - MIDI_SQ / 2]) cube([MIDI_SQ, REAR - 1.0 + 1, MIDI_SQ]);
    translate([OUT_X, D - 2.5, OUT_Z]) rotate([90, 0, 0]) cylinder(d = OUT_D + 9, h = REAR - 2.5 + 1);
    // inscriptions gravées (0,6 mm) sous les prises, et logo ocTavio
    for (t = [[USB_X, USB_Z - USB_H / 2 - 5.5, "USB"], [MIDI_X, MIDI_Z - 11, "MIDI IN"], [OUT_X, OUT_Z - 11, "LINE OUT"]])
        translate([t[0], D - 0.6, t[1]]) rotate([90, 0, 180]) linear_extrude(1)
            text(t[2], size = 3, font = "DejaVu Sans:style=Condensed Bold", halign = "center", valign = "center");
    translate([LOGO_X, D - 0.6, LOGO_Z]) rotate([90, 0, 180]) linear_extrude(1)
        scale(LOGO_W / 274) translate([-137, -24.5]) logo_octavio();

    // --- dessous : 4 logements de 1 mm pour pieds caoutchouc de 10 mm
    for (x = [16, W - 16], y = [16, D - 16]) translate([x, y, -0.01]) cylinder(d = 10.4, h = 1);
}
