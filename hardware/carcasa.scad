// Bobina NFC — parametric enclosure (base + lid).
// ESP32-S3 DevKitC on the floor, PN532 board stuck under the lid with
// double-sided tape, so the antenna sits right below a thin roof.
// Print in PLA/PETG, 0.2 mm layers, no supports (lid upside down).
//
// Render one part:  openscad -D 'part="base"' -o base.stl carcasa.scad
//                   openscad -D 'part="lid"'  -o tapa.stl carcasa.scad

part = "both";          // "base", "lid" or "both"

// ---- Boards (measure yours and adjust) -------------------------------------
esp_l = 70;  esp_w = 26;     // ESP32-S3-DevKitC-1
pn_l = 43;   pn_w = 41;      // red PN532 "V3" module

// ---- Box -------------------------------------------------------------------
clear = 1.0;                 // play around the boards
wall = 2.0;
floor_t = 1.6;
roof_t = 1.2;                // keep thin: NFC range drops fast with distance
in_l = max(esp_l, pn_l) + 2 * clear + 2;
in_w = max(esp_w, pn_w) + 2 * clear;
in_h = 22;                   // room for the DevKit + headers + wires
r = 3;                       // corner radius
lip = 1.6;                   // lid lip depth
tol = 0.25;                  // fit tolerance for the lid lip

usb_w = 12; usb_h = 7; usb_z = 3;   // USB-C cut-out (end wall)
led_d = 3.2;                         // light pipe hole for the RGB LED
$fn = 48;

module rbox(l, w, h, rr) {
  linear_extrude(h) offset(rr) offset(-rr) square([l, w], center = true);
}

module base() {
  difference() {
    translate([0, 0, 0]) rbox(in_l + 2 * wall, in_w + 2 * wall, floor_t + in_h, r);
    translate([0, 0, floor_t]) rbox(in_l, in_w, in_h + 1, r - wall / 2);
    // USB-C opening on the -X end, centred on the DevKit
    translate([-(in_l / 2 + wall / 2), 0, floor_t + usb_z + usb_h / 2])
      cube([wall * 3, usb_w, usb_h], center = true);
    // Vent slots
    for (i = [-2:2]) translate([i * 8, in_w / 2 + wall / 2, floor_t + in_h - 6])
      cube([3, wall * 3, 8], center = true);
  }
  // Rails that keep the DevKit centred on the floor
  for (s = [-1, 1]) translate([0, s * (esp_w / 2 + clear + 1), floor_t])
    linear_extrude(3) square([esp_l * 0.6, 2], center = true);
}

module lid() {
  difference() {
    union() {
      rbox(in_l + 2 * wall, in_w + 2 * wall, roof_t, r);
      // Lip that drops into the base
      translate([0, 0, -lip]) difference() {
        rbox(in_l - 2 * tol, in_w - 2 * tol, lip, r - wall / 2);
        translate([0, 0, -0.5]) rbox(in_l - 2 * tol - 3.2, in_w - 2 * tol - 3.2, lip + 1, 1);
      }
    }
    // "Tap here" ring engraved 0.4 mm on top, centred over the PN532 antenna
    translate([in_l / 2 - pn_l / 2 - clear, 0, roof_t - 0.4])
      difference() { cylinder(d = 30, h = 1); translate([0, 0, -0.5]) cylinder(d = 26, h = 2); }
    // LED hole near the USB end
    translate([-(in_l / 2 - 12), 0, -1]) cylinder(d = led_d, h = roof_t + 2);
  }
}

if (part == "base") base();
else if (part == "lid") translate([0, 0, roof_t]) rotate([180, 0, 0]) lid();
else {
  base();
  translate([0, in_w + 2 * wall + 10, roof_t]) rotate([180, 0, 0]) lid();
}
