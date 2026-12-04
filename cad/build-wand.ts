// Builds the threaded LED shaft and screw-on star as a SolidCraft design.
// Run: bun cad/build-wand.ts
// Writes cad/wand-tube-star.json (the command script) and cad/wand-tube-star.sc.
//
// Z is the wand's axis. Z values match the existing Light-staff design, whose
// handle ends at z = 142.6 and whose shaft starts at z = 140, so these parts
// drop onto that handle.

import { $ } from "bun";

// ---------- dimensions (mm) ----------
// The bore is sized to the rolled matrix: 80 mm wide, so 25.5 mm inside the
// roll plus the LEDs. 32.5 left a visible seam gap in the first print.
const tubeID = 29.5;
const tubeWall = 1.25;
const tubeOD = tubeID + 2 * tubeWall;
const midJoint = 306; // top of the lower half
const shaftTop = 472; // top of the upper half

// Thread: two-start metric profile, pitch 2, lead 4 (two turns to close).
// The screw is 0.6 mm smaller in diameter than the nut for printing clearance.
const pitch = 2;
const threadMale = Math.round((tubeOD + 2.4) * 100) / 100;
const threadFemale = Math.round((threadMale + 0.6) * 100) / 100;
const femaleBore = threadFemale - 1.0825 * pitch; // minor diameter of the nut
const threadLen = 9; // length of the screw
const socketDepth = 10.5; // depth of the nut: the screw plus 1.5 mm, so it seats on the shoulder, not the roof
const socketWall = 1.3;
const socketOD = threadFemale + 2 * socketWall;
const flangeH = 3; // shoulder the nut lands on

// Root: the plug on the bottom of the lower half that goes into the handle.
// These match the socket in the Light-staff handle: a 22.48 mm bore from
// z = 124 to 140, a 26.29 mm opening above it up to z = 142.6, and an M3 cross
// bolt along X at y = 6.5, z = 132.
const rootD = 22;
const rootBottom = 124.2;
const rootTop = 140; // the handle's top face
const hubD = 25.29; // passes through the handle's register ring
const hubTop = 142.8; // 0.2 mm above the ring
const wireBoreD = 6;
// Plug slot through the root and the tube floor, so the matrix lead can be
// threaded into the handle with its JST-SM 3-pin plug still on. JST datasheet:
// receptacle housing 10.5 x 7.5 mm plus a lock tab (about 9.2), plug housing
// 8 x 7.4 mm with lock wings about 14.8 mm across. The slot is moved away
// from the cross bolt, whose hole starts at y = 4.8.
const plugSlotX = 15.5;
const plugSlotY = 10;
const plugSlotR = 3;
const plugSlotCY = -1.7;
const boltD = 3.4;
const boltY = 6.5;
const boltZ = 132;
const floorZ = 148.2; // inside floor of the tube; the matrix stands on it

// LED matrix: 320 x 80 mm, rolled around its long axis, LEDs outward.
const matrixLen = 320;
const matrixInnerD = 80 / Math.PI; // 25.46
const matrixOuterD = matrixInnerD + 2 * 1.7;
const matrixBottom = floorZ;

// Star light: a 7-LED NeoPixel Jewel (22.95 mm disc) lying flat on top of the
// shaft, LEDs up. It sits in a carrier that rests on the shaft's top rim, so
// it stays with the shaft and no wires go into the collar or the star.
const jewelD = 22.95;
const jewelBoard = 1.6;
const jewelStack = 3.2; // board plus LEDs
const carrierFlange = 1.2; // sits on the shaft's rim, under the collar's roof
const carrierPlug = 2.8; // drops into the bore to centre it
const carrierWireHoleD = 17;

// Star top: the star and its nut are one piece that screws onto the shaft, so
// nothing is glued. It prints upright, nut down, without supports.
const collarNutDepth = threadLen + carrierFlange + 0.3; // room for the carrier's flange
const channelX = 24; // light path up into the star, across the star
const cupRim = 1; // straight rim on top of the flare the star stands on

// Star: five points, hollow, lit from below.
const starThickness = 20;
const starFace = 1.2; // front and back wall
const starWall = 1.6; // side wall
const starOuterR = 37; // 70 mm across
const starInnerR = 19.5;
const cavityDepth = starThickness - 2 * starFace;

