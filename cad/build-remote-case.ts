// Builds a two-part case for the remote: a WeMos ESP8266 board with an 18650
// holder on the back and a 0.96" OLED and 5-way joystick on the front.
// Run: bun cad/build-remote-case.ts
// Writes cad/remote-case.json (the command script), cad/remote-case.sc and the
// print files cad/print/remote_tray.3mf and cad/print/remote_lid.3mf.
// Then: bun cad/build-bambu.ts remote   (the Bambu Studio project)
//
// The case is a tray (cell side) and a lid (screen side). The lid is a cap
// that slides down over the upper, thinner part of the tray wall and clicks
// shut: four beads on the tray wall snap into grooves inside the lid. No
// screws. X runs along the board, Z is up, the screen faces +Z.
//
// Board positions are "xf, yf": mm from the board's USB-end corner, xf along
// the board, yf from the long edge that carries the USB socket.

import { $ } from "bun";

// ---------- the board (mm) ----------
// Outline from the seller's listing. Everything marked "photo" was scaled from
// Tim's photos of 3 December and must be measured before printing.
// Length: the listing says 102; Tim measured 103.5 on 3 December, after a
// first print with a 102.6 pocket was too short.
const boardL = 103.5;
const boardW = 30;
const boardT = 1.6;
const cellDepth = 21; // photo: board underside to the lowest point of holder and cell
const topClear = 4.5; // photo: room above the board for the tallest part
const stemH = 5; // photo: joystick stem top above the board
// The stem ends in a square on a round collar (Tim's photo of 4 December,
// taken through the lid's 9.5 mm hole). Measured in that photo against the
// hole, the square is about 2.0 mm wide and the collar 3.1. Tim's own
// reading was 1.1 mm wide and about 1 mm high, which the photo does not
// bear out; one cap is sized for it anyway.
const stemSquare = 2.0;
const stemSquareH = 1.3; // photo and Tim's "maybe 1 mm": a guess
const stemCollarD = 3.1;
// Everything along the board is placed from the screen end. The distances
// were scaled from the photos when the board was thought to be 102 long, so
// they were all 1.5 % short. In the second print (3 December) the screen sat
// right, the joystick a little too far from the screen and the USB socket
// against the far edge of its notch: an error that grows with the distance
// from the screen, which is what a wrong scale gives. fromScreen() rescales.
const fromScreen = (photoMm: number) => boardL - (photoMm * boardL) / 102;
const usb = { xf: fromScreen(78.8), w: 8.2, h: 2.7, out: 1.5 }; // photo: socket centre, size, overhang past the edge
const sw = { xf: fromScreen(90.8), w: 9.1 }; // photo: slide switch centre and width, on the edge opposite the USB socket
const joy = { xf: fromScreen(30.5), yf: 8.8 }; // photo: joystick centre
// The screen is left where it was: Tim confirmed it lines up.
const oled = { x0: boardL - 26.5, x1: boardL - 0.2, y0: 5.5, y1: 24.8 }; // photo: glass outline
// Lit area of a 0.96" OLED inside its glass: 21.7 x 10.9 mm, 2.1 mm from the
// glass edge away from the ribbon.
const lit = { cx: (oled.x0 + oled.x1) / 2, cy: oled.y0 + 2.1 + 10.9 / 2 };

