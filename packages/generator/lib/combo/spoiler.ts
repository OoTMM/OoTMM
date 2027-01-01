import type { Options, Settings, TrickKey, Region, SongEventSongs } from '@ootmm/core';
import type { EntranceData } from '@ootmm/data';
import type { PlayerItem, LogicResult, LogicResultWorld, HintGossipFoolish, HintGossipPath, HintGossipItemExact, HintGossipItemRegion, AnalysisPath, SphereEntryEvent, Location } from '@ootmm/logic';

import { sortBy } from 'lodash-es';
import { ENTRANCES, REGIONS, WORLD, entranceRustyKeys, hintLocations } from '@ootmm/data';
import { SETTINGS, TRICKS, MM_GENERIC_GROTTOS, exportSettings, regionData, SONG_EVENT_LOCATIONS_OOT, SONG_EVENT_LOCATIONS_MM, SONG_EVENT_SONGS, enemyPhysicalRoom, enemyDefinition, enemySceneName, ENEMIES, ENEMY_SCRIPTED_ROOMS, ENEMY_GOLD_SKULLTULA_SOURCES, OOT_DESERT_LEEVER_SLOTS, OOT_FIELD_STALCHILD_SLOTS, OOT_FOREST_BOW_SLOTS, OOT_BURIAL_ENEMY_SLOTS, OOT_ENCOUNTER_MEMORY_ROOMS } from '@ootmm/core';
import { DUNGEONS, DUNGEONS_BY_KEY, PATH_EVENT_DATA, BOSS_METADATA_BY_DUNGEON, ANALYSIS_EVENTS, WORLD_FLAGS, locationData, makeLocation } from '@ootmm/logic';

import { entranceExplorer, type EntranceGuide, type GuideSection, type GuideStep, type GuideEnemy, type GuideRoom, type GuideLink } from './entrance-explorer';
import { itemName } from './names';
import { regionName } from './regions';
import { LogWriter } from './util/log-writer';

const VERSION = process.env.VERSION || 'XXX';

function writeSeedHeader(writer: LogWriter, options: Options) {
  writer.write(`Seed: ${options.seed}`);
  writer.write(`Version: ${VERSION}`);
}

const SONG_EVENT_SONG_NAMES: Record<SongEventSongs, string> = {
  ZELDAS_LULLABY: 'Zelda\'s Lullaby',
  EPONAS: 'Epona\'s Song',
  SARIAS: 'Saria\'s Song',
  SUNS: 'Sun\'s Song',
  TIME: 'Song of Time',
  STORMS: 'Song of Storms',
  MINUET: 'Minuet of Forest',
  BOLERO: 'Bolero of Fire',
  SERENADE: 'Serenade of Water',
  REQUIEM: 'Requiem of Spirit',
  NOCTURNE: 'Nocturne of Shadow',
  PRELUDE: 'Prelude of Light',
  HEALING: 'Song of Healing',
  SOARING: 'Song of Soaring',
  SONATA: 'Sonata of Awakening',
  GORON_LULLABY: 'Goron Lullaby',
  GORON_LULLABY_INTRO: 'Goron Lullaby Intro',
  NEW_WAVE: 'New Wave Bossa Nova',
  ELEGY: 'Elegy of Emptiness',
  OATH: 'Oath to Order',
};

class SpoilerWriter {
  private writer: LogWriter;
  private isMulti: boolean;
  private worlds: number;

  constructor(
    private readonly logic: LogicResult,
    private readonly opts: Options,
  ) {
    this.writer = new LogWriter();
    this.isMulti = this.opts.settings.mode === 'multi';
    this.worlds = this.isMulti ? this.opts.settings.players : 1;
  }

  private getMaxKeyLength(map: [string, any][]): number {
    let maxLength = 0;
    for (const key of map) {
      maxLength = Math.max(maxLength, key[0].length);
    }
    return maxLength+1;
  }

  private getImportanceSuffix(importance: number): string {
    if (this.opts.settings.logic === 'none' || !this.opts.settings.hintImportance) return ""; // No need for importance in no-logic
    switch (importance) {
      case  0: return "(unreachable)";
      case  1: return "(not required)";
      case  2: return "(sometimes required)";
      case  3: return "(required)";
      default: return "";
    }
  }

  private plandoSongEventSongName(song: SongEventSongs | 'random') {
    return song === 'random'
        ? 'Random'
        : this.songEventSongName(song);
  }

  private writeSettings() {
    this.writer.indent('Settings');
    for (const s in this.opts.settings) {
      if (s === 'startingItems' || s === 'tricks' || s === 'junkLocations' || s === 'specialConds' || s === 'plando' || s === 'hints') {
        continue;
      }
      if (this.opts.settings.goal !== 'triforce' && (s === 'triforceGoal' || s === 'triforcePieces')) {
        continue;
      }
      if (WORLD_FLAGS.includes(s as any)) {
        continue;
      }
      const v = (this.opts.settings as any)[s];
      const data = SETTINGS.find(x => x.key === s)! as any;
      if (data && data.cond && !data.cond(this.opts.settings)) {
        continue;
      }
      this.writer.write(`${s}: ${v}`);
    }
    this.writer.unindent('');
  }

  private writeSpecialConds() {
    this.writer.indent('Special Conditions');
    for (const s in this.opts.settings.specialConds) {
      const cond = this.opts.settings.specialConds[s as keyof typeof this.opts.settings.specialConds];
      this.writer.indent(`${s}:`);
      for (const key in cond) {
        this.writer.write(`${key}: ${cond[key as keyof typeof cond]}`);
      }
      this.writer.unindent();
    }
    this.writer.unindent('');
  }

  private writeTricks() {
    let { tricks } = this.opts.settings;
    tricks = tricks.filter(x => !TRICKS[x].glitch);
    if (tricks.length === 0) {
      return;
    }
    this.writer.indent('Tricks');
    for (const trick of tricks) {
      this.writer.write(`${TRICKS[trick as TrickKey].name}`);
    }
    this.writer.unindent('');
  }

  private writeGlitches() {
    const { tricks } = this.opts.settings;
    const glitches = tricks.filter(x => TRICKS[x].glitch);
    if (glitches.length === 0) {
      return;
    }
    this.writer.indent('Glitches');
    for (const glitch of glitches) {
      this.writer.write(`${TRICKS[glitch].name}`);
    }
    this.writer.unindent('');
  }

  private writeStartingItems() {
    const { startingItems } = this.logic;
    if (startingItems.size === 0) {
      return;
    }

    this.writer.indent('Starting Items');
    for (let playerId = 0; playerId < this.opts.settings.players; ++playerId) {
      if (this.isMulti) this.writer.indent(`Player ${playerId + 1}`);
      const items = new Map(Array.from(startingItems.entries()).filter(([x, _]) => x.player === playerId));
      for (const [item, count] of items) {
        this.writer.write(`${itemName(item.item.id)}: ${count}`);
      }
      if (this.isMulti) this.writer.unindent('');
    }
    this.writer.unindent('');
  }

  private writeJunkLocations() {
    const { junkLocations } = this.opts.settings;
    if (junkLocations.length === 0) {
      return;
    }

    this.writer.indent('Junk Locations');
    for (const location of junkLocations) {
      this.writer.write(`${location}`);
    }
    this.writer.unindent('');
  }