// ---------- derived ----------
const rO = tubeOD / 2;
const rI = tubeID / 2;
const rM = threadMale / 2;
const rF = femaleBore / 2;
const rS = socketOD / 2;
const step = rS - rO; // radial step of the joint, also the 45 degree chamfer size

const lowShoulder = midJoint - threadLen; // 297
const topShoulder = shaftTop - threadLen; // 463

// The nut's roof is a 45 degree cone that closes down to the width of the
// star's cavity. Outside, the nut flares out at 45 degrees into a cup wide
// enough for the star's two lower points to stand on.
const rT = cavityDepth / 2;
const collarBottom = topShoulder;
const collarRoofStart = collarBottom + collarNutDepth;
const collarRoofEnd = collarRoofStart + (rF - rT);
const collarTop = Math.ceil(collarRoofEnd + 0.5);
const tipX = starOuterR * Math.cos((54 * Math.PI) / 180);
const tipDrop = starOuterR * Math.sin((54 * Math.PI) / 180);
const rCup = Math.ceil((Math.hypot(tipX, starThickness / 2) + 0.5) * 2) / 2;
const flareStart = collarTop - cupRim - (rCup - rS);
const starBottom = collarTop - 0.5; // the star is sunk 0.5 mm into the cup
const starZ = Math.round((starBottom + tipDrop) * 1000) / 1000;

type P = [number, number];
const r3 = (n: number) => Math.round(n * 1000) / 1000;

function starPoints(outer: number, inner: number): P[] {
  const pts: P[] = [];
  for (let k = 0; k < 10; k++) {
    const a = ((90 + k * 36) * Math.PI) / 180;
    const r = k % 2 === 0 ? outer : inner;
    pts.push([r3(r * Math.cos(a)), r3(starZ + r * Math.sin(a))]);
  }
  return pts;
}

// Inward offset of a closed polygon by d (vertices counter-clockwise).
function inset(pts: P[], d: number): P[] {
  const n = pts.length;
  const lines = pts.map((p, i) => {
    const q = pts[(i + 1) % n]!;
    const dx = q[0] - p[0];
    const dy = q[1] - p[1];
    const len = Math.hypot(dx, dy);
    const nx = -dy / len; // left normal = inward for counter-clockwise
    const ny = dx / len;
    return { px: p[0] + nx * d, py: p[1] + ny * d, dx, dy };
  });
  return lines.map((l2, i) => {
    const l1 = lines[(i + n - 1) % n]!;
    const det = l1.dx * l2.dy - l1.dy * l2.dx;
    const t = ((l2.px - l1.px) * l2.dy - (l2.py - l1.py) * l2.dx) / det;
    return [r3(l1.px + t * l1.dx), r3(l1.py + t * l1.dy)] as P;
  });
}

// Outline: the star with the notch between its two lower points filled in, so
// it has a flat foot on the cup and no overhang there.
const starOuter = starPoints(starOuterR, starInnerR).filter((_, k) => k !== 5);
// Cavity: the outline moved in by the wall. Under the upper edge of each side
// arm the cavity gets a flat ceiling, which prints as a short bridge between
// the front and back walls; the sloped edge itself would not.
const cav = inset(starOuter, starWall);
const starCavity: P[] = [
  cav[0]!,
  cav[1]!,
  [cav[1]![0], cav[2]![1]],
  cav[2]!,
  cav[3]!,
  cav[4]!,
  cav[5]!,
  cav[6]!,
  cav[7]!,
  [cav[8]![0], cav[7]![1]],
  cav[8]!,
];
const cavityFloor = cav[4]![1];

// ---------- command script ----------
type Cmd = { command: string; params: Record<string, unknown> };
const cmds: Cmd[] = [];
const add = (command: string, params: Record<string, unknown>) =>
  cmds.push({ command, params });

// A body of revolution from an (r, z) outline.
function revolve(name: string, outline: P[]) {
  add("sketch.create", { plane: "YZ", name: `${name} section` });
  add("sketch.line", { points: outline.map(([r, z]) => [r3(r), r3(z)]), closed: true });
  add("sketch.finish", {});
  add("solid.revolve", { axis: "Z", operation: "new", name: `${name} body`, body_name: name });
}

