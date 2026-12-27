import type { Entrance, Game } from '@ootmm/data';
import type { EnemyPlan, Region } from '@ootmm/core';
import type { Item } from '../items';
import type { ResolvedWorldFlags } from './flags';
import type { RoomPreset } from './pre-completed';
import type { Expr, ExprParser } from '../expr';

export type ExprMap = {
  [k: string]: Expr;
}

export type WorldArea = {
  routes?: () => import('./transport').Routes;
  resources?: ExprMap;
  doorParent?: string;
  carrying?: string;
  doorRoom?: number | string;
  doorSection?: number | string;
  doorLock?: { id: number; room: string; key: Item; ring: Item };
  exits: ExprMap;
  events: ExprMap;
  locations: ExprMap;
  gossip: ExprMap;
  stay: Expr[] | null;
  game: Game;
  boss: boolean;
  ageChange: boolean;
  dungeon: string | null;
  time: 'still' | 'day' | 'night' | 'flow';
  region: string;
};

export type WorldGossip = {
  game: Game;
  type: 'gossip' | 'gossip-grotto' | 'gossip-moon';
};

export type ExprParsers = {
  oot: ExprParser;
  mm: ExprParser;
}

type DungeonEntranceReplace = {
  readonly type: 'replace';
  readonly entrance: Entrance;
};

type DungeonEntranceRegion = {
  readonly type: 'region';
  readonly region: Region;
};

export type DungeonEntrance =
  | DungeonEntranceReplace
  | DungeonEntranceRegion
  ;

export type World = {
  areas: { [k: string]: WorldArea };
  dungeons: { [k: string]: Set<string> };
  dungeonsBossAreas: { [k: string]: Set<string> };
  regions: { [k: string]: string };
  gossip: { [k: string]: WorldGossip };
  locations: Set<string>;
  songLocations: Set<string>;
  warpLocations: Set<string>;
  enemyPlan: EnemyPlan;
  prices: number[];
  songEventsOot: number[];
  songEventsMm: number[];
  bossIds: number[];
  roomExchanges?: import('./doors').RoomExchange[];
  entranceOverrides: Map<string, string>;
  entranceOverridesRev: Map<string, readonly string[]>;
  preCompleted: Set<string>;
  roomPresets?: Set<RoomPreset>;
  resolvedFlags: ResolvedWorldFlags;
  exprParsers: ExprParsers;
  dungeonControlRules?: ExprMap;
  dungeonsEntrances: Map<string, DungeonEntrance>;
  checkItems: Map<string, Item>;
};
