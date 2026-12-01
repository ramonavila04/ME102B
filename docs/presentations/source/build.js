const pptxgen = require("pptxgenjs");
const path = require("path");
const { applyTheme } = require("/root/.claude/skills/synced/07d2f1c1-e98d-4e9c-9638-1378d1e79bde_d0616d02-8330-4e86-be90-e09d488760f0/pptx/scripts/apply_theme.js");

const HERE = __dirname;
const OUT = process.argv[2] || path.join(HERE, "ME102B_Aim3_Design_Questions.pptx");

const THEME = {
  name: "Pill Dispenser",
  headFontFace: "Cambria",
  bodyFontFace: "Calibri",
  colors: {
    dk1: "1B2B34", lt1: "FFFFFF", dk2: "0F4C5C", lt2: "EEF4F3",
    accent1: "0F4C5C", accent2: "E09F3E", accent3: "5B8E7D", accent4: "9A3B3B",
    accent5: "7A8C93", accent6: "C9DDD8", hlink: "0F4C5C", folHlink: "5B8E7D",
  },
};
const HEX = THEME.colors;

const pres = new pptxgen();
pres.layout = "LAYOUT_WIDE"; // 13.333 x 7.5
pres.title = "Pill dispenser: Aim 3 design questions";
pres.author = "ME102B Group 19";
pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
const C = pres.SchemeColor;
const W = 13.333, H = 7.5;

// ---------- layouts ----------
pres.defineSlideMaster({
  title: "TITLE_DARK",
  background: { color: C.text2 },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.7, y: 2.2, w: 7.4, h: 1.8, fontSize: 40, bold: true, color: C.background1, valign: "bottom", fontFace: THEME.headFontFace }, text: "" } },
    { placeholder: { options: { name: "body", type: "body", x: 0.7, y: 4.15, w: 7.4, h: 1.4, fontSize: 18, color: C.accent6, valign: "top" }, text: "" } },
  ],
});
pres.defineSlideMaster({
  title: "SECTION_DARK",
  background: { color: C.text2 },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.7, y: 2.6, w: 11.9, h: 1.2, fontSize: 40, bold: true, color: C.background1, fontFace: THEME.headFontFace }, text: "" } },
    { placeholder: { options: { name: "body", type: "body", x: 0.7, y: 3.85, w: 11.9, h: 1.0, fontSize: 18, color: C.accent6 }, text: "" } },
  ],
  slideNumber: { x: 12.4, y: 6.95, w: 0.6, h: 0.3, fontSize: 10, color: C.accent6, align: "right" },
});
pres.defineSlideMaster({
  title: "CONTENT",
  background: { color: C.background1 },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.6, y: 0.35, w: 12.1, h: 0.9, fontSize: 30, bold: true, color: C.text2, valign: "middle", align: "left", fontFace: THEME.headFontFace }, text: "" } },
    { text: { text: "ME102B Group 19 · Aim 3 design questions", options: { x: 0.6, y: 6.95, w: 8, h: 0.3, fontSize: 10, color: C.accent5 } } },
  ],
  slideNumber: { x: 12.1, y: 6.95, w: 0.6, h: 0.3, fontSize: 10, color: C.accent5, align: "right" },
});

let n = 0;
let SEC = null;
function section(t) { SEC = t; pres.addSection({ title: t }); }
function newSlide(master) { return pres.addSlide({ masterName: master, sectionTitle: SEC }); }
const obj = (s) => `${s}_${++n}`;

