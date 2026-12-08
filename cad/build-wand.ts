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

// Foot: how the lower half sits on the handle. Nothing here twists except
// the ring nut, so the panel's wires are never turned. (Until 4 December this
// was a 22 mm root plug locked with an M3 cross bolt.)
//   - The lower half ends in a flat flange, the foot. It is also the face the
//     part is printed on.
//   - The handle ends in a neck: a threaded collar with a post in the middle.
//     The tube goes over the post and the matrix stands on top of the post.
//   - Two lugs on the neck sit in slots in the foot, so the shaft cannot turn.
//   - A ring nut, slid over the shaft from above before the upper half goes
//     on, screws onto the neck and clamps the foot.
const floorZ = 148.2; // top of the post; the matrix stands on it
const postH = 12; // how far the post goes into the tube
const seatZ = floorZ - postH; // the neck's top face and the foot's underside
const postD = tubeID - 0.3;
const neckBoreD = 24; // wire way (the JST-SM plug is 14.8 mm across its lock wings), and a finger's way to the button's nut
const footT = 3;
const footFillet = 2.5; // 45 degree, where the foot meets the tube
const neckMale = 45; // the neck's screw, same two-start profile as the shaft's
const neckFemale = neckMale + 0.6;
const neckFemaleBore = neckFemale - 1.0825 * pitch; // 43.44
const footD = neckFemaleBore - 1; // the nut's thread has to pass over the foot
const neckThreadLen = 10;
const neckBaseT = 4; // flat base under the thread; on the real handle this is the handle
const nutEngage = 9; // thread in use; an odd number so the drawn threads mesh (pitch 2)
const nutLipT = 2.5;
const nutWall = 2.2;
const nutOD = neckFemale + 2 * nutWall; // 50
const nutLipHole = Math.round((tubeOD + 2.4 + 0.6 + 2 * socketWall + 0.6) * 100) / 100; // passes the mid joint (37.6)
const lugW = 5;
const lugH = footT - 0.4; // stays under the nut's lip
const lugR0 = 17;
const lugR1 = 20.5;
const slotW = lugW + 0.6;
const slotR0 = lugR0 - 0.4;

