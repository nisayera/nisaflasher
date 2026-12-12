// nisaflasher — 3D-druckbares Gehäuse (OpenSCAD, parametrisch)
//
// Außen: USB-Buchse (Stirnseite A), 5-poliger Header SWCLK·SWDIO·GND·nRST·3V3
// (Stirnseite B), 12-mm-Taster + LED-Fenster im Deckel.
// Board liegt flach auf Schienen, Pins nach unten; Kabel innen per Dupont.
//
// Export:  openscad -D 'part="base"' -o base.stl nisaflasher_case.scad
//          openscad -D 'part="lid"'  -o lid.stl  nisaflasher_case.scad
// Druck:   PETG/PLA, 0,2 mm, keine Stützen (Deckel mit Oberseite nach unten).

// ── Board-Auswahl ───────────────────────────────────────────────────────────
board = "devkitc38";   // "devkitc38" | "devkit30" | "s3devkitc" | "c3supermini"
part  = "both";        // "base" | "lid" | "both" (nebeneinander, zum Ansehen)

// [Länge, Breite, Platinendicke, Höhe Bauteile oben, Pins unten,
//  USB-Breite, USB-Höhe, USB-Mitte über Platinen-Unterkante]
function boardDims(b) =
  b == "devkit30"    ? [51.5, 28.5, 1.6, 4.0, 9.0, 12.0, 7.0, 3.0] :
  b == "s3devkitc"   ? [69.0, 26.0, 1.6, 4.0, 9.0, 12.0, 7.0, 3.0] :
  b == "c3supermini" ? [22.5, 18.0, 1.0, 3.5, 3.0, 10.0, 5.0, 2.2] :
                       [55.0, 28.0, 1.6, 4.0, 9.0, 12.0, 7.0, 3.0];   // devkitc38
D = boardDims(board);
bL = D[0]; bW = D[1]; bT = D[2]; topH = D[3]; pinH = D[4];
usbW = D[5]; usbH = D[6]; usbZ = D[7];

// ── Gehäuse-Parameter ───────────────────────────────────────────────────────
wall   = 2.0;     // Wandstärke
floorT = 2.0;     // Bodendicke
lidT   = 2.0;     // Deckeldicke
clr    = 0.6;     // Luft rund um die Platine
endGap = 14;      // Platz an Stirnseite B für Header + Kabel
sideGap= 8;       // Platz seitlich für Dupont-Kabel
wireH  = 9;       // Platz über der Platine für Kabel/Taster
r      = 3;       // Eckradius außen
screwD = 1.8;     // M2 selbstschneidend in Säulen
screwHeadD = 4.2;

// Taster/LED (Deckel)
btnD   = 12.2;    // 12-mm-Taster (z. B. Metall-Drucktaster, rastend NICHT)
ledD   = 5.2;     // 5-mm-WS2812 (PL9823) oder Lichtleiter
// Header-Ausschnitt (1×5, 2,54 mm Raster, Buchsenleiste)
hdrN = 5; hdrPitch = 2.54;
hdrW = hdrN * hdrPitch + 0.6; hdrH = 2.8;
hdrLabels = ["CLK", "DIO", "GND", "RST", "3V3"];

inL = bL + 2*clr + endGap;
inW = bW + 2*clr + sideGap;
inH = pinH + bT + topH + wireH;
oL = inL + 2*wall; oW = inW + 2*wall; oH = floorT + inH;
railZ = floorT + pinH;          // Platinen-Unterkante
bX0 = wall + clr;               // Platine beginnt an Stirnseite A (USB)
bY0 = wall + (inW - bW)/2;

$fn = 48;

module rbox(l, w, h, rr) {
  hull() for (x = [rr, l-rr], y = [rr, w-rr]) translate([x, y, 0]) cylinder(r = rr, h = h);
}

postPos = [[wall+3.5, wall+3.5], [oL-wall-3.5, wall+3.5], [wall+3.5, oW-wall-3.5], [oL-wall-3.5, oW-wall-3.5]];