// helpers
function card(slide, x, y, w, h, fill) {
  slide.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h, rectRadius: 0.08, fill: { color: fill || C.background2 }, line: { type: "none" }, objectName: obj("card") });
}
function text(slide, t, o) {
  slide.addText(t, Object.assign({ isTextBox: true, objectName: obj("text"), fontSize: 15, color: C.text1, valign: "top", margin: 0.05 }, o));
}
function bullets(slide, items, o) {
  const runs = items.map((it, i) => {
    const r = typeof it === "string" ? { text: it, options: {} } : it;
    return { text: r.text, options: Object.assign({ bullet: { indent: 16 }, paraSpaceAfter: 6, breakLine: i < items.length - 1 }, r.options) };
  });
  text(slide, runs, o);
}
function stat(slide, x, y, w, big, label, color) {
  text(slide, big, { x, y, w, h: 0.75, fontSize: 36, bold: true, color: color || C.text2, fontFace: THEME.headFontFace });
  text(slide, label, { x, y: y + 0.75, w, h: 0.75, fontSize: 13, color: C.text1 });
}
function badge(slide, x, y, num) {
  slide.addShape(pres.shapes.OVAL, { x, y, w: 0.5, h: 0.5, fill: { color: C.accent2 }, line: { type: "none" }, objectName: obj("badge") });
  text(slide, String(num), { x, y, w: 0.5, h: 0.5, fontSize: 16, bold: true, color: C.background1, align: "center", valign: "middle", margin: 0 });
}
function table(slide, rows, o) {
  const head = rows[0].map((c) => ({ text: c, options: { bold: true, color: C.background1, fill: { color: C.text2 } } }));
  const body = rows.slice(1).map((r, i) => r.map((c) => (typeof c === "object" ? c : { text: c, options: { fill: { color: i % 2 ? C.background1 : C.background2 } } })));
  slide.addTable([head, ...body], Object.assign({ fontSize: 13, color: C.text1, border: { type: "solid", pt: 0.5, color: HEX.accent6 }, margin: 0.06, valign: "middle", objectName: obj("table") }, o));
}

// ---------- 1. title ----------
section("Overview");
{
  const s = newSlide("TITLE_DARK");
  s.addText("Automated pill dispenser: why it is built this way", { placeholder: "title" });
  s.addText("Aim 3 design questions · functionality test prep · 2 Dec 2026\nAdrita Chakraborty, Ramon Avila, Brayan Morataya Solares, Ethan Descamps, Caroline Johnson", { placeholder: "body" });
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 8.9, y: 0.7, w: 3.8, h: 6.1, rectRadius: 0.12, fill: { color: C.background1 }, line: { type: "none" }, objectName: "module_frame" });
  s.addImage({ path: path.join(HERE, "module.png"), x: 9.2, y: 0.95, w: 3.2, h: 5.12, altText: "Render of one dispensing module: canister above the inclined disc, gearmotor beside the shaft, on its stand", objectName: "module_render" });
  text(s, "One module (Sambucol kit)", { x: 8.9, y: 6.15, w: 3.8, h: 0.4, fontSize: 12, color: C.accent5, align: "center" });
  s.addNotes("Five questions, one section each: motor, drive train (bearings, shaft, gears, coupler), materials and assembly, the standard, and the capstone analysis. The last slide is a one-line cheat sheet for everyone.");
}

// ---------- 2. overview ----------
{
  const s = newSlide("CONTENT");
  s.addText("Six identical modules, one gearmotor each", { placeholder: "title" });
  card(s, 0.6, 1.5, 4.6, 5.2);
  s.addImage({ path: path.join(HERE, "section.png"), x: 0.8, y: 1.65, w: 4.2, h: 3.97, altText: "Cross-section through the shaft: disc, two flanged bearings in the back plate, shaft gear behind", objectName: "section_overview" });
  text(s, "Disc on a 1/4\" steel D-shaft in two flanged bearings; gear behind the plate.", { x: 0.8, y: 5.75, w: 4.2, h: 0.8, fontSize: 13, color: C.accent5 });
  const xs = [5.7, 9.3];
  stat(s, xs[0], 1.5, 3.3, "50°", "disc tilt: unseated pills slide back to the pool (tan 50° = 1.19 > μ 0.6)");
  stat(s, xs[1], 1.5, 3.3, "1 pocket", "holds exactly one pill; the beam-break stops the disc at the first pill");
  stat(s, xs[0], 3.3, 3.3, "25 rpm", "tablet index speed (45° per pocket); 5 rpm for capsules");
  stat(s, xs[1], 3.3, 3.3, "0.074 N·m", "peak disc torque in simulation vs 1.0 N·m available");
  stat(s, xs[0], 5.1, 3.3, "599 / 600", "simulated Sambucol doses correct (200 trials, μ 0.2–0.6)", C.accent3);
  stat(s, xs[1], 5.1, 3.3, "0 glue", "M3 screws, heat-set inserts and nuts only");
  s.addNotes("Each module: canister feeds a disc tilted 50 degrees. Pockets in the rim carry one pill up to an exit hole at 12 o'clock. A beam-break in the duct counts each pill and the firmware stops at the first one. The load cell under the cup confirms the dose.");
}