// Handle (4 December): three printed parts.
//   - handle: a rounded-rectangle grip with the neck on top and a screw at the
//     bottom. Inside it is one straight cavity, open at the bottom.
//   - sled: a tray for the T-Energy board and the motion sensor. Everything is
//     soldered on the bench, then the sled is slid in from the bottom.
//   - end_cap: screws onto the bottom and clamps the sled's foot. Only the
//     cap turns.
// The board lies with its chip side to the sled's floor (-Y) and the cell
// toward the button (+Y), aerial end up. Seen like that its USB socket is on
// the -X edge and its switch on the +X edge, both near the bottom end.
// Measured by Tim: 91 x 29 mm, 25 mm high with a cell. The shop says 91.6 x
// 29.0. Positions of the socket and the switch are taken from his photos.
const boardL = 91.6;
const boardW = 29.0;
const boardT = 1.6;
const chipSideGap = 4.0; // under the board; the parts there are about 3 mm tall
const cellSideH = 20.3; // board to top of cell: 25 overall, less the board and the chip side
const cavX = 33.2; // cavity, across the board
const cavY = 29.2; // cavity, through board and cell
const cavR = 19.8; // the cavity's corners are cut by this circle, so it also passes the bottom screw
const hWall = 2.4;
const outX = cavX + 2 * hWall; // 38
const outY = cavY + 2 * hWall; // 34
const outR = cavR + hWall;
const sledGap = 0.2;
const sledFloorT = 1.6;
const sledWall = 1.6;
const yFloor0 = -cavY / 2 + sledGap; // underside of the sled
const yFloorTop = yFloor0 + sledFloorT;
const yPcb0 = yFloorTop + chipSideGap; // chip face of the board
const yPcb1 = yPcb0 + boardT; // battery face of the board
const yWallTop = yPcb1 + 2;
const pocketHalf = boardW / 2 + 0.3;
const sledHalf = cavX / 2 - sledGap;
const collarZ = seatZ - neckThreadLen - neckBaseT; // underside of the collar below the neck's screw
const cavConeZ = 117.5; // from here the cavity narrows at 45 degrees to the neck's hole
const sledTop = cavConeZ - 0.5;
const padZone = 27; // sled above the board: the sensor's place
const boardTopZ = sledTop - padZone; // aerial end of the board's pocket
const boardZ0 = boardTopZ - (boardL + 0.6); // bottom end of the pocket
const rimZ = boardZ0 - 7.5; // the handle's bottom rim
const capThreadLen = 10;
const sledFootT = 2.5;
const sledFootR = 20.6; // wider than the cavity, narrower than the cap's thread
const capFloorT = 2.5;
const capTop = rimZ + capThreadLen - 0.5;
const capFloorTop = rimZ - sledFootT - 0.1;
const capBottom = capFloorTop - capFloorT;
const buttonZ = 104;
const buttonHoleD = 16.2; // 16 mm pushbutton; its depth is not measured yet (15 mm assumed)
const usbZ = boardZ0 + 0.3 + 12.5; // centre of the micro-USB socket
const switchZ = boardZ0 + 0.3 + 10; // centre of the slide switch
// GY-521 module: 20 x 15 mm (Tim, 4 December). It lies with its 20 mm side
// across the sled and its pin row next to the main board, so its X arrow
// points to the tip.
const sensorW = 20; // across the sled
const sensorL = 15; // along the sled
const padFit = 0.3; // clearance on each side
const padW = sensorW + 2 * padFit;
const padL = sensorL + 2 * padFit;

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
function revolve(name: string, outline: P[], into: Cmd[] = cmds) {
  into.push(
    { command: "sketch.create", params: { plane: "YZ", name: `${name} section` } },
    { command: "sketch.line", params: { points: outline.map(([r, z]) => [r3(r), r3(z)]), closed: true } },
    { command: "sketch.finish", params: {} },
    { command: "solid.revolve", params: { axis: "Z", operation: "new", name: `${name} body`, body_name: name } },
  );
}

// The plane the star is drawn on: sketch x = world X, sketch y = world Z.
const starPlane = { origin: [0, 0, 0], x_dir: [1, 0, 0], y_dir: [0, 0, 1] };

