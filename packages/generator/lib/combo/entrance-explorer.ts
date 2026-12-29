import { OOTMM_LOGO } from '@ootmm/data';

export type GuideEnemy = {
  game: string;
  location: string;
  source: string;
  target: string;
  details: string[];
  rooms: number[];
};

export type GuideRoom = {
  game: string;
  area: string;
  dungeon?: string;
  mapDungeon?: string;
  mapRegion?: string;
  title: string;
  name: string;
  checks: { name: string; item: string; id: string }[];
};

export type GuideLink = {
  from: number;
  to: number;
  via: string;
  items: string[];
  ref?: string;
  paired?: boolean;
  arrival?: string;
  src?: string;
  dst?: string;
};

export type GuideStep = {
  area: string;
  room?: number;
  from?: number;
  link?: number;
  age: string;
  check?: string;
  reward?: string;
  sphere?: number;
  required?: boolean;
  parents: number[];
  location?: string;
  sources: string[];
  items: string[];
  macros: string[];
  conditions: string[];
};

export type EntranceGuide = {
  steps: GuideStep[];
  goal: string;
  enemies: GuideEnemy[];
  mixed: boolean;
  rooms: GuideRoom[];
  links: GuideLink[];
  crossings: Record<string, { entrances: number[]; exits: number[] }>;
};

function physicalGuide(world: EntranceGuide): EntranceGuide {
  const incoming = world.rooms.map(() => [] as GuideLink[]);
  const outgoing = world.rooms.map(() => [] as GuideLink[]);
  for (const e of world.links) {
    incoming[e.to].push(e);
    outgoing[e.from].push(e);
  }
  const owner = world.rooms.map((_, i) => i);
  const internal = (e: GuideLink) => !e.ref && !e.items.length && e.via === 'Continue';
  const collection = / (?:Rupee Arrow|Grass|(?:Child |Adult )?Rupees|Soil(?: Early| Late)? Fairies|Butterflies|Pots|Trees|(?:Red|Silver|Maze) Boulders(?: Upper| Lower)?)$/;
  const interaction = /^(?:Owl |Tingle |Kotake Reward$|Curiosity Shop 2$)| (?:Wallmaster\b.*|Postbox|Rewards|Heart Piece|Elder|Keaton|Pot Game|Water Void|After Boss)$/;
  let changed = true;
  while (changed) {
    changed = false;
    world.rooms.forEach((room, i) => {
      if (owner[i] !== i || !incoming[i].length || !incoming[i].every(internal)) return;
      const parent = incoming[i][0].from;
      const base = world.rooms[parent];
      if (parent === i || owner[parent] !== parent || room.game !== base.game) return;
      const suffix = room.name.slice(base.name.length);
      const variant = room.name.startsWith(base.name) && /^ (Child|Adult|Items)$/.test(suffix);
      const alternate = room.name.endsWith(' Alt') && room.name.slice(0, -4) + ' Normal' === base.name;
      if (!variant && !alternate && !collection.test(room.name) && !interaction.test(room.name)) return;
      const transport = / Wallmaster\b/.test(room.name) && incoming[i].every(e =>
        e.from === parent || world.rooms[e.from].name.replace(/ Alt$/, ' Normal') === base.name.replace(/ Alt$/, ' Normal'));
      if (!transport) {
        if (incoming[i].length > 1 && (outgoing[i].length || variant)) return;
        if (!outgoing[i].every(e => internal(e) && (e.to === parent || owner[e.to] !== e.to ||
          world.rooms[e.to].name === 'Oath to Order'))) return;
      }
      owner[i] = parent;
      changed = true;
    });
  }
  world.rooms.forEach((room, i) => {
    if (/ (Owl Flight|Telescope Exit)$/.test(room.name) && incoming[i].length === 1 && internal(incoming[i][0]))
      owner[i] = incoming[i][0].from;
    if (!incoming[i].length && !room.checks.length && outgoing[i].length &&
        outgoing[i].every(e => !e.ref) && / (Fake Exit|Telescope Exit|Throne To Cage|Cage To Throne|Night 1\/2 Exchange)$/.test(room.name))
      owner[i] = outgoing[i][0].to;
    if (/^Lost Woods Lost (North|East|South|West|Forest)$/.test(room.name) &&
        !incoming[i].length && outgoing[i].length === 1 && !outgoing[i][0].ref)
      owner[i] = outgoing[i][0].to;
  });
  const rooms: GuideRoom[] = [];
  const ids = owner.map((parent, i) => {
    if (parent !== i) return -1;
    const room = world.rooms[i];
    const copy = { ...room, checks: [...room.checks] };
    if (room.name === 'Oath to Order') copy.area = room.mapRegion ?? "Giant's Dream";
    if (room.name === 'Woodfall Temple Main Pots') copy.title = 'Main Room Pot Ledge';
    if (room.name === 'Swamp Rupee Flowers') {
      copy.area = 'Southern Swamp';
      copy.title = 'Flower Platforms';
    }
    if (room.name === 'Lost Woods Lost Forest') copy.title = 'Forest Exit';
    if (room.name === 'Beneath The Graveyard Night 1/2 Exchange') copy.title = 'Passage Between Graves';
    return rooms.push(copy) - 1;
  });
  owner.forEach((parent, i) => {
    if (parent === i) return;
    while (owner[parent] !== parent) parent = owner[parent];
    ids[i] = ids[parent];
    rooms[ids[i]].checks.push(...world.rooms[i].checks);
  });
  const links: GuideLink[] = [];
  const edges = world.links.map(e => {
    if (!e.ref && owner[e.to] !== e.to) return undefined;
    if (!e.ref && owner[e.from] !== e.from && (!incoming[e.from].length || ids[e.from] === ids[e.to])) return undefined;
    const origin = world.rooms[e.from].name;
    const action = origin.endsWith(' Owl Flight') ? 'Owl flight' : / Wallmaster\b/.test(origin) ? 'Wallmaster' : '';
    const via = action && !e.via.includes(action) ? action + ' · ' + e.via : e.via;
    return links.push({ ...e, via, from: ids[e.from], to: ids[e.to] }) - 1;
  });
  const remap = (indices: number[]) => indices.flatMap(i => edges[i] ?? []);
  const crossings = Object.fromEntries(Object.entries(world.crossings).map(([key, group]) =>
    [key, { entrances: remap(group.entrances), exits: remap(group.exits) }]));
  const enemies = world.enemies.map(e => ({ ...e, rooms: [...new Set(e.rooms.map(i => ids[i]))] }));
  const steps: GuideStep[] = [];
  for (const s of world.steps) {
    const from = s.from == null ? undefined : ids[s.from];
    let room = s.room == null ? undefined : ids[s.room];
    if (s.room != null && incoming[s.room].length > 1 && owner[s.room] !== s.room)
      room = from ?? steps[s.parents[0]]?.room ?? room;
    steps.push({ ...s, room, from, link: s.link == null ? undefined : edges[s.link] });
  }
  return { ...world, rooms, links, crossings, enemies, steps };
}

