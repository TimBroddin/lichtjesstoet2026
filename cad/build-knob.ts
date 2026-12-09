// Builds a replacement knob for the M5Stack FACES encoder panel (the remote,
// option 1), whose own knob is lost.
// Run: bun cad/build-knob.ts
// Writes cad/knob.json (the command script), cad/knob.sc and the print files
// cad/print/knob.3mf and cad/print/knob_socket_tests.3mf.
// Then: bun cad/build-bambu.ts knob   (the Bambu Studio project)
//
// The knob is a cup turned upside down: a top, a thin wall that reaches down
// into the round opening of the panel, and a short hub inside that pushes
// onto the encoder's shaft. It rests on the tip of the shaft. Printed in a
// white or clear filament, the twelve lights under it shine through the wall.
//
// Heights are "u": mm above the circuit board at the bottom of the opening.

import { $ } from "bun";

// ---------- the panel, measured by Tim on 9 December (mm) ----------
const shaftD = 5.91; // the encoder's shaft
const openingD = 35.71; // the round opening in the panel's shell
const openingDepth = 7.38; // from the shell's face down to the bottom of the opening
const shaftTop = 19.64; // the tip of the shaft above the bottom of the opening
// Not measured. The encoder is taken to be the common kind with a 20 mm
// shaft: its threaded neck can reach 13.5 above the board, and a press moves
// the shaft 0.5 down. The lights are taken to be at most 1.6 high.
const neckTop = 13.5;
const pressTravel = 0.5;
const lightH = 1.6;

// ---------- the knob ----------
const gap = 0.45; // all round, between the knob and the opening
const knobD = r3(openingD - 2 * gap);
const wall = 1.6;
const topT = 2;
const top = r3(shaftTop + topT);
const skirtBottom = 4; // clears the lights, also when pressed
const hubD = 10;
const hubBottom = r3(neckTop + pressTravel + 0.6); // clears the neck, also when pressed
const grip = r3(shaftTop - hubBottom); // how much of the shaft is in the hub
// Grooves down the outside, for a finger to turn it by. The first print was
// smooth and slipped (Tim, 9 December). Each is a round cut 0.6 deep and about
// 1.5 wide; they are shallower than the top edge's chamfer, so the top face
// stays round.
const grooves = 36;
const grooveD = 1.6;
const grooveDepth = 0.6;

// How the hub holds the shaft. The shaft's shape was not known (round with a
// flat, or with fine ridges), so the knob has a round hole with three thin
// ribs that work on both, and there is a strip of four test sockets. The
// first print, with socket 1, fits (Tim, 9 December).
type Socket = { boreD: number; ribD?: number; flat?: number };
// ribD: the circle the three ribs leave free. flat: the D's size across the flat.
const sockets: Socket[] = [
  { boreD: 6.15, ribD: 5.85 },
  { boreD: 6.15, ribD: 5.65 },
  { boreD: 6.2, flat: 4.7 },
  { boreD: 6.05, flat: 4.55 },
];
const knobSocket = sockets[0]!;
const ribRodD = 1;

function r3(n: number) {
  return Math.round(n * 1000) / 1000;
}
type Cmd = { command: string; params: Record<string, unknown> };
const cmds: Cmd[] = [];
const add = (command: string, params: Record<string, unknown>) => cmds.push({ command, params });
const cut = (body: string) => ({ operation: "cut", targets: [body] });
const join = (body: string) => ({ operation: "join", targets: [body] });