// ---------- Section A: motor ----------
{
  const s = (section("Motor"), newSlide("SECTION_DARK"));
  s.addText("1 · Motor choice, speed and torque", { placeholder: "title" });
  s.addText("Pololu #5229: 1000:1 micro metal gearmotor, HPCB 12 V, 12 CPR encoder (×6, one per module)", { placeholder: "body" });
}
{
  const s = newSlide("CONTENT");
  s.addText("Speed: 25 rpm moves one pocket in 0.3 s and still lets pills settle", { placeholder: "title" });
  card(s, 0.6, 1.5, 6.0, 5.2);
  text(s, "Tablets (8 pockets, 45° pitch)", { x: 0.85, y: 1.65, w: 5.5, h: 0.45, fontSize: 18, bold: true, color: C.text2 });
  bullets(s, [
    "ω = 25 rpm = 150 °/s = 2.62 rad/s",
    "Move one pitch: 45° ÷ 150 °/s = 0.30 s, + 0.12 s ramp",
    "Pill falls the duct while stopped: 0.6 s settle",
    "Dose window ≈ 1.3 s per pocket (firmware MECH_DROP_WINDOW_MS)",
    "Worst case 16 pockets (2 turns) ≈ 21 s, then report EMPTY",
  ], { x: 0.85, y: 2.15, w: 5.5, h: 2.6, fontSize: 15 });
  text(s, "Capsules (4 pockets, 90° pitch): 5 rpm", { x: 0.85, y: 4.75, w: 5.5, h: 0.45, fontSize: 18, bold: true, color: C.text2 });
  text(s, "At 25 rpm a capsule lying ready sits over a passing pocket for only ~0.013 s and never drops in; slowing to 5 rpm gives it 5× longer.", { x: 0.85, y: 5.2, w: 5.5, h: 1.3, fontSize: 15 });
  card(s, 7.0, 1.5, 5.7, 5.2);
  text(s, "Motor fit", { x: 7.25, y: 1.65, w: 5.2, h: 0.45, fontSize: 18, bold: true, color: C.text2 });
  stat(s, 7.25, 2.15, 2.5, "35 rpm", "no-load at 12 V (BOM)");
  stat(s, 9.9, 2.15, 2.6, "71 %", "of no-load at 25 rpm: PWM headroom to hold speed under load");
  bullets(s, [
    "The gearbox alone gives disc speed: no extra reduction needed",
    "Encoder: 12 CPR × 986.4 = 11 837 counts/rev → 0.03° per count; one 45° index = 1 480 counts",
    "Closed-loop indexing: stops exactly at each pocket, detects stalls",
  ], { x: 7.25, y: 3.85, w: 5.2, h: 2.7, fontSize: 15 });
  s.addNotes("Speed comes from the dispensing cycle, not from throughput: one pocket per index, then wait for the pill to fall the duct. 25 rpm moves 45 degrees in 0.3 s. The motor's 35 rpm no-load at 12 V leaves about 30% headroom for the PID loop. The 1000:1 gearbox (986.4:1 exactly) with a 12 CPR encoder gives 11,837 counts per output turn.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Torque: about 0.07 N·m needed, 1.0 N·m available", { placeholder: "title" });
  table(s, [
    ["Load on the disc", "Estimate", "Torque (N·m)"],
    ["Pill pile dragging on the disc", "μ·W·cos 50°·r = 0.6 × 0.90 N × 0.64 × 0.026 m (≈230 tablets × 0.40 g)", "0.009"],
    ["Spin-up of the disc", "I·α = ½·m·r² · α = 3.3×10⁻⁶ kg·m² × 22 rad/s²", "0.0001"],
    ["Two shielded ball bearings", "rolling + seal drag, small shaft", "< 0.001"],
    [{ text: "Simulated peak (incl. pills pinched at the pocket edge)", options: { bold: true, fill: { color: HEX.accent6 } } }, { text: "MuJoCo, max over 3 dispensing trials", options: { fill: { color: HEX.accent6 } } }, { text: "0.074", options: { bold: true, fill: { color: HEX.accent6 } } }],
    ["Gearbox recommended maximum (Pololu, 10 kg·cm)", "used as the simulator's torque cap", "1.0"],
  ], { x: 0.6, y: 1.5, w: 8.2, colW: [2.9, 4.2, 1.1], fontSize: 14, rowH: 0.62 });
  card(s, 9.2, 1.5, 3.5, 5.2);
  stat(s, 9.45, 1.7, 3.0, "13.5×", "safety factor on torque (1.0 ÷ 0.074)", C.accent3);
  stat(s, 9.45, 3.25, 3.0, "0.19 W", "mechanical power at the disc (0.074 N·m × 2.62 rad/s)");
  text(s, "Stall rule: speed < 10 % for 0.3 s → reverse 22.5°, retry twice, then FAULT", { x: 9.45, y: 4.85, w: 3.0, h: 1.6, fontSize: 14, color: C.text1 });
  text(s, "Why this motor: small enough for six modules, high ratio resists back-driving, encoder built in.", { x: 0.6, y: 5.85, w: 8.2, h: 0.8, fontSize: 16, italic: true, color: C.text2 });
  s.addNotes("Hand estimate: a full canister of about 230 tablets weighs 0.9 N. With a 50 degree tilt and friction 0.6 at the pocket radius of 26 mm that is under 0.01 N·m. Spinning the disc up is negligible. The simulation, which includes pills getting pinched, peaks at 0.074 N·m. Pololu recommends at most 10 kg·cm (1 N·m) on this gearbox, so we have more than 13 times margin, and the firmware stops a stall within 0.3 s.");
}