  private writeWorldFlags() {
    let worlds = this.logic.worlds;

    this.writer.indent('World Flags');
    for (let i = 0; i < worlds.length; ++i) {
      const world = worlds[i];
      if (worlds.length > 1) {
        this.writer.indent(`World ${i + 1}`);
      }

      for (const s of WORLD_FLAGS) {
        const v = world.resolvedFlags[s as keyof typeof world.resolvedFlags];
        const setting_name = SETTINGS.find(x => x.key === s)!.name;
        if (v.value === 'specific') {
          this.writer.indent(`${setting_name}:`);
          const setting = SETTINGS.find(x => x.key === v.setting)!;
          const values = ((setting as any).values as any[]).filter(x => v.has(x.value));
          for (const value of values) {
            this.writer.write(`- ${value.name}`);
          }
          this.writer.unindent('');
        } else {
          this.writer.write(`${setting_name}: ${v.value}`);
        }
      }

      if (worlds.length > 1) {
        this.writer.unindent('');
      }
    }
    this.writer.unindent('');
  }

  private writePreCompleted() {
    let worlds = this.logic.worlds;
    if (!worlds.some(world => world.preCompleted.size > 0)) {
      return;
    }

    this.writer.indent('Pre-Completed Dungeons');
    for (let i = 0; i < worlds.length; ++i) {
      if (worlds.length > 1) {
        this.writer.indent(`World ${i + 1}`);
      }

      for (const d of worlds[i].preCompleted) {
        this.writer.write(`${d}`);
      }

      if (worlds.length > 1) {
        this.writer.unindent('');
      }
    }
    this.writer.unindent('');
  }

  private writePlando() {
    const plandoSongEventsOot = this.opts.settings.plando.songEvents?.oot || {};
    const plandoSongEventsMm = this.opts.settings.plando.songEvents?.mm || {};
    const hasPlandoLocations = this.logic.plandoLocations.size >= 1;
    const hasPlandoSongEvents =
        Object.values(plandoSongEventsOot).some(Boolean) ||
        Object.values(plandoSongEventsMm).some(Boolean);

    if (hasPlandoLocations || hasPlandoSongEvents) {
      this.writer.indent('Plando');
      for (let i = 0; i < this.logic.worlds.length; ++i) {
        const world = this.logic.worlds[i];
        if (this.logic.worlds.length > 1) {
          this.writer.indent(`World ${i + 1}`);
        }
        const plandoLocations = Array.from(this.logic.plandoLocations.entries())
            .filter(([loc]) => locationData(loc).world === i);
        if (plandoLocations.length > 0) {
          this.writer.indent('Locations');

          for (const [loc, pi] of plandoLocations) {
            const locD = locationData(loc);
            this.writer.write(`${locD.id}: ${itemName(pi.item.id)}`);
          }
          this.writer.unindent('');
        }
        if (this.opts.settings.songEventsShuffleOot && Object.values(plandoSongEventsOot).some(Boolean)) {
          this.writer.indent('Song Events - Ocarina of Time');
          this.writePlandoSongEventGame(SONG_EVENT_LOCATIONS_OOT, world.songEventsOot, plandoSongEventsOot);
          this.writer.unindent('');
        }

        if (this.opts.settings.songEventsShuffleMm && Object.values(plandoSongEventsMm).some(Boolean)) {
          this.writer.indent('Song Events - Majora\'s Mask');
          this.writePlandoSongEventGame(SONG_EVENT_LOCATIONS_MM, world.songEventsMm, plandoSongEventsMm);
          this.writer.unindent('');
        }
        if (this.logic.worlds.length > 1) {
          this.writer.unindent('');
        }
      }
      this.writer.unindent('');
    }
  }

  private writeSongEvents() {
    let worlds = this.logic.worlds;

    const shouldWriteOot = this.opts.settings.songEventsShuffleOot;
    const shouldWriteMm = this.opts.settings.songEventsShuffleMm;

    if (!shouldWriteOot && !shouldWriteMm) {
      return;
    }

    this.writer.indent('Song Events');

    for (let i = 0; i < worlds.length; ++i) {
      const world = worlds[i];

      if (worlds.length > 1) {
        this.writer.indent(`World ${i + 1}`);
      }

      if (shouldWriteOot) {
        this.writer.indent('Ocarina of Time');
        this.writeSongEventGame(SONG_EVENT_LOCATIONS_OOT, world.songEventsOot);
        this.writer.unindent('');
      }

      if (shouldWriteMm) {
        this.writer.indent('Majora\'s Mask');
        this.writeSongEventGame(SONG_EVENT_LOCATIONS_MM, world.songEventsMm);
        this.writer.unindent('');
      }

      if (worlds.length > 1) {
        this.writer.unindent('');
      }
    }

    this.writer.unindent('');
  }

  private writeSongEventGame(locations: readonly string[], resolvedSongs: readonly number[]) {
    const entries = locations
      .map((event, index) => ({ event, song: resolvedSongs[index] }))
      .filter(({ song }) => song !== undefined);

    if (entries.length === 0) {
      return;
    }

    const longestEventName = Math.max(...entries.map(({ event }) => event.length));

    for (const { event, song } of entries) {
      this.writer.write(`${event.padEnd(longestEventName + 1)}: ${this.songEventSongName(SONG_EVENT_SONGS[song])}`);
    }
  }

  private writePlandoSongEventGame(
      locations: readonly string[],
      resolvedSongs: readonly number[],
      plandoSongs: Record<string, { song: SongEventSongs | 'random'; group?: string } | null | undefined>,
  ) {
    const entries = Object.entries(plandoSongs)
        .flatMap(([event, plando]) => {
          const resolvedSong = resolvedSongs[locations.indexOf(event)];
          return plando && resolvedSong !== undefined
              ? [{ event, plando, resolvedSong }]
              : [];
        });
    if (!entries.length) return;
    const longestEventName = Math.max(...entries.map(({ event }) => event.length));
    const longestSongName = Math.max(
        ...entries.map(({ plando }) => this.plandoSongEventSongName(plando.song).length),
    );
    for (const { event, plando, resolvedSong } of entries) {
      const songName = this.plandoSongEventSongName(plando.song);
      const group = plando.group ? ` (${plando.group})` : '';
      const eventName = `${event.padEnd(longestEventName + 1)}: `;
      this.writer.write(
          plando.song === 'random'
              ? `${eventName}${songName} - ${this.songEventSongName(SONG_EVENT_SONGS[resolvedSong])}${group}`
              : `${eventName}${songName}${group}`,
      );
    }
  }

  private songEventSongName(song: SongEventSongs) {
    return SONG_EVENT_SONG_NAMES[song] ?? `Unknown Song (${song})`;
  }

  private pathName(path: AnalysisPath): string {
    switch (path.type) {
    case 'woth': return 'Way of the Hero';
    case 'dungeon': return `Path to ${DUNGEONS_BY_KEY.get(path.dungeon)!.name}`;
    case 'triforce': return `Path to ${path.triforce}`;
    case 'boss': return `Path to ${BOSS_METADATA_BY_DUNGEON.get(path.boss)!.name}`;
    case 'end-boss': return `Path to ${path.boss}`;
    case 'event': return `Path to ${PATH_EVENT_DATA.find(x => x.key === path.event)!.name}`;
    }
  }