// ---------- the case (mm) ----------
const fit = 0.3; // gap around the board
const wall = 2.8; // full wall: tray rim plus lid skirt
const skirt = 1.6; // how far the tray wall steps in where the lid goes over it
const skirtGap = 0.2; // gap between tray rim and lid skirt (0.15 in the second print, which was very hard to open)
const overlap = 5; // the lid reaches this far below the board's top face
const rimGap = 0.3; // tray rim stops this far below the lid's ceiling
const floorT = 1.6;
const lidT = 1.6;
const usbEndBlock = 8; // solid end that carries the lanyard hole
const cornerR = 3.5; // small enough to leave 0.9 mm of rim at the board's screen-end corners
const edgeChamfer = 1;
// The click. A bead is a half-round ridge on the tray rim; the lid skirt has
// to spread by beadOut - skirtGap on each side to pass it. More beadOut or
// longer beads = harder click. The second print had 0.3 mm of spread and
// 12 mm beads and was very hard to open; this is 0.2 mm and 8 mm.
const beadR = 0.8;
const beadOut = 0.4;
const beadZ = 2; // bead centre above the board's top face
const beads: [number, number][] = [
  [36, 44],
  [78, 86],
]; // xf from..to, the same on both long sides, clear of the USB and switch openings
// The joystick sits right beside the screen, so the window is only 0.5 mm
// wider than the lit area and the joystick hole stays small: about 1 mm of
// lid is left between them.
const windowX = 22.7;
const windowY = 12.5;
const joyHoleD = 9.5;
const usbSlotW = 12.5; // room for the plug's grip, not only the socket
const usbSlotBelow = 2.6;
const swSlotW = 13;
const swSlotH = 3.5;
const lanyardD = 4;
const lanyardX = 4;
const lanyardZ = 8;
const padGap = 0.15; // lid pads stop this far above the board
const pryW = 14; // slot at the screen end for a coin
const pryH = 2.6; // the thickest euro coin is 2.4 mm; the first slot was 1.5 and took none of them

// ---------- derived ----------
const L = boardL + 2 * fit + usbEndBlock + wall;
const W = boardW + 2 * fit + 2 * wall;
const pcbBottom = floorT + cellDepth;
const pcbTop = pcbBottom + boardT;
const lidTop = pcbTop + topClear + lidT;
const ceiling = lidTop - lidT;
const step = pcbTop - overlap; // where the lid's edge lands on the tray
const rimTop = ceiling - rimGap;
const inner = skirt - skirtGap; // lid skirt thickness
const pocketX0 = usbEndBlock;
const pocketX1 = L - wall;
const pocketY0 = wall;
const pocketY1 = W - wall;
const r3 = (n: number) => Math.round(n * 1000) / 1000;
// Board position -> case position. The USB edge is at +Y, so a view from
// above matches a photo of the screen side with the USB socket at the top.
const bx = (xf: number) => r3(pocketX0 + fit + xf);
const by = (yf: number) => r3(pocketY1 - fit - yf);

type Cmd = { command: string; params: Record<string, unknown> };
const cmds: Cmd[] = [];
const add = (command: string, params: Record<string, unknown>) => cmds.push({ command, params });

// A box given by its two opposite corners.
function box(name: string, a: number[], b: number[], extra: Record<string, unknown>) {
  add("solid.box", {
    length: r3(Math.abs(b[0]! - a[0]!)),
    width: r3(Math.abs(b[1]! - a[1]!)),
    height: r3(Math.abs(b[2]! - a[2]!)),
    center: [r3((a[0]! + b[0]!) / 2), r3((a[1]! + b[1]!) / 2), r3((a[2]! + b[2]!) / 2)],
    name,
    ...extra,
  });
}
const cut = (body: string) => ({ operation: "cut", targets: [body] });
const join = (body: string) => ({ operation: "join", targets: [body] });
// The four upright edges of a box that sits `inset` inside the case outline.
const uprights = (inset: number, z: number) => [
  [inset, inset, z],
  [r3(L - inset), inset, z],
  [inset, r3(W - inset), z],
  [r3(L - inset), r3(W - inset), z],
];