module base() {
  difference() {
    union() {
      difference() {
        rbox(oL, oW, oH, r);
        translate([wall, wall, floorT]) rbox(inL, inW, inH + 1, max(0.5, r - wall));
      }
      // Schraubsäulen
      for (p = postPos) translate([p[0], p[1], 0]) cylinder(d = 7, h = oH);
      // Auflageschienen (längs, unter den Platinenrändern; Pins sitzen innen)
      for (y = [bY0 - 0.5, bY0 + bW - 2.5])
        translate([bX0 + 2, y, 0]) cube([bL - 4, 3, railZ]);
      // Niederhalter-Nasen an Stirnseite A
      for (y = [bY0 + 1, bY0 + bW - 4])
        translate([wall, y, railZ + bT + 0.2]) cube([1.2, 3, 1.2]);
    }
    // Schraubenlöcher
    for (p = postPos) translate([p[0], p[1], floorT]) cylinder(d = screwD, h = oH);
    // Pin-Kanal zwischen den Schienen freihalten
    translate([bX0 + 1, bY0 + 2.5, floorT]) cube([bL - 2, bW - 5, pinH + 1]);
    // USB (Stirnseite A)
    translate([-1, bY0 + bW/2 - usbW/2, railZ + usbZ - usbH/2 - (bT/2)])
      cube([wall + 2, usbW, usbH]);
    // Header (Stirnseite B), mittig, auf halber Höhe
    translate([oL - wall - 1, oW/2 - hdrW/2, floorT + inH*0.45]) cube([wall + 2, hdrW, hdrH]);
    // Lüftungsschlitze im Boden (ESP32 wird warm im WLAN-Betrieb)
    for (i = [0:5]) translate([bX0 + 8 + i*6, oW/2 - 6, -1]) cube([2, 12, floorT + 2]);
  }
}

module lid() {
  difference() {
    union() {
      rbox(oL, oW, lidT, r);
      // Zentrierlippe
      translate([wall + 0.3, wall + 0.3, lidT])
        difference() {
          rbox(inL - 0.6, inW - 0.6, 2, max(0.5, r - wall));
          translate([1.2, 1.2, -1]) rbox(inL - 3, inW - 3, 4, max(0.5, r - wall - 1));
          for (p = postPos) translate([p[0] - wall - 0.3, p[1] - wall - 0.3, -1]) cylinder(d = 8, h = 5);
        }
      // Taster-Kragen von innen (Verstärkung)
      translate([btnX, btnY, lidT]) difference() { cylinder(d = btnD + 4, h = 1.5); translate([0,0,-1]) cylinder(d = btnD, h = 4); }
    }
    for (p = postPos) translate([p[0], p[1], -1]) {
      cylinder(d = 2.4, h = lidT + 2);
      cylinder(d = screwHeadD, h = 1.6);   // Senkung für Kopf
    }
    translate([btnX, btnY, -1]) cylinder(d = btnD, h = lidT + 4);
    translate([ledX, ledY, -1]) cylinder(d = ledD, h = lidT + 4);
    // Pin-Beschriftung an der Kante über dem Header (Stirnseite B)
    for (i = [0:hdrN-1])
      translate([oL - wall - 1.5, oW/2 - hdrW/2 + 0.3 + (i + 0.5) * hdrPitch, -0.01])
        mirror([0, 1, 0]) linear_extrude(0.6)
          text(hdrLabels[i], size = 1.9, halign = "right", valign = "center", font = "Liberation Sans:style=Bold");
    // Logo
    translate([oL/2 - 8, wall + 6, -0.01]) mirror([0, 1, 0]) linear_extrude(0.6)
      text("nisaflasher", size = 4, halign = "center", valign = "center", font = "Liberation Sans:style=Bold");
  }
}
// Taster/LED über dem Kabelraum (Stirnseite B), nicht über dem Funkmodul
btnX = oL - wall - endGap - 8;  btnY = oW/2 - 3;
ledX = oL - wall - endGap - 8;  ledY = oW/2 + btnD/2 + 3.5;

if (part == "base") base();
else if (part == "lid_mounted") translate([0, oW, oH + lidT]) rotate([180, 0, 0]) lid();
else if (part == "lid") lid();
else { base(); translate([0, oW + 10, 0]) lid(); }

echo(str("Außenmaß: ", oL, " × ", oW, " × ", oH + lidT, " mm"));
