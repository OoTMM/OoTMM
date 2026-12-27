import type { Settings } from './settings';
import { Random, randString, randomInt } from './random';
import { makeSettings, validateSettings } from './settings';
import { MM_AGE_REQ_ITEMS, isMmAgeReqItemInPool, randomizeMmAgeRequirements } from './mm-age-requirements';

export const DEFAULT_RANDOM_SETTINGS = {
  mq: false,
  jp: false,
  er: false,
  extraShuffles: false,
};

export type OptionRandomSettings = typeof DEFAULT_RANDOM_SETTINGS;

export function makeRandomSettings(arg: Partial<OptionRandomSettings>): OptionRandomSettings {
  return { ...DEFAULT_RANDOM_SETTINGS, ...arg };
}

function sampleWeighted<T extends string>(rng: Random, args: {[k in T]: number}) {
  /* Computet the sum */
  let sum = 0;
  for (const key in args) {
    sum += args[key];
  }

  /* Pick a random number */
  const n = randomInt(rng, sum);
  let acc = 0;
  for (const key in args) {
    acc += args[key];
    if (n < acc) {
      return key as T;
    }
  }
  throw new Error('Unreachable');
}

function booleanWeighted(rng: Random, chance: number): boolean {
  const mul = 65536;
  return randomInt(rng, mul) < (chance * mul);
}