// ---------- tray ----------
const tray = "remote_tray";
box("tray block", [0, 0, 0], [L, W, step], { operation: "new", body_name: tray });
add("solid.fillet", { edges: uprights(0, r3(step / 2)), radius: cornerR, body: tray, name: "tray corners" });
add("solid.chamfer", { edges: [[r3(L / 2), 0, 0]], distance: edgeChamfer, body: tray, name: "tray bed edge" });
// The rim: the part of the tray the lid goes over.
box("tray rim block", [skirt, skirt, step - 0.5], [L - skirt, W - skirt, rimTop], join(tray));
add("solid.fillet", {
  edges: uprights(skirt, r3((step + rimTop) / 2)),
  radius: r3(cornerR - skirt),
  body: tray,
  name: "tray rim corners",
});
add("solid.chamfer", { edges: [[r3(L / 2), skirt, rimTop]], distance: 0.4, body: tray, name: "tray rim lead-in" });
box("tray pocket", [pocketX0, pocketY0, floorT], [pocketX1, pocketY1, rimTop + 1], cut(tray));
// What the board rests on. The cell holder leaves about 5 mm free along the
// header edge, 2.5 mm along the USB edge and 20 mm at the screen end.
const sink = 0.5; // ribs reach this far into wall and floor so they fuse
box("tray rib header side", [bx(4), pocketY0 - sink, floorT - sink], [bx(76), by(boardW - 3), pcbBottom], join(tray));
box("tray rib usb side a", [pocketX0 - sink, by(1.3), floorT - sink], [bx(12), pocketY1 + sink, pcbBottom], join(tray));
box("tray rib usb side b", [bx(32), by(1.3), floorT - sink], [bx(76), pocketY1 + sink, pcbBottom], join(tray));
box("tray shelf screen end", [bx(88), by(7), floorT - sink], [pocketX1 + sink, pocketY1 + sink, pcbBottom], join(tray));
// Openings in the rim, open at the top so the board drops in.
box(
  "tray usb notch",
  [bx(usb.xf) - usbSlotW / 2, pocketY1 - 0.1, pcbTop - usbSlotBelow],
  [bx(usb.xf) + usbSlotW / 2, W + 0.1, rimTop + 1],
  cut(tray),
);
box(
  "tray switch notch",
  [bx(sw.xf) - swSlotW / 2, -0.1, pcbTop],
  [bx(sw.xf) + swSlotW / 2, pocketY0 + 0.1, rimTop + 1],
  cut(tray),
);
// The beads. Each is a cylinder lying along the rim, sunk in so that only
// beadOut of it stands proud.
const beadCentre = r3(skirt + beadR - beadOut); // from the outer face of the case
const beadSides: [string, number][] = [
  ["header side", beadCentre],
  ["usb side", r3(W - beadCentre)],
];
for (const [side, y] of beadSides)
  for (const [x0, x1] of beads)
    add("solid.cylinder", {
      diameter: r3(2 * beadR),
      height: r3(x1 - x0),
      base: [bx(x0), y, r3(pcbTop + beadZ)],
      axis: [1, 0, 0],
      ...join(tray),
      name: `tray bead ${side} ${x0}`,
    });
// Lanyard hole across the USB end. A sketch cut, because it comes out through
// the rounded corners.
add("sketch.create", { plane: "XZ", offset: -1, name: "tray lanyard sketch" });
add("sketch.circle.center", { center: [lanyardX, -lanyardZ], diameter: lanyardD });
add("sketch.finish", {});
add("solid.extrude", { distance: r3(W + 2), ...cut(tray), name: "tray lanyard hole" });

// ---------- lid ----------
const lid = "remote_lid";
box("lid block", [0, 0, step], [L, W, lidTop], { operation: "new", body_name: lid });
add("solid.fillet", { edges: uprights(0, r3((step + lidTop) / 2)), radius: cornerR, body: lid, name: "lid corners" });
add("solid.chamfer", { edges: [[r3(L / 2), 0, lidTop]], distance: edgeChamfer, body: lid, name: "lid bed edge" });
// The cavity has rounded corners that follow the outside, so the skirt keeps
// its thickness there. A square cavity would break through the corners.
box("lid cavity long", [inner, cornerR, step - 1], [L - inner, W - cornerR, ceiling], cut(lid));
box("lid cavity wide", [cornerR, inner, step - 1], [L - cornerR, W - inner, ceiling], cut(lid));
for (const [x, y] of uprights(cornerR, 0))
  add("solid.cylinder", {
    diameter: r3(2 * (cornerR - inner)),
    height: r3(ceiling - step + 1),
    base: [x, y, r3(step - 1)],
    ...cut(lid),
    name: `lid cavity corner ${x} ${y}`,
  });