  private writeHints() {
    const globalHints = this.logic.hints;
    this.writer.indent('Hints');
    for (let worldId = 0; worldId < this.worlds; ++worldId) {
      if (this.isMulti) this.writer.indent(`World ${worldId + 1}:`);
      const hints = globalHints[worldId];
      const gossipStones = Object.entries(hints.gossip);
      const gossipsPaths = gossipStones.filter(stone => stone[1].type === 'path').sort() as [string, HintGossipPath][];
      const gossipsFoolish = gossipStones.filter(stone => stone[1].type === 'foolish').sort() as [string, HintGossipFoolish][];
      const gossipsItemExact = gossipStones.filter(stone => stone[1].type === 'item-exact').sort() as [string, HintGossipItemExact][];
      const gossipsItemRegion = gossipStones.filter(stone => stone[1].type === 'item-region').sort() as [string, HintGossipItemRegion][];

      if (gossipsPaths.length > 0) {
        const paths = new Set(gossipsPaths.map(x => x[1].path));
        for (const path of paths) {
          const hints = gossipsPaths.filter(x => x[1].path === path);
          const name = this.pathName(path);
          this.writer.indent(`${name}:`);
          const longestRegionNameLength = [...hints].reduce( function (a, b) { return regionName(a[1].location).length > regionName(b[1].location).length ? a : b; } )[1].location.length;
          const longestGossipNameLength = this.getMaxKeyLength(hints);
          for (const [stone, hint] of hints) {
            this.writer.write(`${stone.padEnd(longestGossipNameLength)} ${this.locationName(hint.location).padEnd(longestRegionNameLength)} ${this.itemName(this.logic.items.get(hint.location)!)}`);
          }
          this.writer.unindent('');
        }
      }

      if (gossipsFoolish.length > 0) {
        this.writer.indent('Foolish:');
        const longestGossipNameLength = this.getMaxKeyLength(gossipsFoolish);
        for (const [stone, hint] of gossipsFoolish) {
          this.writer.write(`${stone.padEnd(longestGossipNameLength)} ${this.regionName(hint.region)}`);
        }
        this.writer.unindent('');
      }

      if (gossipsItemExact.length > 0) {
        this.writer.indent('Specific Hints:');
        let longestLocationNameLength = 0;
        for (const [stone, hint] of gossipsItemExact) {
          const world = this.logic.worlds[hint.world];
          const locations = hintLocations(hint.check).filter(x => world.locations.has(x));
          const longestLocationName = Math.max(...locations.map(x => x.length));
          longestLocationNameLength = Math.max(longestLocationNameLength, longestLocationName);
        }
        for (const [stone, hint] of gossipsItemExact) {
          const world = this.logic.worlds[hint.world];
          const longestGossipNameLength = this.getMaxKeyLength(gossipsItemExact);
          const locations = hintLocations(hint.check).filter(x => world.locations.has(x));
          for(let i = 0; i < hint.items.length; i++) {
            this.writer.write(`${(i ? " ": stone).padEnd(longestGossipNameLength)} ${locations[i].padEnd(longestLocationNameLength + 1)} ${this.itemName(hint.items[i])} ${this.getImportanceSuffix(hint.importances[i])}`);
          }
        }
        this.writer.unindent('');
      }

      if (gossipsItemRegion.length > 0) {
        this.writer.indent('Regional Hints:');
        const longestRegionNameLength = this.regionName([...gossipsItemRegion.values()].reduce((a, b) => { return this.regionName(a[1].region).length > this.regionName(b[1].region).length ? a : b; } )[1].region).length;
        const longestGossipNameLength = this.getMaxKeyLength(gossipsItemRegion);
        for (const [stone, hint] of gossipsItemRegion) {
          this.writer.write(`${stone.padEnd(longestGossipNameLength)} ${this.regionName(hint.region).padEnd(longestRegionNameLength + 1)} ${this.itemName(hint.item)} ${this.getImportanceSuffix(hint.importance)}`);
        }
        this.writer.unindent('');
      }

      if(hints.foolish.size > 0) {
        this.writer.indent('Foolish Regions:');
        const foolish = sortBy([...hints.foolish.keys()], x => -hints.foolish.get(x)!);
        const longestRegionName = foolish.reduce( function (a, b) { return regionName(a).length > regionName(b).length ? regionName(a) : regionName(b); } ).length;
        for (const f of foolish) {
          const weight = hints.foolish.get(f);
          this.writer.write(`${regionName(f).padEnd(longestRegionName + 1)}: ${weight}`);
        }
        this.writer.unindent();
      }

      if (this.isMulti) this.writer.unindent('');
    }
    this.writer.unindent('');
  }

  private writePaths() {
    const { paths } = this.logic.analysis;
    if (paths.length === 0) {
      return;
    }
    this.writer.indent('Paths');
    for (const path of paths) {
      this.writer.indent(this.pathName(path));
      const locations = [...path.locations].map(x => `${this.locationName(x)}: ${this.itemName(this.logic.items.get(x)!)}`).sort();
      for (const loc of locations) {
        this.writer.write(loc);
      }
      this.writer.unindent('');
    }
    this.writer.unindent('');
  }

  private decPad(n: number, width: number) {
    const s = n.toString();
    const count = width - s.length;
    return count > 0 ? '0'.repeat(width - s.length) + s : s;
  }

  private strPad(s: string, number: number) {
    return `${s} ${this.decPad(number, this.logic.worlds.length.toString().length)}`;
  }

  private locationName(location: Location, names?: ReadonlyMap<string, string>) {
    const data = locationData(location);
    const name = names?.get(data.id) ?? data.id;
    if (this.isMulti) {
      return `${this.strPad("World", data.world! + 1)} ${name}`;
    } else {
      return name;
    }
  }

  private itemName(item: PlayerItem) {
    if (this.isMulti && item.player !== 'all') {
      return `${this.strPad("Player", item.player + 1)} ${itemName(item.item.id)}`;
    } else {
      return itemName(item.item.id);
    }
  }

  private itemNameAt(loc: Location) {
    const pi = this.logic.items.get(loc)!;
    const cloakItem = this.logic.itemCloaks.get(loc);

    let str = this.itemName(pi);
    if (cloakItem) {
      str += ` (cloaked as ${itemName(cloakItem.id)})`;
    }
    return str;
  }

  private regionName(region: Region) {
    const data = regionData(region);
    if (this.isMulti) {
      return `${this.strPad("World", data.world + 1)} ${regionName(data.id)}`;
    } else {
      return regionName(data.id);
    }
  }

  private eventName(entry: SphereEntryEvent) {
    const event = ANALYSIS_EVENTS.get(entry.event)!;
    if (this.isMulti) {
      return `${this.strPad("World", entry.playerId + 1)} ${event}`;
    } else {
      return event;
    }
  }

  private writeLocations() {
    const { worlds } = this.logic;
    const allLocsCount = worlds.map(x => x.locations.size).reduce((a, b) => a + b, 0);
    this.writer.writeSectionHeader();
    this.writer.indent(`Location List (${allLocsCount})`);
    for (let i = 0; i < worlds.length; ++i) {
      if (this.isMulti) this.writer.indent(`World ${i+1} (${worlds[i].locations.size})`);
      const world = worlds[i];
      const regionNames = new Set(Object.values(world.regions));
      for (const region of regionNames) {
        const regionalLocations = Object.keys(world.regions)
          .filter(location => world.regions[location] === region)
          .map(loc => `${loc}: ${this.itemNameAt(makeLocation(loc, i)!)}`);
        this.writer.indent(`${regionName(region)} (${regionalLocations.length}):`);
        for (const loc of regionalLocations) {
          this.writer.write(loc);
        }
        this.writer.unindent('');
      }
      if (this.isMulti) this.writer.unindent('');
    }
    this.writer.unindent('');
  }