// The plane the star is drawn on: sketch x = world X, sketch y = world Z.
const starPlane = { origin: [0, 0, 0], x_dir: [1, 0, 0], y_dir: [0, 0, 1] };

// Lower shaft half: root plug for the handle, a 45 degree flare out to the
// tube, then a shoulder and the screw at the top. Prints upright, root down.
revolve("shell_lower", [
  [wireBoreD / 2, rootBottom],
  [rootD / 2, rootBottom],
  [rootD / 2, rootTop],
  [hubD / 2, rootTop],
  [hubD / 2, hubTop],
  [rO, hubTop + (rO - hubD / 2)],
  [rO, lowShoulder - flangeH - step],
  [rS, lowShoulder - flangeH],
  [rS, lowShoulder],
  [rM, lowShoulder],
  [rM, midJoint],
  [rI, midJoint],
  [rI, floorZ],
  [wireBoreD / 2, floorZ],
]);
add("solid.thread", {
  face: [rM, 0, midJoint - 2],
  from: [rM, 0, midJoint],
  designation: `M${threadMale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  tip: "start",
  name: "shell_lower screw",
});
add("solid.cylinder", {
  diameter: boltD,
  height: rootD + 8,
  base: [-(rootD / 2 + 4), boltY, boltZ],
  axis: "X",
  operation: "cut",
  targets: ["shell_lower"],
  name: "shell_lower cross bolt",
});
// Plug slot: a rounded rectangle made of two boxes and four corner cylinders.
{
  const z0 = rootBottom - 1;
  const h = floorZ - rootBottom + 2;
  const cut = { operation: "cut", targets: ["shell_lower"] };
  add("solid.box", {
    length: plugSlotX - 2 * plugSlotR,
    width: plugSlotY,
    height: h,
    center: [0, plugSlotCY, z0 + h / 2],
    ...cut,
    name: "plug slot tall",
  });
  add("solid.box", {
    length: plugSlotX,
    width: plugSlotY - 2 * plugSlotR,
    height: h,
    center: [0, plugSlotCY, z0 + h / 2],
    ...cut,
    name: "plug slot wide",
  });
  for (const sx of [-1, 1])
    for (const sy of [-1, 1])
      add("solid.cylinder", {
        diameter: 2 * plugSlotR,
        height: h,
        base: [
          sx * (plugSlotX / 2 - plugSlotR),
          r3(plugSlotCY + sy * (plugSlotY / 2 - plugSlotR)),
          z0,
        ],
        ...cut,
        name: `plug slot corner ${sx > 0 ? "+" : "-"}x${sy > 0 ? "+" : "-"}y`,
      });
}

// Upper shaft half: nut at the bottom, the same screw again at the top.
revolve("shell_upper", [
  [rF, lowShoulder],
  [rS, lowShoulder],
  [rS, lowShoulder + socketDepth + socketWall],
  [rO, lowShoulder + socketDepth + socketWall + step],
  [rO, topShoulder - flangeH - step],
  [rS, topShoulder - flangeH],
  [rS, topShoulder],
  [rM, topShoulder],
  [rM, shaftTop],
  [rI, shaftTop],
  [rI, lowShoulder + socketDepth + (rF - rI)],
  [rF, lowShoulder + socketDepth],
]);
add("solid.thread", {
  face: [rF, 0, lowShoulder + 2],
  from: [rF, 0, lowShoulder],
  designation: `M${threadFemale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  name: "shell_upper nut",
});
add("solid.thread", {
  face: [rM, 0, shaftTop - 2],
  from: [rM, 0, shaftTop],
  designation: `M${threadMale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  tip: "start",
  name: "shell_upper screw",
});

// Star top: the nut and cup as a body of revolution, then the star joined on.
revolve("star_top", [
  [rF, collarBottom],
  [rS, collarBottom],
  [rS, flareStart],
  [rCup, collarTop - cupRim],
  [rCup, collarTop],
  [rT, collarTop],
  [rT, collarRoofEnd],
  [rF, collarRoofStart],
]);
add("solid.thread", {
  face: [rF, 0, collarBottom + 2],
  from: [rF, 0, collarBottom],
  designation: `M${threadFemale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  name: "star_top nut",
});
add("sketch.create", { plane: starPlane, name: "star outline" });
add("sketch.line", { points: starOuter, closed: true });
add("sketch.finish", {});
add("solid.extrude", {
  distance: starThickness,
  direction: "symmetric",
  operation: "join",
  targets: ["star_top"],
  name: "star prism",
});
add("sketch.create", { plane: starPlane, name: "star cavity outline" });
add("sketch.line", { points: starCavity, closed: true });
add("sketch.finish", {});
add("solid.extrude", {
  distance: cavityDepth,
  direction: "symmetric",
  operation: "cut",
  targets: ["star_top"],
  name: "star cavity",
});
// Light channel from the nut's roof up into the cavity. It starts where the
// roof cone is as wide as the channel, so it adds no ceiling inside.
const channelBottom = collarRoofStart + (rF - Math.hypot(channelX / 2, rT));
const channelTop = cavityFloor + 1;
add("solid.box", {
  length: channelX,
  width: cavityDepth,
  height: channelTop - channelBottom,
  center: [0, 0, (channelTop + channelBottom) / 2],
  operation: "cut",
  targets: ["star_top"],
  name: "star light channel",
});

// Jewel carrier: a ring that rests on the shaft's top rim and holds the Jewel.
const carrierTop = shaftTop + carrierFlange;
const jewelSeat = carrierTop - jewelBoard - 1.2; // board sits 1.2 mm below the rim
revolve("jewel_carrier", [
  [carrierWireHoleD / 2, shaftTop - carrierPlug],
  [rI - 0.2, shaftTop - carrierPlug],
  [rI - 0.2, shaftTop],
  [rO, shaftTop],
  [rO, carrierTop],
  [jewelD / 2 + 0.25, carrierTop],
  [jewelD / 2 + 0.25, jewelSeat],
  [carrierWireHoleD / 2, jewelSeat],
]);

// Reference bodies (not printed): the rolled matrix and the Jewel.
revolve("ref_led_matrix", [
  [matrixInnerD / 2, matrixBottom],
  [matrixOuterD / 2, matrixBottom],
  [matrixOuterD / 2, matrixBottom + matrixLen],
  [matrixInnerD / 2, matrixBottom + matrixLen],
]);
add("solid.cylinder", {
  diameter: jewelD,
  height: jewelStack,
  base: [0, 0, jewelSeat],
  operation: "new",
  name: "ref_led_jewel disc",
  body_name: "ref_led_jewel",
});

// Print plate: the same parts, each stood on its print face and spread out.
const printed = ["shell_lower", "shell_upper", "star_top", "jewel_carrier"];
const plate: Cmd[] = [
  ...cmds,
  { command: "solid.move", params: { bodies: ["shell_lower"], translate: [-60, 45, -rootBottom], name: "plate shell_lower" } },
  { command: "solid.move", params: { bodies: ["shell_upper"], translate: [-60, -10, -lowShoulder], name: "plate shell_upper" } },
  { command: "solid.move", params: { bodies: ["star_top"], translate: [20, 30, -collarBottom], name: "plate star_top" } },
  { command: "solid.move", params: { bodies: ["jewel_carrier"], translate: [20, -35, -(shaftTop - carrierPlug)], name: "plate jewel_carrier" } },
  { command: "inspect.measure", params: { bodies: printed, summary: true } },
];

add("appearance.assign", { bodies: ["shell_lower", "shell_upper"], color: "#bfeee8", opacity: 0.35 });
add("appearance.assign", { bodies: ["star_top"], color: "#f5c04a", opacity: 0.45 });
add("appearance.assign", { bodies: ["jewel_carrier"], color: "#f2f2f2" });
add("appearance.assign", { bodies: ["ref_led_matrix"], color: "#2b2b2b" });
add("appearance.assign", { bodies: ["ref_led_jewel"], color: "#111111" });

// One component per part, so the design opens as an assembly.
add("component.from_bodies", {
  bodies: ["shell_lower", "shell_upper", "star_top", "jewel_carrier", "ref_led_matrix", "ref_led_jewel"],
});

const dir = import.meta.dir;

// The base: the handle, battery door, end cap and USB-C carrier of the earlier
// Light-staff design ("Grip assembly"), exported once from Light-staff.sc to
// handle-base.step. It comes in where that design had it, so its socket meets
// the root plug above. It is the old handle as it was, not yet reworked for
// the T-Energy board, the button or the plug slot.
const baseBodies = ["handle", "battery_door", "end_cap", "usb_carrier"];
add("file.insert_step", { path: `${dir}/handle-base.step`, name: "base" });
add("appearance.assign", { bodies: baseBodies, color: "#4a4f57" });

await Bun.write(`${dir}/wand-tube-star.json`, JSON.stringify({ commands: cmds }, null, 1));
console.log(
  JSON.stringify({ tubeID, tubeOD, threadMale, threadFemale, socketOD, collarTop, rCup, starZ, cavityFloor, total: r3(starZ + starOuterR) }),
);
const run = await $`solidcraft-cli run ${dir}/wand-tube-star.json --save ${dir}/wand-tube-star.sc`
  .nothrow()
  .quiet();
console.log(run.exitCode === 0 ? "built" : `FAILED\n${run.stderr.toString()}`);

// 3MF files for the slicer: one plate per material and one file per part.
// Plate 1 is the clear shaft and star, plate 2 the opaque base.
await $`mkdir -p ${dir}/print`.quiet();
plate.push({
  command: "file.export_3mf",
  params: { path: `${dir}/print/plate_1_shaft.3mf`, bodies: printed, quality: "fine" },
});
for (const body of printed) {
  plate.push({
    command: "file.export_3mf",
    params: { path: `${dir}/print/${body}.3mf`, bodies: [body], quality: "fine" },
  });
}
await Bun.write(`${dir}/print/plate.json`, JSON.stringify({ commands: plate }, null, 1));
const print = await $`solidcraft-cli run ${dir}/print/plate.json --results --json-out ${dir}/print/.plate-results.json`
  .nothrow()
  .quiet();
console.log(print.exitCode === 0 ? "3MF written" : `3MF FAILED\n${print.stderr.toString()}`);

// Plate 2: the base, in the print orientations of the Light-staff project.
// The handle stands on its butt, the cap on its rim and the USB-C carrier on
// its flange, as they sit in the assembly. The battery door is turned a
// quarter turn about X so its outer (+Y) face is on the bed.
const doorOuterY = 16.4;
const doorMidZ = (13.1 + 123.85) / 2;
const basePlate: Cmd[] = [
  { command: "solid.move", params: { bodies: ["handle"], translate: [-45, 0, 0], name: "plate handle" } },
  {
    command: "solid.move",
    params: {
      bodies: ["battery_door"],
      axis: [1, 0, 0],
      angle: "-90 deg",
      origin: [0, 0, 0],
      translate: [5, r3(-doorMidZ), doorOuterY],
      name: "plate battery_door",
    },
  },
  { command: "solid.move", params: { bodies: ["end_cap"], translate: [50, 30, 7], name: "plate end_cap" } },
  { command: "solid.move", params: { bodies: ["usb_carrier"], translate: [50, -20, 4.38], name: "plate usb_carrier" } },
  { command: "inspect.measure", params: { bodies: baseBodies, summary: true } },
  { command: "inspect.interference", params: { bodies: baseBodies } },
  { command: "file.export_3mf", params: { path: `${dir}/print/plate_2_base.3mf`, bodies: baseBodies, quality: "fine" } },
  ...baseBodies.map((body) => ({
    command: "file.export_3mf",
    params: { path: `${dir}/print/${body}.3mf`, bodies: [body], quality: "fine" },
  })),
];
await Bun.write(`${dir}/print/base-plate.json`, JSON.stringify({ commands: basePlate }, null, 1));
const basePrint =
  await $`solidcraft-cli run ${dir}/print/base-plate.json --in ${dir}/handle-base.step --results --json-out ${dir}/print/.base-plate-results.json`
    .nothrow()
    .quiet();
console.log(basePrint.exitCode === 0 ? "base plate written" : `base plate FAILED\n${basePrint.stderr.toString()}`);

// Test piece: a 30 mm slice of the shaft with the real bore and the real screw
// on top. Slide it over the rolled matrix to check the roll fits, and screw
// star_top onto it to check the thread clearance, before the tall prints.
const testH = 30;
const testShoulder = testH - threadLen;
const test: Cmd[] = [
  { command: "sketch.create", params: { plane: "YZ", name: "test_tube section" } },
  {
    command: "sketch.line",
    params: {
      points: [
        [rI, 0],
        [rO, 0],
        [rO, testShoulder - flangeH - step],
        [rS, testShoulder - flangeH],
        [rS, testShoulder],
        [rM, testShoulder],
        [rM, testH],
        [rI, testH],
      ].map(([r, z]) => [r3(r!), r3(z!)]),
      closed: true,
    },
  },
  { command: "sketch.finish", params: {} },
  { command: "solid.revolve", params: { axis: "Z", operation: "new", name: "test_tube body", body_name: "test_tube" } },
  {
    command: "solid.thread",
    params: {
      face: [rM, 0, testH - 2],
      from: [rM, 0, testH],
      designation: `M${threadMale}xPh${2 * pitch}P${pitch}`,
      modeled: true,
      tip: "start",
      name: "test_tube screw",
    },
  },
  { command: "inspect.measure", params: { summary: true } },
  { command: "file.export_3mf", params: { path: `${dir}/print/test_tube.3mf`, bodies: ["test_tube"], quality: "fine" } },
];
await Bun.write(`${dir}/print/test-tube.json`, JSON.stringify({ commands: test }, null, 1));
const testRun = await $`solidcraft-cli run ${dir}/print/test-tube.json --save ${dir}/print/test_tube.sc --results --json-out ${dir}/print/.test-results.json`
  .nothrow()
  .quiet();
console.log(testRun.exitCode === 0 ? "test tube written" : `TEST TUBE FAILED\n${testRun.stderr.toString()}`);

// Fit gauge: four plain rings with different bores, to find the bore the
// rolled matrix fills without a seam gap. The shortest ring is the tightest.
const gaugeBores = [29.5, 30, 30.5, 31];
const gauge: Cmd[] = [];
gaugeBores.forEach((bore, i) => {
  const h = 8 + 3 * i;
  const name = `gauge_${String(bore).replace(".", "_")}`;
  gauge.push(
    { command: "sketch.create", params: { plane: "YZ", name: `${name} section` } },
    {
      command: "sketch.line",
      params: {
        points: [
          [bore / 2, 0],
          [bore / 2 + tubeWall, 0],
          [bore / 2 + tubeWall, h],
          [bore / 2, h],
        ],
        closed: true,
      },
    },
    { command: "sketch.finish", params: {} },
    { command: "solid.revolve", params: { axis: "Z", operation: "new", name: `${name} body`, body_name: name } },
    { command: "solid.move", params: { bodies: [name], translate: [(i - 1.5) * 40, 0, 0], name: `plate ${name}` } },
  );
});
gauge.push(
  { command: "inspect.measure", params: { summary: true } },
  { command: "file.export_3mf", params: { path: `${dir}/print/fit_gauge.3mf`, quality: "fine" } },
);
await Bun.write(`${dir}/print/fit-gauge.json`, JSON.stringify({ commands: gauge }, null, 1));
const gaugeRun = await $`solidcraft-cli run ${dir}/print/fit-gauge.json --results --json-out ${dir}/print/.gauge-results.json`
  .nothrow()
  .quiet();
console.log(gaugeRun.exitCode === 0 ? "fit gauge written" : `FIT GAUGE FAILED\n${gaugeRun.stderr.toString()}`);

// One Bambu Studio project with both plates, for the X1C (see build-bambu.ts).
const bambu = await $`bun ${dir}/build-bambu.ts`.nothrow().quiet();
console.log(bambu.exitCode === 0 ? "Bambu project written" : `Bambu project FAILED\n${bambu.stderr.toString()}`);