// The hole for the shaft, with its ribs or its flat, in a hub whose mouth is
// at height m0 and whose hole ends at m1 (m0 may be above m1: mouth up).
function socket(body: string, s: Socket, x: number, y: number, m0: number, m1: number) {
  const lo = Math.min(m0, m1);
  const hi = Math.max(m0, m1);
  const mouthUp = m0 > m1;
  // 0.1 past the mouth, so the cut is clean.
  add("solid.cylinder", {
    diameter: s.boreD,
    height: r3(hi - lo + 0.1),
    base: [x, y, r3(mouthUp ? lo : lo - 0.1)],
    name: `${body} hole`,
    ...cut(body),
  });
  // The filling starts 0.8 in from the mouth, so the shaft finds the hole first.
  const fillLo = r3(mouthUp ? lo : lo + 0.8);
  const fillH = r3(hi - lo - 0.8);
  if (s.ribD !== undefined) {
    for (let i = 0; i < 3; i++) {
      const a = ((90 + i * 120) * Math.PI) / 180;
      const rc = s.ribD / 2 + ribRodD / 2;
      add("solid.cylinder", {
        diameter: ribRodD,
        height: fillH,
        base: [r3(x + rc * Math.cos(a)), r3(y + rc * Math.sin(a)), fillLo],
        name: `${body} rib ${i + 1}`,
        ...join(body),
      });
    }
  }
  if (s.flat !== undefined) {
    const x0 = r3(x + s.flat - s.boreD / 2);
    const x1 = r3(x + s.boreD / 2 + 0.4);
    add("solid.box", {
      length: r3(x1 - x0),
      width: r3(s.boreD - 1),
      height: fillH,
      center: [r3((x0 + x1) / 2), y, r3(fillLo + fillH / 2)],
      name: `${body} flat`,
      ...join(body),
    });
  }
}

// The knob. In use the board is at z0 and the top is up; for printing the top
// lies on the bed and the mouth is up.
function knob(body: string, x: number, y: number, z0: number, topUp: boolean) {
  const z = (u: number) => r3(topUp ? z0 + u : z0 + top - u);
  const cyl = (name: string, d: number, u0: number, u1: number, extra: Record<string, unknown>) =>
    add("solid.cylinder", {
      diameter: d,
      height: r3(Math.abs(u1 - u0)),
      base: [x, y, Math.min(z(u0), z(u1))],
      name: `${body} ${name}`,
      ...extra,
    });
  cyl("outside", knobD, skirtBottom, top, { operation: "new", body_name: body });
  add("solid.chamfer", { edges: [[r3(x + knobD / 2), y, z(top)]], distance: 1, body, name: `${body} top edge` });
  add("solid.chamfer", { edges: [[r3(x + knobD / 2), y, z(skirtBottom)]], distance: 0.4, body, name: `${body} bottom edge` });
  cyl("inside", r3(knobD - 2 * wall), skirtBottom - 0.1, shaftTop, cut(body));
  cyl("hub", hubD, hubBottom, shaftTop + 0.3, join(body));
  socket(body, knobSocket, x, y, z(hubBottom), z(shaftTop));
  const rc = knobD / 2 + grooveD / 2 - grooveDepth;
  for (let i = 0; i < grooves; i++) {
    const a = ((i + 0.5) * 2 * Math.PI) / grooves;
    add("solid.cylinder", {
      diameter: grooveD,
      height: r3(top - skirtBottom + 0.2),
      base: [r3(x + rc * Math.cos(a)), r3(y + rc * Math.sin(a)), r3(Math.min(z(skirtBottom), z(top)) - 0.1)],
      name: `${body} groove ${i + 1}`,
      ...cut(body),
    });
  }
}

// A strip with the four sockets, mouths up, each marked with one to four
// dimples. Each hub is as deep as the knob's.
const strip = "knob_socket_tests";
const stripT = 1.2;
function socketTests(x: number, y: number) {
  const pitch = 14;
  const len = pitch * sockets.length + 2;
  add("solid.box", {
    length: len,
    width: 16,
    height: stripT,
    center: [r3(x + len / 2), y, stripT / 2],
    name: `${strip} strip`,
    operation: "new",
    body_name: strip,
  });
  sockets.forEach((s, i) => {
    const cx = r3(x + 1 + pitch / 2 + i * pitch);
    add("solid.cylinder", { diameter: hubD, height: r3(grip + 0.3), base: [cx, y, r3(stripT - 0.3)], name: `${strip} hub ${i + 1}`, ...join(strip) });
    socket(strip, s, cx, y, r3(stripT + grip), stripT);
    for (let d = 0; d <= i; d++)
      add("solid.cylinder", {
        diameter: 1.2,
        height: 0.6,
        base: [r3(cx - 3 + d * 2), r3(y - 6.6), r3(stripT - 0.5)],
        name: `${strip} mark ${i + 1}.${d + 1}`,
        ...cut(strip),
      });
  });
}