// ---------- Section B: drive train ----------
{
  const s = (section("Drive train"), newSlide("SECTION_DARK"));
  s.addText("2 · Bearings, shaft, gear ratio and coupler", { placeholder: "title" });
  s.addText("Two 6383K213 flanged bearings · 1/4\" D-shaft 8632T139 · 14T : 14T spur pair, module 1.5", { placeholder: "body" });
}
{
  const s = newSlide("CONTENT");
  s.addText("Two flanged bearings straddle the loads and set the disc gap", { placeholder: "title" });
  s.addImage({ path: path.join(HERE, "section.png"), x: 0.6, y: 1.4, w: 5.3, h: 5.01, altText: "Section through the shaft showing the front bearing flange in a flat recess, the rear bearing, and the shaft gear", objectName: "section_bearings" });
  bullets(s, [
    { text: "Where: front bearing in the plate face, rear bearing at the tube end, ~23 mm apart", options: { bold: true } },
    "The pair forms a couple that resists the disc's overturning moment (pill load at r ≈ 26 mm) and the gear's tooth force; disc and gear each overhang a bearing by only a few mm",
    { text: "Front flange sits on a flat Ø21.2 shoulder, 2.46 mm deep", options: { bold: true } },
    "Inner race 1.59 mm proud → disc runs 0.40 mm off the plate with no washer",
    "Shaft gear sits on the rear inner race → full 6 mm gear mesh",
    { text: "Shaft: 1/4\" carbon-steel D-profile", options: { bold: true } },
    "Flat drives the disc's D-bore and the gear's set screw anywhere along it; 2\" stock used uncut",
    "At 1.0 N·m: torsion 16T/πd³ ≈ 20 MPa; bending (95 N, 8 mm arm) ≈ 30 MPa ≪ ~350 MPa yield",
  ], { x: 6.2, y: 1.45, w: 6.5, h: 5.3, fontSize: 14 });
  s.addNotes("Two bearings rather than one so the shaft is located in angle. The front flange used to sit on a 50 degree cone and slid 0.42 mm down it until the disc touched the plate. We changed it to a flat square shoulder: the bearing's proud inner race now sets the 0.4 mm running gap without a washer.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Gear ratio 1:1: the gears only move the motor beside the shaft", { placeholder: "title" });
  s.addImage({ path: path.join(HERE, "gear.png"), x: 0.6, y: 1.45, w: 6.4, h: 3.0, altText: "Renders of the shaft gear (orange) meshing with the motor gear (red) behind the disc", objectName: "gear_render" });
  bullets(s, [
    "14 : 14 teeth, module 1.5, 6 mm wide, pitch Ø21 mm, centres 21.15 mm (0.15 mm backlash allowance)",
    "Overall ratio motor → disc = 986.4 × 1 = 986.4 : 1",
    "1:1 because the gearbox already gives 35 rpm vs 25 needed",
  ], { x: 0.6, y: 4.6, w: 6.4, h: 2.1, fontSize: 15 });
  text(s, "Lewis bending check:  σ = F / (b·m·Y),  F = T / r,  Y = 0.277", { x: 7.3, y: 1.45, w: 5.4, h: 0.5, fontSize: 15, bold: true, color: C.text2 });
  table(s, [
    ["Load case", "T (N·m)", "F (N)", "σ (MPa)"],
    ["Normal dispensing (sim peak)", "0.074", "7", "2.8"],
    ["Gearbox maximum", "1.0", "95", "38"],
  ], { x: 7.3, y: 2.05, w: 5.4, colW: [2.6, 0.95, 0.85, 1.0] });
  card(s, 7.3, 3.75, 5.4, 2.95);
  bullets(s, [
    "Printed PLA/PETG ≈ 30–50 MPa → margin > 10 in normal use",
    "At a hard jam the gear ≈ gearbox limit: the cheap printed gear is the fuse, not the motor",
    "Printed 100 % infill, fine layers; motor gear in a 4-bore fit set (+0.35 to +0.65 mm)",
  ], { x: 7.5, y: 3.9, w: 5.0, h: 2.7, fontSize: 14 });
  s.addNotes("The gear pair exists to package the motor beside the shaft so six modules fit on the V7 deck. Lewis equation with the simulated peak torque gives 2.8 MPa in the teeth; at the gearbox's maximum it reaches about 38 MPa, close to printed plastic strength, so the gear fails before the gearbox and is easy to reprint.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Coupler: in-line couplers replaced by a gear offset", { placeholder: "title" });
  card(s, 0.6, 1.5, 5.9, 5.2);
  text(s, "In-line coupler (first V2 build)", { x: 0.85, y: 1.65, w: 5.4, h: 0.5, fontSize: 18, bold: true, color: C.accent4 });
  bullets(s, [
    "ServoCity 3 mm → 1/4\" set-screw coupler (BOM, ×6)",
    "Motor 100 mm behind the plate: duct grew 50 → 96 mm, stand 32 mm taller",
    "Motor shaft and two bearings all on one axis: must be coaxial or the coupler loads the bearings",
    "A module reaches outside the V7 housing",
  ], { x: 0.85, y: 2.25, w: 5.4, h: 4.3, fontSize: 17 });
  card(s, 6.8, 1.5, 5.9, 5.2, C.accent6);
  text(s, "1:1 spur gears beside the shaft (now)", { x: 7.05, y: 1.65, w: 5.4, h: 0.5, fontSize: 18, bold: true, color: C.text2 });
  bullets(s, [
    "Six modules fit the V7 deck (≤ 111 mm from the axis)",
    "Gear mesh tolerates small misalignment: no over-constrained shaft",
    "Still a true transmission (course requirement), same speed and torque",
    "Printed gear is a cheap, replaceable weak link",
    "Motor held by a printed mount + strap (2 × M3 × 12, 2 × M3 × 16 + nuts)",
  ], { x: 7.05, y: 2.25, w: 5.4, h: 4.3, fontSize: 17 });
  s.addNotes("If asked why we did not use the couplers we bought: they worked, but the in-line motor made every module 100 mm longer behind the plate and needed the motor shaft exactly coaxial with two bearings. The gear offset fixes both.");
}