export function entranceExplorer(seed: string, hash: string, worlds: EntranceGuide[]) {
  const payload = JSON.stringify({ seed, hash, worlds: worlds.map(physicalGuide) }).replaceAll('<', '\\u003c');
  return String.raw`<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<script>
const themeKey = "ootmm-explorer-theme";
let dark = matchMedia("(prefers-color-scheme: dark)").matches;
try {
  const saved = localStorage.getItem(themeKey);
  if (saved) dark = saved === "dark";
} catch {}
document.documentElement.classList.toggle("dark", dark);
</script>
<title>Spoiler Visualizer · OoTMM</title>
<style>
*{box-sizing:border-box}
:root{
  --gold:#b56a00;
  --font-sans:'Helvetica','Arial',sans-serif;
  --font-mono:ui-monospace,SFMono-Regular,Menlo,Monaco,Consolas,'Liberation Mono','Courier New',monospace;
  color-scheme:light;
  --ink:#101828;--muted:#4a5565;--line:#99a1af;--paper:#d1d5dc;--panel:#f3f4f6;--field:#fff;
  --action:#193cb8;--accent:#193cb8;--selected:#dbeafe;--hover:#e5e7eb;
  --oot:#193cb8;--oot-bg:#dbeafe;--mm:#6e11b0;--mm-bg:#f3e8ff;
  --key:#894b00;--key-bg:#fef3c6;--warn:#9f2d00;--warn-bg:#ffedd4;
}
:root.dark{
  --gold:#ffca46;
  color-scheme:dark;
  --ink:#f9fafb;--muted:#d1d5dc;--line:#4a5565;--paper:#101828;--panel:#364153;--field:#1e2939;
  --accent:#8ec5ff;--selected:#1c398e;--hover:#4a5565;
  --oot:#bedbff;--oot-bg:#162456;--mm:#e9d4ff;--mm-bg:#59168b;
  --key:#fee685;--key-bg:#573500;--warn:#ffd6a7;--warn-bg:#7e2a0c;
}
body{margin:0;font:15px/1.45 var(--font-sans);background:var(--paper);color:var(--ink)}
button,input,select{font:inherit;color:inherit;border:1px solid var(--line);border-radius:8px;background:var(--field);padding:9px 12px;min-width:0}
button,select,summary{cursor:pointer}
button{font-weight:600}
button:hover,summary:hover{color:var(--accent);background:var(--hover)}
button:disabled{opacity:.45;cursor:default}
:focus-visible{outline:3px solid #2b7fff;outline-offset:1px}
header,.row,.tools,.actions,.bar{display:flex;align-items:center;gap:10px}
header{background:linear-gradient(to right,#1c398e,#59168b);color:white;min-height:72px;padding:12px clamp(16px,3vw,54px);flex-wrap:wrap}
header b{font: bold 24px var(--font-sans)}
#theme{display:flex;align-items:center;gap:10px;background:#364153;border:0;border-radius:99px;color:white;padding:5px}
#theme svg{padding:3px;border-radius:50%}
:root:not(.dark) .sun,.dark .moon{background:#99a1af;color:#101828}
header select{background:#364153;color:white}
#seed{margin-left:auto;max-width:40vw;white-space:nowrap;text-overflow:ellipsis;overflow:hidden;color:#f3f4f6;font-size:14px}
.layout{display:grid;grid-template-columns:clamp(310px,29vw,430px) minmax(0,1fr);max-width:1680px;margin:auto;height:calc(100dvh - 72px)}
aside{background:var(--panel);display:flex;flex-direction:column;border-inline:1px solid var(--line);min-height:0}
.filters{padding:20px 18px 12px;border-bottom:1px solid var(--line)}
.filters input,.filters select{width:100%}
.filters input{background:var(--field)}
.filters .row{margin:10px 0}
#game{max-width:95px}
#count,.note,small{font-size:13px;color:var(--muted)}
#list,main{overflow:auto;min-height:0}
#list{padding:8px}
#list .group{position:sticky;top:-8px;z-index:1;background:var(--field);padding:10px 12px;font-weight:700;color:var(--accent);border-bottom:1px solid var(--line)}
#list button{background:transparent;display:block;width:100%;text-align:left;border:0;padding:12px;overflow-wrap:anywhere}
#list button:hover{background:var(--hover)}
#list button.active{background:var(--selected);color:var(--ink)}
#list button.active{box-shadow:inset 3px 0 var(--accent)}
#list small{display:block;font-weight:400;margin-top:3px}
.badge,.pill,.key{display:inline-block;border-radius:5px;font:700 12px/1.55 var(--font-sans);padding:2px 7px;white-space:normal}
.badge{background:var(--oot-bg);color:var(--oot);margin-right:6px}
.mm{background:var(--mm-bg);color:var(--mm)}
.pill{background:var(--hover);color:var(--muted)}
.one{color:var(--warn);background:var(--warn-bg)}
.key{background:var(--key-bg);color:var(--key)}
main{padding:24px clamp(16px,3vw,52px) 60px;overflow-wrap:anywhere}
.bar{justify-content:space-between;flex-wrap:wrap;margin-bottom:24px}
.actions{flex-wrap:wrap;gap:8px}
.actions button,.tools button{font-size:14px}
.primary,.primary:hover{background:var(--action);border-color:var(--action);color:#fff}
.primary:hover{background:#1c398e}
h1,h2,h3,p{margin:0}
h1{font: bold clamp(28px,3vw,44px)/1.12 var(--font-sans);margin:9px 0 16px;letter-spacing:-.6px}
h2,summary{font: bold 21px var(--font-sans)}
h2{margin:25px 0 10px}
h2 small,summary small{font:500 13px var(--font-sans);margin-left:5px}
#home{font-weight:bold;color:var(--accent);margin-bottom:8px}
.eyebrow{font-weight:600;color:var(--muted)}
.panel,details{border:1px solid var(--line);border-radius:12px;background:var(--panel);overflow:hidden;margin:12px 0}
details{margin-top:18px}
.overview h2{margin:12px 18px 0;font-size:17px}
.overview summary{font:600 15px var(--font-sans);color:var(--accent)}
summary{padding:16px}
.link,.check,.step{padding:14px 18px;display:flex;align-items:baseline;gap:12px}
.link+.link,.check+.check,.step+.step,details[open] summary{border-top:1px solid var(--line)}
.link, .step{align-items:flex-start}
.link>div,.step>div{flex:1;min-width:0}
.link p,.step p{margin-top:5px}
.jump{font-size:16px;text-align:left;display:inline;padding:0;border:0;color:var(--accent);background:transparent}
.jump:hover{text-decoration:underline;background:none}
.num{color:var(--muted);font:13px var(--font-mono);white-space:nowrap;margin-top:4px}
.check{justify-content:space-between;gap:20px}
.check b{color:var(--mm);text-align:right}
.check.hit{background:var(--selected)}
#planner{padding:18px;border-top:4px solid var(--accent);margin:0 0 22px}
#planner .row{margin-bottom:10px}
#planner .row button{flex:1;text-align:left}
#planner .row span{width:48px;font-size:13px;font-weight:bold;color:var(--muted)}
#planner .picked{background:var(--selected);border-color:var(--accent)}
#route{margin-top:12px}
#route h2{margin:14px 0}
#route .step{padding-inline:0}
#route .step .num{background:var(--action);border-radius:50%;padding:6px;color:white;min-width:28px;text-align:center}
#prompt{font-weight:bold;color:var(--accent);margin-bottom:8px}
#route .note{margin-top:10px}
#ids{font:12px/1.8 var(--font-mono);padding:0 16px 16px;overflow-wrap:anywhere}
.empty{padding:18px;color:var(--muted)}
#views{gap:4px}
#views [aria-pressed=true]{background:var(--selected);border-color:var(--accent);color:var(--accent)}
#mapHead{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
#mapHead h2{margin:0}
#zoom{font-variant-numeric:tabular-nums;min-width:44px;text-align:center}
#diagram{position:relative;overflow:clip;touch-action:none;user-select:none;cursor:grab;height:clamp(350px,calc(100dvh - 360px),900px);margin:10px 0;border:1px solid var(--line);border-radius:12px;background:radial-gradient(var(--line) .7px,transparent 1px) 0 0/20px 20px var(--field)}
#diagram:active{cursor:grabbing}
#plane{position:absolute;transform-origin:0 0}
#plane svg{position:absolute;overflow:visible;pointer-events:none}
.trace{fill:none;stroke:#fffbd4;stroke-width:var(--glow);stroke-linecap:round;stroke-dasharray:.28 1.5;stroke-dashoffset:.3;filter:drop-shadow(0 0 var(--glow) #ff9900) drop-shadow(0 0 var(--glow) #ffc400)}
.wire{fill:none;stroke:var(--muted);stroke-width:2.5}
.bridge{fill:none;stroke:var(--field);stroke-width:9}
.connection{pointer-events:stroke}
.leader{stroke:var(--muted);stroke-width:1.6;stroke-dasharray:4 3}
.passageLabel{position:absolute;width:max-content;max-width:196px;padding:5px 8px;border-radius:7px;border:1px solid var(--line);background:var(--field);font:600 13px/1.3 var(--font-sans);overflow-wrap:anywhere;box-shadow:0 1px 4px #0002}
.passageLabel strong{font:12px var(--font-mono);color:var(--accent)}
.passageLabel div+div{border-top:1px solid var(--line);margin-top:4px;padding-top:4px}
.passageLabel b,.passageLabel small{display:block;font-size:12px}
.passageLabel b{color:var(--key);background:var(--key-bg);padding:1px 3px;border-radius:4px}
.passageLabel.hot{border-color:var(--accent)}
.passageLabel.gold{border-color:var(--gold)}
.passageLabel.faded{opacity:.13}
#layout{font-size:14px}
.connection:hover .wire{stroke-width:7}
.connection.faded{opacity:.09}
.node.faded{opacity:.42}
#passages[aria-pressed=true],#isolate[aria-pressed=true]{background:var(--selected);border-color:var(--accent)}
#plane .wire.gold{stroke:var(--gold);stroke-width:5}
.node.winning{border:4px solid var(--gold)}
.node.winning b{position:absolute;top:-14px;right:-6px;background:#ffcc48;color:#422006;padding:3px 5px;border-radius:6px;max-width:52px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#win[aria-pressed=true],#win:hover{background:var(--key-bg);color:var(--key);border-color:var(--gold)}
#winPanel{border-left:4px solid var(--gold);padding:12px;margin:0 0 12px}
#winPanel .row{margin-top:8px;gap:6px;flex-wrap:wrap}
#winPanel button,#winPanel select{padding:6px 9px;font-size:14px}
#target,#pass{flex:1;min-width:min(200px,100%);max-width:100%}
#why{max-height:165px;overflow:auto}
#why.expanded{max-height:none}
#winPanel #expandProof{float:right;padding:3px 8px;font-size:12px;margin-top:5px}
#winPanel .proof button{padding:0 4px;font-size:13px}
.proof{padding:10px 2px 0;font-size:14px}
.proof p{margin-top:4px}
.proof code{display:inline-block;max-width:100%;background:var(--hover);border-radius:4px;padding:2px 5px;margin-top:2px;font:12px var(--font-mono)}
.proof .used{color:var(--key);background:var(--key-bg);padding:3px 7px;border-radius:4px}
.proof .jump{font-size:13px}
.pass{margin:6px 0}
.pass summary{font:600 14px var(--font-sans);padding:10px}
.pass .proof{padding:12px}
#winPanel:not([hidden])~#diagram{height:clamp(310px,calc(100dvh - 555px),750px)}
.wire.hot{stroke:var(--accent);stroke-width:5}
.node{position:absolute;padding:4px 7px;background:var(--panel);border:2px solid var(--line);font-size:15px;line-height:1.12}
.node span{display:-webkit-box;-webkit-box-orient:vertical;-webkit-line-clamp:3;overflow:hidden}
.node small{display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;color:var(--mm);font-size:12px}
.node.outside{border-style:dashed;background:var(--warn-bg);color:var(--warn)}
.node.neighbor{border-color:var(--accent)}
.node[aria-pressed=true]{color:white;background:var(--action);border-color:var(--action);box-shadow:inset 0 0 0 2px var(--accent)}
.node[aria-pressed=true] small{color:white}
#mapInfo{margin:12px 0}
#mapInfo strong{flex:1}
.enemy{margin:0;border:0;border-radius:0;background:none}
.enemy+.enemy{border-top:1px solid var(--line)}
.enemy summary{font:600 15px var(--font-sans)}
.enemy summary small{display:block;margin:6px 0 0;font-weight:400}
.enemy p{margin:0 16px 10px}
.enemy b{color:var(--mm)}
#enemySearch{flex:1}
#enemyCount{margin:12px 0}
@media(max-width:760px){
header{gap:6px;min-height:auto}header b{font-size:21px}header img{width:36px;height:36px}#theme{margin-left:auto}#seed{order:1;max-width:100%;margin-left:0;width:100%}header select{order:2}
.layout{display:block;height:auto}aside{border-bottom:1px solid var(--line)}
.filters{padding:12px}#list{max-height:23dvh}main{padding-top:15px}
.bar{margin-bottom:14px}.check{display:block}.check b{display:block;text-align:left}
.link{padding:12px;gap:8px}.bar button{padding:8px}.row{gap:6px}}
</style>
</head>
<body>
<header>
<img src="${OOTMM_LOGO.src}" alt="OoTMM" width="48" height="48">
<b>Spoiler Visualizer</b><span id="seed"></span><select id="world" aria-label="World"></select>
<button id="theme" aria-label="Dark mode" title="Switch light and dark mode">
<svg class="sun" width="24" height="24" viewBox="0 0 24 24" stroke="currentColor" stroke-width="2" fill="none" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 1v3m0 16v3M1 12h3m16 0h3M4 4l2 2m12 12 2 2M4 20l2-2M18 6l2-2"/></svg>
<svg class="moon" width="24" height="24" viewBox="0 0 24 24" stroke="currentColor" stroke-width="2" fill="none" aria-hidden="true"><path d="M21 13A9 9 0 0 1 11 3a9 9 0 1 0 10 10Z"/></svg>
</button>
</header>
<div class="layout">
<aside>
<div class="filters">
<div id="prompt" role="status"></div>
<input id="search" type="search" aria-label="Search rooms, checks, items and entrance IDs" placeholder="Search room, item, check or #ID…">
<div class="row"><select id="game" aria-label="Room origin game" title="Filter by original game"><option value="">Both</option><option>OoT</option><option>MM</option></select><select id="area" aria-label="Area or dungeon"></select></div>
<div id="count" aria-live="polite"></div>
</div>
<nav id="list" aria-label="Room list"></nav>
</aside>
<main id="main">
<div class="bar">
<div class="tools"><button id="back" aria-label="Back">←</button><button id="forward" aria-label="Forward">→</button></div>
<div class="actions" id="views" role="group" aria-label="View">
<button data-view="room">Room guide</button><button data-view="chart">Flowchart</button><button data-view="enemies" id="enemyTab">Enemies</button>
</div>
<div class="actions"><button id="win" hidden>The Way of the Hero</button><button class="primary" id="plan">Find a route</button></div>
</div>
<section class="panel" id="planner" hidden>
<div class="row"><span>From</span><button id="start"></button></div>
<div class="row"><span>To</span><button id="goal"></button></div>
<div class="actions"><button id="swap">⇅ Swap</button><button id="reset">Clear route</button><button id="copy">Copy directions</button><span id="copied" role="status"></span></div>
<div id="route" aria-live="polite"></div>
<p class="note">Shortest path by recorded exits, including unchanged paths. Check key requirements, inventory, tricks and puzzle states in game. Routes do not simulate progression.</p>
</section>
<article id="room"></article>
<article id="chart" hidden>
<section id="winPanel" class="panel" hidden>
<strong id="winGoal"></strong>
<p class="note">Steps follow discovery order across branches. ★ marks required checks. Select a check to isolate its path.</p>
<div class="row"><button id="prevSphere" aria-label="Previous sphere">‹</button><select id="sphere" aria-label="Sphere"></select><button id="nextSphere" aria-label="Next sphere">›</button>
<select id="target" aria-label="Progression check or event"></select></div>
<div class="row"><button id="prevStep" aria-label="Previous step">←</button><select id="pass" aria-label="Replay step"></select><button id="nextStep" aria-label="Next step">→</button></div>
<button id="expandProof" aria-expanded="false">Expand details</button><div id="why" aria-live="polite"></div>
</section>
<div id="mapHead"><h2 id="mapName"></h2><div class="actions">
<button id="minus" aria-label="Zoom out">−</button><small id="zoom"></small><button id="plus" aria-label="Zoom in">+</button>
<button id="passages" aria-pressed="false" title="Show doors, entrances, other passages and recorded requirements">Passage Labels</button><select id="layout" aria-label="Map layout"><option value="spatial">Spatial</option><option value="layered">Layered</option></select><button id="isolate" aria-pressed="false" title="Show only connections touching the selected room">Focus links</button><button id="fit">Fit all</button><button id="locate">Center room</button>
</div></div>
<div id="diagram" tabindex="0" aria-label="Dungeon or overworld map. Arrow keys pan, plus and minus zoom, Home fits all rooms."><div id="plane"></div></div>
<p class="note">Drag to pan · Scroll or pinch to zoom · Dashed borders mark outside rooms. <span id="arrowKey" hidden>Solid gold arrows show the direction taken. Outlined gold arrows mark unused return paths.</span> <span id="layoutNote"></span></p>
<div id="roomPasses"></div>
<div id="mapInfo"></div>
</article>
<article id="enemies" hidden>
<h1>Enemy replacements</h1>
<div class="row"><input type="search" id="enemySearch" aria-label="Search enemies" placeholder="Search enemies, scenes or actors…">
<select id="enemyGame" aria-label="Enemy location game"><option value="">Both games</option><option>OoT</option><option>MM</option></select></div>
<p id="enemyCount" class="note" role="status"></p>
<div id="placements" class="panel"></div>
<button id="more">Show more</button>
</article>
</main>
</div>
<script type="application/json" id="data">${payload}</script>
<script>
'use strict';
const $ = id => document.getElementById(id);
$('theme').setAttribute('aria-pressed', String(dark));
$('theme').onclick = () => {
  dark = document.documentElement.classList.toggle('dark');
  $('theme').setAttribute('aria-pressed', String(dark));
  try { localStorage.setItem(themeKey, dark ? 'dark' : 'light'); } catch {}
};
const data = JSON.parse($('data').textContent);
const esc = s => String(s).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
const norm = s => s.toLowerCase().replace(/[^a-z0-9#]+/g,' ').trim();
const searchFields = fields => fields.filter(Boolean).map(norm).join('|');
const badge = r => '<span class="badge '+(r.game==='MM'?'mm':'')+'">'+esc(r.game)+'</span>';
const label = r => r.area + (r.title ? ' / '+r.title : '');
const title = r => r.title || r.area;
const dungeon = r => r.dungeon || r.mapDungeon;
const category = r => dungeon(r) || r.mapRegion || r.area;
const destination = r => r.area!==category(r) ? label(r)+' (in '+category(r)+')' : label(r);
let view, enemies, mixed, rooms, links, crossings, order, selected, historyIds, cursor, start, goal, picking;
$('seed').textContent = 'Seed '+data.seed+'  ·  '+data.hash;
$('world').hidden = data.worlds.length < 2;
data.worlds.forEach((_,i)=>$('world').add(new Option('World '+(i+1),i)));

function byDungeon(a,b){return Number(!a.dungeon)-Number(!b.dungeon)||category(a).localeCompare(category(b))}
function loadWorld(){
  map=null;
  ({rooms,links,mixed,crossings,enemies}=data.worlds[Number($('world').value)]);
  rooms.forEach((r,i)=>{r.id=i;r.ins=[];r.outs=[];r.enemies=[];});
  enemies.forEach(e=>{
    e.rooms.forEach(id=>rooms[id].enemies.push(e));
    e.search=searchFields([e.game,e.location,e.source,e.target,...e.details,...e.rooms.map(id=>destination(rooms[id]))]);
  });
  loadPath(data.worlds[Number($('world').value)]);
  $('enemyTab').hidden=!enemies.length;
  $('enemySearch').value=$('enemyGame').value='';
  view=enemies.length&&!links.some(e=>e.ref)?'enemies':'room';
  links.forEach(e=>{rooms[e.from].outs.push(e);rooms[e.to].ins.push(e);});
  rooms.forEach(r=>{
    const edges=r.ins.concat(r.outs);
    r.shuffled=edges.some(e=>e.ref);
    r.place=searchFields([r.game,category(r)==='Market'?'Hyrule Market':category(r),label(r),r.name]);
    r.loot=searchFields(r.checks.flatMap(c=>[c.name,c.id,c.item]));
    const connections=searchFields([...edges.flatMap(e=>[e.ref,e.src,e.dst,...e.items]),...r.outs.map(e=>e.via)]);
    r.search=[r.place,r.loot,...r.enemies.map(e=>e.search),connections].join('|');
  });
  order=rooms.slice().sort((a,b)=>Number(b.shuffled)-Number(a.shuffled)||b.game.localeCompare(a.game)||label(a).localeCompare(label(b),undefined,{numeric:true}));
  if(mixed)order.sort(byDungeon);
  historyIds=[];cursor=-1;start=goal=picking=null;
  $('planner').hidden=true;$('plan').textContent='Find a route';
  $('search').value=$('game').value='';
  areas();
  selected=null;
  if(order.length) visit(order[0].id);
  else { show();$('room').innerHTML='<p>No shuffled entrances in this world.</p>'; renderList(); }
  $('plan').disabled=!order.length;
  $('back').disabled=$('forward').disabled=true;
  route();
}
function areas(){
  const game=$('game').value;
  $('area').replaceChildren(new Option('All dungeons & regions',''));
  const available=new Set(rooms.filter(r=>!game||r.game===game).map(category));
  const dungeons=new Set(rooms.map(dungeon).filter(Boolean));
  for(const [label,isDungeon] of [['Dungeons',true],['Overworld regions',false]]){
    const choices=[...available].filter(name=>dungeons.has(name)===isDungeon);
    if(!choices.length)continue;
    const group=document.createElement('optgroup');
    group.label=label;
    for(const name of choices.sort())group.append(new Option(name,name));
    $('area').append(group);
  }
}
function search(entries,value){
  const phrase=norm(value);
  if(!phrase)return {matches:entries,query:[]};
  const matches=entries.filter(entry=>entry.search.includes(phrase));
  if(matches.length||!phrase.includes(' '))return {matches,query:[phrase]};
  const query=phrase.split(' ');
  return {matches:entries.filter(entry=>query.every(q=>entry.search.includes(q))),query};
}
function roomSearch(){
  const game=$('game').value,area=$('area').value;
  return search(order.filter(r=>(!game||game===r.game)&&(!area||area===category(r))),$('search').value);
}
function renderList(){
  const {matches,query}=roomSearch();
  const phrase=query.join(' ');
  if(query.length){
    const rank=r=>{
      if(query.every(q=>r.place.includes(q)))return 0;
      if(query.every(q=>r.place.includes(q)||r.loot.includes(q)))return 1;
      return 2;
    };
    matches.sort((a,b)=>rank(a)-rank(b));
  }
  let previous;
  $('count').textContent=matches.length+(matches.length===1?' room':' rooms')+(query.length?' found':' · shuffled connections first');
  $('list').innerHTML=matches.map(r=>{
    let hit=query.length&&r.checks.find(c=>norm(c.item).includes(phrase));
    if(query.length&&!hit){
      const roomLabel=norm(label(r));
      const extra=query.filter(q=>!roomLabel.includes(q));
      if(extra.length)hit=r.checks.find(c=>norm(c.name).includes(phrase))||
        r.checks.find(c=>extra.some(q=>searchFields([c.name,c.item]).includes(q)));
    }
    const heading=mixed&&previous!==category(r)?'<div class="group">'+esc(category(r))+'</div>':'';
    previous=category(r);
    return heading+'<button data-room="'+r.id+'" class="'+(selected===r.id?'active':'')+'">'+badge(r)+esc(title(r))+
      '<small>'+esc([r.title?r.area:'',hit?hit.item:''].filter(Boolean).join(' · '))+'</small></button>';
  }).join('')||'<p class="empty">No matching rooms. Try clearing the filters.</p>';
}
function jump(id){
  return '<button class="jump" data-room="'+id+'">'+badge(rooms[id])+esc(destination(rooms[id]))+'</button>';
}
function tags(e){
  return (e.ref&&!e.paired?' <span class="pill one">One-way</span>':'')+
    e.items.map(i=>' <span class="key">Requires '+esc(i)+'</span>').join('');
}
function edge(e,incoming){
  return '<div class="link"><div>'+jump(incoming?e.from:e.to)+
    '<p>'+esc(e.via)+tags(e)+'</p>'+
    (e.arrival?'<small>Arrive at '+esc(e.arrival)+'</small>':'')+'</div><span class="num">'+(e.ref||'')+'</span></div>';
}
function dungeonOverview(r){
  if(!r.dungeon)return '';
  const boundary=crossings[r.dungeon];
  if(!boundary)return '';
  function section(title,indices){
    if(!indices.length)return '';
    return '<h2>'+title+'</h2>'+indices.map(i=>{
      const e=links[i];
      return '<div class="link"><div>'+jump(e.from)+'<p>'+esc(e.via)+' → '+jump(e.to)+tags(e)+'</p></div>'+
        '<span class="num">'+(e.ref||'')+'</span></div>';
    }).join('');
  }
  return '<details class="overview"><summary>'+esc(r.dungeon)+' · entrances &amp; exits</summary>'+
    section('Entrances',boundary.entrances)+section('Exits',boundary.exits)+'</details>';
}
function placement(e,withRooms){
  const name=s=>esc(s.split(' [')[0]);
  return '<details class="enemy"><summary>'+badge(e)+name(e.source)+' → <b>'+name(e.target)+'</b><small>'+esc(e.location)+'</small></summary>'+
    [e.source,e.target,...e.details].map(line=>'<p>'+esc(line)+'</p>').join('')+
    (withRooms?e.rooms.map(id=>'<p>'+jump(id)+'</p>').join(''):'')+'</details>';
}
function renderEnemies(append=false){
  const game=$('enemyGame').value;
  const {matches}=search(enemies.filter(e=>!game||game===e.game),$('enemySearch').value);
  const list=$('placements');
  if(!append)list.replaceChildren();
  const offset=list.childElementCount;
  list.insertAdjacentHTML('beforeend',matches.slice(offset,offset+75).map(e=>placement(e,true)).join(''));
  list.hidden=!matches.length;
  $('more').hidden=list.childElementCount>=matches.length;
  $('enemyCount').textContent=list.childElementCount+' of '+matches.length+' matching placements · Original → replacement';
}
$('enemySearch').oninput=()=>renderEnemies();
$('enemyGame').onchange=()=>renderEnemies();
$('more').onclick=()=>renderEnemies(true);

const diagram=$('diagram'),plane=$('plane');
const baseW=184,baseH=82;
let map,arrivalZoom,scale=1,tx=0,ty=0;

function cardSize(cards){
  const pitch=22;
  const nodeW=Math.max(baseW,...cards.map(p=>Math.max(p.top.length,p.bottom.length)*pitch+64));
  const nodeH=Math.max(baseH,...cards.map(p=>Math.max(p.left.length,p.right.length)*pitch+16));
  function spread(list,center,space){
    const step=Math.min(38,space/list.length);
    list.sort((a,b)=>a.other-b.other);
    list.forEach((end,i)=>end.at=center+(i-(list.length-1)/2)*step);
  }
  function placePorts(p){
    spread(p.top,p.x-20,nodeW-64);
    spread(p.bottom,p.x,nodeW-24);
    spread(p.left,p.y,nodeH-16);
    spread(p.right,p.y,nodeH-16);
  }
  return {nodeW,nodeH,placePorts};
}
function obstacleRouter(cards,nodeW,nodeH){
  const rx=nodeW/2+18,ry=nodeH/2+18;
  function clear(a,b){
    for(const c of cards){
      let lo=0,hi=1;
      for(const axis of ['x','y']){
        const radius=(axis==='x'?rx:ry)-.1;
        const d=b[axis]-a[axis],offset=c[axis]-a[axis];
        if(!d){
          if(Math.abs(offset)>=radius){hi=-1;break;}
        }else{
          const t=offset/d,h=radius/Math.abs(d);
          lo=Math.max(lo,t-h);hi=Math.min(hi,t+h);
        }
      }
      if(lo<hi)return false;
    }
    return true;
  }
  const corners=cards.flatMap(p=>[-rx,rx].flatMap(dx=>[-ry,ry].map(dy=>({x:p.x+dx,y:p.y+dy}))));
  const distance=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y);
  function route(start,end){
    const pending=new Set([start]),cost=new Map([[start,0]]),prev=new Map();
    while(pending.size){
      let current,score=Infinity;
      for(const p of pending){
        const est=cost.get(p)+distance(p,end);
        if(est<score){score=est;current=p;}
      }
      if(clear(current,end)){
        const result=[end];
        for(let p=current;p;p=prev.get(p))result.push(p);
        return result.reverse();
      }
      pending.delete(current);
      for(const p of corners){
        const next=cost.get(current)+distance(current,p)+10;
        if(next<(cost.get(p)??Infinity)&&clear(current,p)){
          prev.set(p,current);cost.set(p,next);pending.add(p);
        }
      }
    }
    return [start,end];
  }
  function toward(a,b){
    const k=Math.min(.45,22/(distance(a,b)||1));
    return [a.x+k*(b.x-a.x),a.y+k*(b.y-a.y)].join(' ');
  }
  return (a,b,c,d)=>{
    const start={x:a.x+Math.sign(b.x-a.x)*a.stub,y:a.y+Math.sign(b.y-a.y)*a.stub};
    const end={x:d.x+Math.sign(c.x-d.x)*d.stub,y:d.y+Math.sign(c.y-d.y)*d.stub};
    const move='M'+a.x+' '+a.y;
    const point=t=>{
      const u=1-t;
      const coord=k=>u*u*u*a[k]+3*u*u*t*b[k]+3*u*t*t*c[k]+t*t*t*d[k];
      return {x:coord('x'),y:coord('y')};
    };
    let blocked=false;
    const count=Math.ceil(distance(a,d)/10);
    for(let i=1;i<count&&!blocked;i++){
      const p=point(i/count);
      blocked=cards.some(r=>r!==a.card&&r!==d.card&&Math.abs(p.x-r.x)<rx&&Math.abs(p.y-r.y)<ry);
    }
    if(!blocked)return move+'C'+[b.x,b.y,c.x,c.y,d.x,d.y].join(' ');
    const points=[a,...route(start,end),d];
    let path=move;
    for(let i=1;i<points.length-1;i++){
      const p=points[i];
      path+='L'+toward(p,points[i-1])+'Q'+p.x+' '+p.y+' '+toward(p,points[i+1]);
    }
    return path+'L'+d.x+' '+d.y;
  };
}

const landmarks={
  'Kokiri Forest':{
    'Kokiri Forest':[0,0], 'Lost Woods':[-.6,-2.4], 'Lost Woods Lost Forest':[-1.8,-2.4],
    'Lost Woods Bridge from Forest':[-2.8,-.55], 'Lost Woods Bridge':[-2.8,.55],
    "Mido's House":[-1.35,-1.25], 'Storms Grotto':[.7,-2.4], 'Kokiri Shop':[.5,-1.2],
    'Know It All House':[-1.65,1.35], 'Kokiri Forest Sword Maze':[-1.65,2.55],
    'House of Twins':[-.5,1.25], "Link's House":[.35,2.55], "Saria's House":[.8,1.25],
    'Kokiri Forest Past Mido':[1.65,0], 'Kokiri Forest Near Deku Tree':[2.8,-.65], 'Deku Tree':[2.8,-1.85]
  },
  'Termina Field':{
    'Termina Field':[0,0], 'Mountain Gossip Grotto':[.3,-2.4], 'Ocean Gossip Grotto':[-2.6,0],
    'Canyon Gossip Grotto':[2.6,.3], 'Swamp Gossip Grotto':[.3,2.4],
    'Great Bay Fence':[-1.45,-.3], 'Behind Large Icicles':[-.9,-2.4],
    'North Clock Town':[0,-1.2], 'South Clock Town':[0,1.2],
    'West Clock Town':[-1.3,1], 'East Clock Town':[1.3,-.25]
  },
  'South Clock Town':{
    'South Clock Town':[0,0], 'North Clock Town':[0,-2.5], 'Termina Field':[0,2],
    'Laundry Pool':[-1.5,2], 'West Clock Town':[-2.8,0], 'East Clock Town':[2.8,0],
    'South Clock Town Upper East':[1.45,-.8], 'South Clock Town Lower East':[1.45,.8],
    'South Clock Town Upper West':[-1.45,-.8], 'South Clock Town Lower West':[-1.45,.8],
    'Clock Town Near Clock Tower':[0,-1.25]
  },
  'Market':{
    'Market':[0,0], 'Market Entryway':[0,1.4], 'Market Castle Entry':[0,-1.5],
    'Temple of Time Entryway':[1.5,-1.5], 'Back Alley':[-1.5,1.4],
    'Bazaar':[-1.4,-.4], 'Potion Shop':[-1.4,-1.5], 'Shooting Gallery Child':[1.4,-.15]
  },
  'Hyrule Field':{
    'Hyrule Field':[0,0], 'Hyrule Field Near Market':[0,-2], 'Hyrule Field Moat':[-1.3,-2],
    'Kakariko':[2,-2], 'Zora River Front':[2.6,-.75], 'Lost Woods Bridge':[2.6,1.3],
    'Lake Hylia':[-1.6,2.4], 'Gerudo Valley':[-2.6,.2], 'Lon Lon Ranch':[-.7,1.2],
    'Southeast Grotto':[1.3,2.4], 'Grotto Near Market':[.75,-3.2],
    'Grotto Near GV':[-2.6,-1], 'Grotto Near Kak':[1.3,-.8]
  },
  'Kakariko':{
    'Kakariko':[0,0], 'Hyrule Field':[-2,2], 'Graveyard':[2.7,1],
    'Kakariko Trail Start':[-.4,-2.5], 'Kakariko Back':[1,-2.5],
    'Windmill':[2.6,-.6], 'Kakariko Well':[1.4,-.6], 'Bazaar':[-1.7,-1.25],
    'Potion Shop':[.3,-1.25], 'Impa House Front':[.6,1.8], 'Skulltula House':[-.8,1.4]
  }
};
function mapAnchors(inside,adjacent,pairs){
  const anchors=new Map();
  const area=category(rooms[inside.values().next().value]);
  const points=landmarks[area];
  if(!points)return anchors;
  for(const id of adjacent.keys()){
    const name=rooms[id].name;
    if(Object.hasOwn(points,name))anchors.set(id,points[name]);
  }
  for(const pair of pairs)for(const index of [pair.index,pair.reverse]){
    const e=links[index];
    if(!e||!inside.has(e.from)||!e.via.startsWith('Exit toward '))continue;
    const slot=e.via.slice('Exit toward '.length);
    if(Object.hasOwn(points,slot))anchors.set(e.to,points[slot]);
  }
  return anchors;
}

function spatialLayout(inside,adjacent,pairs,labeled){
  const pos=new Map();
  const ids=[...adjacent.keys()].sort((a,b)=>adjacent.get(b).size-adjacent.get(a).size||a-b);
  const anchors=mapAnchors(inside,adjacent,pairs);
  const shuffled=(mixed&&dungeon(rooms[inside.values().next().value]))||pairs.some(e=>links[e.index].ref&&inside.has(e.from)&&inside.has(e.to));
  for(const [i,id] of ids.entries()){
    const outside=!inside.has(id);
    const name=title(rooms[id]).toLowerCase();
    const hint=(plus,minus)=>Number(plus.test(name))-Number(minus.test(name));
    const hx=shuffled?0:hint(/\b((north|south)?east|right|ne|se|e)\b/,/\b((north|south)?west|left|nw|sw|w)\b/);
    const hy=shuffled?0:hint(/\b(south(east|west)?|lower|basement|bottom|sw|se|s)\b/,/\b(north(east|west)?|upper|roof|top|nw|ne|n)\b/);
    const angle=i*2.399963,radius=Math.sqrt(i)*.7;
    const anchor=anchors.get(id);
    pos.set(id,{id,outside,hx,hy,anchor,x:anchor?anchor[0]:Math.cos(angle)*radius+hx,y:anchor?anchor[1]:Math.sin(angle)*radius+hy,
      top:[],bottom:[],left:[],right:[]});
  }
  const cards=[...pos.values()];
  const springs=[];
  for(const a of cards){
    const dist=new Map([[a.id,0]]);
    for(const [id,n] of dist)for(const next of adjacent.get(id))
      if(!dist.has(next))dist.set(next,n+1);
    for(const b of cards)if(a.id<b.id){
      const hops=dist.get(b.id);
      springs.push({a,b,length:hops?1+.74*(hops-1):Infinity,k:hops ? .42/(hops*hops):0});
    }
  }
  for(let t=0;t<145;t++){
    for(const a of cards){
      const gravity=a.outside?-.018:.045;
      a.dx=a.hx*.15-a.x*gravity;
      a.dy=a.hy*.15-a.y*gravity;
    }
    for(const {a,b,length,k} of springs){
      const x=b.x-a.x,y=b.y-a.y,d=Math.hypot(x,y)||.001;
      const force=((k?(d-length)*k:0)-.24/(d*d+.07))/d;
      a.dx+=x*force;a.dy+=y*force;b.dx-=x*force;b.dy-=y*force;
    }
    for(const a of cards){
      if(a.anchor)continue;
      const step=Math.min(.18,(1-t/145)*.32/(Math.hypot(a.dx,a.dy)||1));
      a.x+=a.dx*step;a.y+=a.dy*step;
    }
  }
  if(!anchors.size)for(const p of cards){p.x*=.78;p.y*=.78;}
  for(let pass=0;pass<32;pass++){
    let overlap=false;
    for(const {a,b} of springs){
      const axis=Math.abs(a.x-b.x)>Math.abs(a.y-b.y)?'x':'y';
      const diff=b[axis]-a[axis];
      if(Math.abs(diff)>=1)continue;
      const delta=(1.01-Math.abs(diff))*(diff<0?-.5:.5);
      if(a.anchor&&!b.anchor)b[axis]+=2*delta;
      else if(b.anchor&&!a.anchor)a[axis]-=2*delta;
      else {a[axis]-=delta;b[axis]+=delta;}overlap=true;
    }
    if(!overlap)break;
  }
  const placed=[];
  for(const p of [...cards].sort((a,b)=>Number(!!b.anchor)-Number(!!a.anchor))){
    const free=(x,y)=>placed.every(q=>Math.abs(q.x-x)>=1||Math.abs(q.y-y)>=1);
    if(!free(p.x,p.y)){
      search:for(let ring=1;;ring++){
        for(let i=0;i<8*ring;i++){
          const angle=i*Math.PI/(4*ring);
          const x=p.x+ring*.25*Math.cos(angle),y=p.y+ring*.25*Math.sin(angle);
          if(free(x,y)){p.x=x;p.y=y;break search;}
        }
      }
    }
    placed.push(p);
  }
  for(const e of pairs){
    const a=pos.get(e.from),b=pos.get(e.to);
    const dx=b.x-a.x,dy=b.y-a.y;
    e.horizontal=Math.abs(dx)>Math.abs(dy);
    e.start={other:e.horizontal?b.y:b.x};
    e.end={other:e.horizontal?a.y:a.x};
    if(a===b){
      a.top.push(e.start,e.end);
    }else if(e.horizontal){
      a[dx>0?'right':'left'].push(e.start);
      b[dx>0?'left':'right'].push(e.end);
    }else{
      a[dy>0?'bottom':'top'].push(e.start);
      b[dy>0?'top':'bottom'].push(e.end);
    }
  }
  const {nodeW,nodeH,placePorts}=cardSize(cards);
  const gapX=nodeW+(labeled?272:70),gapY=nodeH+(labeled?190:78);
  const minX=Math.min(...cards.map(p=>p.x)),minY=Math.min(...cards.map(p=>p.y));
  const pad=labeled?164:84;
  for(const p of cards){
    p.x=(p.x-minX)*gapX+pad+nodeW/2;
    p.y=(p.y-minY)*gapY+pad+nodeH/2;
    placePorts(p);
  }
  const width=Math.max(...cards.map(p=>p.x))+nodeW/2+pad;
  const height=Math.max(...cards.map(p=>p.y))+nodeH/2+pad;
  const curve=obstacleRouter(cards,nodeW,nodeH);
  function path(e){
    const a=pos.get(e.from),b=pos.get(e.to);
    const start=e.reverse!=null?14:0;
    const x=e.start.at,u=e.end.at;
    if(a===b)return 'M'+x+' '+(a.y-nodeH/2)+'C'+[x,a.y-nodeH/2-70,u,a.y-nodeH/2-70,u,a.y-nodeH/2-14].join(' ');
    const sign=e.horizontal?Math.sign(b.x-a.x):Math.sign(b.y-a.y);
    const size=(e.horizontal?nodeW:nodeH)/2;
    const y=(e.horizontal?a.x:a.y)+sign*(size+start),v=(e.horizontal?b.x:b.y)-sign*(size+14);
    const mid=(y+v)/2;
    const point=(i,j)=>e.horizontal?{x:j,y:i}:{x:i,y:j};
    return curve({...point(x,y),card:a,stub:26-start},point(x,mid),point(u,mid),{...point(u,v),card:b,stub:12});
  }
  return {pos,width,height,nodeW,nodeH,path};
}
function layeredLayout(inside,adjacent,pairs,labeled){
  const room=rooms[inside.values().next().value];
  function layers(root){
    const seen=new Set([root]),rows=[[root]];
    for(let i=0;i<rows.length;i++){
      const next=[];
      for(const id of rows[i])for(const other of adjacent.get(id)){
        if(!seen.has(other)){seen.add(other);next.push(other);}
      }
      if(next.length)rows.push(next);
    }
    return rows;
  }
  const todo=new Set(adjacent.keys()),rows=[];
  while(todo.size){
    const first=layers(todo.values().next().value);
    let best=Infinity,chosen=first;
    for(const root of first.flat()){
      todo.delete(root);
      const levels=layers(root);
      if(!dungeon(room)&&levels[1]?.length>=6){
        const leaves=levels[1].filter(id=>adjacent.get(id).size===1);
        const moved=leaves.slice(0,Math.floor(levels[1].length/2)+1);
        levels[1]=levels[1].filter(id=>!moved.includes(id));
        if(moved.length>=3){
          levels[0].unshift(moved.shift());
          levels[0].push(moved.pop());
        }
        if(moved.length)levels.unshift(moved);
      }
      const w=Math.max(...levels.map(row=>row.length))*(baseW+36),h=levels.length*(baseH+94);
      const score=Math.max(w/1.6,h)+.08*(w+h);
      if(score<best){best=score;chosen=levels;}
    }
    rows.push(...chosen);
  }
  for(let pass=0;pass<4;pass++){
    rows.reverse();
    let prev=new Map();
    for(const row of rows){
      const rank=id=>{
        const xs=[...adjacent.get(id)].filter(n=>prev.has(n)).map(n=>prev.get(n));
        return xs.length?xs.reduce((a,b)=>a+b)/xs.length:0;
      };
      if(dungeon(room)||!row.some(id=>adjacent.get(id).size>=6))row.sort((a,b)=>rank(a)-rank(b));
      prev=new Map(row.map((id,i)=>[id,i]));
    }
  }
  // Allocate both ends together, including outgoing lines without arrowheads.
  const pos=new Map();
  rows.forEach((row,i)=>row.forEach((id,j)=>pos.set(id,{
    row:i,col:j-(row.length-1)/2,top:[],bottom:[],left:[],right:[]
  })));
  const lanes=new Map();
  for(const e of pairs){
    const a=pos.get(e.from),b=pos.get(e.to);
    const down=a.row<b.row,right=a.col<b.col;
    e.horizontal=a.row===b.row&&Math.abs(a.col-b.col)===1;
    e.start={other:b.col};
    e.end={other:a.col};
    if(e.horizontal){
      a[right?'right':'left'].push(e.start);
      b[right?'left':'right'].push(e.end);
    }else if(a.row===b.row){
      a.top.push(e.start);
      b.top.push(e.end);
      // Nested arcs need different heights, even when they share a room.
      if(!lanes.has(a.row))lanes.set(a.row,[]);
      lanes.get(a.row).push({e,lo:Math.min(a.col,b.col),hi:Math.max(a.col,b.col)});
    }else{
      a[down?'bottom':'top'].push(e.start);
      b[down?'top':'bottom'].push(e.end);
    }
  }
  let depth=0;
  for(const arcs of lanes.values()){
    const tracks=[];
    for(const arc of arcs.sort((a,b)=>(a.hi-a.lo)-(b.hi-b.lo))){
      let i=0;
      while(tracks[i]?.some(x=>x.lo<=arc.hi&&arc.lo<=x.hi))i++;
      (tracks[i]??=[]).push(arc);
      arc.e.lane=i;
    }
    depth=Math.max(depth,tracks.length);
  }
  const cards=[...pos.values()];
  const {nodeW,nodeH,placePorts}=cardSize(cards);
  const colGap=nodeW+(labeled?272:36),rowGap=nodeH+(labeled?190:94)+Math.max(0,depth-2)*18;
  const width=Math.max(...rows.map(row=>row.length))*colGap+40,height=rows.length*rowGap+(labeled?128:40);
  for(const p of cards){
    p.x=width/2+p.col*colGap;
    p.y=rowGap-nodeH/2-22+p.row*rowGap;
    placePorts(p);
  }
  function path(e){
    const a=pos.get(e.from),b=pos.get(e.to);
    const start=e.reverse!=null?14:0,end=14;
    const x=e.start.at,u=e.end.at;
    if(e.horizontal){
      const side=Math.sign(b.x-a.x);
      return 'M'+(a.x+side*(nodeW/2+start))+' '+x+'H'+(b.x-side*(nodeW/2+end));
    }
    if(a.y===b.y){
      const top=a.y-nodeH/2-43-e.lane*18;
      const y=a.y-nodeH/2-start,v=b.y-nodeH/2-end;
      if(a===b)return 'M'+x+' '+y+'C'+[x,top-12,u,top-12,u,v].join(' ');
      const bend=Math.sign(u-x)*Math.min(95,Math.abs(u-x)/3);
      return 'M'+x+' '+y+'C'+[x,top,x,top,x+bend,top].join(' ')+
        'H'+(u-bend)+'C'+[u,top,u,top,u,v].join(' ');
    }
    const sign=Math.sign(b.y-a.y),mid=(a.y+b.y)/2;
    const y=a.y+sign*(nodeH/2+start),v=b.y-sign*(nodeH/2+end);
    return 'M'+x+' '+y+'C'+[x,mid,u,mid,u,v].join(' ');
  }
  return {pos,width,height,nodeW,nodeH,path};
}

function labelPassages(pairs,pos,nodeW,nodeH,width,height){
  const boxes=[...pos.values()].map(p=>({x:p.x,y:p.y,w:nodeW+38,h:nodeH+40}));
  const uses=new Map();
  for(const s of steps)if(s.link!=null&&s.items.length&&!uses.has(s.link))
    uses.set(s.link,[...new Set(s.items.map(i=>i.split(' — ')[0]))]);
  const line=(index,arrow)=>{
    const e=links[index];
    const items=e.items.length?'<b>Requires '+esc(e.items.join(' + '))+'</b>':'';
    const used=(uses.get(index)||[]).filter(i=>!e.items.includes(i)&&(!e.items.length||!i.includes('door key')));
    const name=e.via==='Continue'?'To '+title(rooms[e.to]):e.via;
    return '<div>'+arrow+' '+esc(name)+items+(used.length?'<small>Used '+esc(used.join(' + '))+'</small>':'')+'</div>';
  };
  const labels=[];
  for(const group of plane.querySelectorAll('.connection')){
    const pair=pairs[group.dataset.pair],a=pos.get(pair.from),b=pos.get(pair.to);
    const arrows=a===b?['↻','↺']:Math.abs(a.x-b.x)>Math.abs(a.y-b.y)?
      (a.x<b.x?['→','←']:['←','→']):(a.y<b.y?['↓','↑']:['↑','↓']);
    const body=line(pair.index,arrows[0])+(pair.reverse!=null?line(pair.reverse,arrows[1]):'');
    const label=document.createElement('div');
    label.className='passageLabel';
    label.dataset.pair=group.dataset.pair;
    label.innerHTML=(links[pair.index].ref?'<strong>'+esc(links[pair.index].ref)+'</strong>':'')+body;
    label.title=group.querySelector('title').textContent;
    plane.append(label);
    const path=group.querySelector('.wire');
    labels.push({pair,group,label,path,length:path.getTotalLength()});
  }
  for(const row of labels){row.w=row.label.offsetWidth;row.h=row.label.offsetHeight;}
  const fits=(x,y,w,h)=>x>w/2&&y>h/2&&x<width-w/2&&y<height-h/2&&
    boxes.every(b=>Math.abs(x-b.x)>(w+b.w)/2+5||Math.abs(y-b.y)>(h+b.h)/2+5);
  for(const {pair,group,label,path,length,w,h} of labels.sort((a,b)=>a.length-b.length)){
    const points=[.5,.4,.6,.3,.7,.2,.8].map(t=>path.getPointAtLength(length*t));
    let point=points.find(p=>fits(p.x,p.y,w,h));
    if(!point){
      const mid=points[0];
      for(let radius=24;!point&&radius<Math.max(width,height);radius+=18){
        for(let i=0;i<24;i++){
          const angle=i*Math.PI/12;
          const x=mid.x+radius*Math.cos(angle),y=mid.y+radius*Math.sin(angle);
          if(fits(x,y,w,h)){point={x,y};break;}
        }
      }
      if(!point)point=mid;
      group.insertAdjacentHTML('afterbegin','<path class="leader" d="M'+mid.x+' '+mid.y+'L'+point.x+' '+point.y+'"/>');
    }
    label.style.left=(point.x-w/2)+'px';label.style.top=(point.y-h/2)+'px';
    boxes.push({x:point.x,y:point.y,w,h});
    pair.label=label;
  }
}

function buildMap(room){
  const inside=new Set(rooms.filter(r=>category(room)===category(r)).map(r=>r.id));
  const adjacent=new Map(),pairs=[],pending=new Map();
  function add(id){
    if(!adjacent.has(id))adjacent.set(id,new Set());
    return adjacent.get(id);
  }
  const boundaryLinks=new Set();
  if(win){
    const visible=new Set(inside);
    for(const e of links){
      if(inside.has(e.from))visible.add(e.to);
      if(inside.has(e.to))visible.add(e.from);
    }
    for(const s of steps){
      if(s.link==null)continue;
      const e=links[s.link];
      if(!inside.has(e.from)&&!inside.has(e.to)&&visible.has(e.from)&&visible.has(e.to)){
        boundaryLinks.add(e.from+':'+e.to);
        boundaryLinks.add(e.to+':'+e.from);
      }
    }
  }
  inside.forEach(add);
  for(const [index,e] of links.entries()){
    if(!inside.has(e.from)&&!inside.has(e.to)&&!boundaryLinks.has(e.from+':'+e.to))continue;
    add(e.from).add(e.to);
    add(e.to).add(e.from);
    const reversible=e.from!==e.to&&(!e.ref||e.paired);
    const key=(a,b)=>a+':'+b+':'+(e.ref||'');
    const pair=reversible&&pending.get(key(e.to,e.from))?.shift();
    if(pair){
      pair.reverse=index;
      continue;
    }
    const edge={from:e.from,to:e.to,index};
    pairs.push(edge);
    if(reversible){
      const id=key(e.from,e.to);
      if(!pending.has(id))pending.set(id,[]);
      pending.get(id).push(edge);
    }
  }

  const labeled=$('passages').getAttribute('aria-pressed')==='true';
  const spatial=$('layout').value==='spatial';
  const layout=spatial?spatialLayout:layeredLayout;
  const {pos,width,height,nodeW,nodeH,path}=layout(inside,adjacent,pairs,labeled);
  $('layoutNote').textContent=spatial?'':'Rows group connected rooms.';
  const markerColors={normal:'muted',hot:'accent',goldArrow:'gold',goldReturn:'gold'};
  const markers=Object.entries(markerColors).map(([name,color])=>{
    const cutout=name==='goldReturn'?' M3 4.5L8 7L3 9.5Z':'';
    return '<marker id="'+name+'" markerUnits="userSpaceOnUse" markerWidth="14" markerHeight="14" refX="0" refY="7" orient="auto-start-reverse">'+
      '<path fill="var(--'+color+')" fill-rule="evenodd" d="M0 0L14 7L0 14Z'+cutout+'"/></marker>';
  }).join('');
  plane.innerHTML='<svg width="'+width+'" height="'+height+'" aria-hidden="true"><defs>'+markers+'</defs>'+
    pairs.map((e,i)=>{
      const d=path(e);
      const link=links[e.index];
      const text=destination(rooms[e.from])+(e.reverse!=null?' ↔ ':' → ')+destination(rooms[e.to])+' · '+[link.ref,link.via].filter(Boolean).join(' ');
      return '<g class="connection" data-pair="'+i+'"><title>'+esc(text)+'</title><path class="bridge" d="'+d+'"/><path class="wire" d="'+d+'"/></g>';
    }).join('')+'</svg>'+
    [...pos].map(([id,p])=>{
      const r=rooms[id],outside=!inside.has(id);
      return '<button class="node'+(outside?' outside':'')+'" data-room="'+id+'" title="'+esc(destination(r))+
        '" style="width:'+nodeW+'px;height:'+nodeH+'px;left:'+(p.x-nodeW/2)+'px;top:'+(p.y-nodeH/2)+'px">'+
        '<small>'+esc(r.game+(outside?' · Outside':'')+(r.title?' · '+r.area:''))+'</small><span>'+esc(title(r))+'</span></button>';
    }).join('');
  if(labeled)labelPassages(pairs,pos,nodeW,nodeH,width,height);
  $('mapName').textContent=category(room)+' · '+inside.size+(inside.size===1?' room':' rooms');
  return {inside,adjacent,pos,width,height,pairs,room,win};
}
function transform(){
  arrivalZoom?.cancel();
  tx=Math.max(32-map.width*scale,Math.min(diagram.clientWidth-32,tx));
  ty=Math.max(32-map.height*scale,Math.min(diagram.clientHeight-32,ty));
  plane.style.transform='translate('+tx+'px,'+ty+'px) scale('+scale+')';
  $('zoom').textContent=Math.round(scale*100)+'%';
}
function fitScale(){return Math.min(1.4,diagram.clientWidth/map.width,diagram.clientHeight/map.height);}
function fitMap(){
  scale=fitScale();
  tx=(diagram.clientWidth-map.width*scale)/2;ty=(diagram.clientHeight-map.height*scale)/2;
  transform();
}
function centerRoom(){
  const p=map.pos.get(selected);
  scale=Math.max(scale,1);
  tx=diagram.clientWidth/2-p.x*scale;ty=diagram.clientHeight/2-p.y*scale;
  transform();
}
function zoomBy(factor,x=diagram.clientWidth/2,y=diagram.clientHeight/2){
  const next=Math.min(4,Math.max(.025,scale*factor));
  tx=x-(x-tx)*next/scale;ty=y-(y-ty)*next/scale;scale=next;
  transform();
}
function redrawMap(){
  let anchor;
  if(map&&scale>fitScale()+.001){
    for(const [id,p] of map.pos){
      const x=tx+p.x*scale,y=ty+p.y*scale;
      const distance=Math.hypot(x-diagram.clientWidth/2,y-diagram.clientHeight/2);
      if(!anchor||distance<anchor.distance)anchor={id,x,y,distance,scale};
    }
  }
  const region=map?.pos.has(selected)?map.room:rooms[selected];
  map=null;
  flowchart(rooms[selected],region);
  if(anchor&&map.pos.has(anchor.id)){
    const p=map.pos.get(anchor.id);
    scale=anchor.scale;
    tx=anchor.x-p.x*scale;ty=anchor.y-p.y*scale;
    transform();
  }
}
$('layout').onchange=redrawMap;
$('passages').onclick=()=>{
  $('passages').setAttribute('aria-pressed',String($('passages').getAttribute('aria-pressed')!=='true'));
  redrawMap();
};
$('fit').onclick=fitMap;
$('locate').onclick=centerRoom;
$('plus').onclick=()=>zoomBy(1.3);
$('minus').onclick=()=>zoomBy(1/1.3);
diagram.onkeydown=e=>{
  if(e.key==='Home')fitMap();
  else if(e.key==='+'||e.key==='=')zoomBy(1.3);
  else if(e.key==='-')zoomBy(1/1.3);
  else if(e.key.startsWith('Arrow')){
    tx+=e.key==='ArrowLeft'?60:e.key==='ArrowRight'?-60:0;
    ty+=e.key==='ArrowUp'?60:e.key==='ArrowDown'?-60:0;
    transform();
  }else return;
  e.preventDefault();
};
diagram.addEventListener('wheel',e=>{
  e.preventDefault();
  const box=diagram.getBoundingClientRect();
  zoomBy(Math.exp(-Math.max(-300,Math.min(300,e.deltaY*(e.deltaMode?16:1)))*.002),e.clientX-box.left,e.clientY-box.top);
},{passive:false});
const pointers=new Map();
let dragged=false;
diagram.onpointerdown=e=>{
  if(e.button!==0)return;
  dragged=pointers.size>0;
  pointers.set(e.pointerId,e);
  e.target.setPointerCapture(e.pointerId);
};
diagram.onpointermove=e=>{
  const last=pointers.get(e.pointerId);
  if(!last)return;
  const dx=e.clientX-last.clientX,dy=e.clientY-last.clientY;
  if(!dragged&&Math.hypot(dx,dy)<4)return;
  dragged=true;
  pointers.set(e.pointerId,e);
  const other=[...pointers.values()].find(p=>p.pointerId!==e.pointerId);
  if(!other){tx+=dx;ty+=dy;transform();return;}
  const distance=p=>Math.hypot(p.clientX-other.clientX,p.clientY-other.clientY);
  const box=diagram.getBoundingClientRect();
  zoomBy(distance(e)/Math.max(1,distance(last)),other.clientX-box.left,other.clientY-box.top);
};
diagram.onpointerup=diagram.onpointercancel=e=>pointers.delete(e.pointerId);
diagram.onclick=e=>{if(dragged&&e.detail)e.stopPropagation();};
new ResizeObserver(()=>{if(map&&view==='chart'&&diagram.clientWidth)fitMap();}).observe(diagram);

const edgeGroup=(name,edges,incoming)=>edges.length?'<h2>'+name+' <small>'+edges.length+'</small></h2><div class="panel">'+edges.map(e=>edge(e,incoming)).join('')+'</div>':'';
let steps=[],milestones=[],pathSteps=[],win=false;
const providers=new Map();
data.worlds.forEach((w,world)=>w.steps.forEach((s,id)=>{
  if(s.location&&s.sphere!=null)providers.set(s.location,{world,id,s});
}));
$('expandProof').onclick=()=>{
  const open=$('why').classList.toggle('expanded');
  $('expandProof').setAttribute('aria-expanded',String(open));
  $('expandProof').textContent=open?'Collapse details':'Expand details';
};
const caption=s=>(s.check||s.area)+(s.reward?' → '+s.reward:'')+(s.required?' ★':'');
const sphereLabel=s=>'S'+s.sphere+' · '+caption(s);
function loadPath(world){
  steps=world.steps;
  steps.forEach((s,i)=>s.id=i);
  milestones=steps.filter(s=>s.sphere!=null);
  win=false;
  $('isolate').setAttribute('aria-pressed','false');
  $('win').hidden=!milestones.length;
  $('win').setAttribute('aria-pressed','false');
  $('winGoal').textContent=world.goal;
  $('sphere').replaceChildren(new Option('All spheres',''));
  for(const number of new Set(milestones.map(s=>s.sphere)))
    $('sphere').add(new Option('Sphere '+number,number));
  $('winPanel').hidden=true;
}
function pathTargets(){
  const value=$('sphere').value;
  return milestones.filter(s=>!value||s.sphere===Number(value));
}
function setSphere(target){
  const targets=pathTargets();
  $('target').replaceChildren(new Option('All checks and events ('+targets.length+')',''));
  for(const s of targets)$('target').add(new Option(sphereLabel(s),s.id));
  $('prevSphere').disabled=$('sphere').selectedIndex===0;
  $('nextSphere').disabled=$('sphere').selectedIndex===$('sphere').length-1;
  if(typeof target==='number')$('target').value=String(target);
  selectPath();
}
function selectPath(){
  const id=$('target').value;
  const targets=id?[steps[Number(id)]]:pathTargets();
  const visible=new Set(targets.map(s=>s.id));
  for(let i=steps.length-1;i>=0;i--)if(visible.has(i))
    for(const parent of steps[i].parents)visible.add(parent);
  pathSteps=steps.filter(s=>visible.has(s.id));
  $('pass').replaceChildren(...pathSteps.map(s=>new Option('#'+(s.id+1)+' · '+caption(s),s.id)));
  follow(targets[0].id);
}
function explain(s){
  const sources=s.sources.map(loc=>providers.get(loc)).filter(Boolean);
  const notes=s.macros.map(m=>'<code>'+esc(m)+'</code>').join(' ');
  return '<div class="proof"><strong>'+esc(s.check?caption(s):s.area)+'</strong> <span class="pill">'+s.age+'</span>'+
    (s.link!=null?' <small>'+esc([links[s.link].ref,links[s.link].via].filter(Boolean).join(' · '))+'</small>':'')+
    (s.check?'<p class="note">'+esc(s.area)+'</p>':'')+
    (s.room==null?'<p class="note">Logic step without a map room. The map stays on a nearby recorded room when available.</p>':'')+
    s.items.map(item=>'<p class="used">'+esc(item)+'</p>').join('')+
    (notes?'<p>'+notes+'</p>':'')+
    (s.conditions.length?'<p class="note">'+s.conditions.map(esc).join(' · ')+'</p>':'')+
    (!s.items.length&&!notes&&!s.conditions.length?'<p class="note">No additional rule</p>':'')+
    (sources.length?'<p class="note">Trace item sources '+sources.map(x=>'<button class="jump" data-provider="'+x.world+'" data-branch="'+x.id+'">'+
      (data.worlds.length>1?'W'+(x.world+1)+' · ':'')+'S'+x.s.sphere+' · '+esc(x.s.reward)+'</button>').join(' · ')+'</p>':'')+
    (s.parents.length?'<p class="note">Reached from '+s.parents.map(i=>'<button class="jump" data-step="'+i+'" title="'+esc(caption(steps[i]))+'">#'+(i+1)+'</button>').join(' · ')+'</p>':'')+'</div>';
}
function follow(id){
  const s=steps[id];
  $('pass').value=String(id);
  $('prevStep').disabled=$('pass').selectedIndex===0;
  $('nextStep').disabled=$('pass').selectedIndex===$('pass').length-1;
  const edge=s.link!=null?links[s.link]:null;
  const branch=edge&&selected!==edge.from&&selected!==edge.to;
  const route=edge?(branch?'Resuming branch at ':'')+destination(rooms[edge.from])+' → '+destination(rooms[edge.to]):'';
  $('why').innerHTML=(route?'<div class="note">'+esc(route)+'</div>':'')+explain(s);
  $('expandProof').hidden=true;
  $('why').scrollTop=0;
  let room=s.room??s.from;
  if(room==null){
    let ancestor=s;
    while(room==null&&ancestor.parents.length){
      ancestor=steps[ancestor.parents[0]];
      room=ancestor.room??ancestor.from;
    }
    room??=pathSteps.find(p=>p.room!=null)?.room;
  }
  if(room!=null){
    if($('area').value&&$('area').value!==category(rooms[room]))$('area').value='';
    // Manual navigation still opens the destination region immediately.
    const stay=map?.win&&map.pos.has(room)&&(!edge||map.pos.has(edge.from));
    visit(room,true,stay?map.room:undefined);
  }else show();
  if(matchMedia('(max-width:760px)').matches)$('winPanel').scrollIntoView();
  $('expandProof').hidden=!$('why').classList.contains('expanded')&&$('why').scrollHeight<=165;
}
function openWin(id){
  win=true;view='chart';planner(false);
  $('isolate').setAttribute('aria-pressed','false');
  $('win').setAttribute('aria-pressed','true');
  $('sphere').value=id!=null?String(steps[id].sphere):'';
  setSphere(id);
}
$('win').onclick=()=>{
  if(!win||view!=='chart')return openWin();
  win=false;$('win').setAttribute('aria-pressed','false');show();
};
$('sphere').onchange=setSphere;
$('target').onchange=selectPath;
$('pass').onchange=()=>follow(Number($('pass').value));
let replayAnimations=[];
function stopTrace(){
  for(const animation of replayAnimations)animation.cancel();
  replayAnimations=[];
  plane.querySelectorAll('.trace').forEach(path=>path.remove());
}
function frameArrival(room,route,reduceMotion){
  // Measure in map coordinates so zoom and pan don't affect the bounds.
  const cards=new Set([room]);
  const bounds=[];
  for(const {wire,edge,label} of route){
    cards.add(edge.from);
    cards.add(edge.to);
    bounds.push(wire.getBBox());
    if(label)bounds.push(label);
  }
  for(const id of cards)bounds.push(plane.querySelector('.node[data-room="'+id+'"]'));
  let left=Infinity,top=Infinity,right=-Infinity,bottom=-Infinity;
  for(const box of bounds){
    const x=box.offsetLeft??box.x,y=box.offsetTop??box.y;
    left=Math.min(left,x);top=Math.min(top,y);
    right=Math.max(right,x+(box.offsetWidth??box.width));
    bottom=Math.max(bottom,y+(box.offsetHeight??box.height));
  }
  const before=plane.style.transform;
  const w=diagram.clientWidth,h=diagram.clientHeight;
  scale=Math.max(fitScale(),Math.min(1.4,(w-48)/(right-left),(h-48)/(bottom-top)));
  tx=(w-(left+right)*scale)/2;
  ty=(h-(top+bottom)*scale)/2;
  transform();
  if(reduceMotion||before===plane.style.transform)return 0;
  const duration=260;
  arrivalZoom=plane.animate({transform:[before,plane.style.transform]},{duration,easing:'ease-out'});
  replayAnimations.push(arrivalZoom);
  return duration;
}
function traceArrival(previousMap,previous){
  if(!map)return;
  const changed=previousMap!==map;
  const reduceMotion=matchMedia('(prefers-reduced-motion: reduce)').matches;
  const step=steps[Number($('pass').value)];
  if(step?.room==null){
    if(changed&&map.pos.has(selected))frameArrival(selected,[],reduceMotion);
    return;
  }
  const route=[];
  let s=step;
  while(s&&(changed||s.room!==previous)){
    if(s.link!=null){
      const pair=map.pairs.findIndex(e=>e.index===s.link||e.reverse===s.link);
      if(pair<0)break;
      const group=plane.querySelector('.connection[data-pair="'+pair+'"]');
      if(group.style.display==='none')break;
      const edge=links[s.link];
      route.unshift({wire:group.querySelector('.wire'),edge,label:map.pairs[pair].label,reverse:map.pairs[pair].reverse===s.link});
      if(changed&&!map.inside.has(edge.from))break;
    }
    const parent=steps[s.parents[0]];
    if(parent?.room!==(s.from??s.room))break;
    s=parent;
  }
  const delay=changed?frameArrival(step.room,route,reduceMotion):0;
  if(reduceMotion)return;
  const glow=Math.max(8,5/scale);
  const duration=route.length?Math.min(850,360+100*route.length):0;
  const svg=plane.querySelector('svg');
  route.forEach(({wire,reverse},i)=>{
    const path=document.createElementNS(svg.namespaceURI,'path');
    path.setAttribute('class','trace');
    path.style.setProperty('--glow',glow+'px');
    path.setAttribute('d',wire.getAttribute('d'));
    path.setAttribute('pathLength','1');
    svg.append(path);
    const offsets=['0.3','-1.02'];
    const animation=path.animate({strokeDashoffset:reverse?offsets.reverse():offsets},
      {duration:duration/route.length,delay:delay+i*duration/route.length});
    animation.onfinish=()=>path.remove();
    replayAnimations.push(animation);
  });
  const node=plane.querySelector('.node[data-room="'+step.room+'"]');
  const clear='0 0 0 0 #ffcb4200';
  if(node)replayAnimations.push(node.animate({boxShadow:[clear,'0 0 '+(glow*2)+'px '+glow+'px #ffcb42',clear]},
    {delay:delay+duration*.85,duration:480,easing:'ease-out'}));
}
for(const [name,delta] of [['prev',-1],['next',1]]){
  $(name+'Sphere').onclick=()=>{
    const previousMap=map;
    $('sphere').selectedIndex+=delta;
    setSphere();
    if(delta>0)traceArrival(previousMap);
  };
  $(name+'Step').onclick=()=>{
    const previousMap=map,previous=selected;
    $('pass').selectedIndex+=delta;
    $('pass').onchange();
    if(delta>0)traceArrival(previousMap,previous);
  };
}
function highlightPath(){
  const relevant=win?pathSteps:[];
  const edges=new Set(),visits=new Map(),badges=new Map();
  const targets=new Set(win?pathTargets().filter(s=>!$('target').value||s.id===Number($('target').value)):[]);
  for(const s of relevant){
    if(s.room==null)continue;
    if(s.link!=null)edges.add(s.link);
    if(!visits.has(s.room))visits.set(s.room,[]);
    visits.get(s.room).push(s);
    if(targets.has(s)){
      const ids=badges.get(s.room)??new Set();
      ids.add(s.sphere);badges.set(s.room,ids);
    }
  }
  for(const node of plane.querySelectorAll('.node')){
    const id=Number(node.dataset.room),labels=badges.get(id);
    node.classList.toggle('winning',visits.has(id));
    node.querySelector('b')?.remove();
    if(labels)node.insertAdjacentHTML('beforeend','<b>S'+[...labels].join(' · S')+'</b>');
  }
  const svg=plane.querySelector('svg');
  const groups=[...svg.querySelectorAll('.connection')];
  for(const group of groups){
    const e=map.pairs[group.dataset.pair],wire=group.querySelector('.wire');
    const hot=e.from===selected||e.to===selected;
    const forward=edges.has(e.index),reverse=edges.has(e.reverse);
    e.label?.classList.toggle('hot',hot);
    e.label?.classList.toggle('gold',forward||reverse);
    wire.classList.toggle('hot',hot);
    wire.classList.toggle('gold',forward||reverse);
    const marker=forward||reverse?'url(#goldReturn)':hot?'url(#hot)':'url(#normal)';
    wire.setAttribute('marker-end',forward?'url(#goldArrow)':marker);
    if(e.reverse!=null)wire.setAttribute('marker-start',reverse?'url(#goldArrow)':marker);
    group.dataset.priority=forward||reverse?2:hot?1:0;
  }
  for(const group of groups.sort((a,b)=>a.dataset.priority-b.dataset.priority))svg.append(group);
  focusLinks();
  const here=visits.get(selected)??[];
  $('roomPasses').innerHTML=win?(here.length?'<h2>Recorded steps here</h2>'+here.map(s=>
    '<details class="pass"><summary>#'+(s.id+1)+' · '+esc(caption(s))+'</summary>'+explain(s)+'</details>').join(''):
    '<p class="note">This room is outside the selected path.</p>'):'';
}
function focusLinks(pair,room){
  if(!map)return;
  const focus=$('isolate').getAttribute('aria-pressed')==='true';
  const visible=new Set();
  for(const group of plane.querySelectorAll('.connection')){
    const e=map.pairs[group.dataset.pair];
    const local=e.from===selected||e.to===selected;
    group.style.display=focus&&!local?'none':'';
    const match=pair?group===pair:room!=null?e.from===room||e.to===room:true;
    group.classList.toggle('faded',!match);
    if(e.label){
      e.label.hidden=focus&&!local;
      e.label.classList.toggle('faded',!match);
    }
    if(match&&(!focus||local)){visible.add(e.from);visible.add(e.to);}
  }
  for(const node of plane.querySelectorAll('.node')){
    const id=Number(node.dataset.room);
    node.classList.toggle('faded',id!==selected&&!visible.has(id)&&(focus||!!pair||room!=null));
  }
}
$('isolate').onclick=()=>{
  $('isolate').setAttribute('aria-pressed',String($('isolate').getAttribute('aria-pressed')!=='true'));
  focusLinks();
};
plane.onpointerover=e=>{
  if(e.pointerType!=='mouse'||e.buttons)return;
  const node=e.target.closest('.node');
  const label=e.target.closest('.passageLabel');
  const pair=label?plane.querySelector('.connection[data-pair="'+label.dataset.pair+'"]'):e.target.closest('.connection');
  focusLinks(pair,node?Number(node.dataset.room):undefined);
};
plane.onpointerleave=()=>focusLinks();
function flowchart(r,region=r){
  stopTrace();
  if(!map||map.win!==win||!map.inside.has(region.id)){
    map=buildMap(region);
    fitMap();
  }
  plane.querySelectorAll('.node').forEach(node=>{
    const id=Number(node.dataset.room);
    node.setAttribute('aria-pressed',String(id===r.id));
    node.classList.toggle('neighbor',map.adjacent.get(r.id).has(id));
  });
  highlightPath();
  const p=map.pos.get(r.id),x=tx+p.x*scale,y=ty+p.y*scale;
  if(x<0||y<0||x>diagram.clientWidth||y>diagram.clientHeight){
    tx=diagram.clientWidth/2-p.x*scale;
    ty=diagram.clientHeight/2-p.y*scale;
    transform();
  }
  $('mapInfo').innerHTML='<div class="row"><strong>'+badge(r)+esc(destination(r))+'</strong><button data-view="room">View room</button></div>'+
    edgeGroup('How to enter',r.ins,true)+edgeGroup('Where the exits lead',r.outs,false);
}
function show(region){
  if(view!=='chart')stopTrace();
  $('winPanel').hidden=!win||view!=='chart';
  $('arrowKey').hidden=!win;
  $('win').setAttribute('aria-pressed',String(win&&view==='chart'));

  for(const btn of $('views').children){
    const active=btn.dataset.view===view;
    btn.setAttribute('aria-pressed',String(active));
    $(btn.dataset.view).hidden=!active;
    btn.disabled=!rooms.length&&btn.dataset.view!=='enemies';
  }
  $('back').disabled=cursor<=0;$('forward').disabled=cursor>=historyIds.length-1;
  if(view==='enemies')return renderEnemies();
  if(selected==null)return;
  if(view==='chart')return flowchart(rooms[selected],region);
  const r=rooms[selected],ins=r.ins.filter(e=>e.ref),outs=r.outs.filter(e=>e.ref);
  const otherIn=r.ins.filter(e=>!e.ref),otherOut=r.outs.filter(e=>!e.ref);
  const query=roomSearch().query.filter(q=>!norm(label(r)).includes(q));
  const checks=r.checks.map(c=>'<div class="check '+(query.length&&query.every(q=>searchFields([c.name,c.item,c.id]).includes(q))?'hit':'')+'"><span>'+esc(c.name)+'</span><b>'+esc(c.item)+'</b></div>').join('');
  const ids=[...new Set(ins.concat(outs))].map(e=>e.ref+'  '+e.src+' -> '+e.dst);
  $('room').innerHTML=(mixed||category(r)!==r.area?'<div id="home">'+esc(category(r))+'</div>':'')+'<div class="eyebrow">'+badge(r)+esc(r.title?r.area:'Room guide')+'</div><h1>'+esc(title(r))+'</h1>'+
    '<div class="actions"><button data-pick="start">Route from here</button><button data-pick="goal">Route here</button></div>'+
    milestones.filter(s=>s.room===selected).map(s=>'<div class="panel proof"><button class="jump" data-branch="'+s.id+'">The Way of the Hero · '+esc(sphereLabel(s))+'</button></div>').join('')+
    dungeonOverview(r)+
    (checks?'<details open><summary>Items <small>'+r.checks.length+'</small></summary>'+checks+'</details>':'')+
    (r.enemies.length?'<h2>Enemies in this physical room <small>'+r.enemies.length+'</small></h2><div class="panel">'+r.enemies.map(e=>placement(e,false)).join('')+'</div>':'')+
    edgeGroup('How to enter',ins,true)+edgeGroup('Where the exits lead',outs,false)+
    (otherIn.length+otherOut.length?'<details '+(!r.shuffled?'open':'')+'><summary>Unchanged paths</summary>'+edgeGroup('How to enter',otherIn,true)+edgeGroup('Where the exits lead',otherOut,false)+'</details>':'')+
    (ids.length?'<details><summary>Entrance IDs</summary><div id="ids">'+ids.map(esc).join('<br>')+'</div></details>':'');
}
function visit(id,record=true,region){
  if(id==null)return;
  if(record&&selected!==id){historyIds.splice(++cursor);historyIds.push(id);}
  if(view==='enemies'&&selected!=null)view='room';
  selected=id;show(region);renderList();
  $('main').scrollTop=0;
  const active=$('list').querySelector('.active');
  if(active)$('list').scrollTop=active.offsetTop-$('list').offsetTop-40;
}
function shortest(a,b){
  const queue=[a],prev=new Map([[a,null]]);
  for(let i=0;i<queue.length;i++){
    const id=queue[i];
    if(id===b){
      const path=[];
      for(let x=b;x!==a;x=prev.get(x).from)path.push(prev.get(x));
      return path.reverse();
    }
    for(const e of rooms[id].outs)if(!prev.has(e.to)){prev.set(e.to,e);queue.push(e.to);}
  }
  return null;
}
function route(){
  $('prompt').textContent=picking?'Choose a '+(picking==='start'?'starting room':'destination')+' below':'';
  for(const key of ['start','goal']){
    const id=key==='start'?start:goal;
    $(key).textContent=id==null?'Choose a room…':rooms[id].game+' · '+destination(rooms[id]);
    $(key).classList.toggle('picked',key===picking);
  }
  $('swap').disabled=start==null||goal==null;
  const path=start!=null&&goal!=null?shortest(start,goal):null;
  $('copy').hidden=!path?.length;
  $('copied').textContent='';
  $('route').innerHTML=start==null||goal==null?'':!path?'<p>No directed route found in the recorded connections.</p>':
    !path.length?'<p>You are already here.</p>':'<h2>'+path.length+' step'+(path.length===1?'':'s')+'</h2>'+
      path.map((e,i)=>'<div class="step"><span class="num">'+(i+1)+'</span><div>'+jump(e.from)+
        '<p>'+esc(e.via)+tags(e)+' <small>'+(e.ref||'')+'</small></p></div></div>').join('')+
      '<div class="step"><strong>Goal</strong>'+jump(goal)+'</div>';
}
function choose(key){
  picking=key;
  $('search').value=$('game').value='';areas();renderList();route();
  $('search').focus();$('list').scrollTop=0;
}
function planner(open){
  $('planner').hidden=!open;$('plan').textContent=open?'Close planner':'Find a route';
  picking=null;route();$('main').scrollTop=0;
}
$('plan').onclick=()=>{
  if(!$('planner').hidden)return planner(false);
  planner(true);
  if(start==null)start=selected;
  if(goal==null)choose('goal');else route();
};
$('copy').onclick=async()=>{
  const path=shortest(start,goal);
  if(!path?.length)return;
  const place=id=>'['+rooms[id].game+'] '+destination(rooms[id]);
  const text=path.map((e,i)=>(i+1)+'. '+place(e.from)+' — '+e.via+
    (e.items.length?' (requires '+e.items.join(' and ')+')':'')).concat('Goal: '+place(goal)).join('\n');
  try {
    await navigator.clipboard.writeText(text);
    $('copied').textContent='Copied';
  } catch {
    const field=document.createElement('textarea');
    field.value=text;field.readOnly=true;field.rows=6;field.style.width='100%';
    $('route').prepend(field);field.select();
  }
};
$('start').onclick=()=>choose('start');
$('goal').onclick=()=>choose('goal');
$('swap').onclick=()=>{[start,goal]=[goal,start];picking=null;route();};
$('reset').onclick=()=>{start=goal=null;choose('start');};
$('back').onclick=()=>visit(historyIds[--cursor],false);
$('forward').onclick=()=>visit(historyIds[++cursor],false);
$('search').oninput=()=>{renderList();$('list').scrollTop=0;show()};
$('game').onchange=()=>{areas();renderList()};
$('area').onchange=()=>{
  renderList();
  if(!picking&&$('area').value){
    const candidates=[...$('list').querySelectorAll('button')].map(btn=>rooms[Number(btn.dataset.room)]);
    if(candidates.length){
      const hub=candidates.reduce((a,b)=>b.outs.length>a.outs.length?b:a);
      visit(dungeon(hub)||norm($('search').value)?candidates[0].id:hub.id);
      const overview=$('room').querySelector('.overview');
      if(overview)overview.open=true;
    }
  }
};
$('world').onchange=loadWorld;
document.addEventListener('click',ev=>{
  const btn=ev.target.closest('button');
  if(!btn)return;
  if(btn.dataset.provider!==undefined&&btn.dataset.provider!==$('world').value){
    $('world').value=btn.dataset.provider;loadWorld();
  }
  if(btn.dataset.branch!==undefined)return openWin(Number(btn.dataset.branch));
  if(btn.dataset.step!==undefined)return follow(Number(btn.dataset.step));
  if(btn.dataset.view){
    view=btn.dataset.view;
    show();$('main').scrollTop=0;
  }
  if(btn.dataset.pick){
    const key=btn.dataset.pick;
    if(key==='start')start=selected;else goal=selected;
    planner(true);
    if(start==null||goal==null)choose(start==null?'start':'goal');
  }
  if(btn.dataset.room!==undefined){
    const id=Number(btn.dataset.room);
    if(picking&&btn.closest('#list')){
      if(picking==='start')start=id;else goal=id;
      picking=null;route();
      if(start==null||goal==null)choose(start==null?'start':'goal');
      else if(matchMedia('(max-width:760px)').matches)$('planner').scrollIntoView();
      else $('main').scrollTop=0;
    }else{
      if(!$('planner').hidden)planner(false);
      visit(id);
      if(matchMedia('(max-width:760px)').matches)$('main').scrollIntoView();
    }
  }
});
loadWorld();
</script>
</body>
</html>`;
}