// ---------- the model: the knob on its shaft, in the opening ----------
const ref = "panel_ref";
add("solid.cylinder", { diameter: 50, height: openingDepth, base: [0, 0, 0], name: "ref shell", operation: "new", body_name: ref });
add("solid.cylinder", { diameter: openingD, height: r3(openingDepth + 0.2), base: [0, 0, -0.1], name: "ref opening", ...cut(ref) });
add("solid.cylinder", { diameter: 50, height: 1.6, base: [0, 0, -1.6], name: "ref board", ...join(ref) });
add("solid.cylinder", { diameter: 7, height: neckTop, base: [0, 0, 0], name: "ref neck", ...join(ref) });
add("solid.cylinder", { diameter: shaftD, height: shaftTop, base: [0, 0, 0], name: "ref shaft", ...join(ref) });
const inPlace = "knob_in_place";
knob(inPlace, 0, 0, 0, true);

const dir = import.meta.dir;

// Print files: the knob with its top on the bed, the strip as it lies. Neither
// needs supports.
const assembly = cmds.length;
const printKnob = "knob";
knob(printKnob, 0, 60, 0, false);
socketTests(-30, 95);
const printCmds = cmds.splice(assembly);
const plate: Cmd[] = [
  ...printCmds,
  { command: "inspect.measure", params: { bodies: [printKnob, strip], summary: true } },
  ...[printKnob, strip].map((body) => ({
    command: "file.export_3mf",
    params: { path: `${dir}/print/${body}.3mf`, bodies: [body], quality: "fine" },
  })),
];

add("appearance.assign", { bodies: [inPlace], color: "#f2f2ee" });
add("appearance.assign", { bodies: [ref], color: "#9a9a9a" });
add("inspect.measure", { summary: true });
add("inspect.interference", { bodies: [inPlace, ref] });

await Bun.write(`${dir}/knob.json`, JSON.stringify({ commands: cmds }, null, 1));
console.log(
  JSON.stringify({
    knobD,
    height: r3(top - skirtBottom),
    aboveShell: r3(top - openingDepth),
    intoOpening: r3(openingDepth - skirtBottom),
    aboveBoard: skirtBottom,
    wallInGroove: r3(wall - grooveDepth),
    aboveLightsWhenPressed: r3(skirtBottom - pressTravel - lightH),
    grip,
    hubAboveNeckWhenPressed: r3(hubBottom - pressTravel - neckTop),
  }),
);
const run = await $`solidcraft-cli run ${dir}/knob.json --save ${dir}/knob.sc --results --json-out ${dir}/.knob-results.json`.nothrow().quiet();
console.log(run.exitCode === 0 ? "built" : `FAILED\n${run.stdout.toString().slice(-1500)}\n${run.stderr.toString().slice(-1500)}`);

await $`mkdir -p ${dir}/print`.quiet();
await Bun.write(`${dir}/print/knob-plate.json`, JSON.stringify({ commands: plate }, null, 1));
const print = await $`solidcraft-cli run ${dir}/print/knob-plate.json --results --json-out ${dir}/print/.knob-plate-results.json`.nothrow().quiet();
console.log(print.exitCode === 0 ? "3MF written" : `3MF FAILED\n${print.stdout.toString().slice(-1500)}\n${print.stderr.toString().slice(-1500)}`);
