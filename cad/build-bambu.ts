// Builds a Bambu Studio project for the X1 Carbon from the part files in print/.
// Run: bun cad/build-bambu.ts            print/wand-x1c.3mf, after bun cad/build-wand.ts:
//                                        plate 1 the clear shaft parts, plate 2 the fit tests
//                                        with the sled, cap and nut, plate 3 the handle
//      bun cad/build-bambu.ts remote     print/remote-case-x1c.3mf, after
//                                        bun cad/build-remote-case.ts: tray and lid on one plate
//      bun cad/build-bambu.ts knob       print/knob-x1c.3mf, after bun cad/build-knob.ts:
//                                        the M5Stack remote's knob, and its socket tests on plate 2
//      add --slice to also slice the plates as a check
//
// It needs Bambu Studio installed. Bambu Studio itself writes the project
// file; this script only moves the parts onto their plates in between.

import { $ } from "bun";
import { mkdtemp } from "node:fs/promises";
import { tmpdir } from "node:os";

const dir = import.meta.dir;
const studio = "/Applications/BambuStudio.app/Contents/MacOS/BambuStudio";
const profiles = "/Applications/BambuStudio.app/Contents/Resources/profiles/BBL";

const presets = {
  machine: "Bambu Lab X1 Carbon 0.4 nozzle",
  process: "0.20mm Standard @BBL X1C",
  filament: "Generic PETG",
};
const bedType = "Textured PEI Plate";
const bed = 256; // X1C bed, mm
const plateStride = bed * 1.2; // distance between plates in Bambu Studio's grid
// Bambu Studio lays the plates out in a grid: the next plate goes to the right,
// and a new row starts below (see where the parts are placed).

const projects = {
  wand: {
    file: "wand-x1c.3mf",
    plates: [
      { name: "Shaft and star (clear)", parts: ["shell_lower", "shell_upper", "star_top", "jewel_carrier"] },
      // Everything that confirms a dimension, in one print before the long ones.
      // The sled, the cap and the nut are the real parts; the other four are
      // test pieces: two slices of the handle, the handle's neck on a flat
      // base, and the bottom of the lower shaft half.
      {
        name: "Print first: fit tests",
        parts: ["end_cap", "union_nut", "handle_bottom_test", "handle_button_test", "handle_neck", "foot_test"],
      },
      { name: "Handle", parts: ["handle"] },
      // On its own plate since 4 December: the sensor pocket changed after the
      // first sled was printed, so only the sled is printed again.
      { name: "Sled", parts: ["sled"] },
    ],
  },
  remote: {
    file: "remote-case-x1c.3mf",
    plates: [
      { name: "Remote case", parts: ["remote_tray", "remote_lid"] },
      { name: "Joystick caps", parts: ["joy_cap_1", "joy_cap_2", "joy_cap_3", "joy_cap_4"] },
    ],
  },
  knob: {
    file: "knob-x1c.3mf",
    // The knob for the M5Stack remote's encoder panel. A white or clear
    // filament lets the lights through. Plate 2 is the strip of four test
    // sockets for the shaft, only needed if the knob does not hold on another
    // panel's shaft.
    plates: [
      { name: "Knob", parts: ["knob"] },
      { name: "Socket tests", parts: ["knob_socket_tests"] },
    ],
  },
};
const project = process.argv.includes("remote") ? projects.remote : process.argv.includes("knob") ? projects.knob : projects.wand;
const plates = project.plates;
const out = `${dir}/print/${project.file}`;

const work = await mkdtemp(`${tmpdir()}/wand-bambu-`);

// Bambu's system presets inherit from each other; the command line wants each
// one as a single file.
async function flatten(kind: string, name: string): Promise<Record<string, unknown>> {
  const data = await Bun.file(`${profiles}/${kind}/${name}.json`).json();
  const parent: string | undefined = data.inherits;
  const includes: string[] = data.include ?? [];
  delete data.inherits;
  delete data.include;
  const merged = parent ? await flatten(kind, parent) : {};
  for (const inc of includes) Object.assign(merged, await flatten(kind, inc));
  return Object.assign(merged, data);
}
for (const [kind, name] of Object.entries(presets))
  await Bun.write(`${work}/${kind}.json`, JSON.stringify(await flatten(kind, name)));