// ---------- Section C: materials, assembly, features ----------
{
  const s = (section("Materials and assembly"), newSlide("SECTION_DARK"));
  s.addText("3 · Materials, assembly and feature locations", { placeholder: "title" });
  s.addText("Print what we iterate, buy what wears, no glue", { placeholder: "body" });
}
{
  const s = newSlide("CONTENT");
  s.addText("Materials: print what we iterate, buy what wears", { placeholder: "title" });
  table(s, [
    ["Part", "Material / process", "Why"],
    ["Disc, stub, canister, stand, mount", "PLA, FDM (Bambu X2D, 0.2 mm, 15 % infill)", "Fast design iteration; stresses < 3 MPa"],
    ["Back plate", "Opaque PLA", "IR beam-break looks across the duct: no light leak"],
    ["Gears", "PETG/PLA, 100 % infill, 0.12–0.16 mm layers", "Tooth strength and toughness"],
    ["Shaft", "1/4\" carbon-steel D-profile (McMaster 8632T139)", "Stiff, flat drives disc and gear"],
    ["Bearings", "Flanged steel ball bearings, shielded (6383K213)", "Low friction, flange locates axially"],
    ["Threads", "Brass M3 heat-set inserts + M3 nuts in printed pockets", "Reusable threads in plastic; no glue"],
  ], { x: 0.6, y: 1.5, w: 12.1, colW: [3.0, 4.9, 4.2], fontSize: 16, rowH: 0.62 });
  s.addNotes("Everything that changes from pill to pill (disc, back plate, stub, canister) is printed, so a new pill is a reprint. Parts that wear or carry torque (shaft, bearings, threads) are bought metal.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Assembly: one axis, M3 hardware only", { placeholder: "title" });
  const steps = [
    ["Inserts and nuts", "6 heat-set inserts in the back plate; M3 nuts in the 4 tab pockets"],
    ["Bearings", "Front: body into the bore, flange flat on its shoulder. Rear: into the tube end"],
    ["Disc and shaft", "Disc on the D-shaft, through both bearings; shaft gear set screw on the flat"],
    ["Stub and motor", "Stub: 2 × M3 × 12. Motor in mount (connector up), then strap: 2 × M3 × 16 + nuts"],
    ["Sensor and stand", "Beam-break across the duct; plate into the stand: 4 × M3 × 12 into the tab nuts"],
    ["Canister", "Ears on the stub's columns: 2 × M3 × 10 into inserts. Check: disc 3.2 mm above the plate, turns freely"],
  ];
  steps.forEach((st, i) => {
    const col = i % 3, row = Math.floor(i / 3);
    const x = 0.6 + col * 4.1, y = 1.5 + row * 2.65;
    card(s, x, y, 3.9, 2.45);
    badge(s, x + 0.2, y + 0.2, i + 1);
    text(s, st[0], { x: x + 0.85, y: y + 0.2, w: 2.9, h: 0.5, fontSize: 17, bold: true, color: C.text2, valign: "middle" });
    text(s, st[1], { x: x + 0.2, y: y + 0.85, w: 3.5, h: 1.5, fontSize: 15 });
  });
  s.addNotes("Every screw is M3 between 6 and 16 mm, the range in our kit. Inserts give reusable threads, so the canister comes off with two screws for cleaning.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Every feature sits where the physics needs it", { placeholder: "title" });
  const cards = [
    ["Disc tilted 50°", "tan 50° = 1.19, twice the worst friction (0.6): a pill not seated slides back to the pool"],
    ["Exit at 12 o'clock", "180° from the pool at the bottom, so the pile can never reach the exit"],
    ["Pocket 70 % of pill thickness", "A second pill cannot nest on top. Iron: 91 % deep doubled 2× in 200 trials, 70 % never"],
    ["Beam-break 8 mm into the duct", "Counts every pill; firmware stops at the first one seen"],
    ["Motor beside the shaft", "Keeps six modules inside the V7 body"],
    ["Canister ears at 200° and 340°", "Inside the V7 body outline, so each screw hole is fully enclosed (≥ 1.2 mm wall)"],
  ];
  cards.forEach((c, i) => {
    const col = i % 3, row = Math.floor(i / 3);
    const x = 0.6 + col * 4.1, y = 1.5 + row * 2.65;
    card(s, x, y, 3.9, 2.45);
    text(s, c[0], { x: x + 0.2, y: y + 0.15, w: 3.5, h: 0.55, fontSize: 17, bold: true, color: C.text2 });
    text(s, c[1], { x: x + 0.2, y: y + 0.8, w: 3.5, h: 1.55, fontSize: 16 });
  });
  s.addNotes("These are the reasons behind each location. The pocket depth is the most important: deeper than about 75% of the pill's thickness lets a second pill ride on the first.");
}