  private writeSpheres() {
    const { spheres } = this.logic.analysis;
    const names = sphereLocationNames();
    this.writer.writeSectionHeader();
    this.writer.indent('Spheres');
    for (const i in spheres) {
      this.writer.indent(`Sphere ${i}`);
      const text: string[] = [];
      const sphere = spheres[i];
      for (const entry of sphere) {
        switch (entry.type) {
          case 'location': text.push(`Location - ${this.locationName(entry.location, names)}: ${this.itemName(this.logic.items.get(entry.location)!)}`); break;
          case 'event': text.push(`Event - ${this.eventName(entry)}`); break;
        }
      }

      for (const t of text.sort()) {
        this.writer.write(t);
      }
      this.writer.unindent('');
    }
    this.writer.unindent();
  }

  run() {
    writeSeedHeader(this.writer, this.opts);
    this.writer.write(`SettingsString: ${exportSettings(this.opts.settings)}`);
    this.writer.write('');
    this.writeSettings();
    this.writeSpecialConds();
    this.writeTricks();
    this.writeGlitches();
    this.writeStartingItems();
    this.writeJunkLocations();
    this.writeWorldFlags();
    this.writePreCompleted();
    this.writeSongEvents();
    this.writeHints();
    this.writePaths();
    this.writePlando();
    if (this.opts.settings.logic !== 'none') {
      this.writeSpheres();
    }
    this.writeLocations();
    return this.writer.emit();
  };
}

export function makeSpoilerLog(result: LogicResult, options: Options): string {
  const spoilerWriter = new SpoilerWriter(result, options);
  return spoilerWriter.run();
}

const entranceAreas = [
  ...DUNGEONS.flatMap(d => [d.name, 'MQ ' + d.name]), ...Object.keys(REGIONS).map(regionName),
  'Stone Tower Temple Inverted', 'Ganon Castle Tower',
  'Beneath The Graveyard', 'Before the Portal to Termina', "Igos du Ikana's Lair",
  "Mayor's Residence", 'Ranch House', "Sakon's Hideout", 'Stock Pot Inn',
  'Moon Trial', 'Graveyard Royal Tomb', 'Treasure Chest Game', 'Hyrule Castle',
  'Lon Lon Ranch', 'Clock Town', 'Market', 'Kakariko', 'Goron City', 'Zora Hall',
  'Lost Woods', 'Hyrule Field', 'Termina Field', 'Great Bay Coast', 'Lake Hylia',
].sort((a, b) => b.length - a.length);

function roomTerms(transitions: Record<string, unknown>) {
  const terms = new Map<string, string>();
  for (const side of Object.keys(transitions)) {
    const match = /^(.+?) \(([^)]+)\)/.exec(side.split(' Door to ')[0]);
    if (!match) continue;
    const area = entranceArea(match[0]);
    if (area) terms.set(match[2], match[0].slice(area.length + 1));
  }
  return terms;
}

function sphereLocationNames() {
  type Room = Record<string, unknown> & { transitions?: Record<string, unknown>; locations?: Record<string, unknown> };
  const names = new Map<string, string>();
  for (const [layout, sets] of Object.entries(WORLD)) {
    const game = layout === 'oot' || layout === 'mq' ? 'OOT ' : 'MM ';
    for (const [set, rooms] of Object.entries(sets)) {
      const dungeon = new Map<string, string>();
      const areas = Object.values<Room>(rooms).map(({ transitions, locations }) => {
        const terms = transitions && Object.keys(transitions).length ? roomTerms(transitions) : undefined;
        if (set !== 'overworld') terms?.forEach((room, term) => dungeon.set(term, room));
        return { terms, locations };
      });
      for (const { terms, locations } of areas) {
        for (const [term, room] of terms ?? dungeon) {
          for (const id of Object.keys(locations ?? {})) {
            const start = (id + ' ').indexOf(' ' + term + ' ');
            if (start < 0) continue;
            const suffix = id.slice(start + 1 + term.length).replace(/^ Room\b/, '');
            names.set(game + id, game + id.slice(0, start + 1) + room + suffix);
          }
        }
      }
    }
  }
  return names;
}

function entranceArea(location: string) {
  const lower = location.toLowerCase();
  return entranceAreas.find(a => lower === a.toLowerCase() || lower.startsWith(a.toLowerCase() + ' '));
}

function areaName(area: string) {
  if (area === 'MM Clock Town From Clock Tower' || area === 'MM Clock Town Near Clock Tower')
    return 'South Clock Town Clock Tower entrance';
  return area.replace(/^(OOT|MM) /, '')
    .replace(/^Clock Town (South|East|West|North)\b/, '$1 Clock Town')
    .replaceAll('_', ' ');
}

function entranceEndpoint(entry: EntranceData, arrival: boolean) {
  const side = arrival ? entry.to : entry.from;
  const other = areaName(arrival ? entry.from : entry.to);
  const label = areaName(side);
  const passage = entry.type === 'door' && label.match(/ (Door|Stairs|Hole|Crawlspace|Passage|Tunnel|Pit [0-9]+) to (.+)$/);
  const roomName = passage ? label.slice(0, passage.index) : label;
  const location = roomName.startsWith('SONG TP ') ? (entry.debug?.[1] as string | undefined) ?? roomName : roomName;
  const area = entranceArea(location) ?? location;
  const room = location.slice(area.length).trim();
  const nearby = other.startsWith(area + ' ') ? other.slice(area.length + 1) : other;
  const via = passage
    ? passage[2] + ' ' + passage[1].toLowerCase()
    : arrival ? 'from ' + other : 'Exit toward ' + nearby;
  return { game: entry.game === 'oot' ? 'OoT' : 'MM', area, room, via };
}

function openingItems(source: EntranceData, rustyKey: string | undefined, settings: Settings, locks: LogicResultWorld['doorLocks']) {
  const items: string[] = [];
  const oot = source.game === 'oot';
  const shuffle = oot ? settings.smallKeyShuffleOot : settings.smallKeyShuffleMm;
  const locked = source.locked === 'always' || (source.locked === 'anywhere' && shuffle === 'anywhere') ||
    (source.locked === true && shuffle !== 'removed');
  if (source.type === 'door') {
    const lock = locks?.get(source.from);
    if (lock)
      items.push(itemName(lock.key));
    else if (!locks && locked)
      items.push('Small Key');
  }
  if (rustyKey && (oot ? settings.rustyKeysOot : settings.rustyKeysMm))
    items.push(itemName(rustyKey));
  if (source.type === 'grotto' && (oot ? settings.shovelOot : settings.shovelMm))
    items.push(settings.sharedShovel ? 'Shared Shovel' : itemName(oot ? 'OOT_SHOVEL' : 'MM_SHOVEL'));
  return items;
}

const entries: Readonly<Record<string, EntranceData>> = ENTRANCES;

