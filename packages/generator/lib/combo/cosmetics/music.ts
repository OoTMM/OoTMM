import type { Game } from '@ootmm/data';
import type { Cosmetics } from '@ootmm/core';

import JSZip from 'jszip';
import { Monitor, Random, sample, shuffle } from '@ootmm/core';

import { toU32Buffer } from '../util';
import { RomBuilder } from '../rom-builder';
import { LogWriter } from '../util/log-writer';
import { concatUint8Arrays } from 'uint8array-extras';
import { externalMusicSamples } from './music-samples';
import { bufEqual } from '../util/buffer';
import { NIGHT_SCENES, NightTable, sceneGame, type NightScene } from './night-music';

type MusicType = 'bgm' | 'fanfare';

type MusicEntry = {
  type: MusicType;
  name: string;
  oot?: number[];
  mm?: number[];
  categories: MusicCategory[];
}

enum MusicCategory {
  NONE = 0,
  BGM_TITLE_SCREEN,
  BGM_FILE_SELECT,
  BGM_CALM,
  BGM_FIELD,
  BGM_DUNGEON,
  BGM_DUNGEON_FINAL,
  BGM_TOWN,
  BGM_BATTLE,
  BGM_ACTION,
  BGM_MINIGAME,
  BGM_MINIBOSS,
  BGM_BOSS,
  BGM_BOSS_FINAL,
  BGM_INDOOR,
  BGM_NIGHT,
}