// ---------- Section D: standard + capstone ----------
{
  const s = (section("Standard and capstone"), newSlide("SECTION_DARK"));
  s.addText("4 · Standard  ·  5 · Capstone analysis", { placeholder: "title" });
  s.addText("Engineering standard applied, and the core ME analysis behind the design", { placeholder: "body" });
}
{
  const s = newSlide("CONTENT");
  s.addText("Deliverable 6 standard: ISO 286 fits", { placeholder: "title" });
  s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x: 10.2, y: 0.5, w: 2.5, h: 0.6, rectRadius: 0.08, fill: { color: C.accent2 }, line: { type: "none" }, objectName: "confirm_tag" });
  text(s, "CONFIRM with team", { x: 10.2, y: 0.5, w: 2.5, h: 0.6, fontSize: 14, bold: true, color: C.background1, align: "center", valign: "middle", margin: 0 });
  card(s, 0.6, 1.5, 6.0, 5.2);
  text(s, "Where ISO 286 is applied", { x: 0.85, y: 1.65, w: 5.5, h: 0.5, fontSize: 18, bold: true, color: C.text2 });
  bullets(s, [
    "Bearing seats: Ø21.2 flange recess and bearing bore, clearance vs location fit",
    "Shaft-to-disc D-bore and shaft gear bore on the 1/4\" shaft",
    "Motor gear bore on the 3 mm D-shaft: a fit set (+0.35/+0.45/+0.55/+0.65 mm) to pick the right fit after printing",
    "Heat-set insert holes Ø4.0 with a 0.6 mm lead-in",
  ], { x: 0.85, y: 2.25, w: 5.5, h: 4.3, fontSize: 16 });
  card(s, 7.0, 1.5, 5.7, 5.2);
  text(s, "Supporting standards in the design", { x: 7.25, y: 1.65, w: 5.2, h: 0.5, fontSize: 18, bold: true, color: C.text2 });
  bullets(s, [
    "ISO 54: gear module series (m = 1.5)",
    "Lewis / ISO 6336 basis for gear tooth stress",
    "ISO 262 / ISO 68-1: metric M3 threads (screws, inserts, nuts)",
    "McMaster/ANSI inch parts: 1/4\" shaft and bearings",
  ], { x: 7.25, y: 2.25, w: 5.2, h: 4.3, fontSize: 16 });
  s.addNotes("No submitted Deliverable 6 was found in the repo or the shared Drive. ISO 286 is proposed because the fits drive this design: the bearing seat, the motor gear bore and the D-bores. Replace this slide's title with the standard we actually submitted if it differs.");
}
{
  const s = newSlide("CONTENT");
  s.addText("Capstone: torque and gear-stress analysis, simulated", { placeholder: "title" });
  card(s, 0.6, 1.5, 5.6, 5.2);
  text(s, "Core ME topic: machine design and dynamics", { x: 0.85, y: 1.65, w: 5.1, h: 0.5, fontSize: 18, bold: true, color: C.text2 });
  bullets(s, [
    "Torque budget → motor and gear ratio (friction, inertia, stall margin)",
    "Lewis bending → printed gear size and the gear as a fuse",
    "Shaft torsion and bending → 1/4\" steel shaft",
    { text: "Tool: hand calcs + MuJoCo multibody simulation", options: { bold: true } },
    "200 randomized trials per design: μ 0.2–0.6, 3–20 pills, motor speed–torque line, 3° gear backlash",
    "Test: measure no-load rpm and dose count with ~20 Sambucol tablets, compare with the model",
  ], { x: 0.85, y: 2.2, w: 5.1, h: 4.4, fontSize: 14 });
  s.addChart(pres.charts.BAR, [{
    name: "Doses correct (%)",
    labels: ["Sambucol (tablet)", "Nature Made Iron", "St John's Wort, leaning", "St John's Wort, vertical"],
    values: [99.8, 99.7, 99.8, 99.5],
  }], {
    x: 6.5, y: 1.5, w: 6.2, h: 5.2, barDir: "bar",
    chartColors: [HEX.accent1],
    showTitle: true, title: "Simulated doses correct, 200-trial campaigns", titleFontSize: 14, titleColor: HEX.dk2, titleFontFace: "+mj-lt",
    showValue: true, dataLabelPosition: "outEnd", dataLabelFontSize: 12, dataLabelFontFace: "+mn-lt", dataLabelColor: HEX.dk1, dataLabelFormatCode: "0.0",
    valAxisMinVal: 95, valAxisMaxVal: 100, valAxisLabelFontSize: 11, valAxisLabelColor: HEX.accent5, valAxisLabelFontFace: "+mn-lt",
    catAxisLabelFontSize: 12, catAxisLabelColor: HEX.dk1, catAxisLabelFontFace: "+mn-lt", catAxisOrientation: "maxMin",
    valGridLine: { color: HEX.accent6, size: 0.5 }, catGridLine: { style: "none" }, showLegend: false,
    objectName: "sim_chart", altText: "Bar chart: Sambucol 99.8 %, iron 99.7 %, St John's Wort leaning 99.8 %, vertical 99.1 % of doses correct",
  });
  s.addNotes("Sambucol 599/600, iron (70% notch) 598/600 with no doubles, St John's Wort with the no-hub disc 599/600 on the leaning hopper and 567/570 in the vertical canister (with the firmware rocking the disc after 4 empty pockets). The remaining failures are misses, which the firmware reports as EMPTY: none over-dose. The axis starts at 95%.");
}