function returnExit(src: string, dst: string, overrides: ReadonlyMap<string, string>) {
  const origin = entries[src], destination = entries[dst];
  const back = destination.reverse, landing = origin.reverse;
  if (!back || !landing || back === src || overrides.get(back) !== landing) return;
  if (areaName(entries[back].from) === areaName(destination.to) && areaName(entries[back].to) === areaName(destination.from) &&
      areaName(entries[landing].to) === areaName(origin.from) && areaName(entries[landing].from) === areaName(origin.to))
    return back;
}

function worldListing(world: LogicResultWorld, settings: Settings, keys: ReadonlyMap<string, string>, debug: string[]) {
  const overrides = world.entranceOverrides;
  const departures = sortBy(Array.from(overrides, ([src, dst]) => ({
    src, dst, from: entranceEndpoint(entries[src], false), to: entranceEndpoint(entries[dst], true),
    items: openingItems(entries[src], keys.get(src), settings, world.doorLocks),
  })), r => r.from.game === 'OoT' ? 0 : 1, r => r.from.area, r => r.from.room, r => r.from.via, r => r.src);

  const references = new Map<string, { ref: string; arrow: string }>();
  let crossGame = 0;
  const previousCount = debug.length;
  for (const { src, dst, from, to } of departures) {
    if (references.has(src)) continue;
    const ref = '#' + String(debug.length + 1).padStart(3, '0');
    const back = settings.erDecoupled ? undefined : returnExit(src, dst, overrides);
    const reference = { ref, arrow: back ? '↔' : '→' };
    references.set(src, reference);
    let ids = `${ref}  ${src} -> ${dst}`;
    if (back) {
      references.set(back, reference);
      ids += `\n      ${back} -> ${overrides.get(back)}`;
    }
    debug.push(ids);
    if (from.game !== to.game) crossGame++;
  }
  const rows = departures.map(row => ({ ...row, ...references.get(row.src)! }));
  return { rows, connections: debug.length - previousCount, crossGame };
}

type Row = ReturnType<typeof worldListing>['rows'][number];

function winPath(result: LogicResult, world: number, names: ReadonlyMap<string, string>,
  roomId: (area: string) => number | undefined, edges: ReadonlyMap<string, number>): GuideStep[] {
  const trace = result.analysis.trace?.[world];
  if (!trace) return [];
  const locations = new Map<Location, number>();
  const events = new Map<string, number>();
  result.analysis.spheres.forEach((sphere, i) => {
    for (const entry of sphere) {
      if (entry.type === 'location') locations.set(entry.location, i);
      else if (entry.playerId === world) events.set(entry.event, i);
    }
  });
  const sphere = (s: typeof trace[number]) => s.location ? locations.get(makeLocation(s.location, world))
    : s.event ? events.get(s.event) : undefined;
  const keep = new Set<number>();
  for (let i = trace.length - 1; i >= 0; --i) {
    if (!keep.has(i) && sphere(trace[i]) === undefined) continue;
    keep.add(i);
    for (const parent of trace[i].parents) keep.add(parent);
  }
  const indices = new Map<number, number>();
  const source = (loc: Location) => {
    const { id, world: player } = locationData(loc);
    const label = names.get(id) ?? id;
    return (result.worlds.length > 1 ? 'World ' + (player! + 1) + ' · ' : '') + label +
      (locations.has(loc) ? ' (S' + locations.get(loc) + ')' : '');
  };
  const starting = new Set<string>([...result.startingItems.keys()].filter(pi => pi.player === world).map(pi => pi.item.id));
  const steps: GuideStep[] = [];
  trace.forEach((s, i) => {
    if (!keep.has(i)) return;
    indices.set(i, steps.length);
    const loc = s.location ? makeLocation(s.location, world) : undefined;
    const placement = loc && result.items.get(loc);
    const reward = placement && (result.worlds.length > 1 && placement.player !== 'all' ? 'Player ' + (placement.player + 1) + ' · ' : '') + itemName(placement.item.id);
    const check = s.location ? names.get(s.location) ?? s.location : s.event && (ANALYSIS_EVENTS.get(s.event) ?? s.event);
    const items = s.items.map(item => {
      const origins = item.sources?.map(source) ?? [];
      if (item.kind !== 'renewable' && starting.has(item.id)) origins.unshift('Starting inventory');
      return itemName(item.id) + (item.count > 1 ? ' ×' + item.count : '') + (item.kind === 'item' ? '' : ' · ' + item.kind)
        + (origins.length ? ' — ' + origins.join(', ') : '');
    });
    const macros: string[] = [];
    for (const note of s.macros) {
      if (note.startsWith('Starting item · ')) items.push(itemName(note.slice('Starting item · '.length)) + ' — Starting inventory');
      else macros.push(note);
    }
    steps.push({
      room: roomId(s.area), from: s.from ? roomId(s.from) : undefined,
      link: s.from ? edges.get(s.from + '\n' + s.area) : undefined,
      area: s.area, age: s.age, check, reward, sphere: sphere(s), location: loc,
      sources: [...new Set(s.items.flatMap(item => item.sources ?? []).filter(loc => locations.has(loc)))],
      required: loc && result.analysis.required.has(loc),
      parents: [...new Set(s.parents.map(p => indices.get(p)!))],
      items: [...new Set(items)], macros: [...new Set(macros)], conditions: [...new Set(s.conditions)],
    });
  });
  return steps;
}