export async function applyRandomSettings(rnd: OptionRandomSettings, oldSettings: Settings): Promise<Settings> {
  /* Get a new RNG */
  const random = new Random();
  await random.seed(randString());

  /* Get base random settings */
  const base = makeSettings({});
  base.junkLocations = oldSettings.junkLocations;
  base.tricks = oldSettings.tricks;
  base.hints = oldSettings.hints;
  base.games = oldSettings.games;
  base.optimizeCollision = oldSettings.optimizeCollision;
  base.mode = oldSettings.mode;
  base.players = oldSettings.players;
  base.teams = oldSettings.teams;
  base.probabilisticFoolish = oldSettings.probabilisticFoolish;
  base.noPlandoHints = oldSettings.noPlandoHints;
  base.extraHintRegions = oldSettings.extraHintRegions;
  base.hintPathDungeons = oldSettings.hintPathDungeons;
  base.hintPathBoss = oldSettings.hintPathBoss;
  base.hintPathEndBoss = oldSettings.hintPathEndBoss;
  base.hintPathEvents = oldSettings.hintPathEvents;
  base.hintImportance = oldSettings.hintImportance;

  /* Main Settings */
  base.goal = sampleWeighted(random, { both: 10, triforce: 3, triforce3: 3 });
  if (base.goal === 'triforce') {
    base.triforcePieces = randomInt(random, 48) + 2;
    base.triforceGoal = randomInt(random, base.triforcePieces - 1) + 1;
  }
  base.logic = sampleWeighted(random, { allLocations: 10, beatable: 5 });
  base.itemPool = sampleWeighted(random, { normal: 10, plentiful: 2, scarce: 2, minimal: 1 });
  base.shuffleOcarinasOot = booleanWeighted(random, 0.7);
  base.shuffleMasterSword = booleanWeighted(random, 0.4);
  base.shuffleGerudoCard = booleanWeighted(random, 0.5);

  /* Scrub shuffle - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.scrubShuffleOot = false;
    base.scrubShuffleMm = false;
    break;
  case 1:
    base.scrubShuffleOot = true;
    base.scrubShuffleMm = true;
    break;
  default:
    base.scrubShuffleOot = booleanWeighted(random, 0.5);
    base.scrubShuffleMm = booleanWeighted(random, 0.5);
  }

  /* Cow shuffle - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.cowShuffleOot = false;
    base.cowShuffleMm = false;
    break;
  case 1:
    base.cowShuffleOot = true;
    base.cowShuffleMm = true;
    break;
  default:
    base.cowShuffleOot = booleanWeighted(random, 0.5);
    base.cowShuffleMm = booleanWeighted(random, 0.5);
  }

  base.shuffleMerchantsMm = booleanWeighted(random, 0.50);
  base.shuffleMerchantsOot = booleanWeighted(random, 0.50);
  base.shuffleFrogsRupeesOot = booleanWeighted(random, 0.50);
  base.shuffleLotteryMm = booleanWeighted(random, 0.30);
  base.eggShuffle = booleanWeighted(random, 0.50);
  base.songs = sampleWeighted(random, { songLocations: 6, anywhere: 4 });
  base.divingGameRupeeShuffle = booleanWeighted(random, 0.50);
  base.pondFishShuffle = booleanWeighted(random, 0.50);
  base.fairyFountainFairyShuffleOot = booleanWeighted(random, 0.50);
  base.fairyFountainFairyShuffleMm = booleanWeighted(random, 0.50);

  /* Tokens - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.goldSkulltulaTokens = 'none';
    base.housesSkulltulaTokens = 'none';
    break;
  case 1:
    base.goldSkulltulaTokens = 'all';
    base.housesSkulltulaTokens = 'all';
    break;
  default:
    base.goldSkulltulaTokens = sampleWeighted(random, { none: 5, dungeons: 3, overworld: 3, all: 2 });
    base.housesSkulltulaTokens = sampleWeighted(random, { none: 5, all: 3 });
  }

  base.tingleShuffle = sampleWeighted(random, { vanilla: 10, anywhere: 7, starting: 7, removed: 5 });
  base.mapCompassShuffle = sampleWeighted(random, { ownDungeon: 10, anywhere: 7, starting: 7, removed: 5 });

  /* Small key shuffle */
  base.smallKeyShuffleOot = sampleWeighted(random, { ownDungeon: 10, anywhere: 8, removed: 4 });
  if (booleanWeighted(random, 0.5)) {
    base.smallKeyShuffleMm = base.smallKeyShuffleOot;
  } else {
    base.smallKeyShuffleMm = sampleWeighted(random, { ownDungeon: 10, anywhere: 8, removed: 4 });
  }
  if (booleanWeighted(random, 0.5)) {
    base.smallKeyShuffleHideout = base.smallKeyShuffleOot === 'anywhere' ? 'anywhere' : 'ownDungeon';
  } else {
    base.smallKeyShuffleHideout = sampleWeighted(random, { ownDungeon: 10, anywhere: 7 });
  }

  /* Bombchu Bag behavior */
  switch (randomInt(random, 4)) {
  case 0:
    base.bombchuBehaviorOot = 'free';
    break;
  case 1:
    base.bombchuBehaviorOot = 'bombBag';
    break;
  case 2:
    base.bombchuBehaviorOot = 'bagFirst';
    break;
  case 3:
    base.bombchuBehaviorOot = 'bagSeparate';
    break;
  }

  switch (randomInt(random, 4)) {
  case 0:
    base.bombchuBehaviorMm = 'free';
    break;
  case 1:
    base.bombchuBehaviorMm = 'bombBag';
    break;
  case 2:
    base.bombchuBehaviorMm = 'bagFirst';
    break;
  case 3:
    base.bombchuBehaviorMm = 'bagSeparate';
    break;
  }

  if (booleanWeighted(random, 0.5)) {
    base.bombchuBehaviorMm = base.bombchuBehaviorOot;
  }

  /* Skeleton key */
  switch (randomInt(random, 4)) {
  case 0:
    break;
  case 1:
    base.skeletonKeyOot = true;
    base.skeletonKeyMm = true;
    break;
  default:
    base.skeletonKeyOot = booleanWeighted(random, 0.5);
    base.skeletonKeyMm = booleanWeighted(random, 0.5);
    break;
  }

  /* No skeleton key if keysy */
  if (base.smallKeyShuffleOot === 'removed') {
    base.skeletonKeyOot = false;
  }
  if (base.smallKeyShuffleMm === 'removed') {
    base.skeletonKeyMm = false;
  }

  /* Platinum token */
  switch (randomInt(random, 4)) {
  case 0:
    break;
  case 1:
    base.platinumTokenOot = true;
    base.platinumTokenMm = true;
    break;
  default:
    base.platinumTokenOot = booleanWeighted(random, 0.5);
    base.platinumTokenMm = booleanWeighted(random, 0.5);
    break;
  }

  /* Boss key shuffle */
  base.bossKeyShuffleOot = sampleWeighted(random, { ownDungeon: 10, anywhere: 8, removed: 4 });
  if (booleanWeighted(random, 0.5)) {
    base.bossKeyShuffleMm = base.bossKeyShuffleOot;
  } else {
    base.bossKeyShuffleMm = sampleWeighted(random, { ownDungeon: 10, anywhere: 8, removed: 4 });
  }

  /* Ganon BK - 50% chance to follow OoT BK */
  if (base.goal !== 'triforce' && base.goal !== 'triforce3') {
    if (booleanWeighted(random, 0.5)) {
      base.ganonBossKey = base.bossKeyShuffleOot === 'ownDungeon' ? 'ganon' : base.bossKeyShuffleOot;
    } else {
      base.ganonBossKey = sampleWeighted(random, { removed: 10, vanilla: 5, anywhere: 7, ganon: 5 });
    }
  }

  /* Silver rupees */
  base.silverRupeeShuffle = sampleWeighted(random, { ownDungeon: 10, anywhere: 7, vanilla: 3 });

  /* Stray fairies - 50% together, 50% individual */
  if (booleanWeighted(random, 0.5)) {
    base.strayFairyOtherShuffle = sampleWeighted(random, { anywhere: 7, vanilla: 3, ownDungeon: 5, starting: 3, removed: 3 });
    base.strayFairyChestShuffle = base.strayFairyOtherShuffle === 'removed' ? 'starting' : base.strayFairyOtherShuffle;
    base.townFairyShuffle = base.strayFairyChestShuffle === 'anywhere' ? 'anywhere' : 'vanilla';
  } else {
    base.strayFairyChestShuffle = sampleWeighted(random, { anywhere: 7, vanilla: 3, ownDungeon: 5, starting: 6 });
    base.strayFairyOtherShuffle = sampleWeighted(random, { anywhere: 7, vanilla: 3, ownDungeon: 5, starting: 3, removed: 3 });
    base.townFairyShuffle = sampleWeighted(random, { anywhere: 5, vanilla: 5 });
  }

  /* Dungeon reward shuffle */
  base.dungeonRewardShuffle = sampleWeighted(random, { dungeonBlueWarps: 6, dungeons: 2, dungeonsLimited: 3, anywhere: 2 });

  /* Shop shuffle */
  base.shopShuffleOot = sampleWeighted(random, { none: 10, full: 7 });
  if (booleanWeighted(random, 0.5)) {
    base.shopShuffleMm = base.shopShuffleOot;
  } else {
    base.shopShuffleMm = sampleWeighted(random, { none: 10, full: 7 });
  }
  base.owlShuffle = sampleWeighted(random, { none: 10, anywhere: 7 });

  /* Soul shuffle - 25% enabled, 25% disabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    break;
  case 1:
    base.soulsEnemyOot = true;
    base.soulsEnemyMm = true;
    base.soulsBossOot = true;
    base.soulsBossMm = true;
    base.soulsNpcOot = true;
    base.soulsNpcMm = true;
    base.soulsAnimalOot = true;
    base.soulsAnimalMm = true;
    base.soulsMiscOot = true;
    base.soulsMiscMm = true;
    break;
  default:
    base.soulsEnemyOot = booleanWeighted(random, 0.5);
    base.soulsEnemyMm = booleanWeighted(random, 0.5);
    base.soulsBossOot = booleanWeighted(random, 0.5);
    base.soulsBossMm = booleanWeighted(random, 0.5);
    base.soulsNpcOot = booleanWeighted(random, 0.5);
    base.soulsNpcMm = booleanWeighted(random, 0.5);
    base.soulsAnimalOot = booleanWeighted(random, 0.5);
    base.soulsAnimalMm = booleanWeighted(random, 0.5);
    base.soulsMiscOot = booleanWeighted(random, 0.5);
    base.soulsMiscMm = booleanWeighted(random, 0.5);
  }

  /* Events - 25% full open, 25% full closed, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.skipZelda = true;
    base.openMoon = true;
    base.ganonTrials = { type: 'none' };
    base.openDungeonsMm = { type: 'all' };
    base.openDungeonsOot = { type: 'all' };
    base.openMaskShop = true;
    base.clearStateDungeonsMm = { type: 'all' };
    base.doorOfTime = 'open';
    base.dekuTree = 'open';
    base.kakarikoGate = 'open';
    base.zoraKing = 'open';
    base.gerudoFortress = 'open';
    base.beneathWell = 'open';
    base.openZdShortcut = true;
    break;
  case 1:
    base.skipZelda = false;
    base.openMoon = false;
    base.ganonTrials = { type: 'all' };
    base.openDungeonsMm = { type: 'none' };
    base.openDungeonsOot = { type: 'none' };
    base.clearStateDungeonsMm = { type: 'none' };
    base.openMaskShop = false;
    base.doorOfTime = 'closed';
    base.dekuTree = 'closed';
    base.kakarikoGate = 'vanilla';
    base.zoraKing = 'vanilla';
    base.gerudoFortress = 'vanilla';
    base.beneathWell = 'vanilla';
    base.openZdShortcut = false;
    break;
  default:
    base.skipZelda = booleanWeighted(random, 0.3);
    base.openMoon = booleanWeighted(random, 0.3);
    base.ganonTrials = { type: 'random' };
    base.openDungeonsMm = { type: 'random' };
    base.openDungeonsOot = { type: 'random' };
    base.openMaskShop = booleanWeighted(random, 0.3);
    base.clearStateDungeonsMm = { type: 'random' };
    base.doorOfTime = sampleWeighted(random, { closed: 10, open: 7 });
    base.dekuTree = sampleWeighted(random, { open: 10, closed: 7 });
    base.kakarikoGate = sampleWeighted(random, { vanilla: 10, open: 5, closed: 5 });
    base.zoraKing = sampleWeighted(random, { vanilla: 10, open: 5, adult: 5 });
    base.gerudoFortress = sampleWeighted(random, { vanilla: 1, single: 1, open: 1 });
    base.beneathWell = sampleWeighted(random, { vanilla: 1, remorseless: 1, open: 1 });
    base.openZdShortcut = booleanWeighted(random, 0.5);
  }

  base.startingAgeOot = sampleWeighted(random, { child: 10, adult: 10 });
  base.startingAgeMm = sampleWeighted(random, { child: 10, adult: 10 });
  base.timeTravelSword = booleanWeighted(random, 0.5);
  base.ageChange = sampleWeighted(random, { none: 10, always: 5, oot: 5 });
  base.moonCrash = sampleWeighted(random, { cycle: 3, reset: 10 });
  base.bossWarpPads = sampleWeighted(random, { bossBeaten: 10, remains: 4 });
  base.freeScarecrowOot = booleanWeighted(random, 0.5);
  base.freeScarecrowMm = booleanWeighted(random, 0.5);
  base.ootPreplantedBeans = booleanWeighted(random, 0.5);
  base.strayFairyRewardCount = randomInt(random, 16);
  base.crossAge = booleanWeighted(random, 0.5);

  /* Cross FW - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.crossGameFw = false;
    break;
  case 1:
    base.crossGameFw = true;
    break;
  default:
    base.crossGameFw = booleanWeighted(random, 0.5);
  }

  base.songSunMm = booleanWeighted(random, 0.5);
  base.elegyOot = booleanWeighted(random, 0.5);
  base.songHealingOot = booleanWeighted(random, 0.5);
  base.songSoaringOot = booleanWeighted(random, 0.5);
  base.songAwakeningOot = booleanWeighted(random, 0.5);
  base.songGoronOot = booleanWeighted(random, 0.5);
  base.songZoraOot = booleanWeighted(random, 0.5);
  base.songOrderOot = booleanWeighted(random, 0.5);
  base.songMinuetMm = booleanWeighted(random, 0.5);
  base.songBoleroMm = booleanWeighted(random, 0.5);
  base.songSerenadeMm = booleanWeighted(random, 0.5);
  base.songRequiemMm = booleanWeighted(random, 0.5);
  base.songNocturneMm = booleanWeighted(random, 0.5);
  base.songPreludeMm = booleanWeighted(random, 0.5);
  base.csmc = sampleWeighted(random, { always: 18, agony: 1, never: 1 });
  if (base.csmc !== 'never') {
    base.csmcHearts = booleanWeighted(random, 0.75);
  }

  /* Ageless items - 50% disabled, 10% enabled, 40% individual */
  switch (randomInt(random, 10)) {
  case 0:
  case 1:
  case 2:
  case 3:
  case 4:
    break;
  case 5:
    base.agelessBoomerang = true;
    base.agelessSticks = true;
    base.agelessHammer = true;
    base.agelessGFS = true;
    base.agelessHookshot = true;
    base.agelessTunics = true;
    base.agelessSwords = true;
    base.agelessShields = true;
    base.agelessBoots = true;
    base.agelessSoaring = true;
    break;
  default:
    base.agelessBoomerang = booleanWeighted(random, 0.1);
    base.agelessSticks = booleanWeighted(random, 0.1);
    base.agelessHammer = booleanWeighted(random, 0.1);
    base.agelessGFS = booleanWeighted(random, 0.1);
    base.agelessHookshot = booleanWeighted(random, 0.1);
    base.agelessTunics = booleanWeighted(random, 0.1);
    base.agelessSwords = booleanWeighted(random, 0.1);
    base.agelessShields = booleanWeighted(random, 0.1);
    base.agelessBoots = booleanWeighted(random, 0.1);
    base.agelessSoaring = booleanWeighted(random, 0.1);
  }

  base.blastMaskCooldown = sampleWeighted(random, { default: 10, instant: 2, veryshort: 3, short: 3, long: 2, verylong: 2 });

  /* Items */
  base.fillWallets = booleanWeighted(random, 0.5);

  /* Progressive items - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.progressiveShieldsOot = 'separate';
    base.progressiveSwordsOot = 'separate';
    base.progressiveShieldsMm = 'separate';
    base.progressiveGoronLullabyMm = 'single';
    base.progressiveGoronLullabyOot = 'single';
    break;
  case 1:
    base.progressiveShieldsOot = 'progressive';
    base.progressiveSwordsOot = 'progressive';
    base.progressiveShieldsMm = 'progressive';
    base.progressiveGoronLullabyMm = 'progressive';
    base.progressiveGoronLullabyOot = 'progressive';
    break;
  default:
    base.progressiveShieldsOot = sampleWeighted(random, { separate: 10, progressive: 10 });
    base.progressiveSwordsOot = sampleWeighted(random, { separate: 10, progressive: 10, goron: 5 });
    base.progressiveShieldsMm = sampleWeighted(random, { separate: 10, progressive: 10 });
    base.progressiveGoronLullabyMm = sampleWeighted(random, { progressive: 10, single: 10 });
    base.progressiveGoronLullabyOot = sampleWeighted(random, { progressive: 10, single: 10 });
  }

  /* Shared items - 25% disabled, 25% enabled, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    break;
  case 1:
    base.sticksNutsUpgradesMm = true; /* Required for shared nuts & sticks */
    base.sharedNutsSticks = true;
    base.sharedBows = true;
    base.sharedBombBags = true;
    base.sharedBombchu = true;
    base.sharedMagic = true;
    base.sharedMagicArrowFire = true;
    base.sharedMagicArrowIce = true;
    base.sharedMagicArrowLight = true;
    base.sharedSongEpona = true;
    base.sharedSongStorms = true;
    base.sharedSongTime = true;
    base.sharedSongSun = true;
    base.sharedSongElegy = true;
    base.sharedSongHealing = true;
    base.sharedSongSoaring = true;
    base.sharedSongAwakening = true;
    base.sharedSongGoron = true;
    base.sharedSongZora = true;
    base.sharedSongOrder = true;
    base.sharedSongMinuet = true;
    base.sharedSongBolero = true;
    base.sharedSongSerenade = true;
    base.sharedSongRequiem = true;
    base.sharedSongNocturne = true;
    base.sharedSongPrelude = true;
    base.sharedHookshot = true;
    base.sharedLens = true;
    base.sharedOcarina = true;
    base.sharedMaskGoron = true;
    base.sharedMaskZora = true;
    base.sharedMaskBunny = true;
    base.sharedMaskTruth = true;
    base.sharedMaskKeaton = true;
    base.sharedMaskBlast = true;
    base.sharedMaskStone = true;
    base.sharedMaskKamaro = true;
    base.sharedPowderKeg = true;
    base.sharedWallets = true;
    base.sharedHealth = true;
    base.sharedSoulsEnemy = true;
    base.sharedSkeletonKey = true;
    base.sharedPlatinumToken = true;
    base.sharedSpellFire = true;
    base.sharedSpellWind = true;
    base.sharedSpellLove = true;
    base.sharedBootsIron = true;
    base.sharedBootsHover = true;
    base.sharedTunicGoron = true;
    base.sharedTunicZora = true;
    base.sharedHammer = true;
    base.sharedBoomerang = true;
    base.sharedGFS = true;
    base.sharedSlingshot = true;
    base.sharedStoneAgony = true;
    base.sharedSpinUpgrade = true;
    base.sharedMaskGerudo = true;
    base.sharedMaskSkull = true;
    base.sharedMaskSpooky = true;
    break;
  default:
    base.sharedNutsSticks = booleanWeighted(random, 0.5);
    base.sharedBows = booleanWeighted(random, 0.5);
    base.sharedBombBags = booleanWeighted(random, 0.5);
    base.sharedBombchu = booleanWeighted(random, 0.5);
    base.sharedPowderKeg = booleanWeighted(random, 0.5);
    base.sharedMagic = booleanWeighted(random, 0.5);
    base.sharedHookshot = booleanWeighted(random, 0.5);
    base.sharedLens = booleanWeighted(random, 0.5);
    base.sharedOcarina = booleanWeighted(random, 0.5);
    base.sharedWallets = booleanWeighted(random, 0.5);
    base.sharedHealth = booleanWeighted(random, 0.5);
    base.sharedSoulsEnemy = booleanWeighted(random, 0.5);
    base.sharedSkeletonKey = booleanWeighted(random, 0.5);
    base.sharedPlatinumToken = booleanWeighted(random, 0.5);
    base.sharedHammer = booleanWeighted(random, 0.5);
    base.sharedBoomerang = booleanWeighted(random, 0.5);
    base.sharedGFS = booleanWeighted(random, 0.5);
    base.sharedSlingshot = booleanWeighted(random, 0.5);
    base.sharedStoneAgony = booleanWeighted(random, 0.5);
    base.sharedSpinUpgrade = booleanWeighted(random, 0.5);
    base.sharedMaskGerudo = booleanWeighted(random, 0.5);
    base.sharedMaskSkull = booleanWeighted(random, 0.5);
    base.sharedMaskSpooky = booleanWeighted(random, 0.5);

    /* Boots - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedBootsIron = true;
      base.sharedBootsHover = true;
      break;
    default:
      base.sharedBootsIron = booleanWeighted(random, 0.5);
      base.sharedBootsHover = booleanWeighted(random, 0.5);
      break;
    }

    /* Tunics - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedTunicGoron = true;
      base.sharedTunicZora = true;
      break;
    default:
      base.sharedTunicGoron = booleanWeighted(random, 0.5);
      base.sharedTunicZora = booleanWeighted(random, 0.5);
      break;
    }

    /* Spells - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedSpellFire = true;
      base.sharedSpellWind = true;
      base.sharedSpellLove = true;
      break;
    default:
      base.sharedSpellFire = booleanWeighted(random, 0.5);
      base.sharedSpellWind = booleanWeighted(random, 0.5);
      base.sharedSpellLove = booleanWeighted(random, 0.5);
      break;
    }

    /* Masks - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedMaskGoron = true;
      base.sharedMaskZora = true;
      base.sharedMaskBunny = true;
      base.sharedMaskTruth = true;
      base.sharedMaskKeaton = true;
      base.sharedMaskBlast = true;
      base.sharedMaskStone = true;
      base.sharedMaskKamaro = true;
      base.sharedMaskGerudo = true;
      base.sharedMaskSkull = true;
      base.sharedMaskSpooky = true;
      break;
    default:
      base.sharedMaskGoron = booleanWeighted(random, 0.5);
      base.sharedMaskZora = booleanWeighted(random, 0.5);
      base.sharedMaskBunny = booleanWeighted(random, 0.5);
      base.sharedMaskTruth = booleanWeighted(random, 0.5);
      base.sharedMaskKeaton = booleanWeighted(random, 0.5);
      base.sharedMaskBlast = booleanWeighted(random, 0.5);
      base.sharedMaskStone = booleanWeighted(random, 0.5);
      base.sharedMaskKamaro = booleanWeighted(random, 0.5);
      base.sharedMaskGerudo = booleanWeighted(random, 0.5);
      base.sharedMaskSkull = booleanWeighted(random, 0.5);
      base.sharedMaskSpooky = booleanWeighted(random, 0.5);
      break;
    }

    /* Songs - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedSongEpona = true;
      base.sharedSongStorms = true;
      base.sharedSongTime = true;
      base.sharedSongSun = true;
      base.sharedSongElegy = true;
      base.sharedSongHealing = true;
      base.sharedSongSoaring = true;
      base.sharedSongAwakening = true;
      base.sharedSongGoron = true;
      base.sharedSongZora = true;
      base.sharedSongOrder = true;
      base.sharedSongMinuet = true;
      base.sharedSongBolero = true;
      base.sharedSongSerenade = true;
      base.sharedSongRequiem = true;
      base.sharedSongNocturne = true;
      base.sharedSongPrelude = true;
      break;
    default:
      base.sharedSongEpona = booleanWeighted(random, 0.5);
      base.sharedSongStorms = booleanWeighted(random, 0.5);
      base.sharedSongTime = booleanWeighted(random, 0.5);
      base.sharedSongSun = booleanWeighted(random, 0.5);
      base.sharedSongElegy = booleanWeighted(random, 0.5);
      base.sharedSongHealing = booleanWeighted(random, 0.5);
      base.sharedSongSoaring = booleanWeighted(random, 0.5);
      base.sharedSongAwakening = booleanWeighted(random, 0.5);
      base.sharedSongGoron = booleanWeighted(random, 0.5);
      base.sharedSongZora = booleanWeighted(random, 0.5);
      base.sharedSongOrder = booleanWeighted(random, 0.5);
      base.sharedSongMinuet = booleanWeighted(random, 0.5);
      base.sharedSongBolero = booleanWeighted(random, 0.5);
      base.sharedSongSerenade = booleanWeighted(random, 0.5);
      base.sharedSongRequiem = booleanWeighted(random, 0.5);
      base.sharedSongNocturne = booleanWeighted(random, 0.5);
      base.sharedSongPrelude = booleanWeighted(random, 0.5);
      break;
    }

    /* Magical Arrows - grouping */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.sharedMagicArrowFire = true;
      base.sharedMagicArrowIce = true;
      base.sharedMagicArrowLight = true;
      break;
    default:
      base.sharedMagicArrowFire = booleanWeighted(random, 0.5);
      base.sharedMagicArrowIce = booleanWeighted(random, 0.5);
      base.sharedMagicArrowLight = booleanWeighted(random, 0.5);
      break;
    }
  }

  base.fairyOcarinaMm = booleanWeighted(random, 0.5);
  base.shortHookshotMm = booleanWeighted(random, 0.25);
  base.blastMaskOot = booleanWeighted(random, 0.25);
  base.stoneMaskOot = booleanWeighted(random, 0.25);
  base.kamaroMaskOot = booleanWeighted(random, 0.25);
  base.powderKegOot = booleanWeighted(random, 0.25);
  base.gfsOot = booleanWeighted(random, 0.25);
  base.hammerMm = booleanWeighted(random, 0.25);
  base.boomerangMm = booleanWeighted(random, 0.25);
  base.slingshotMm = booleanWeighted(random, 0.25);
  base.gerudoMaskMm = booleanWeighted(random, 0.25);
  base.skullMaskMm = booleanWeighted(random, 0.25);
  base.spookyMaskMm = booleanWeighted(random, 0.25);
  base.adultMaskMm = booleanWeighted(random, 0.25);
  base.sticksNutsUpgradesMm = booleanWeighted(random, 0.5);
  base.stoneAgonyMm = booleanWeighted(random, 0.5);
  base.spinUpgradeOot = booleanWeighted(random, 0.33);

  /* Boots - 50% disabled, 25% enabled, 25% individual */
  switch (randomInt(random, 4)) {
  case 0:
  case 1:
    base.bootsIronMm = false;
    base.bootsHoverMm = false;
    break;
  case 2:
    base.bootsIronMm = true;
    base.bootsHoverMm = true;
    break;
  default:
    base.bootsIronMm = booleanWeighted(random, 0.25);
    base.bootsHoverMm = booleanWeighted(random, 0.25);
  }

  /* Tunics - 50% disabled, 25% enabled, 25% individual */
  switch (randomInt(random, 4)) {
  case 0:
  case 1:
    base.tunicGoronMm = false;
    base.tunicZoraMm = false;
    break;
  case 2:
    base.tunicGoronMm = true;
    base.tunicZoraMm = true;
    break;
  default:
    base.tunicGoronMm = booleanWeighted(random, 0.25);
    base.tunicZoraMm = booleanWeighted(random, 0.25);
  }

  /* Scales - 50% disabled, 25% enabled, 25% individual */
  switch (randomInt(random, 4)) {
  case 0:
  case 1:
    base.scalesMm = false;
    break;
  case 2:
    base.scalesMm = true;
    break;
  default:
    base.scalesMm = booleanWeighted(random, 0.25);
  }

  /* Magic spells - 50% disabled, 25% enabled, 25% individual */
  switch (randomInt(random, 4)) {
  case 0:
  case 1:
    base.spellFireMm = false;
    base.spellWindMm = false;
    base.spellLoveMm = false;
    break;
  case 2:
    base.spellFireMm = true;
    base.spellWindMm = true;
    base.spellLoveMm = true;
    break;
  default:
    base.spellFireMm = booleanWeighted(random, 0.25);
    base.spellWindMm = booleanWeighted(random, 0.25);
    base.spellLoveMm = booleanWeighted(random, 0.25);
  }

  /* MM Age Requirements - 50% none, 50% age-locked */
  if (base.games !== 'oot' && booleanWeighted(random, 0.5)) {
    if (!base.crossAge && !base.adultMaskMm) {
      base.adultMaskMm = true;
    }

    const ageReqItemIds = MM_AGE_REQ_ITEMS
        .filter(item => isMmAgeReqItemInPool(base, item))
        .map(item => item.id);

    randomizeMmAgeRequirements(base, random, ageReqItemIds);
  }

  /* Extra Wallets - 25% none, 25% all, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    base.childWallets = false;
    base.colossalWallets = false;
    break;
  case 1:
    base.childWallets = true;
    base.colossalWallets = true;
    break;
  default:
    base.childWallets = booleanWeighted(random, 0.25);
    base.colossalWallets = booleanWeighted(random, 0.5);
  }

  /* Price rando - 25% none, 25% all, 50% individual */
  switch (randomInt(random, 4)) {
  case 0:
    break;
  case 1:
    const option = sampleWeighted(random, { affordable: 5, weighted: 10 });
    base.priceOotShops = option;
    base.priceMmShops = option;
    base.priceOotScrubs = option;
    base.priceMmTingle = option;
    break;
  default:
    base.priceOotShops = sampleWeighted(random, { vanilla: 10, affordable: 10, weighted: 10 });
    base.priceMmShops = sampleWeighted(random, { vanilla: 10, affordable: 10, weighted: 10 });
    base.priceOotScrubs = sampleWeighted(random, { vanilla: 10, affordable: 10, weighted: 10 });
    base.priceMmTingle = sampleWeighted(random, { vanilla: 10, affordable: 10, weighted: 10 });
    break;
  }

  /* MQ - 25% Disabled, 25% Enabled, 50% Individual */
  if (rnd.mq) {
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.mqDungeons = { type: 'all' };
      break;
    default:
      base.mqDungeons = { type: 'random' };
      break;
    }
  }

  /* JP - 25% Disabled, 25% Enabled, 50% Individual */
  if (rnd.jp) {
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.jpLayouts = { type: 'all' };
      break;
    default:
      base.jpLayouts = { type: 'random' };
      break;
    }
  }

  if (rnd.er) {
    /* ER Types: 25% Disabled, 25% Full, 50% Individual */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.erDungeons = 'full';
      base.erBoss = 'full';
      base.erRegions = 'full';
      base.erIndoors = 'full';
      base.erWarps = 'full';
      base.erOneWays = 'full';
      break;
    default:
      base.erDungeons = sampleWeighted(random, { none: 10, full: 10, ownGame: 10 });
      base.erBoss = sampleWeighted(random, { none: 10, full: 10, ownGame: 10 });
      base.erRegions = sampleWeighted(random, { none: 10, full: 10, ownGame: 10 });
      base.erIndoors = sampleWeighted(random, { none: 10, full: 10, ownGame: 10 });
      base.erWarps = sampleWeighted(random, { none: 10, ootOnly: 10, mmOnly: 10, ownGame: 10, full: 10 });
      base.erOneWays = sampleWeighted(random, { none: 10, full: 10, ownGame: 10 });
    }

    /* ER sub-settings - 25% all on, 25% all off, 50% individual */
    switch (randomInt(random, 4)) {
    case 0:
      break;
    case 1:
      base.erBeneathWell = true;
      base.erGanonCastle = true;
      base.erGanonTower = true;
      base.erMoon = true;
      base.erIkanaCastle = true;
      base.erMajorDungeons = true;
      base.erMinorDungeons = true;
      base.erPirateFortress = true;
      base.erSecretShrine = true;
      base.erSpiderHouses = true;
      base.erRegionsExtra = true;
      base.erRegionsShortcuts = true;
      base.erIndoorsMajor = true;
      base.erIndoorsExtra = true;
      base.erOneWaysMajor = true;
      base.erOneWaysIkana = true;
      base.erOneWaysPirateCurrents = true;
      base.erOneWaysSongs = true;
      base.erOneWaysStatues = true;
      base.erOneWaysOwls = true;
      break;
    default:
      base.erBeneathWell = booleanWeighted(random, 0.5);
      base.erGanonCastle = booleanWeighted(random, 0.5);
      base.erGanonTower = booleanWeighted(random, 0.5);
      base.erMoon = booleanWeighted(random, 0.5);
      base.erIkanaCastle = booleanWeighted(random, 0.5);
      base.erMajorDungeons = booleanWeighted(random, 0.5);
      base.erMinorDungeons = booleanWeighted(random, 0.5);
      base.erPirateFortress = booleanWeighted(random, 0.5);
      base.erSecretShrine = booleanWeighted(random, 0.5);
      base.erSpiderHouses = booleanWeighted(random, 0.5);
      base.erRegionsExtra = booleanWeighted(random, 0.5);
      base.erRegionsShortcuts = booleanWeighted(random, 0.5);
      base.erIndoorsMajor = booleanWeighted(random, 0.5);
      base.erIndoorsExtra = booleanWeighted(random, 0.5);
      base.erOneWaysMajor = booleanWeighted(random, 0.5);
      base.erOneWaysIkana = booleanWeighted(random, 0.5);
      base.erOneWaysPirateCurrents = booleanWeighted(random, 0.5);
      base.erOneWaysSongs = booleanWeighted(random, 0.5);
      base.erOneWaysStatues = booleanWeighted(random, 0.5);
      base.erOneWaysOwls = booleanWeighted(random, 0.5);
    }
  }

  /* Extra shuffles */
  if (rnd.extraShuffles) {
    /* 15% none, 5% all, 5% OW, 5% dungeons, 70% individual */
    switch (randomInt(random, 20)) {
    case 0:
    case 1:
      break;
    case 2:
      base.shufflePotsOot = 'all';
      base.shufflePotsMm = 'all';
      base.shuffleCratesOot = 'all';
      base.shuffleCratesMm = 'all';
      base.shuffleGrassOot = 'all';
      base.shuffleGrassMm = 'all';
      base.shuffleTFGrassMm = true;
      base.shuffleRocksOot = true;
      base.shuffleRocksMm = 'all';
      base.shuffleTreesOot = true;
      base.shuffleTreesMm = 'all';
      base.shuffleBushOot = true;
      base.shuffleBushMm = 'all';
      base.shuffleSoilOot = true;
      base.shuffleSoilMm = 'all';
      base.shuffleFreeHeartsOot = 'all';
      base.shuffleFreeHeartsMm = true;
      base.shuffleFreeRupeesOot = 'all';
      base.shuffleFreeRupeesMm = 'all';
      base.shuffleBarrelsMm = 'all';
      base.shuffleHivesOot = true;
      base.shuffleHivesMm = true;
      base.shuffleSnowballsMm = 'all';
      base.shuffleGossipFairiesOot = 'all';
      base.shuffleGossipBigFairiesOot = 'all';
      base.shuffleGossipFairiesMm = 'all';
      base.shuffleGossipBigFairiesMm = 'all';
      base.shuffleWonderItemsOot = 'all';
      base.shuffleWonderItemsMm = true;
      base.shuffleButterfliesOot = true;
      base.shuffleButterfliesMm = true;
      base.shuffleBouldersOot = 'all';
      base.shuffleBouldersMm = 'all';
      base.shuffleRedBouldersOot = true;
      base.shuffleRedBouldersMm = true;
      base.shuffleSilverBouldersOot = true;
      base.shuffleIciclesOot = true;
      base.shuffleIciclesMm = true;
      break;
    case 3:
      base.shufflePotsOot = 'overworld';
      base.shufflePotsMm = 'overworld';
      base.shuffleCratesOot = 'overworld';
      base.shuffleCratesMm = 'overworld';
      base.shuffleGrassOot = 'overworld';
      base.shuffleGrassMm = 'overworld';
      base.shuffleTFGrassMm = true;
      base.shuffleRocksOot = true;
      base.shuffleRocksMm = 'overworld';
      base.shuffleTreesOot = true;
      base.shuffleTreesMm = 'overworld';
      base.shuffleBushOot = true;
      base.shuffleBushMm = 'overworld';
      base.shuffleSoilOot = true;
      base.shuffleSoilMm = 'overworld';
      base.shuffleFreeHeartsOot = 'overworld';
      base.shuffleFreeRupeesOot = 'overworld';
      base.shuffleFreeRupeesMm = 'overworld';
      base.shuffleBarrelsMm = 'overworld';
      base.shuffleHivesOot = true;
      base.shuffleHivesMm = true;
      base.shuffleSnowballsMm = 'overworld';
      base.shuffleGossipFairiesOot = 'overworld';
      base.shuffleGossipBigFairiesOot = 'overworld';
      base.shuffleGossipFairiesMm = 'overworld';
      base.shuffleGossipBigFairiesMm = 'overworld';
      base.shuffleWonderItemsOot = 'overworld';
      base.shuffleWonderItemsMm = true;
      base.shuffleButterfliesOot = true;
      base.shuffleButterfliesMm = true;
      base.shuffleBouldersOot = 'overworld';
      base.shuffleBouldersMm = 'overworld';
      base.shuffleRedBouldersOot = true;
      base.shuffleRedBouldersMm = true;
      base.shuffleSilverBouldersOot = true;
      base.shuffleIciclesOot = true;
      base.shuffleIciclesMm = true;
      break;
    case 4:
      base.shufflePotsOot = 'dungeons';
      base.shufflePotsMm = 'dungeons';
      base.shuffleCratesOot = 'dungeons';
      base.shuffleCratesMm = 'dungeons';
      base.shuffleGrassOot = 'dungeons';
      base.shuffleGrassMm = 'dungeons';
      base.shuffleRocksMm = 'dungeons';
      base.shuffleTreesMm = 'dungeons';
      base.shuffleBushMm = 'dungeons';
      base.shuffleSoilMm = 'dungeons';
      base.shuffleFreeHeartsOot = 'dungeons';
      base.shuffleFreeHeartsMm = true;
      base.shuffleFreeRupeesOot = 'dungeons';
      base.shuffleFreeRupeesMm = 'dungeons';
      base.shuffleBarrelsMm = 'dungeons';
      base.shuffleSnowballsMm = 'dungeons';
      base.shuffleGossipFairiesOot = 'dungeons';
      base.shuffleGossipBigFairiesOot = 'dungeons';
      base.shuffleGossipFairiesMm = 'dungeons';
      base.shuffleGossipBigFairiesMm = 'dungeons';
      base.shuffleWonderItemsOot = 'dungeons';
      base.shuffleBouldersOot = 'dungeons';
      base.shuffleBouldersMm = 'dungeons';
      break;
    default:
      base.shufflePotsOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shufflePotsMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleCratesOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleCratesMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGrassOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGrassMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleTFGrassMm = booleanWeighted(random, 0.5);
      base.shuffleRocksOot = booleanWeighted(random, 0.5);
      base.shuffleRocksMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleTreesOot = booleanWeighted(random, 0.5);
      base.shuffleTreesMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleBushOot = booleanWeighted(random, 0.5);
      base.shuffleBushMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleSoilOot = booleanWeighted(random, 0.5);
      base.shuffleSoilMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleFreeHeartsOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleFreeHeartsMm = booleanWeighted(random, 0.5);
      base.shuffleFreeRupeesOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleFreeRupeesMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleBarrelsMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleHivesOot = booleanWeighted(random, 0.5);
      base.shuffleHivesMm = booleanWeighted(random, 0.5);
      base.shuffleSnowballsMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGossipFairiesOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGossipBigFairiesOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGossipFairiesMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleGossipBigFairiesMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleWonderItemsOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleWonderItemsMm = booleanWeighted(random, 0.5);
      base.shuffleButterfliesOot = booleanWeighted(random, 0.5);
      base.shuffleButterfliesMm = booleanWeighted(random, 0.5);
      base.shuffleBouldersOot = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleBouldersMm = sampleWeighted(random, { none: 10, overworld: 10, dungeons: 10, all: 10 });
      base.shuffleRedBouldersOot = booleanWeighted(random, 0.5);
      base.shuffleRedBouldersMm = booleanWeighted(random, 0.5);
      base.shuffleSilverBouldersOot = booleanWeighted(random, 0.5);
      base.shuffleIciclesOot = booleanWeighted(random, 0.5);
      base.shuffleIciclesMm = booleanWeighted(random, 0.5);
      break;
    }
  }

  return validateSettings(base);
}