// ---------- cheat sheet ----------
{
  const s = newSlide("CONTENT");
  s.addText("Cheat sheet: one answer each", { placeholder: "title" });
  table(s, [
    ["Question", "Short answer"],
    ["Why this motor? Speed and torque?", "Pololu 1000:1 12 V with encoder: 35 rpm no-load covers the 25 rpm index (5 rpm capsules); needs ~0.07 N·m of 1.0 N·m available (13×); encoder gives 0.03° indexing and stall detection"],
    ["Bearings, shaft, ratio, coupler?", "Two flanged 6383K213 ~23 mm apart straddle disc and gear loads; flat shoulder sets a 0.4 mm disc gap; 1/4\" steel D-shaft; 1:1 printed spur pair replaced the in-line coupler so six modules fit the V7"],
    ["Materials, assembly, feature locations?", "Printed PLA for pill-specific parts, steel/brass where it wears; M3 screws and inserts, no glue; 50° tilt, exit at 12 o'clock, pocket 70 % of pill thickness"],
    ["Standard (Deliverable 6)?", "ISO 286 limits and fits on bearing seats and bores (confirm), plus ISO 54 gear module and metric M3 threads"],
    ["Capstone ME topic and analysis?", "Machine design: torque budget, Lewis gear stress and shaft stress, checked with 200-trial MuJoCo simulations (≥ 99 % doses correct) and the functionality test"],
  ], { x: 0.6, y: 1.5, w: 12.1, colW: [3.2, 8.9], fontSize: 16, rowH: 0.85 });
  s.addNotes("Each teammate can take one row.");
}

pres.writeFile({ fileName: OUT }).then(async () => {
  await applyTheme(OUT, THEME);
  console.log("wrote", OUT);
});