function roomGuide(result: LogicResult, index: number, enemies: GuideEnemy[], rows: Row[], settings: Settings, keys: ReadonlyMap<string, string>, names: ReadonlyMap<string, string>): EntranceGuide {
  const world = result.worlds[index];
  const graph = world.entranceGraph ?? {};
  const mixed = settings.erDoors === 'mixedDungeons';
  const rooms: GuideRoom[] = [];
  const links: GuideLink[] = [];
  const ids = new Map<string, number>();
  const parent = (side: string) => graph[side]?.parent ?? side;

  function room(side: string, label?: Row['from']) {
    const raw = parent(side);
    const known = ids.get(raw);
    if (known !== undefined) return known;
    const name = raw === 'MM Clock Town From Clock Tower' || raw === 'MM Clock Town Near Clock Tower'
      ? raw.slice('MM '.length) : areaName(raw);
    const area = label?.area ?? entranceArea(name) ?? name;
    const title = label?.room ?? name.slice(area.length).trim();
    const checks: GuideRoom['checks'] = [];
    for (const id of graph[raw]?.locations ?? []) {
      const placement = result.items.get(makeLocation(id, index));
      if (!placement) continue;
      const player = result.worlds.length > 1 && placement.player !== 'all' ? `Player ${placement.player + 1} · ` : '';
      const check = (names.get(id) ?? id).replace(/^(OOT|MM) /, '');
      checks.push({ name: check.startsWith(area + ' ') ? check.slice(area.length + 1) : check,
        item: player + itemName(placement.item.id), id });
    }
    const id = rooms.length;
    ids.set(raw, id);
    const home = graph[raw]?.dungeon;
    const dungeon = home === 'TCG' ? 'Treasure Chest Game' : home === 'GF' ? 'Thieves Hideout' :
      home && DUNGEONS_BY_KEY.get(home)?.name;
    const region = graph[raw]?.region;
    const mapRegion = !home && region && region in REGIONS && region !== 'NONE' && region !== 'NAMELESS'
      ? regionName(region) : undefined;
    rooms.push({ game: raw.startsWith('MM ') ? 'MM' : 'OoT', area, title, name, checks,
      dungeon: mixed ? dungeon : undefined, mapDungeon: mixed ? undefined : dungeon, mapRegion });
    return id;
  }

  for (const r of rows) {
    for (const [e, arrival] of [[entries[r.src], false], [entries[r.dst], true]] as const) {
      if (e.type === 'door' && !e.passage) room(arrival ? e.to : e.from, arrival ? r.to : r.from);
    }
  }
  function direction(id: number, side: Row['from']) {
    const room = rooms[id];
    if (!side.room || side.room === room.title) return side.via;
    const detail = room.title && side.room.startsWith(room.title + ' ')
      ? side.room.slice(room.title.length + 1) : side.room;
    return detail + ' · ' + side.via;
  }
  const edgeIds = new Map<string, number>();
  for (const r of rows) {
    const a = entries[r.src].from, b = entries[r.dst].to;
    edgeIds.set(a + '\n' + b, links.length);
    const from = room(a, r.from), to = room(b, r.to);
    links.push({ from, to, via: direction(from, r.from), arrival: direction(to, r.to),
      ref: r.ref, paired: r.arrow === '↔', items: r.items, src: r.src, dst: r.dst });
  }

  const vanilla = new Map<string, string>();
  for (const [id, e] of Object.entries(entries)) {
    if (!world.entranceOverrides.has(id)) vanilla.set(e.from + '\n' + e.to, id);
  }
  const hub = /^(OOT|MM) (GLOBAL|ACCESS|VOID|WARP_SONGS|SOARING|GENERIC_GROTTO_EVENTS|EGGS|SPAWN.*|SONG_TP_.*)$/;
  for (const [a, node] of Object.entries(graph)) {
    if (hub.test(a)) continue;
    for (const b of node.exits) {
      if (!graph[b] || hub.test(b) || parent(a) === parent(b)) continue;
      const key = a + '\n' + b;
      if (edgeIds.has(key)) continue;
      edgeIds.set(key, links.length);
      const id = vanilla.get(key);
      const e = id ? entries[id] : undefined;
      const label = e ? entranceEndpoint(e, false) : undefined;
      const destination = e ? entranceEndpoint(e, true) : undefined;
      const from = room(a, label), to = room(b, destination);
      links.push({ from, to, via: label ? direction(from, label) : 'Continue',
        items: e && id ? openingItems(e, keys.get(id), settings, world.doorLocks) : [] });
    }
  }
  for (const [id, node] of Object.entries(graph)) {
    if (node.locations.length && !node.parent && !ids.has(id)) room(id);
  }
  const neighbors = rooms.map(() => new Set<string>());
  for (const { from, to } of links) {
    const a = rooms[from].mapRegion, b = rooms[to].mapRegion;
    if (a) neighbors[to].add(a);
    if (b) neighbors[from].add(b);
  }
  rooms.forEach((r, i) => {
    if (!r.dungeon && !r.mapDungeon && !r.mapRegion && neighbors[i].size === 1)
      r.mapRegion = [...neighbors[i]][0];
  });
  const labels = new Map<string, GuideRoom[]>();
  for (const r of rooms) {
    const key = [r.game, r.area, r.title].join('/');
    const group = labels.get(key) ?? [];
    group.push(r);
    labels.set(key, group);
  }
  for (const group of labels.values()) {
    if (group.length < 2) continue;
    for (const r of group) {
      const detail = r.name.startsWith(r.area + ' ') ? r.name.slice(r.area.length + 1) : r.name;
      if (r.title !== detail) r.title = r.title ? r.title + ' — ' + detail : detail;
    }
  }
  const crossings: EntranceGuide['crossings'] = {};
  links.forEach(({ from, to }, index) => {
    const a = rooms[from].dungeon, b = rooms[to].dungeon;
    if (a === b) return;
    if (a) (crossings[a] ??= { entrances: [], exits: [] }).exits.push(index);
    if (b) (crossings[b] ??= { entrances: [], exits: [] }).entrances.push(index);
  });
  const areas = new Map<number, Set<number>>();
  for (const node of Object.values(graph)) {
    if (node.physical === undefined || !node.parent) continue;
    const id = ids.get(node.parent);
    if (id === undefined) continue;
    const group = areas.get(node.physical) ?? new Set<number>();
    group.add(id);
    areas.set(node.physical, group);
  }
  for (const enemy of enemies)
    enemy.rooms = [...new Set(enemy.rooms.flatMap(key => [...(areas.get(key) ?? [])]))];
  const steps = winPath(result, index, names, side => ids.get(parent(side)), edgeIds);
  const goal = { ganon: 'Defeat Ganon', majora: 'Defeat Majora', both: 'Defeat Ganon and Majora',
    any: 'Defeat Ganon or Majora', triforce: 'Collect ' + settings.triforceGoal + ' Triforce pieces',
    triforce3: 'Collect Power, Wisdom and Courage' }[settings.goal];
  return { rooms, links, mixed, crossings, enemies, steps, goal };
}

function place(r: GuideRoom) {
  return `[${r.game}] ${r.area}${r.title ? ' / ' + r.title : ''}`;
}

function writeGuide(writer: LogWriter, { rooms, links, mixed, crossings }: EntranceGuide) {
  const incoming = rooms.map((): GuideLink[] => []);
  const outgoing = rooms.map((): GuideLink[] => []);
  for (const link of links) {
    if (link.ref || rooms[link.to].dungeon) incoming[link.to].push(link);
    if (link.ref || rooms[link.from].dungeon) outgoing[link.from].push(link);
  }
  const ordered = sortBy(rooms.map((_, id) => id), id => rooms[id].dungeon,
    id => rooms[id].game === 'OoT' ? 0 : 1, id => rooms[id].area, id => rooms[id].title);
  const listed = new Set<string>();
  const sections: GuideSection[] = [];
  const included = new Set<number>();
  let section: string | undefined;
  for (const id of ordered) {
    const room = rooms[id];
    if (!incoming[id].length && !outgoing[id].length && !(room.dungeon && room.checks.length)) continue;
    const group = room.dungeon ?? 'Outside dungeons';
    if (mixed && group !== section) {
      section = group;
      writer.write('');
      writer.writeSectionHeader();
      const heading = room.dungeon ? `Dungeon: ${group}` : group;
      sections.push({ heading, ids: [] });
      writer.write(heading);
      writer.writeSectionHeader();
      const boundary = crossings[group];
      if (boundary) {
        for (const [title, indices] of [['ENTRANCES', boundary.entrances], ['EXITS', boundary.exits]] as const) {
          if (!indices.length) continue;
          writer.write(title);
          for (const i of indices) {
            const edge = links[i];
            const lock = edge.items.length ? ' · Requires ' + edge.items.join(' and ') : '';
            writer.write(`  ${place(rooms[edge.from])} — ${edge.via} → ${place(rooms[edge.to])}  ${edge.ref ?? '[unchanged]'}${lock}`);
          }
        }
      }
    }
    writer.write('');
    if (!sections.length) sections.push({ heading: '', ids: [] });
    sections[sections.length - 1].ids.push(id);
    included.add(id);
    writer.write(place(room));
    if (room.checks.length) {
      writer.write('  ITEMS');
      for (const check of room.checks) {
        listed.add(check.id);
        writer.write(`    ${check.name}  →  ${check.item}`);
      }
    }
    for (const arrival of [true, false]) {
      const list = arrival ? incoming[id] : outgoing[id];
      if (!list.length) continue;
      writer.write(arrival ? '  HOW TO ENTER' : '  WHERE THE EXITS LEAD');
      for (const edge of list) {
        const other = rooms[arrival ? edge.from : edge.to];
        const home = other.dungeon && other.dungeon !== room.dungeon ? ` (in ${other.dungeon})` : '';
        const target = place(other) + home;
        const step = arrival ? `From ${target} — ${edge.via}` : `${edge.via} → ${target}`;
        const ref = edge.ref ? edge.ref + (edge.paired ? '' : '  [one-way]') : '[unchanged]';
        writer.write(`    ${step}  ${ref}`);
        if (edge.items.length) writer.write('      Requires ' + edge.items.join(' and '));
      }
    }
  }
  const other: string[] = [];
  const otherRooms: number[] = [];
  for (const id of ordered) {
    const room = rooms[id];
    for (const check of room.checks) {
      if (listed.has(check.id)) continue;
      listed.add(check.id);
      if (!included.has(id)) {
        otherRooms.push(id);
        included.add(id);
      }
      other.push(`  ${place(room)} — ${check.name} → ${check.item}`);
    }
  }
  if (other.length) {
    writer.write('');
    const heading = 'Other checks outside shuffled rooms';
    sections.push({ heading, ids: otherRooms });
    writer.write(heading);
    for (const line of other) writer.write(line);
  }
  const remaining = ordered.filter(id => !included.has(id));
  if (remaining.length) sections.push({ heading: 'Other rooms', ids: remaining });
  return sections;
}