add("solid.chamfer", { edges: [[r3(L / 2), inner, step]], distance: 0.4, body: lid, name: "lid skirt lead-in" });
// Four pads that hold the board down at its corners, where it carries nothing.
const padZ = r3(pcbTop + padGap);
const pads: [string, number, number, number, number][] = [
  ["usb end usb side", 0, 4, 0, 4],
  ["usb end header side", 0, 4, boardW - 4, boardW],
  ["screen end usb side", boardL - 3.5, boardL, 0, 4],
  ["screen end header side", boardL - 3.5, boardL, boardW - 4, boardW],
];
for (const [name, x0, x1, y0, y1] of pads)
  box(`lid pad ${name}`, [bx(x0), by(y1), padZ], [bx(x1), by(y0), ceiling + sink], join(lid));
// Screen window, joystick hole.
box(
  "lid screen window",
  [bx(lit.cx) - windowX / 2, by(lit.cy) - windowY / 2, ceiling - 1],
  [bx(lit.cx) + windowX / 2, by(lit.cy) + windowY / 2, lidTop + 1],
  cut(lid),
);
add("solid.cylinder", {
  diameter: joyHoleD,
  height: lidT + 2,
  base: [bx(joy.xf), by(joy.yf), ceiling - 1],
  ...cut(lid),
  name: "lid joystick hole",
});
add("solid.chamfer", {
  edges: [[r3(bx(joy.xf) - joyHoleD / 2), by(joy.yf), lidTop]],
  distance: 0.6,
  body: lid,
  name: "lid joystick hole bevel",
});
// Openings for the USB socket and the slide switch. Both run down to the
// lid's edge, so the lid passes over whatever sticks out past the board.
box(
  "lid usb notch",
  [bx(usb.xf) - usbSlotW / 2, W - inner - 0.1, step - 1],
  [bx(usb.xf) + usbSlotW / 2, W + 0.1, ceiling],
  cut(lid),
);
box(
  "lid switch notch",
  [bx(sw.xf) - swSlotW / 2, -0.1, step - 1],
  [bx(sw.xf) + swSlotW / 2, inner + 0.1, pcbTop + swSlotH],
  cut(lid),
);
// Grooves the beads click into: a little larger than the beads, and 3 mm
// longer at each end, so this lid also goes on the second printed tray,
// whose beads were 12 mm long around the same centres.
for (const [side, y] of beadSides)
  for (const [x0, x1] of beads)
    add("solid.cylinder", {
      diameter: r3(2 * beadR + 0.2),
      height: r3(x1 - x0 + 6),
      base: [r3(bx(x0) - 3), y, r3(pcbTop + beadZ + 0.05)],
      axis: [1, 0, 0],
      ...cut(lid),
      name: `lid groove ${side} ${x0}`,
    });
// Slot at the screen end to lever the lid off.
box(
  "lid pry slot",
  [L - inner - 0.1, W / 2 - pryW / 2, step - 1],
  [L + 0.1, W / 2 + pryW / 2, step + pryH],
  cut(lid),
);

// ---------- the board, as a stand-in (not printed) ----------
const ref = "ref_remote_board";
box("ref board", [bx(0), by(boardW), pcbBottom], [bx(boardL), by(0), pcbTop], { operation: "new", body_name: ref });
const part = (name: string, x0: number, x1: number, y0: number, y1: number, z0: number, z1: number) =>
  box(`ref ${name}`, [bx(x0), by(y1), z0], [bx(x1), by(y0), z1], join(ref));