// Lower shaft half: the foot at the bottom, then the tube, a shoulder and the
// screw at the top. Open at the bottom. Prints upright, foot down.
revolve("shell_lower", [
  [rI, seatZ],
  [footD / 2 - 0.4, seatZ],
  [footD / 2, seatZ + 0.4],
  [footD / 2, seatZ + footT],
  [rO + footFillet, seatZ + footT],
  [rO, seatZ + footT + footFillet],
  [rO, lowShoulder - flangeH - step],
  [rS, lowShoulder - flangeH],
  [rS, lowShoulder],
  [rM, lowShoulder],
  [rM, midJoint],
  [rI, midJoint],
]);
add("solid.thread", {
  face: [rM, 0, midJoint - 2],
  from: [rM, 0, midJoint],
  designation: `M${threadMale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  tip: "start",
  name: "shell_lower screw",
});
// Slots in the foot for the neck's lugs, open to the rim.
function footSlots(body: string, into: Cmd[] = cmds) {
  for (const sx of [-1, 1])
    into.push({
      command: "solid.box",
      params: {
        length: footD / 2 + 1 - slotR0,
        width: slotW,
        height: footT + 0.5,
        center: [r3((sx * (slotR0 + footD / 2 + 1)) / 2), 0, r3(seatZ - 0.5 + (footT + 0.5) / 2)],
        operation: "cut",
        targets: [body],
        name: `${body} lug slot ${sx > 0 ? "+" : "-"}x`,
      },
    });
}
footSlots("shell_lower");

// Ring nut: slides over the shaft from above and screws onto the neck. The
// lip at its top presses on the foot. Prints lip down.
const nutTop = seatZ + footT + nutLipT;
const nutBottom = seatZ - nutEngage;
revolve("union_nut", [
  [neckFemaleBore / 2, nutBottom],
  [nutOD / 2 - 0.6, nutBottom],
  [nutOD / 2, nutBottom + 0.6],
  [nutOD / 2, nutTop - 1],
  [nutOD / 2 - 1, nutTop],
  [nutLipHole / 2, nutTop],
  [nutLipHole / 2, nutTop - nutLipT],
  [neckFemaleBore / 2, nutTop - nutLipT],
]);
add("solid.thread", {
  face: [neckFemaleBore / 2, 0, nutBottom + 2],
  from: [neckFemaleBore / 2, 0, nutBottom],
  designation: `M${neckFemale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  name: "union_nut thread",
});
// Turned a quarter so the drawn threads mesh with the neck's. (Checked: the
// nut and neck overlap at 0, 45 and 135 degrees and are clear at 90.)
add("solid.move", { bodies: ["union_nut"], axis: [0, 0, 1], angle: "90 deg", origin: [0, 0, 0], name: "union_nut turned to mesh" });

// The neck's two lugs, for the handle and for the test piece.
function neckLugs(body: string, into: Cmd[] = cmds) {
  for (const sx of [-1, 1])
    into.push({
      command: "solid.box",
      params: {
        length: lugR1 - lugR0,
        width: lugW,
        height: lugH + 0.5,
        center: [(sx * (lugR0 + lugR1)) / 2, 0, r3(seatZ - 0.5 + (lugH + 0.5) / 2)],
        operation: "join",
        targets: [body],
        name: `${body} lug ${sx > 0 ? "+" : "-"}x`,
      },
    });
}
const box = (name: string, x: [number, number], y: [number, number], z: [number, number], rest: Record<string, unknown>) =>
  add("solid.box", {
    length: r3(x[1] - x[0]),
    width: r3(y[1] - y[0]),
    height: r3(z[1] - z[0]),
    center: [r3((x[0] + x[1]) / 2), r3((y[0] + y[1]) / 2), r3((z[0] + z[1]) / 2)],
    name,
    ...rest,
  });

// Handle. First the round parts as one body of revolution: the bottom screw,
// a core, the 45 degree flare up to the collar, the neck's screw and the post.
const coreR = outY / 2;
revolve("handle", [
  [1, rimZ],
  [neckMale / 2, rimZ],
  [neckMale / 2, rimZ + capThreadLen],
  [coreR, rimZ + capThreadLen],
  [coreR, collarZ - (nutOD / 2 - coreR)],
  [nutOD / 2, collarZ],
  [nutOD / 2, seatZ - neckThreadLen],
  [neckMale / 2, seatZ - neckThreadLen],
  [neckMale / 2, seatZ],
  [postD / 2, seatZ],
  [postD / 2, floorZ - 0.8],
  [postD / 2 - 0.8, floorZ],
  [1, floorZ],
]);
add("solid.thread", {
  face: [neckMale / 2, 0, seatZ - 2],
  from: [neckMale / 2, 0, seatZ],
  designation: `M${neckMale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  tip: "start",
  name: "handle neck screw",
});
add("solid.thread", {
  face: [neckMale / 2, 0, rimZ + 5],
  from: [neckMale / 2, 0, rimZ],
  designation: `M${neckMale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  tip: "start",
  name: "handle bottom screw",
});
neckLugs("handle");
// The grip: a rectangle with its corners cut by a circle.
add("solid.cylinder", {
  diameter: 2 * outR,
  height: r3(collarZ - (rimZ + capThreadLen)),
  base: [0, 0, r3(rimZ + capThreadLen)],
  operation: "new",
  name: "handle grip round",
  body_name: "handle_grip",
});
box("handle grip flats", [-outX / 2, outX / 2], [-outY / 2, outY / 2], [rimZ, collarZ + 1], { operation: "new", body_name: "handle_grip_box" });
add("solid.combine", { target: "handle_grip", tools: ["handle_grip_box"], operation: "intersect", name: "handle grip shape" });
add("solid.combine", { target: "handle", tools: ["handle_grip"], operation: "join", name: "handle grip joined" });
// The cavity: the same rounded rectangle, narrowing at 45 degrees into the
// neck's hole, so it has no flat ceiling to print.
revolve("handle_cavity", [
  [1, rimZ - 1],
  [cavR, rimZ - 1],
  [cavR, cavConeZ],
  [neckBoreD / 2, cavConeZ + (cavR - neckBoreD / 2)],
  [1, cavConeZ + (cavR - neckBoreD / 2)],
]);
add("solid.cylinder", {
  diameter: neckBoreD,
  height: r3(floorZ + 1 - (rimZ - 1)),
  base: [0, 0, r3(rimZ - 1)],
  operation: "join",
  targets: ["handle_cavity"],
  name: "handle cavity hole",
});
box("handle cavity flats", [-cavX / 2, cavX / 2], [-cavY / 2, cavY / 2], [rimZ - 2, floorZ + 2], { operation: "new", body_name: "handle_cavity_box" });
add("solid.combine", { target: "handle_cavity", tools: ["handle_cavity_box"], operation: "intersect", name: "handle cavity shape" });
add("solid.combine", { target: "handle", tools: ["handle_cavity"], operation: "cut", name: "handle cavity cut" });
// Button hole in the front (+Y) wall.
add("solid.cylinder", {
  diameter: buttonHoleD,
  height: hWall + 6,
  base: [0, r3(cavY / 2 - 3), buttonZ],
  axis: "Y",
  operation: "cut",
  targets: ["handle"],
  name: "handle button hole",
});
// Windows: for the micro-USB plug (-X wall) and for the switch (+X wall).
const usbY: [number, number] = [yPcb0 - 1.35 - 4.2, yPcb0 - 1.35 + 4.2];
const usbZr: [number, number] = [usbZ - 7.5, usbZ + 7.5];
const switchY: [number, number] = [yPcb0 - 1 - 3.5, yPcb0 - 1 + 3.5];
const switchZr: [number, number] = [switchZ - 6.5, switchZ + 6.5];
box("handle usb window", [-outX / 2 - 2, -cavX / 2 + 1], usbY, usbZr, { operation: "cut", targets: ["handle"] });
box("handle switch window", [cavX / 2 - 1, outX / 2 + 2], switchY, switchZr, { operation: "cut", targets: ["handle"] });

// Sled. A block, hollowed into a tray for the board, with a floor above it for
// the sensor and a foot below it that the cap clamps against the rim.
box("sled block", [-sledHalf, sledHalf], [yFloor0, yWallTop], [rimZ, boardTopZ + sledWall], { operation: "new", body_name: "sled" });
box("sled sensor floor", [-sledHalf, sledHalf], [yFloor0, yFloorTop], [boardTopZ + sledWall, sledTop], { operation: "join", targets: ["sled"] });
box("sled board pocket", [-pocketHalf, pocketHalf], [yFloorTop, yWallTop + 1], [boardZ0, boardTopZ], { operation: "cut", targets: ["sled"] });
// The wall at the aerial end only reaches the top of the board, so the wires pass over it.
box("sled top wall lowered", [-sledHalf - 1, sledHalf + 1], [yPcb1, yWallTop + 1], [boardTopZ, boardTopZ + sledWall + 1], { operation: "cut", targets: ["sled"] });
// Ledges under the board's long edges, kept to the middle: near the ends the
// socket, the switch and the EN button sit at the edge.
for (const sx of [-1, 1])
  box(
    `sled ledge ${sx > 0 ? "+" : "-"}x`,
    sx > 0 ? [pocketHalf - 1.4, pocketHalf + 0.2] : [-pocketHalf - 0.2, -pocketHalf + 1.4],
    [yFloorTop, yPcb0],
    [boardZ0 + 20, boardTopZ - 16],
    { operation: "join", targets: ["sled"] },
  );
// Two lips over the board's +X edge: the board is tilted in under them.
for (const z of [boardZ0 + 35, boardZ0 + 62]) {
  add("sketch.create", { plane: { origin: [0, 0, r3(z)], x_dir: [1, 0, 0], y_dir: [0, 1, 0] }, name: `sled lip ${r3(z)} outline` });
  add("sketch.line", {
    points: [
      [pocketHalf + 0.1, yPcb1 + 0.2],
      [pocketHalf - 1, yPcb1 + 1.3],
      [pocketHalf - 1, yWallTop],
      [pocketHalf + 0.1, yWallTop],
    ].map(([x, y]) => [r3(x!), r3(y!)]),
    closed: true,
  });
  add("sketch.finish", {});
  add("solid.extrude", { distance: 8, direction: "symmetric", operation: "join", targets: ["sled"], name: `sled lip ${r3(z)}` });
}
// Openings in the tray's sides for the socket (with room for the plug) and the switch.
box("sled usb notch", [-sledHalf - 1, -8.5], [yFloor0 - 1, yWallTop + 1], [usbZr[0] - 0.5, usbZr[1] + 0.5], { operation: "cut", targets: ["sled"] });
box("sled switch notch", [11, sledHalf + 1], [yFloorTop, yWallTop + 1], [switchZr[0] - 0.5, switchZr[1] + 0.5], { operation: "cut", targets: ["sled"] });
// The sensor's place: a pocket the size of the module, with a low fence on
// all four sides, so the module is located while its glue or tape sets. A
// groove under the pin row takes the solder bumps, so the module lies flat.
const padZ0 = boardTopZ + sledWall + 1.5;
for (const sx of [-1, 1])
  box(
    `sled pad fence ${sx > 0 ? "+" : "-"}x`,
    sx > 0 ? [padW / 2, padW / 2 + 1.2] : [-padW / 2 - 1.2, -padW / 2],
    [yFloorTop, yFloorTop + 1.5],
    [boardTopZ + sledWall, padZ0 + padL],
    { operation: "join", targets: ["sled"] },
  );
box("sled pad fence top", [-padW / 2 - 1.2, padW / 2 + 1.2], [yFloorTop, yFloorTop + 1.5], [padZ0 + padL, padZ0 + padL + 1.2], { operation: "join", targets: ["sled"] });
box("sled pad fence pin side", [-padW / 2 - 1.2, padW / 2 + 1.2], [yFloorTop, yFloorTop + 1.5], [boardTopZ + sledWall, padZ0], { operation: "join", targets: ["sled"] });
box("sled pad pin groove", [-padW / 2, padW / 2], [yFloorTop - 0.8, yFloorTop + 0.01], [padZ0, padZ0 + 3.4], { operation: "cut", targets: ["sled"] });
// Foot: a disc under the rim, flat where the sled lies on the printer's bed,
// with a hole to hook a finger in when pulling the sled out.
add("solid.cylinder", {
  diameter: 2 * sledFootR,
  height: sledFootT,
  base: [0, 0, r3(rimZ - sledFootT)],
  operation: "join",
  targets: ["sled"],
  name: "sled foot",
});
box("sled foot flat", [-30, 30], [-30, yFloor0], [rimZ - sledFootT - 1, rimZ + 1], { operation: "cut", targets: ["sled"] });
add("solid.cylinder", {
  diameter: 16,
  height: sledFootT + 2,
  base: [0, 8, r3(rimZ - sledFootT - 1)],
  operation: "cut",
  targets: ["sled"],
  name: "sled finger hole",
});
// Trim the sled to the cavity's rounded corners (the foot stays wider).
add("solid.cylinder", {
  diameter: 2 * (cavR - sledGap),
  height: r3(sledTop + 1 - (rimZ - 0.01)),
  base: [0, 0, r3(rimZ - 0.01)],
  operation: "new",
  name: "sled envelope",
  body_name: "sled_env",
});
add("solid.cylinder", {
  diameter: 2 * sledFootR + 2,
  height: sledFootT + 1,
  base: [0, 0, r3(rimZ - sledFootT - 1)],
  operation: "join",
  targets: ["sled_env"],
  name: "sled envelope foot",
});
add("solid.combine", { target: "sled", tools: ["sled_env"], operation: "intersect", name: "sled trimmed to the cavity" });

// End cap: a cup with the nut's thread. It presses the sled's foot against the rim.
revolve("end_cap", [
  [3, capBottom],
  [nutOD / 2 - 1, capBottom],
  [nutOD / 2, capBottom + 1],
  [nutOD / 2, capTop - 1],
  [nutOD / 2 - 1, capTop],
  [neckFemaleBore / 2, capTop],
  [neckFemaleBore / 2, capFloorTop],
  [3, capFloorTop],
]);
add("solid.thread", {
  face: [neckFemaleBore / 2, 0, capTop - 2],
  from: [neckFemaleBore / 2, 0, capTop],
  designation: `M${neckFemale}xPh${2 * pitch}P${pitch}`,
  modeled: true,
  name: "end_cap thread",
});
add("solid.cylinder", {
  diameter: 8,
  height: capFloorT,
  base: [0, 0, r3(capBottom)],
  operation: "join",
  targets: ["end_cap"],
  name: "end_cap floor centre",
});
// Turned so the drawn threads mesh with the handle's. (Checked: clear from 100
// to 124 degrees, overlapping at 0, 45, 90 and 135.)
add("solid.move", { bodies: ["end_cap"], axis: [0, 0, 1], angle: "112 deg", origin: [0, 0, 0], name: "end_cap turned to mesh" });

// Reference bodies (not printed): board, cell with its holder, button, sensor.
box("ref_board plate", [-boardW / 2, boardW / 2], [yPcb0, yPcb1], [boardZ0 + 0.3, boardZ0 + 0.3 + boardL], { operation: "new", body_name: "ref_board" });
box("ref_cell block", [-10.5, 10.5], [yPcb1, yPcb1 + cellSideH], [boardZ0 + 5, boardZ0 + 5 + 78], { operation: "new", body_name: "ref_cell" });
add("solid.cylinder", {
  diameter: 16,
  height: 15 + hWall + 2,
  base: [0, r3(cavY / 2 - 15), buttonZ],
  axis: "Y",
  operation: "new",
  name: "ref_button body",
  body_name: "ref_button",
});
box("ref_sensor plate", [-sensorW / 2, sensorW / 2], [yFloorTop, yFloorTop + 3], [padZ0 + padFit, padZ0 + padFit + sensorL], { operation: "new", body_name: "ref_sensor" });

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
const printed = ["shell_lower", "shell_upper", "star_top", "jewel_carrier", "union_nut", "handle", "sled", "end_cap"];
const built: Cmd[] = [...cmds]; // the model as it is here, before the assembly steps below
const plate: Cmd[] = [
  ...built,
  { command: "solid.move", params: { bodies: ["shell_lower"], translate: [-60, 45, -seatZ], name: "plate shell_lower" } },
  // The nut is turned over, so it stands on its lip.
  {
    command: "solid.move",
    params: { bodies: ["union_nut"], axis: [1, 0, 0], angle: "180 deg", origin: [0, 0, nutTop], translate: [100, 45, -nutTop], name: "plate union_nut" },
  },
  { command: "solid.move", params: { bodies: ["handle"], translate: [100, -20, r3(-rimZ)], name: "plate handle" } },
  // The sled is laid on its floor.
  {
    command: "solid.move",
    params: { bodies: ["sled"], axis: [1, 0, 0], angle: "90 deg", origin: [0, 0, 0], translate: [160, 0, r3(-yFloor0)], name: "plate sled" },
  },
  { command: "solid.move", params: { bodies: ["end_cap"], translate: [100, -80, r3(-capBottom)], name: "plate end_cap" } },
  { command: "solid.move", params: { bodies: ["shell_upper"], translate: [-60, -10, -lowShoulder], name: "plate shell_upper" } },
  { command: "solid.move", params: { bodies: ["star_top"], translate: [20, 30, -collarBottom], name: "plate star_top" } },
  { command: "solid.move", params: { bodies: ["jewel_carrier"], translate: [20, -35, -(shaftTop - carrierPlug)], name: "plate jewel_carrier" } },
  { command: "inspect.measure", params: { bodies: printed, summary: true } },
];

add("appearance.assign", { bodies: ["shell_lower", "shell_upper"], color: "#bfeee8", opacity: 0.35 });
add("appearance.assign", { bodies: ["star_top"], color: "#f5c04a", opacity: 0.45 });
add("appearance.assign", { bodies: ["jewel_carrier"], color: "#f2f2f2" });
add("appearance.assign", { bodies: ["union_nut"], color: "#e2a53a" });
add("appearance.assign", { bodies: ["handle"], color: "#4a4f57", opacity: 0.45 });
add("appearance.assign", { bodies: ["end_cap"], color: "#e2a53a" });
add("appearance.assign", { bodies: ["sled"], color: "#d8dde3" });
add("appearance.assign", { bodies: ["ref_board"], color: "#1f6b3a" });
add("appearance.assign", { bodies: ["ref_cell"], color: "#3f8fd6" });
add("appearance.assign", { bodies: ["ref_button", "ref_sensor"], color: "#b0392e" });
add("appearance.assign", { bodies: ["ref_led_matrix"], color: "#2b2b2b" });
add("appearance.assign", { bodies: ["ref_led_jewel"], color: "#111111" });

// One component per part, so the design opens as an assembly.
add("component.from_bodies", {
  bodies: ["shell_lower", "shell_upper", "star_top", "jewel_carrier", "union_nut", "handle", "sled", "end_cap", "ref_led_matrix", "ref_led_jewel", "ref_board", "ref_cell", "ref_button", "ref_sensor"],
});

const dir = import.meta.dir;

add("inspect.interference", {
  bodies: ["shell_lower", "shell_upper", "union_nut", "handle", "sled", "end_cap", "star_top", "jewel_carrier", "ref_board", "ref_cell", "ref_button", "ref_sensor"],
});
add("inspect.measure", { bodies: ["handle", "sled", "end_cap", "union_nut"], summary: true });

await Bun.write(`${dir}/wand-tube-star.json`, JSON.stringify({ commands: cmds }, null, 1));
console.log(
  JSON.stringify({ tubeID, tubeOD, threadMale, threadFemale, socketOD, collarTop, rCup, starZ, cavityFloor, total: r3(starZ + starOuterR) }),
);
const run = await $`solidcraft-cli run ${dir}/wand-tube-star.json --save ${dir}/wand-tube-star.sc --results --json-out ${dir}/.wand-results.json`
  .nothrow()
  .quiet();
console.log(run.exitCode === 0 ? "built" : `FAILED\n${run.stderr.toString()}`);

// 3MF files for the slicer: one file per part (build-bambu.ts puts them on
// plates).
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

// Foot test: the bottom 25 mm of the lower half. With the nut and the neck it
// lets the new joint be tried in a short print, before the tall clear one.
const footTestH = 25;
const footTest: Cmd[] = [
  { command: "sketch.create", params: { plane: "YZ", name: "foot_test section" } },
  {
    command: "sketch.line",
    params: {
      points: [
        [rI, seatZ],
        [footD / 2 - 0.4, seatZ],
        [footD / 2, seatZ + 0.4],
        [footD / 2, seatZ + footT],
        [rO + footFillet, seatZ + footT],
        [rO, seatZ + footT + footFillet],
        [rO, seatZ + footTestH],
        [rI, seatZ + footTestH],
      ].map(([r, z]) => [r3(r!), r3(z!)]),
      closed: true,
    },
  },
  { command: "sketch.finish", params: {} },
  { command: "solid.revolve", params: { axis: "Z", operation: "new", name: "foot_test body", body_name: "foot_test" } },
];
footSlots("foot_test", footTest);
// And the handle's neck on a flat base, to go with it.
const neckBottom = seatZ - neckThreadLen - neckBaseT;
revolve(
  "handle_neck",
  [
    [neckBoreD / 2, neckBottom],
    [nutOD / 2, neckBottom],
    [nutOD / 2, seatZ - neckThreadLen],
    [neckMale / 2, seatZ - neckThreadLen],
    [neckMale / 2, seatZ],
    [postD / 2, seatZ],
    [postD / 2, floorZ - 0.8],
    [postD / 2 - 0.8, floorZ],
    [neckBoreD / 2, floorZ],
  ],
  footTest,
);
footTest.push({
  command: "solid.thread",
  params: {
    face: [neckMale / 2, 0, seatZ - 2],
    from: [neckMale / 2, 0, seatZ],
    designation: `M${neckMale}xPh${2 * pitch}P${pitch}`,
    modeled: true,
    tip: "start",
    name: "handle_neck screw",
  },
});
neckLugs("handle_neck", footTest);
footTest.push(
  { command: "solid.move", params: { bodies: ["foot_test"], translate: [40, -80, -seatZ], name: "plate foot_test" } },
  { command: "solid.move", params: { bodies: ["handle_neck"], translate: [40, -18, -neckBottom], name: "plate handle_neck" } },
  { command: "inspect.measure", params: { summary: true } },
  { command: "file.export_3mf", params: { path: `${dir}/print/foot_test.3mf`, bodies: ["foot_test"], quality: "fine" } },
  { command: "file.export_3mf", params: { path: `${dir}/print/handle_neck.3mf`, bodies: ["handle_neck"], quality: "fine" } },
);
await Bun.write(`${dir}/print/foot-test.json`, JSON.stringify({ commands: footTest }, null, 1));
const footRun = await $`solidcraft-cli run ${dir}/print/foot-test.json --results --json-out ${dir}/print/.foot-results.json`
  .nothrow()
  .quiet();
console.log(footRun.exitCode === 0 ? "foot test written" : `FOOT TEST FAILED\n${footRun.stderr.toString()}`);

// Handle test pieces: two slices of the real handle, so what they show holds
// for the handle itself.
//   - handle_bottom_test: from the bottom rim to just above the two windows.
//     With the sled and the cap it shows whether the sled goes in, the cap's
//     thread runs, and the USB socket and the switch sit behind their windows.
//   - handle_button_test: a ring around the button hole. It shows whether the
//     button and its nut fit, and, slid along the loaded sled, whether board
//     and cell pass through the cavity and the button clears the sensor.
const bottomTestTop = usbZ + 7.5 + 4;
const buttonTestZ: [number, number] = [buttonZ - 12, buttonZ + 10];
const slab = (name: string, z: [number, number]): Cmd[] => [
  {
    command: "solid.box",
    params: { length: 80, width: 80, height: r3(z[1] - z[0]), center: [0, 0, r3((z[0] + z[1]) / 2)], operation: "new", name: `${name} slab`, body_name: name },
  },
  { command: "solid.combine", params: { target: name, tools: ["handle"], operation: "intersect", keep_tools: true, name: `${name} slice` } },
];
const handleTests: Cmd[] = [
  ...built,
  ...slab("handle_bottom_test", [rimZ - 1, bottomTestTop]),
  ...slab("handle_button_test", buttonTestZ),
  { command: "solid.move", params: { bodies: ["handle_bottom_test"], translate: [100, -18, r3(-rimZ)], name: "plate handle_bottom_test" } },
  { command: "solid.move", params: { bodies: ["handle_button_test"], translate: [40, 45, r3(-buttonTestZ[0])], name: "plate handle_button_test" } },
  { command: "inspect.measure", params: { bodies: ["handle_bottom_test", "handle_button_test"], summary: true } },
  { command: "file.export_3mf", params: { path: `${dir}/print/handle_bottom_test.3mf`, bodies: ["handle_bottom_test"], quality: "fine" } },
  { command: "file.export_3mf", params: { path: `${dir}/print/handle_button_test.3mf`, bodies: ["handle_button_test"], quality: "fine" } },
];
await Bun.write(`${dir}/print/handle-tests.json`, JSON.stringify({ commands: handleTests }, null, 1));
const handleTestRun = await $`solidcraft-cli run ${dir}/print/handle-tests.json --results --json-out ${dir}/print/.handle-tests-results.json`
  .nothrow()
  .quiet();
console.log(handleTestRun.exitCode === 0 ? "handle tests written" : `HANDLE TESTS FAILED\n${handleTestRun.stderr.toString().slice(-1500)}`);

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