export function makeVisualizerSpoilers(result: LogicResult, options: Options) {
  const { worlds } = result;
  const hasEntrances = worlds.some(world => world.entranceOverrides.size);
  const enemies: GuideEnemy[][] = worlds.map(() => []);
  const enemyText = makeEnemySpoilerLog(result, options, enemies);
  if (!hasEntrances && !enemyText && !result.analysis.trace) return;
  const writer = new LogWriter();
  writeSeedHeader(writer, options);
  const { settings } = options;
  const keys = settings.rustyKeysOot || settings.rustyKeysMm ? entranceRustyKeys() : new Map<string, string>();
  const debug: string[] = [];
  const names = sphereLocationNames();
  writer.write('');
  writer.write('Search for a room or item. Each room lists its checks and shuffled connections.');
  writer.write('Use the HTML explorer for routes through unchanged areas. # numbers match the ID key below.');
  if (settings.erDoors === 'mixedDungeons')
    writer.write('Rooms are grouped by assigned dungeon. Game and area labels show where each room came from.');
  const guides = worlds.map((world, i) => {
    const { rows, connections, crossGame } = worldListing(world, settings, keys, debug);
    const guide = roomGuide(result, i, enemies[i], rows, settings, keys, names);
    writer.write('');
    writer.writeSectionHeader();
    if (worlds.length > 1) writer.write(`World ${i + 1}`);
    writer.write(`${rows.length} exits · ${connections} connections · ${crossGame} cross-game`);
    if (!rows.length) writer.write('No shuffled entrances in this world.');
    return { ...guide, sections: writeGuide(writer, guide) };
  });
  writer.write('');
  writer.writeSectionHeader();
  writer.write('Entrance IDs (debug)');
  for (const line of debug) writer.write(line);
  return { text: hasEntrances ? writer.emit() : undefined, enemyText, html: entranceExplorer(options.seed, result.hash, guides) };
}

function enemyRoomLabel(game: string, scene: number, room: number, setup?: number, slot?: number) {
  const name = enemySceneName(game, scene);
  const id = `0x${scene.toString(16).padStart(2, '0')}`;
  return [name ? `${name} (${id})` : `Scene ${id}`, `room ${room}`,
  setup === undefined ? undefined : `setup ${setup}`,
  slot === undefined ? undefined : `slot ${slot}`].filter(Boolean).join(', ');
}

const ENEMY_SPAWNER_SLOTS = new Map([
  ...OOT_DESERT_LEEVER_SLOTS, ...OOT_FIELD_STALCHILD_SLOTS, ...OOT_FOREST_BOW_SLOTS, ...OOT_BURIAL_ENEMY_SLOTS,
].map(slot => [slot.key, slot]));

function enemySpoilerHex(value: number): string {
  return `0x${(value & 0xffff).toString(16).padStart(4, '0')}`;
}