part("cell holder", 1, 80, 2.5, 24.5, pcbBottom - 20, pcbBottom + 0.2);
part("oled", oled.x0, oled.x1, oled.y0, oled.y1, pcbTop - 0.2, pcbTop + 2);
part("joystick", joy.xf - 3.75, joy.xf + 3.75, joy.yf - 3.75, joy.yf + 3.75, pcbTop - 0.2, pcbTop + 2);
part("usb socket", usb.xf - usb.w / 2, usb.xf + usb.w / 2, -usb.out, 4.5, pcbTop - 0.2, pcbTop + usb.h);
part("radio module", 45.4, 57.7, 7.2, 22.6, pcbTop - 0.2, pcbTop + 3);
part("coil", 0.5, 7.4, 13.7, 21.4, pcbTop - 0.2, pcbTop + 4);
part("switch", sw.xf - sw.w / 2, sw.xf + sw.w / 2, 26.5, 30, pcbTop - 0.2, pcbTop + 2.5);
part("switch lever", sw.xf - 1.5, sw.xf + 1.5, 29.5, 31.5, pcbTop + 0.5, pcbTop + 2);
add("solid.cylinder", {
  diameter: stemCollarD,
  height: r3(stemH - stemSquareH - 1.5),
  base: [bx(joy.xf), by(joy.yf), pcbTop + 1.5],
  ...join(ref),
  name: "ref joystick collar",
});
part(
  "joystick square",
  joy.xf - stemSquare / 2,
  joy.xf + stemSquare / 2,
  joy.yf - stemSquare / 2,
  joy.yf + stemSquare / 2,
  pcbTop + stemH - stemSquareH - 0.2,
  pcbTop + stemH,
);

// ---------- joystick cap ----------
// A mushroom that is pushed onto the joystick stem from outside, after the
// lid is on: a shaft that goes down through the lid's hole with a socket for
// the stem, and a disc above the lid for the thumb. Pull it off before
// opening the lid. The socket is square, for the square at the top of the
// stem; the shaft's end rests on the collar below it. The caps come in four
// socket widths: one for Tim's reading of the square (1.1 mm) and three
// around the photo's (2.0 mm). The dimples under the disc (1 to 4) tell them
// apart. The first caps had a round 3.3 to 3.6 mm socket and did not fit.
const capDiscD = 10.5; // just covers the 9.5 hole, stays clear of the screen window
const capDiscT = 1.6;
const capShaftD = 5; // leaves 2.25 mm all round in the lid's hole for tilting
const capGap = 1.8; // disc underside above the lid, so it can tilt and press
const capSocket = stemSquareH; // how much of the stem goes into the cap
const capHoles = [1.3, 2.1, 2.25, 2.4];
const capShaftLen = r3(lidTop + capGap - (pcbTop + stemH - capSocket));
const capH = r3(capShaftLen + capDiscT);
// Builds one cap. `u` runs along the cap from the socket's mouth (0) to the
// top of the disc (capH). In use the mouth is at z0 and the disc is up; for
// printing the disc lies on the bed and the mouth is up.
function cap(body: string, holeD: number, x: number, y: number, z0: number, discUp: boolean, dimples: number) {
  const z = (u: number) => r3(discUp ? z0 + u : z0 + capH - u);
  const cyl = (name: string, d: number, u0: number, u1: number, cx: number, cy: number, extra: Record<string, unknown>) =>
    add("solid.cylinder", {
      diameter: d,
      height: r3(u1 - u0),
      base: [r3(cx), r3(cy), Math.min(z(u0), z(u1))],
      name: `${body} ${name}`,
      ...extra,
    });
  cyl("disc", capDiscD, capShaftLen, capH, x, y, { operation: "new", body_name: body });
  add("solid.chamfer", { edges: [[r3(x + capDiscD / 2), y, z(capH)]], distance: 0.5, body, name: `${body} disc edge` });
  cyl("shaft", capShaftD, 0, capShaftLen + 0.3, x, y, join(body));
  // Bevel on the shaft's end, so it clears the switch body when tilted.
  add("solid.chamfer", { edges: [[r3(x + capShaftD / 2), y, z(0)]], distance: 0.6, body, name: `${body} shaft end` });
  box(
    `${body} socket`,
    [x - holeD / 2, y - holeD / 2, Math.min(z(-0.1), z(capSocket))],
    [x + holeD / 2, y + holeD / 2, Math.max(z(-0.1), z(capSocket))],
    cut(body),
  );
  for (let i = 0; i < dimples; i++) {
    const a = (i * 40 * Math.PI) / 180;
    cyl(`dimple ${i + 1}`, 1.2, capShaftLen - 0.4, capShaftLen + 0.1, x + 4.1 * Math.cos(a), y + 4.1 * Math.sin(a), cut(body));
  }
}
// One cap on the stem, for the picture and the collision check.
const capBody = "joy_cap";
cap(capBody, capHoles[2]!, bx(joy.xf), by(joy.yf), r3(pcbTop + stemH - capSocket), true, 0);