// Step 1: Bambu Studio turns the part files into one project.
const partFiles = plates.flatMap((p) => p.parts.map((n) => `${dir}/print/${n}.3mf`));
const first =
  await $`${studio} --debug 2 --datadir ${work}/datadir --load-settings ${`${work}/machine.json;${work}/process.json`} --load-filaments ${work}/filament.json --curr-bed-type ${bedType} --orient 0 --arrange 0 --export-3mf ${work}/stage1.3mf ${partFiles}`
    .nothrow()
    .quiet();
if (first.exitCode !== 0) throw new Error(`Bambu Studio failed on the parts:\n${first.stdout.toString().slice(-2000)}`);
await $`mkdir ${work}/pkg && unzip -q ${work}/stage1.3mf -d ${work}/pkg`.quiet();

// Step 2: move each plate's parts, as a group, to the middle of its plate, and
// list them under that plate.
let settings = await Bun.file(`${work}/pkg/Metadata/model_settings.config`).text();
let model = await Bun.file(`${work}/pkg/3D/3dmodel.model`).text();

type Item = { id: string; name: string; pos: number[]; half: number[]; plate: number };
const items: Item[] = [];
for (const m of settings.matchAll(/<object id="(\d+)">\s*<metadata key="name" value="([^"]*)"\/>[\s\S]*?<part id="(\d+)"/g)) {
  const [, id, name, partId] = m as unknown as [string, string, string, string];
  const plate = plates.findIndex((p) => p.parts.includes(name));
  if (plate < 0) throw new Error(`unexpected object ${name}`);
  const item = model.match(new RegExp(`<item objectid="${id}"[^>]*transform="([^"]*)"`));
  if (!item) throw new Error(`no build item for ${name}`);
  const pos = item[1]!.split(" ").slice(9).map(Number);
  // The mesh file that belongs to this object: find it through the component.
  const comp = model.match(new RegExp(`<object id="${id}"[\\s\\S]*?p:path="([^"]*)" objectid="${partId}"`));
  if (!comp) throw new Error(`no mesh for ${name}`);
  const mesh = await Bun.file(`${work}/pkg${comp[1]}`).text();
  const lo = [Infinity, Infinity, Infinity];
  const hi = [-Infinity, -Infinity, -Infinity];
  for (const v of mesh.matchAll(/<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"/g))
    for (let i = 0; i < 3; i++) {
      const c = Number(v[i + 1]);
      if (c < lo[i]!) lo[i] = c;
      if (c > hi[i]!) hi[i] = c;
    }
  // Bambu Studio centres each mesh on its own origin, so half the size is enough.
  items.push({ id, name, pos, half: hi.map((h, i) => (h - lo[i]!) / 2), plate });
}
if (items.length !== partFiles.length) throw new Error(`expected ${partFiles.length} objects, found ${items.length}`);

const report: string[] = [];
plates.forEach((plate, p) => {
  const mine = items.filter((it) => it.plate === p);
  const min = [0, 1].map((a) => Math.min(...mine.map((it) => it.pos[a]! - it.half[a]!)));
  const max = [0, 1].map((a) => Math.max(...mine.map((it) => it.pos[a]! + it.half[a]!)));
  const size = [max[0]! - min[0]!, max[1]! - min[1]!];
  if (size[0]! > bed - 10 || size[1]! > bed - 10) throw new Error(`plate ${p + 1} is too big: ${size}`);
  const shift = [bed / 2 - (min[0]! + max[0]!) / 2, bed / 2 - (min[1]! + max[1]!) / 2];
  for (const it of mine) {
    const cols = Math.ceil(Math.sqrt(plates.length));
    const x = it.pos[0]! + shift[0]! + (p % cols) * plateStride;
    const y = it.pos[1]! + shift[1]! - Math.floor(p / cols) * plateStride;
    const z = it.half[2]!; // resting on the bed
    const placed = `${x.toFixed(4)} ${y.toFixed(4)} ${z.toFixed(4)}`;
    model = model.replace(
      new RegExp(`(<item objectid="${it.id}"[^>]*transform="1 0 0 0 1 0 0 0 1 )[^"]*"`),
      (_all, head: string) => `${head}${placed}"`,
    );
  }
  report.push(`plate ${p + 1} "${plate.name}": ${mine.map((it) => it.name).join(", ")}; ${size.map((s) => s.toFixed(0)).join(" x ")} mm`);
});

const plateXml = plates
  .map((plate, p) => {
    const n = p + 1;
    const instances = items
      .filter((it) => it.plate === p)
      .map(
        (it) => `    <model_instance>
      <metadata key="object_id" value="${it.id}"/>
      <metadata key="instance_id" value="0"/>
      <metadata key="identify_id" value="${100 + Number(it.id)}"/>
    </model_instance>`,
      )
      .join("\n");
    return `  <plate>
    <metadata key="plater_id" value="${n}"/>
    <metadata key="plater_name" value="${plate.name}"/>
    <metadata key="locked" value="false"/>
    <metadata key="filament_map_mode" value="Auto For Flush"/>
    <metadata key="gcode_file" value=""/>
    <metadata key="thumbnail_file" value="Metadata/plate_${n}.png"/>
    <metadata key="thumbnail_no_light_file" value="Metadata/plate_no_light_${n}.png"/>
    <metadata key="top_file" value="Metadata/top_${n}.png"/>
    <metadata key="pick_file" value="Metadata/pick_${n}.png"/>
${instances}
  </plate>`;
  })
  .join("\n");
settings = settings.replace(/ {2}<plate>[\s\S]*<\/plate>/, () => plateXml);

// Drop the pictures from step 1 (they show the parts before they were moved);
// Bambu Studio draws new ones in step 3.
await $`find ${work}/pkg/Metadata -name ${"*.png"} -delete`.quiet();
const rels = `${work}/pkg/_rels/.rels`;
await Bun.write(rels, (await Bun.file(rels).text()).replace(/\s*<Relationship Target="\/Metadata\/[^>]*>/g, ""));

await Bun.write(`${work}/pkg/Metadata/model_settings.config`, settings);
await Bun.write(`${work}/pkg/3D/3dmodel.model`, model);
await $`cd ${work}/pkg && zip -q -X -r ../stage2.3mf '[Content_Types].xml' _rels 3D Metadata`.quiet();

// Step 3: Bambu Studio reads the plated project and writes it out again, so
// the file Tim opens is one that Bambu Studio produced, pictures included.
const second = await $`${studio} --debug 2 --datadir ${work}/datadir --orient 0 --arrange 0 --export-3mf ${out} ${work}/stage2.3mf`
  .nothrow()
  .quiet();
if (second.exitCode !== 0) throw new Error(`Bambu Studio failed on the plated project:\n${second.stdout.toString().slice(-2000)}`);
console.log(report.join("\n"));
console.log(`wrote ${out}`);

if (process.argv.includes("--slice")) {
  const sliced = await $`${studio} --debug 2 --datadir ${work}/datadir --orient 0 --arrange 0 --slice 0 --outputdir ${work}/sliced --export-3mf sliced.3mf ${out}`
    .nothrow()
    .quiet();
  if (sliced.exitCode !== 0) console.log(`slicing FAILED (${sliced.exitCode})\n${sliced.stdout.toString().slice(-3000)}`);
  else {
    const result = await Bun.file(`${work}/sliced/result.json`).json();
    for (const p of result.sliced_plates) {
      const g = p.filaments.reduce((s: number, f: { total_used_g: number }) => s + f.total_used_g, 0);
      const h = p.total_predication / 3600;
      const warning = p.warning_message ? `, warning: ${p.warning_message}` : "";
      console.log(`sliced plate ${p.id}: ${Math.floor(h)} h ${Math.round((h % 1) * 60)} min, ${g.toFixed(0)} g${warning}`);
    }
  }
}
await $`rm -rf ${work}`.quiet();