const MUSIC: {[k: string]: MusicEntry} = {
  OOT_FILE_SELECT:                      { type: 'bgm',     name: 'OoT - File Select',                     oot: [0x57], categories: [MusicCategory.BGM_FILE_SELECT, MusicCategory.BGM_CALM] },
  OOT_HYRULE_FIELD:                     { type: 'bgm',     name: 'OoT - Hyrule Field',                    oot: [0x02], categories: [MusicCategory.BGM_FIELD] },
  OOT_DODONGO_CAVERN:                   { type: 'bgm',     name: 'OoT - Dodongo Cavern',                  oot: [0x18], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_KAKARIKO_ADULT:                   { type: 'bgm',     name: 'OoT - Kakariko Adult',                  oot: [0x19], categories: [MusicCategory.BGM_TOWN] },
  OOT_BATTLE:                           { type: 'bgm',     name: 'OoT - Battle',                          oot: [0x1a], categories: [MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_BATTLE_BOSS:                      { type: 'bgm',     name: 'OoT - Boss Battle',                     oot: [0x1b], categories: [MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_DEKU_TREE:                        { type: 'bgm',     name: 'OoT - Deku Tree',                       oot: [0x1c], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_MARKET:                           { type: 'bgm',     name: 'OoT - Market',                          oot: [0x1d], categories: [MusicCategory.BGM_TOWN] },
  OOT_TITLE:                            { type: 'bgm',     name: 'OoT - Title Theme',                     oot: [0x1e], categories: [MusicCategory.BGM_TITLE_SCREEN, MusicCategory.BGM_CALM] },
  OOT_HOUSES:                           { type: 'bgm',     name: 'OoT - Houses',                          oot: [0x1f], categories: [MusicCategory.BGM_INDOOR, MusicCategory.BGM_CALM] },
  OOT_JABU_JABU:                        { type: 'bgm',     name: 'OoT - Jabu Jabu',                       oot: [0x26], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_KAKARIKO_CHILD:                   { type: 'bgm',     name: 'OoT - Kakariko Child',                  oot: [0x27], categories: [MusicCategory.BGM_TOWN] },
  OOT_FAIRY_FOUNTAIN:                   { type: 'bgm',     name: 'OoT - Fairy Fountain',                  oot: [0x28], categories: [MusicCategory.BGM_CALM] },
  OOT_ZELDA_THEME:                      { type: 'bgm',     name: 'OoT - Zelda Theme',                     oot: [0x29], categories: [MusicCategory.BGM_CALM] },
  OOT_TEMPLE_FIRE:                      { type: 'bgm',     name: 'OoT - Fire Temple',                     oot: [0x2a], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_TEMPLE_FOREST:                    { type: 'bgm',     name: 'OoT - Forest Temple',                   oot: [0x2c], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_CASTLE_COURTYARD:                 { type: 'bgm',     name: 'OoT - Castle Courtyard',                oot: [0x2d], categories: [MusicCategory.BGM_CALM] },
  OOT_GANONDORF_THEME:                  { type: 'bgm',     name: 'OoT - Ganondorf Theme',                 oot: [0x2e], categories: [MusicCategory.BGM_ACTION] },
  OOT_LON_LON_RANCH:                    { type: 'bgm',     name: 'OoT - Lon Lon Ranch',                   oot: [0x2f], categories: [MusicCategory.BGM_TOWN] },
  OOT_GORON_CITY:                       { type: 'bgm',     name: 'OoT - Goron City',                      oot: [0x30], categories: [MusicCategory.BGM_TOWN] },
  OOT_BATTLE_MINIBOSS:                  { type: 'bgm',     name: 'OoT - Miniboss Battle',                 oot: [0x38], categories: [MusicCategory.BGM_MINIBOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_TEMPLE_OF_TIME:                   { type: 'bgm',     name: 'OoT - Temple of Time',                  oot: [0x3a], categories: [MusicCategory.BGM_CALM] },
  OOT_KOKIRI_FOREST:                    { type: 'bgm',     name: 'OoT - Kokiri Forest',                   oot: [0x3c], categories: [MusicCategory.BGM_TOWN] },
  OOT_LOST_WOODS:                       { type: 'bgm',     name: 'OoT - Lost Woods',                      oot: [0x3e], categories: [] /* ??? */ },
  OOT_TEMPLE_SPIRIT:                    { type: 'bgm',     name: 'OoT - Spirit Temple',                   oot: [0x3f], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_HORSE_RACE:                       { type: 'bgm',     name: 'OoT - Horse Race',                      oot: [0x40], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  OOT_INGO_THEME:                       { type: 'bgm',     name: 'OoT - Ingo Theme',                      oot: [0x42], categories: [MusicCategory.BGM_CALM] },
  OOT_FAIRY_FLYING:                     { type: 'bgm',     name: 'OoT - Fairy Flying',                    oot: [0x4a], categories: [MusicCategory.BGM_CALM] },
  OOT_THEME_DEKU_TREE:                  { type: 'bgm',     name: 'OoT - Deku Tree Theme',                 oot: [0x4b], categories: [MusicCategory.BGM_CALM] },
  OOT_WINDMILL_HUT:                     { type: 'bgm',     name: 'OoT - Windmill Hut',                    oot: [0x4c], categories: [MusicCategory.BGM_CALM] },
  OOT_SHOOTING_GALLERY:                 { type: 'bgm',     name: 'OoT - Shooting Gallery',                oot: [0x4e], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  OOT_SHEIK_THEME:                      { type: 'bgm',     name: 'OoT - Sheik Theme',                     oot: [0x4f], categories: [MusicCategory.BGM_CALM] },
  OOT_ZORAS_DOMAIN:                     { type: 'bgm',     name: 'OoT - Zoras Domain',                    oot: [0x50], categories: [MusicCategory.BGM_TOWN] },
  OOT_SHOP:                             { type: 'bgm',     name: 'OoT - Shop',                            oot: [0x55], categories: [MusicCategory.BGM_CALM] },
  OOT_SAGES:                            { type: 'bgm',     name: 'OoT - Chamber of the Sages',            oot: [0x56], categories: [MusicCategory.BGM_CALM] },
  OOT_ICE_CAVERN:                       { type: 'bgm',     name: 'OoT - Ice Cavern',                      oot: [0x58], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_KAEPORA_GAEBORA:                  { type: 'bgm',     name: 'OoT - Kaepora Gaebora',                 oot: [0x5a], categories: [MusicCategory.BGM_CALM] },
  OOT_TEMPLE_SHADOW:                    { type: 'bgm',     name: 'OoT - Shadow Temple',                   oot: [0x5b], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_TEMPLE_WATER:                     { type: 'bgm',     name: 'OoT - Water Temple',                    oot: [0x5c], categories: [MusicCategory.BGM_DUNGEON] },
  OOT_GERUDO_VALLEY:                    { type: 'bgm',     name: 'OoT - Gerudo Valley',                   oot: [0x5f], categories: [MusicCategory.BGM_ACTION] },
  OOT_POTION_SHOP:                      { type: 'bgm',     name: 'OoT - Potion Shop (OoT)',               oot: [0x60], categories: [MusicCategory.BGM_CALM] },
  OOT_KOTAKE_KOUME:                     { type: 'bgm',     name: 'OoT - Kotake and Koume',                oot: [0x61], categories: [MusicCategory.BGM_CALM] },
  OOT_ESCAPE_CASTLE:                    { type: 'bgm',     name: 'OoT - Castle Escape',                   oot: [0x62], categories: [MusicCategory.BGM_ACTION] },
  OOT_UNDERGROUND_CASTLE:               { type: 'bgm',     name: 'OoT - Castle Underground',              oot: [0x63], categories: [MusicCategory.BGM_ACTION] },
  OOT_BATTLE_GANONDORF:                 { type: 'bgm',     name: 'OoT - Ganondorf Battle',                oot: [0x64], categories: [MusicCategory.BGM_BOSS_FINAL, MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_BATTLE_GANON:                     { type: 'bgm',     name: 'OoT - Ganon Battle',                    oot: [0x65], categories: [MusicCategory.BGM_BOSS_FINAL, MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_BATTLE_BOSS_FIRE:                 { type: 'bgm',     name: 'OoT - Fire Temple Boss',                oot: [0x6b], categories: [MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  OOT_MINIGAME:                         { type: 'bgm',     name: 'OoT - Minigame',                        oot: [0x6c], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  OOT_GROTTOS:                          { type: 'bgm',     name: 'OoT - Grottos',                         oot: [0x6e], categories: [MusicCategory.BGM_CALM] },
  OOT_GRAVES:                           { type: 'bgm',     name: 'OoT - Graves',                          oot: [0x6f], categories: [MusicCategory.BGM_CALM] },
  OOT_GERUDO_TRAINING_GROUNDS:          { type: 'bgm',     name: 'OoT - Gerudo Training Grounds',         oot: [0x70], categories: [MusicCategory.BGM_DUNGEON] },
  MM_TERMINA_FIELD:                     { type: 'bgm',     name: 'MM - Termina Field',                    mm: [0x02], categories: [MusicCategory.BGM_FIELD] },
  MM_TEMPLE_STONE_TOWER:                { type: 'bgm',     name: 'MM - Stone Tower Temple',               mm: [0x06], categories: [MusicCategory.BGM_DUNGEON] },
  MM_TEMPLE_STONE_TOWER_INVERTED:       { type: 'bgm',     name: 'MM - Stone Tower Temple Inverted',      mm: [0x07], categories: [MusicCategory.BGM_DUNGEON] },
  MM_SOUTHERN_SWAMP:                    { type: 'bgm',     name: 'MM - Southern Swamp',                   mm: [0x0c], categories: [MusicCategory.BGM_FIELD] },
  MM_ALIENS:                            { type: 'bgm',     name: 'MM - Aliens',                           mm: [0x0d], categories: [MusicCategory.BGM_ACTION] },
  MM_MINIGAME:                          { type: 'bgm',     name: 'MM - Minigame',                         mm: [0x0e], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_SHARP_CURSE:                       { type: 'bgm',     name: 'MM - Sharp Curse',                      mm: [0x0f], categories: [MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_GREAT_BAY_COAST:                   { type: 'bgm',     name: 'MM - Great Bay Coast',                  mm: [0x10], categories: [MusicCategory.BGM_FIELD] },
  MM_IKANA_VALLEY:                      { type: 'bgm',     name: 'MM - Ikana Valley',                     mm: [0x11], categories: [MusicCategory.BGM_FIELD] },
  MM_COURT_DEKU_KING:                   { type: 'bgm',     name: 'MM - Court of the Deku King',           mm: [0x12], categories: [MusicCategory.BGM_ACTION] },
  MM_MOUNTAIN_VILLAGE:                  { type: 'bgm',     name: 'MM - Mountain Village',                 mm: [0x13], categories: [MusicCategory.BGM_TOWN] },
  MM_PIRATES_FORTRESS:                  { type: 'bgm',     name: 'MM - Pirates Fortress',                 mm: [0x14], categories: [MusicCategory.BGM_DUNGEON] },
  MM_CLOCK_TOWN_DAY_1:                  { type: 'bgm',     name: 'MM - Clock Town Day 1',                 mm: [0x15, 0x1d], categories: [MusicCategory.BGM_TOWN] },
  MM_CLOCK_TOWN_DAY_2:                  { type: 'bgm',     name: 'MM - Clock Town Day 2',                 mm: [0x16, 0x23], categories: [MusicCategory.BGM_TOWN] },
  MM_CLOCK_TOWN_DAY_3:                  { type: 'bgm',     name: 'MM - Clock Town Day 3',                 mm: [0x17], categories: [MusicCategory.BGM_TOWN] },
  MM_BATTLE_BOSS:                       { type: 'bgm',     name: 'MM - Boss Battle',                      mm: [0x1b], categories: [MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_WOODFALL_TEMPLE:                   { type: 'bgm',     name: 'MM - Woodfall Temple',                  mm: [0x1c], categories: [MusicCategory.BGM_DUNGEON] },
  MM_STOCK_POT_INN:                     { type: 'bgm',     name: 'MM - Stock Pot Inn',                    mm: [0x1f], categories: [MusicCategory.BGM_INDOOR] },
  MM_MINIGAME2:                         { type: 'bgm',     name: 'MM - Minigame 2',                       mm: [0x25], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_GORON_RACE:                        { type: 'bgm',     name: 'MM - Goron Race',                       mm: [0x26], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_MUSIC_BOX_HOUSE:                   { type: 'bgm',     name: 'MM - Music Box House',                  mm: [0x27], categories: [MusicCategory.BGM_CALM] },
  MM_FAIRYS_FOUNTAIN:                   { type: 'bgm',     name: 'MM - Fairy\'s Fountain',                mm: [0x28] /* 0x18 = File Select */, categories: [MusicCategory.BGM_CALM] },
  MM_MARINE_RESEARCH_LABORATORY:        { type: 'bgm',     name: 'MM - Marine Research Laboratory',       mm: [0x2c], categories: [MusicCategory.BGM_INDOOR] },
  MM_ROMANI_RANCH:                      { type: 'bgm',     name: 'MM - Romani Ranch',                     mm: [0x2f], categories: [MusicCategory.BGM_TOWN] },
  MM_GORON_VILLAGE:                     { type: 'bgm',     name: 'MM - Goron Village',                    mm: [0x30], categories: [MusicCategory.BGM_TOWN] },
  MM_MAYOR_DOTOUR:                      { type: 'bgm',     name: 'MM - Mayor Dotour',                     mm: [0x31], categories: [MusicCategory.BGM_CALM] },
  MM_ZORA_HALL:                         { type: 'bgm',     name: 'MM - Zora Hall',                        mm: [0x36], categories: [MusicCategory.BGM_TOWN] },
  MM_MINIBOSS:                          { type: 'bgm',     name: 'MM - Mini Boss',                        mm: [0x38], categories: [MusicCategory.BGM_MINIBOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_ASTRAL_OBSERVATORY:                { type: 'bgm',     name: 'MM - Astral Observatory',               mm: [0x3a], categories: [MusicCategory.BGM_CALM] },
  MM_BOMBERS_HIDEOUT:                   { type: 'bgm',     name: 'MM - Bombers Hideout',                  mm: [0x3b], categories: [MusicCategory.BGM_ACTION] },
  MM_MILK_BAR:                          { type: 'bgm',     name: 'MM - Milk Bar',                         mm: [0x3c, 0x56], categories: [MusicCategory.BGM_INDOOR] },
  MM_WOODS_OF_MYSTERY:                  { type: 'bgm',     name: 'MM - Woods of Mystery',                 mm: [0x3e], categories: [MusicCategory.BGM_FIELD] },
  MM_GORMAN_RACE:                       { type: 'bgm',     name: 'MM - Gorman Race',                      mm: [0x40], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_GORMAN_BROS:                       { type: 'bgm',     name: 'MM - Gorman Bros.',                     mm: [0x42], categories: [MusicCategory.BGM_INDOOR] },
  MM_KOTAKE_POTION_SHOP:                { type: 'bgm',     name: 'MM - Kotake\'s Potion Shop',            mm: [0x43], categories: [MusicCategory.BGM_INDOOR] },
  MM_STORE:                             { type: 'bgm',     name: 'MM - Store',                            mm: [0x44], categories: [MusicCategory.BGM_INDOOR] },
  MM_TARGET_PRACTICE:                   { type: 'bgm',     name: 'MM - Target Practice',                  mm: [0x46], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_SWORD_TRAINING:                    { type: 'bgm',     name: 'MM - Sword Training',                   mm: [0x50], categories: [MusicCategory.BGM_MINIGAME, MusicCategory.BGM_ACTION] },
  MM_FINAL_HOURS:                       { type: 'bgm',     name: 'MM - Final Hours',                      mm: [0x57, 0x60] /* Not clear why there are two versions */, categories: [MusicCategory.BGM_CALM] },
  MM_TEMPLE_SNOWHEAD:                   { type: 'bgm',     name: 'MM - Snowhead Temple',                  mm: [0x65], categories: [MusicCategory.BGM_DUNGEON] },
  MM_TEMPLE_GREAT_BAY:                  { type: 'bgm',     name: 'MM - Great Bay Temple',                 mm: [0x66], categories: [MusicCategory.BGM_DUNGEON] },
  MM_BATTLE_MAJORA3:                    { type: 'bgm',     name: 'MM - Majora\'s Wrath',                  mm: [0x69], categories: [MusicCategory.BGM_BOSS_FINAL, MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_BATTLE_MAJORA2:                    { type: 'bgm',     name: 'MM - Majora\'s Incarnation',            mm: [0x6a], categories: [MusicCategory.BGM_BOSS_FINAL, MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_BATTLE_MAJORA1:                    { type: 'bgm',     name: 'MM - Majora\'s Mask',                   mm: [0x6b], categories: [MusicCategory.BGM_BOSS_FINAL, MusicCategory.BGM_BOSS, MusicCategory.BGM_BATTLE, MusicCategory.BGM_ACTION] },
  MM_IKANA_CASTLE:                      { type: 'bgm',     name: 'MM - Ikana Castle',                     mm: [0x6f], categories: [MusicCategory.BGM_DUNGEON] },
  MM_CLEAR_WOODFALL:                    { type: 'bgm',     name: 'MM - Woodfall Clear',                   mm: [0x78], categories: [MusicCategory.BGM_FIELD] },
  MM_CLEAR_SNOWHEAD:                    { type: 'bgm',     name: 'MM - Snowhead Clear',                   mm: [0x79], categories: [MusicCategory.BGM_FIELD] },
  FANFARE_SHARED_ITEM_MAJOR:            { type: 'fanfare', name: 'Shared - Fanfare Item Major',           oot: [0x22], mm: [0x22], categories: [] },
  FANFARE_SHARED_ITEM_HEART_PIECE:      { type: 'fanfare', name: 'Shared - Fanfare Item Heart Piece',     oot: [0x39], mm: [0x39], categories: [] },
  FANFARE_SHARED_ITEM_HEART_CONTAINER:  { type: 'fanfare', name: 'Shared - Fanfare Item Heart Container', oot: [0x24], mm: [0x24], categories: [] },
  FANFARE_SHARED_ITEM_MASK:             { type: 'fanfare', name: 'Shared - Fanfare Item Mask',            oot: [], mm: [0x37], categories: [] },
  FANFARE_SHARED_ITEM_STONE:            { type: 'fanfare', name: 'Shared - Fanfare Item Stone',           oot: [0x32], mm: [], categories: [] },
  FANFARE_SHARED_ITEM_MEDALLION:        { type: 'fanfare', name: 'Shared - Fanfare Item Medallion',       oot: [0x43], mm: [], categories: [] },
  FANFARE_SHARED_ITEM_OCARINA:          { type: 'fanfare', name: 'Shared - Fanfare Item Ocarina',         oot: [0x3d], mm: [0x52], categories: [] },
  FANFARE_OOT_GAME_OVER:                { type: 'fanfare', name: 'OoT - Fanfare Game Over',               oot: [0x20], categories: [] },
  FANFARE_OOT_BOSS_CLEAR:               { type: 'fanfare', name: 'OoT - Fanfare Boss Clear',              oot: [0x21], categories: [] },
};

const OOTRS_CATEGORIES: {[k: string]: MusicCategory[]} = {
  'Battle': [MusicCategory.BGM_BATTLE],
  'MinibossBattle': [MusicCategory.BGM_MINIBOSS],
  'BossBattle': [MusicCategory.BGM_BOSS],
  'Field': [MusicCategory.BGM_FIELD],
  'Dungeon': [MusicCategory.BGM_DUNGEON],
  'Town': [MusicCategory.BGM_TOWN],
  'Indoor': [MusicCategory.BGM_INDOOR],
  'Minigame': [MusicCategory.BGM_MINIGAME],
  'Calm': [MusicCategory.BGM_CALM],
  'TitleScreen': [MusicCategory.BGM_TITLE_SCREEN],
};

const MMRS_CATEGORIES: {[k: string]: MusicCategory[]} = {
  '0': [MusicCategory.BGM_FIELD],
  '1': [MusicCategory.BGM_TOWN],
  '2': [MusicCategory.BGM_DUNGEON],
  '3': [MusicCategory.BGM_INDOOR],
  '4': [MusicCategory.BGM_MINIGAME],
  '5': [MusicCategory.BGM_ACTION],
  '6': [MusicCategory.BGM_CALM],
  '7': [MusicCategory.BGM_BOSS],
  '16': [MusicCategory.BGM_TITLE_SCREEN, MusicCategory.BGM_CALM],
};

type CustomBank = { meta: Uint8Array; data: Uint8Array; samples?: Map<number, Uint8Array> };
type MusicFile = {
  type: 'bgm' | 'fanfare';
  seq: Uint8Array;
  bankIdOot: number | null;
  bankIdMm: number | null;
  bankCustom: CustomBank | null;
  filename: string;
  path: string;
  name: string;
  games: Game[];
  categories: Set<MusicCategory>;
};

const DIACRITICS_BASES = {
  'á': 'a',
  'à': 'a',
  'â': 'a',
  'ä': 'a',
  'Á': 'A',
  'À': 'A',
  'Â': 'A',
  'Ä': 'A',
  'é': 'e',
  'è': 'e',
  'ê': 'e',
  'ë': 'e',
  'É': 'E',
  'È': 'E',
  'Ê': 'E',
  'Ë': 'E',
  'í': 'i',
  'ì': 'i',
  'î': 'i',
  'ï': 'i',
  'Í': 'I',
  'Ì': 'I',
  'Î': 'I',
  'Ï': 'I',
  'ó': 'o',
  'ò': 'o',
  'ô': 'o',
  'ö': 'o',
  'Ó': 'O',
  'Ò': 'O',
  'Ô': 'O',
  'Ö': 'O',
  'ú': 'u',
  'ù': 'u',
  'û': 'u',
  'ü': 'u',
  'Ú': 'U',
  'Ù': 'U',
  'Û': 'U',
  'Ü': 'U',
  'ý': 'y',
  'ÿ': 'y',
  'Ý': 'Y',
  'Ÿ': 'Y',
  'ç': 'c',
  'Ç': 'C',
  'ñ': 'n',
  'Ñ': 'N',
  'æ': 'ae',
  'Æ': 'AE',
  'œ': 'oe',
  'Œ': 'OE',
};

function saneName(name: string) {
  /* Force NFC */
  name = name.normalize('NFC');

  /* Remove diacritics */
  for (const [base, repl] of Object.entries(DIACRITICS_BASES)) {
    name = name.replaceAll(base, repl);
  }

  /* Remove every other non-ascii */
  name = name.replace(/[^ -~]/g, '');

  return name;
}

function isMusicSuitable(entry: MusicEntry, file: MusicFile) {
  if (entry.type !== file.type) return false;
  if (entry.oot !== undefined && !file.games.includes('oot')) return false;
  if (entry.mm !== undefined && !file.games.includes('mm')) return false;

  return true;
}

function musicPriority(file: MusicFile, categories: MusicCategory[]) {
  let priority = 0;
  for (const c of categories) {
    if (file.categories.has(c)) {
      return priority;
    }
    priority++;
  }

  return priority;
}

function mmrSampleBank(sb: number) {
  if (sb === 0xff) {
    return 0xff;
  }
  return sb + 8;
}

function entries(zip: JSZip, re: RegExp) {
  return zip.file(re).filter(f => !/(^|\/)(__MACOSX\/|\._)/i.test(f.name));
}

function single(zip: JSZip, pattern: RegExp, label: string) {
  const files = entries(zip, pattern);
  if (files.length > 1)
    throw new Error(`Multiple ${label} files`);
  return files[0];
}

function bankNumber(text: string) {
  const id = /^(?:0x)?[a-f\d]+$/i.test(text) ? parseInt(text, 16) : NaN;
  if (!Number.isInteger(id) || id >= 0x30)
    throw new Error(`Invalid instrument set "${text}"`);
  return id;
}

function trackName(input: Cosmetics['music'], fallback: string) {
  const name = typeof input === 'string' ? input :
    typeof File !== 'undefined' && input instanceof File ? input.name : fallback;
  return name.split(/[\\/]/).pop()!;
}

export async function readMusicTrack(zip: JSZip, path: string): Promise<MusicFile> {
  const filename = path.split('/').pop()!;
  const oot = /\.ootrs$/i.test(filename);
  const seqFile = single(zip, /\.(z|a)?seq$/i, 'sequence');
  const bank = single(zip, /\.z?bank$/i, 'bank');
  const bankmeta = single(zip, /\.z?bankmeta$/i, 'bankmeta');
  const sounds = entries(zip, /\.z?sound$/i);
  if (!seqFile)
    throw new Error('Missing sequence');
  if (!!bank !== !!bankmeta)
    throw new Error('A custom instrument set needs both bank and bankmeta files');
  const info = oot ? single(zip, /\.meta$/i, 'metadata') : single(zip, /(^|\/)categories\.txt$/i, 'categories');
  if (!info)
    throw new Error(oot ? 'Missing .meta file' : 'Missing categories.txt');
  const text = (await info.async('text')).replace(/^\uFEFF/, '');
  const lines = text.split(/\r?\n/).map(s => s.trim());
  const name = saneName(oot ? lines[0] : filename.replace(/\.mmrs$/i, ''));
  const groups = (oot ? lines[3] || '' : text).split(/[,\r\n-]/).map(s => s.trim());
  const categoryMap = oot ? OOTRS_CATEGORIES : MMRS_CATEGORIES;
  const categories = new Set(groups.flatMap(g =>
    g.toLowerCase() === 'night' ? [MusicCategory.BGM_NIGHT] : categoryMap[g] ?? []));
  const rawType = oot ? lines[2]?.toLowerCase() :
    groups.some(g => ['8', '9', '10'].includes(g)) ? 'fanfare' : 'bgm';
  const type = rawType === 'f' ? 'fanfare' : rawType;
  if (type !== 'bgm' && type !== 'fanfare')
    throw new Error('Expected bgm or fanfare in the metadata');
  if (type === 'fanfare' && categories.has(MusicCategory.BGM_NIGHT))
    throw new Error('The Night category requires background music');
  const mapped = oot && lines.some(l => /^ZSOUND:/i.test(l));
  if ((sounds.length || mapped) && !bank)
    throw new Error('Custom samples require a soundfont bank');

  const games: Game[] = [oot ? 'oot' : 'mm'];
  let bankCustom: CustomBank | null = null;
  let bankIdOot = null;
  let bankIdMm = null;
  if (bank && bankmeta) {
    const data = await bank.async('uint8array');
    const meta = await bankmeta.async('uint8array');
    if (meta.length !== 8 || data.length < 8)
      throw new Error('Invalid soundfont or bankmeta length');
    meta[1] = type === 'bgm' ? 2 : 1;
    if (!oot) {
      meta[2] = mmrSampleBank(meta[2]);
      meta[3] = mmrSampleBank(meta[3]);
    }
    bankCustom = { data, meta };
    if (sounds.length || mapped)
      bankCustom.samples = await externalMusicSamples(data, meta, sounds, oot ? lines : undefined);
    games.push(oot ? 'mm' : 'oot');
  } else {
    const id = bankNumber(oot ? lines[1] : seqFile.name.split('/').pop()!.split('.')[0]);
    if (id >= 2)
      games.push(oot ? 'mm' : 'oot');
    bankIdOot = oot ? id : id + 0x30;
    bankIdMm = oot ? id + 0x30 : id;
  }

  const bytes = await seqFile.async('uint8array');
  if (!bytes.length)
    throw new Error('Empty sequence');
  const seq = new Uint8Array((bytes.length + 15) & ~15);
  seq.set(bytes);
  return { type, seq, bankIdOot, bankIdMm, bankCustom, path, filename, name, games, categories };
}

function sameBank(a: CustomBank, b: CustomBank) {
  if (!bufEqual(a.meta, b.meta) || !bufEqual(a.data, b.data) || a.samples?.size !== b.samples?.size)
    return false;
  for (const [offset, sample] of a.samples ?? []) {
    const other = b.samples?.get(offset);
    if (!other || !bufEqual(sample, other))
      return false;
  }
  return true;
}

function target(file: MusicFile, names: readonly string[]) {
  const parts = file.path.replace(/\.(ootrs|mmrs)$/i, '').toUpperCase().split('/');
  return names.find(k => parts.includes(k));
}

class MusicInjector {
  private banks: CustomBank[] = [];
  private namesBuffer: Uint8Array;
  private bankId: number;

  constructor(
    private cosmetics: Cosmetics,
    private writer: LogWriter,
    private monitor: Monitor,
    private builder: RomBuilder,
    private random: Random,
  ) {
    this.namesBuffer = new Uint8Array(256 * 2 * 48);
    this.bankId = 0x60;
  }

  private isMaxBank() {
    return this.bankId >= 0xf0;
  }

  private addCustomBank(bank: CustomBank) {
    const existing = this.banks.findIndex(x => sameBank(x, bank));
    if (existing >= 0)
      return 0x60 + existing;
    if (this.isMaxBank())
      throw new Error('The combined music packs need more than 144 custom instrument banks');
    this.banks.push(bank);
    const { meta, data, samples } = bank;
    const bankId = this.bankId++;
    const dataVrom = this.appendAudio(data, `custom/music_bank_${bankId}`, samples);
    const dataSize = data.length;
    const prefix = toU32Buffer([dataVrom, dataSize]);
    const fullmeta = concatUint8Arrays([prefix, meta]);
    const customFile = this.builder.fileByNameRequired('custom/bank_table');
    const offset = (bankId - 0x60) * 0x10;
    customFile.data.set(fullmeta, offset);
    return bankId;
  }

  private registerName(seqId: number, name: string) {
    /* Cut name to 48 characters */
    name = name.slice(0, 48);

    /* Write to buffer */
    const offset = seqId * 48;
    const nameEncoded = new TextEncoder().encode(name);
    this.namesBuffer.set(nameEncoded, offset);
  }

  private async loadMusics(data: Uint8Array) {
    const zip = await JSZip.loadAsync(data);
    const songs = entries(zip, /\.(ootrs|mmrs)$/i);
    if (!songs.length) {
      const oot = entries(zip, /\.meta$/i).length > 0;
      const filename = trackName(this.cosmetics.music, oot ? 'Track.ootrs' : 'Track.mmrs');
      const path = /\.(ootrs|mmrs)$/i.test(filename) ? filename : filename + (oot ? '.ootrs' : '.mmrs');
      return [await readMusicTrack(zip, path)];
    }
    const tracks: MusicFile[] = [];
    for (const f of songs) {
      try {
        const song = await JSZip.loadAsync(await f.async('uint8array'));
        tracks.push(await readMusicTrack(song, f.name));
      } catch (error) {
        this.monitor.warn(`Skipped music file ${f.name}: ${error}`);
      }
    }
    if (!tracks.length)
      throw new Error('No usable music tracks in this collection. Check the track warnings.');
    return tracks;
  }

  private injectNightMusic(tracks: MusicFile[]) {
    const tables = { oot: new NightTable(), mm: new NightTable() };
    const available = new Set(NIGHT_SCENES);
    const pool: MusicFile[] = [];
    const put = (scene: NightScene, music: MusicFile) => {
      const game = sceneGame(scene);
      if (!available.delete(scene))
        throw new Error(`Multiple night songs assigned to ${scene}`);
      if (!music.games.includes(game) || music.type !== 'bgm')
        throw new Error(`${music.filename} is not a compatible BGM for ${scene}`);
      const bank = music.bankCustom ? this.addCustomBank(music.bankCustom) :
        (game === 'oot' ? music.bankIdOot! : music.bankIdMm!);
      const vrom = this.appendAudio(music.seq, `custom/music_night_${scene}`);
      const id = tables[game].add(scene, bank, vrom, music.seq.length);
      this.registerName((game === 'mm' ? 256 : 0) + id, music.name);
      this.writer.write(`${scene}: ${music.name} (${music.filename})`);
    };
    this.writer.indent('Night music');
    for (const track of tracks) {
      const scene = target(track, NIGHT_SCENES) as NightScene | undefined;
      if (scene)
        put(scene, track);
      else if (track.type === 'bgm')
        pool.push(track);
    }
    const songs = shuffle(this.random, pool);
    for (const scene of available) {
      const index = songs.findIndex(song => song.games.includes(sceneGame(scene)) && (!song.bankCustom || !this.isMaxBank()));
      if (index >= 0)
        put(scene, songs.splice(index, 1)[0]);
    }
    this.writer.unindent();
    if (available.size === NIGHT_SCENES.length)
      throw new Error('Night music needs at least one compatible background track');
    return tables;
  }

  private appendAudio(seq: Uint8Array, name: string, externalSamples?: Map<number, Uint8Array>) {
    const vrom = this.builder.addFile({ game: 'custom', type: 'uncompressed', name, data: seq, external: true, externalSamples })!;
    return vrom;
  }

  private async injectMusicMeta(game: Game, slot: number, vrom: number, seqLength: number, bankId: number, name: string) {
    const fileSeqTable = this.builder.fileByNameRequired(`${game}/seq_table`);
    const fileSeqBanks = this.builder.fileByNameRequired(`${game}/seq_banks`);

    /* Patch the bank ID */
    fileSeqBanks.data[slot] = bankId;

    /* Add the pointer */
    const seqTableData = toU32Buffer([vrom, seqLength]);
    fileSeqTable.data.set(seqTableData, slot * 0x10);

    /* Register the name */
    this.registerName(game === 'mm' ? slot + 256 : slot, name);
  }

  private async injectMusic(slot: string, music: MusicFile) {
    const entry = MUSIC[slot];
    const vrom = this.appendAudio(music.seq, `custom/music_seq_${slot}`);
    let customBankId: number | null = null;

    if (music.bankCustom) {
      /* Kaepora Gaebora's theme is one of a few special cases where BGM use the fanfare sequence player */
      if (slot === "OOT_KAEPORA_GAEBORA") {
        music.bankCustom.meta[1] = 0x01
      }
      customBankId = this.addCustomBank(music.bankCustom);
    }

    for (const id of entry.oot || []) {
      await this.injectMusicMeta('oot', id, vrom, music.seq.length, customBankId || music.bankIdOot!, music.name);
    }

    for (const id of entry.mm || []) {
      await this.injectMusicMeta('mm', id, vrom, music.seq.length, customBankId || music.bankIdMm!, music.name);
    }
  }

  private patchOot() {
    /* Disable battle music */
    const filePlayerActor = this.builder.fileByNameRequired('oot/ovl_player_actor');
    filePlayerActor.data[0x1690f] = 0;
  }

  private patchMm() {
    /* Disable battle music */
    const filePlayerActor = this.builder.fileByNameRequired('mm/ovl_player_actor');
    filePlayerActor.data[0x16818] = 0x10;
    filePlayerActor.data[0x16819] = 0x00;
  }

  private async shuffleMusics(tracks: MusicFile[]) {
    const slots = shuffle(this.random, Object.keys(MUSIC));
    const musics = new Set(tracks);
    let musics_name = new Array();

    this.writer.indent('Music');
    for (const track of tracks) {
      if (!/(^|\/)Slots\//i.test(track.path))
        continue;
      const slot = target(track, Object.keys(MUSIC));
      if (!slot || !slots.includes(slot) || !isMusicSuitable(MUSIC[slot], track))
        throw new Error(`Unknown, duplicate or incompatible music slot for ${track.path}`);
      slots.splice(slots.indexOf(slot), 1);
      musics.delete(track);
      await this.injectMusic(slot, track);
      musics_name.push(`${MUSIC[slot].name}: ${track.name} (${track.filename})`);
    }
    for (;;) {
      if (musics.size === 0 || slots.length === 0) {
        break;
      }

      const slot = slots.pop()!;
      let candidates = Array.from(musics).filter(x => isMusicSuitable(MUSIC[slot], x));
      if (this.isMaxBank()) {
        candidates = candidates.filter(x => x.bankCustom === null);
      }

      if (candidates.length === 0) {
        continue;
      }

      if (this.cosmetics.musicCategories) {
        const minPriority = Math.min(...candidates.map(x => musicPriority(x, MUSIC[slot].categories)));
        candidates = candidates.filter(x => musicPriority(x, MUSIC[slot].categories) === minPriority);
      }

      const music = sample(this.random, candidates);
      musics.delete(music);
      await this.injectMusic(slot, music);
      const entry = MUSIC[slot];
      musics_name.push(`${entry.name}: ${music.name} (${music.filename})`);
    }
    for(let entry of musics_name.sort()) {
      this.writer.write(entry);
    }
    this.writer.unindent();
  }

  async run(data: Uint8Array) {
    const tracks = await this.loadMusics(data);
    const day: MusicFile[] = [];
    const night: MusicFile[] = [];
    for (const track of tracks) {
      if (track.categories.has(MusicCategory.BGM_NIGHT))
        night.push(track);
      else
        day.push(track);
    }
    const useNight = this.cosmetics.musicCategories && this.cosmetics.nightBgm;
    if (night.length && !useNight)
      this.monitor.warn('Skipped Night tracks. Enable Music Categories and Nighttime BGM to use them.');
    const tables = useNight && night.length ? this.injectNightMusic(night) : null;
    if (day.length) {
      await this.shuffleMusics(day);
      this.patchOot();
      this.patchMm();
    }
    if (day.length || tables)
      this.builder.addFile({ game: 'custom', type: 'uncompressed', vaddr: 0xf1000000, data: this.namesBuffer, name: 'custom/music_names', external: true });
    return { hasDay: day.length > 0, tables };
  }
}

export async function randomizeMusic(cosmetics: Cosmetics, writer: LogWriter, monitor: Monitor, builder: RomBuilder, random: Random, data: Uint8Array) {
  return new MusicInjector(cosmetics, writer, monitor, builder, random).run(data);
}