const dir = import.meta.dir;

// Print files: the tray as it stands, the lid turned over so its outer face
// lies on the bed, the caps disc down. None needs supports.
const assembly = cmds.length;
const capBodies = capHoles.map((_, i) => `joy_cap_${i + 1}`);
capHoles.forEach((d, i) => cap(capBodies[i]!, d, 20 + i * 16, -15, 0, false, i + 1));
const capCmds = cmds.splice(assembly);
const plate: Cmd[] = [
  ...cmds,
  ...capCmds,
  {
    command: "solid.move",
    params: { bodies: [lid], axis: [1, 0, 0], angle: "180 deg", origin: [0, 0, 0], translate: [0, r3(2 * W + 10), r3(lidTop)], name: "plate lid" },
  },
  { command: "inspect.measure", params: { bodies: [tray, lid, ...capBodies], summary: true } },
  ...[tray, lid, ...capBodies].map((body) => ({
    command: "file.export_3mf",
    params: { path: `${dir}/print/${body}.3mf`, bodies: [body], quality: "fine" },
  })),
];

add("appearance.assign", { bodies: [tray, lid], color: "#3d6fa8" });
add("appearance.assign", { bodies: [ref], color: "#1c1c1c" });
add("appearance.assign", { bodies: [capBody], color: "#e8b53a" });
add("component.from_bodies", { bodies: [tray, lid, ref, capBody] });
add("inspect.measure", { summary: true });
add("inspect.interference", { bodies: [tray, lid, ref, capBody] });

await Bun.write(`${dir}/remote-case.json`, JSON.stringify({ commands: cmds }, null, 1));
console.log(
  JSON.stringify({
    L: r3(L),
    W: r3(W),
    H: r3(lidTop),
    step: r3(step),
    pcbTop: r3(pcbTop),
    click: r3(beadOut - skirtGap),
    stemBelowSurface: r3(lidTop - pcbTop - stemH),
  }),
);
const run = await $`solidcraft-cli run ${dir}/remote-case.json --save ${dir}/remote-case.sc --results --json-out ${dir}/.remote-case-results.json`
  .nothrow()
  .quiet();
console.log(run.exitCode === 0 ? "built" : `FAILED\n${run.stdout.toString().slice(-1500)}\n${run.stderr.toString().slice(-1500)}`);

await $`mkdir -p ${dir}/print`.quiet();
await Bun.write(`${dir}/print/remote-plate.json`, JSON.stringify({ commands: plate }, null, 1));
const print = await $`solidcraft-cli run ${dir}/print/remote-plate.json --results --json-out ${dir}/print/.remote-plate-results.json`
  .nothrow()
  .quiet();
console.log(print.exitCode === 0 ? "3MF written" : `3MF FAILED\n${print.stdout.toString().slice(-1500)}\n${print.stderr.toString().slice(-1500)}`);