function enemySpoilerLabel(game: string, actorId: number, params: number | undefined,
  fallback: string, isSource: boolean): string {
  const actor = `${game.toUpperCase()} actor ${enemySpoilerHex(actorId)}`;
  if (params === undefined)
    return `${fallback} [${actor}]`;
  const p = params & 0xffff;
  const lo = p & 0xff, hi = p >>> 8;
  const fields: string[] = [];
  let name: string | undefined;
  const forms = (names: Readonly<Record<number, string>>, value: number, field = 'form') => {
    name = names[value];
    if (name)
      fields.push(`${field}: ${name} (${enemySpoilerHex(value)})`);
  };
  if (game === 'oot' && actorId === 0x69) {
    forms({ 0xff: 'Blue Bubble', 0xfe: 'Red Bubble', 0xfd: 'White Bubble', 0xfc: 'Green Bubble', 0xfb: 'Big Green Bubble' }, lo);
  } else if (game === 'oot' && actorId === 0x13 || game === 'mm' && actorId === 0x0c) {
    forms({ 0: 'Fire Keese', 1: 'Fire Keese', 2: 'Keese', 3: 'Keese', 4: 'Ice Keese' }, lo);
    if (name) {
      if (p & 0x8000)
        name = `Invisible ${name}`;
      fields.push(`invisible: ${p & 0x8000 ? 'yes' : 'no'}`);
    }
  } else if (game === 'oot' && actorId === 0x1b || game === 'mm' && actorId === 0x12) {
    forms(game === 'oot' ? { 0xfffe: 'Blue Tektite', 0xffff: 'Red Tektite', 0: 'Red Tektite' } :
      { 0xfffd: 'Blue Tektite', 0xfffe: 'Blue Tektite', 0xffff: 'Red Tektite', 0: 'Red Tektite' }, p);
  } else if (game === 'oot' && actorId === 0x1af || game === 'mm' && actorId === 0xec) {
    forms({ 0: 'Wolfos', 1: 'White Wolfos' }, lo);
  } else if (game === 'oot' && actorId === 0x113 || game === 'mm' && actorId === 0x84) {
    forms({ 1: 'Silver Iron Knuckle', 2: 'Black Iron Knuckle', 3: 'White Iron Knuckle' }, lo & 0x7f, 'armor');
  } else if (game === 'oot' && actorId === 0x90 || game === 'mm' && actorId === 0x4c) {
    forms({ 0: 'ReDead (mourns when stationary)', 1: 'ReDead', 2: 'ReDead', 3: 'Invisible ReDead',
      4: 'Frozen ReDead', 5: 'Dancing ReDead', 6: 'Dancing ReDead', 7: 'Dancing ReDead' }, lo);
  } else if (game === 'oot' && actorId === 0x8a) {
    forms({ 0: 'Beamos (Large)', 1: 'Beamos (Small)' }, lo, 'size');
  } else if (game === 'oot' && actorId === 0x25) {
    forms({ 0xfffe: 'Dinolfos (OoT)', 0xff80: 'Lizalfos', 0xffff: 'Lizalfos' }, p);
  } else if (game === 'mm' && actorId === 0x19) {
    name = 'Dinolfos (MM)';
  } else if (game === 'mm' && actorId === 0x14a) {
    forms({ 0: 'Blue ChuChu', 1: 'Green ChuChu', 2: 'Yellow ChuChu', 3: 'Red ChuChu' }, lo, 'color');
  } else if (game === 'mm' && actorId === 0x12d) {
    forms({ 0: 'Bio Deku Baba', 1: 'Leafless Bio Deku Baba', 2: 'Bio Deku Baba Lily Pad', 4: 'Walking Bio Deku Baba' }, lo);
  } else if (game === 'mm' && actorId === 0x1e9) {
    forms({ 0: 'Masked Hiploop', 0x0101: 'Hiploop' }, p);
  } else if (game === 'mm' && actorId === 0x1e6) {
    forms({ 0: 'Small Eeno', 1: 'Large Eeno' }, p & 1, 'size');
  } else if (game === 'mm' && actorId === 0x109) {
    forms({ 0: 'Dragonfly', 1: 'Dragonfly (grows when spawned)', 2: 'Woodfall Temple final-room Dragonfly', 3: 'Woodfall Dragonfly', 0xffff: 'Dragonfly (unused normal)' }, p, 'type');
  } else if (game === 'mm' && actorId === 0x15b) {
    const type = p & 0x1f, flags = (p >>> 5) & 7;
    name = flags & 4 ? 'Perching Bad Bat' : type > 1 && type !== 0x1f ? 'Bad Bat swarm' : 'Bad Bat';
    fields.push(`type/count: ${type}`, `switch flag: ${hi}`, `perch: ${flags & 4 ? 'yes' : 'no'}`,
      `check relative height: ${flags & 2 ? 'yes' : 'no'}`);
  } else if (game === 'mm' && actorId === 0x13a) {
    fields.push(`type: ${p >>> 12}`, `revive timer field: ${(p >>> 7) & 0x1f}`, `switch flag: ${p & 0x7f}`);
  }

  if (!name && isSource) {
    const candidates = ENEMIES.filter(e => e.game === game && e.actorId === actorId);
    const exactForms = candidates.filter(e => e.spawnParams === p);
    const exact = [...new Set((exactForms.length ? exactForms : candidates.filter(e => e.params.includes(p))).map(e => e.name))];
    if (exact.length === 1)
      name = exact[0];
  }
  const detail = fields.length ? `, params ${enemySpoilerHex(p)}; ${fields.join('; ')}` : '';
  return `${name ?? fallback} [${actor}${detail}]`;
}

function makeEnemySpoilerLog(result: LogicResult, options: Options, enemies: GuideEnemy[][]): string | undefined {
  if (!result.worlds.some(world => world.enemyPlan.length))
    return;
  const writer = new LogWriter();
  writeSeedHeader(writer, options);
  writer.write('');
  writer.indent('Enemy Replacement Plans');

  result.worlds.forEach((world, index) => {
    writer.indent(`World ${index + 1} (${world.enemyPlan.length} placements)`);
    for (const game of ['oot', 'mm'] as const) {
      const rows = world.enemyPlan.filter(row => enemyDefinition(row.source).game === game);
      if (!rows.length)
        continue;
      writer.indent(game === 'oot' ? 'Ocarina of Time' : 'Majora’s Mask');
      for (const row of rows) {
        const source = enemyDefinition(row.source), target = enemyDefinition(row.target);
        const exact = row.ootr?.location ?? row.placement;
        const spawned = ENEMY_SPAWNER_SLOTS.get(row.source);
        const goldSkulltula = ENEMY_GOLD_SKULLTULA_SOURCES.find(slot => slot.key === row.source);
        const scripted = ENEMY_SCRIPTED_ROOMS.get(row.source);
        const arena = OOT_ENCOUNTER_MEMORY_ROOMS[row.source];
        const rooms = new Set<number>();
        const roomLabel = (scene: number, room: number, setup?: number, slot?: number) => {
          for (const mq of game === 'oot' ? [false, true] : [false]) {
            const key = enemyPhysicalRoom(game, scene, room, mq);
            if (key !== undefined) rooms.add(key);
          }
          return enemyRoomLabel(game, scene, room, setup, slot);
        };
        const location = exact ? roomLabel(exact.scene, exact.room, exact.setup, exact.slot) :
          spawned ? roomLabel(spawned.scene, spawned.room, undefined, spawned.slot) :
            goldSkulltula ? `${goldSkulltula.location} — ${goldSkulltula.slots.map(slot => roomLabel(goldSkulltula.scene, slot.room, slot.setup, slot.slot)).join(' / ')}` :
              scripted ? scripted.map(r => roomLabel(r.scene, r.room, r.setup, r.slots.length === 1 ? r.slots[0] : undefined)).join(' / ') :
                arena ? arena.map(([scene, room]) => roomLabel(scene, room)).join(' / ') :
                  row.source;
        const layout = (row.ootr ?? row.field)?.location.mq ? ' [MQ]' : row.placement?.grotto !== undefined ? ' [' + MM_GENERIC_GROTTOS.find(grotto => grotto.id === row.placement!.grotto)!.name + ' Generic Grotto]' : '';
        const params = row.ootr?.targetParams ?? row.placement?.targetParams ?? row.field?.targetParams ?? target.spawnParams;
        const sourceActorId = row.ootr?.location.actorId ?? row.placement?.sourceActorId ?? source.actorId;
        const sourceParams = row.ootr?.sourceParams ?? row.placement?.sourceParams;
        const sourceLabel = enemySpoilerLabel(game, sourceActorId, sourceParams,
          row.source === 'mm-ikana-throne-scripted' ? 'Igos du Ikana' : source.name, true);
        const targetLabel = row.team ? row.team.name + ' (' + [row.target, ...row.team.members].map(key => {
          const member = enemyDefinition(key);
          return enemySpoilerLabel(member.game, member.actorId, member.spawnParams, member.name, false);
        }).join(', ') + ')' : enemySpoilerLabel(target.game, target.actorId, params, target.name, false);
        writer.write(`${location}${layout}: ${sourceLabel} → ${targetLabel}`);
        const details: string[] = [];
        for (const [scene, room, setup, slot] of row.ootr?.aliases ?? []) {
          details.push(`Also applies to ${roomLabel(scene, room, setup, slot)}`);
        }
        if (row.splitChildren?.length)
          details.push(`Split spawns: ${row.splitChildren.map(key => enemyDefinition(key).name).join(', ')}`);
        const choices = row.chaoticOotChoices?.length ?? row.chaoticMmChoices?.length;
        if (choices)
          details.push(`Runtime alternatives: ${choices}`);
        for (const detail of details) writer.write('  ' + detail);
        enemies[index].push({
          game: game === 'oot' ? 'OoT' : 'MM', location: location + layout,
          source: sourceLabel, target: targetLabel, details, rooms: [...rooms],
        });
      }
      writer.unindent('');
    }
    writer.unindent('');
  });
  writer.unindent('');
  return writer.emit();
}
