import type { TabViewRoute } from '../nav';

import { useMemo } from 'preact/hooks';
import { LuFlaskConical, LuGlobe, LuLink, LuSettings, LuShuffle, LuStar, LuTag, LuTriangleAlert } from 'react-icons/lu';
import { SETTINGS, SPECIAL_CONDS } from '@ootmm/generator';

import { useStore } from '@/app/store';
import { SeedCounter } from './SeedCounter';
import { TabView } from '../nav';
import { Setting } from '../settings/Setting';
import { SettingsGroup } from '../settings/SettingsGroup';
import { SpecialConds } from '../SpecialConds';

type Definition = (typeof SETTINGS)[number];
type Category = Extract<Definition['category'], 'main' | `main.${string}`>;
type Group<C extends Category> = {
  title: string;
  description?: string;
  wide?: boolean;
  rows: Partial<Record<Extract<Definition, { category: C }>['key'], string>>[];
};

function settingsPage<C extends Category>(categories: C[], groups: Group<C>[]) {
  const assigned = new Set(groups.flatMap(group => group.rows.flatMap(row => Object.keys(row))));
  const remaining = SETTINGS.filter(s => categories.some(category => s.category === category) && !assigned.has(s.key));

  return function SettingsPage() {
    return (
      <main className="mx-auto grid max-w-[90rem] grid-cols-1 gap-5 p-4 xl:grid-cols-2">
        {groups.map(({ title, description, rows, wide }) => (
          <SettingsGroup key={title} title={title} wide={wide}>
            {description && <p className="text-sm text-gray-600 dark:text-gray-300">{description}</p>}
            {rows.map(row => {
              const fields = Object.entries<string | undefined>(row);
              return (
                <div key={fields[0][0]} className="grid auto-cols-fr grid-flow-col items-center gap-4">
                  {fields.map(([key, label]) => <Setting key={key} setting={key} label={label} />)}
                </div>
              );
            })}
          </SettingsGroup>
        ))}
        {remaining.length > 0 && (
          <SettingsGroup title="Other settings">
            {remaining.map(s => <Setting key={s.key} setting={s.key} />)}
          </SettingsGroup>
        )}
      </main>
    );
  };
}

const PageMain = settingsPage(['main'], [
  {
    title: 'Game setup',
    rows: [
      { games: 'Games' },
      { logic: 'Logic', itemPool: 'Item pool' },
      { generateSpoilerLog: 'Generate spoiler log' },
    ],
  },
  {
    title: 'Players & teams',
    rows: [
      { mode: 'Mode' },
      { players: 'Players', teams: 'Teams' },
      { trapsLink: 'Link traps across worlds' },
      { damageLink: 'Damage Link', knockbackLink: 'Knockback Link' },
    ],
  },
  {
    title: 'Victory conditions', wide: true,
    rows: [
      { goal: 'Goal', triforcePieces: 'Total Triforce pieces', triforceGoal: 'Pieces required to win' },
      { triforceSharedMulti: 'Share Triforce pieces across worlds' },
    ],
  },
]);

const PageShuffle = settingsPage(['main.shuffle'], [
  {
    title: 'Dungeon rewards & items',
    rows: [
      { dungeonRewardShuffle: 'Dungeon rewards' },
      { mapCompassShuffle: 'Maps & compasses' },
      { silverRupeeShuffle: 'Silver Rupees', silverRupeePouches: 'Silver Rupee pouches' },
      { ganonBossKey: "Ganon's Boss Key" },
    ],
  },
  {
    title: 'Keys & key rings',
    rows: [
      { smallKeyShuffleOot: 'Small keys (OoT)', smallKeyShuffleMm: 'Small keys (MM)' },
      { smallKeyRingOot: 'Key rings (OoT)', smallKeyRingMm: 'Key rings (MM)' },
      { bossKeyShuffleOot: 'Boss keys (OoT)', bossKeyShuffleMm: 'Boss keys (MM)' },
      { smallKeyShuffleHideout: 'Hideout keys', smallKeyShuffleChestGame: 'Chest Game keys' },
    ],
  },
  {
    title: 'Songs, maps & tokens',
    rows: [
      { songs: 'Songs', tingleShuffle: 'Tingle maps' },
      { goldSkulltulaTokens: 'Gold Skulltula tokens', housesSkulltulaTokens: 'Spider House tokens' },
      { owlShuffle: 'Owl statues' },
    ],
  },
  {
    title: 'Shops & services',
    rows: [
      { shopShuffleOot: 'Shops (OoT)', shopShuffleMm: 'Shops (MM)' },
      { scrubShuffleOot: 'Scrubs (OoT)', scrubShuffleMm: 'Scrubs (MM)' },
      { shuffleMerchantsOot: 'Merchants (OoT)', shuffleMerchantsMm: 'Merchants (MM)' },
      { cowShuffleOot: 'Cows (OoT)', cowShuffleMm: 'Cows (MM)' },
    ],
  },
  {
    title: 'Quest items & trades',
    rows: [
      { shuffleOcarinasOot: 'Ocarinas (OoT)', shuffleMasterSword: 'Master Sword' },
      { shuffleGerudoCard: 'Gerudo Card', shuffleMaskTrades: 'Mask trades' },
      { eggShuffle: 'Weird Egg & Pocket Egg contents' },
    ],
  },
  {
    title: 'Minigames & rewards',
    rows: [
      { pondFishShuffle: 'Fishing Pond fish', divingGameRupeeShuffle: 'Diving Game rupees' },
      { shuffleFrogsRupeesOot: 'Frog rupees', shuffleLotteryMm: 'Lottery' },
      { shuffleSkulltulaFinalReward: 'Final Skulltula reward' },
    ],
  },
  {
    title: 'Stray fairies',
    rows: [
      { townFairyShuffle: 'Clock Town fairy' },
      { strayFairyChestShuffle: 'Dungeon chest fairies' },
      { strayFairyOtherShuffle: 'Freestanding dungeon fairies' },
    ],
  },
  {
    title: 'Fairy sources',
    rows: [
      { shuffleGossipFairiesOot: 'Gossip fairies (OoT)', shuffleGossipFairiesMm: 'Gossip fairies (MM)' },
      { shuffleGossipBigFairiesOot: 'Big Gossip fairies (OoT)', shuffleGossipBigFairiesMm: 'Big Gossip fairies (MM)' },
      { fairyFountainFairyShuffleOot: 'Fairy fountains (OoT)', fairyFountainFairyShuffleMm: 'Fairy fountains (MM)' },
      { fairySpotShuffleOot: 'Fairy spots (OoT)' },
    ],
  },
  {
    title: 'Containers & ice',
    rows: [
      { shufflePotsOot: 'Pots (OoT)', shufflePotsMm: 'Pots (MM)' },
      { shuffleCratesOot: 'Crates (OoT)', shuffleCratesMm: 'Crates (MM)' },
      { shuffleBarrelsMm: 'Barrels (MM)', shuffleSnowballsMm: 'Snowballs (MM)' },
      { shuffleHivesOot: 'Hives (OoT)', shuffleHivesMm: 'Hives (MM)' },
      { shuffleIciclesOot: 'Icicles (OoT)', shuffleIciclesMm: 'Icicles (MM)' },
      { shuffleRedIceOot: 'Red ice (OoT)' },
    ],
  },
  {
    title: 'Plants & soil',
    rows: [
      { shuffleGrassOot: 'Grass (OoT)', shuffleGrassMm: 'Grass (MM)' },
      { shuffleTFGrassMm: 'Termina Field grass (MM)' },
      { shuffleTreesOot: 'Trees (OoT)', shuffleTreesMm: 'Trees (MM)' },
      { shuffleBushOot: 'Bushes (OoT)', shuffleBushMm: 'Bushes (MM)' },
      { shuffleSoilOot: 'Soil (OoT)', shuffleSoilMm: 'Soil (MM)' },
    ],
  },
  {
    title: 'Freestanding items & secrets',
    rows: [
      { shuffleFreeRupeesOot: 'Rupees (OoT)', shuffleFreeRupeesMm: 'Rupees (MM)' },
      { shuffleFreeHeartsOot: 'Hearts (OoT)', shuffleFreeHeartsMm: 'Hearts (MM)' },
      { shuffleWonderItemsOot: 'Wonder items (OoT)', shuffleWonderItemsMm: 'Wonder items (MM)' },
      { shuffleButterfliesOot: 'Butterflies (OoT)', shuffleButterfliesMm: 'Butterflies (MM)' },
    ],
  },
  {
    title: 'Rocks & boulder drops',
    rows: [
      { shuffleRocksOot: 'Rocks (OoT)', shuffleRocksMm: 'Rocks (MM)' },
      { shuffleBouldersOot: 'Boulders (OoT)', shuffleBouldersMm: 'Boulders (MM)' },
      { shuffleRedBouldersOot: 'Red boulders (OoT)', shuffleRedBouldersMm: 'Red boulders (MM)' },
      { shuffleSilverBouldersOot: 'Silver boulders (OoT)' },
    ],
  },
]);

const PagePrices = settingsPage(['main.prices'], [
  {
    title: 'Ocarina of Time',
    rows: [
      { priceOotShops: 'Shop prices' },
      { priceOotScrubs: 'Scrub prices' },
      { priceOotMerchants: 'Merchant prices' },
    ],
  },
  {
    title: "Majora's Mask",
    rows: [
      { priceMmShops: 'Shop prices' },
      { priceMmTingle: 'Tingle map prices' },
    ],
  },
]);

const PageEvents = settingsPage(['main.events'], [
  {
    title: 'Age & time travel',
    rows: [
      { startingAgeOot: 'Starting age (OoT)', startingAgeMm: 'Starting age (MM)' },
      { doorOfTime: 'Door of Time', ageChange: 'Song of Time age change' },
      { timeTravelSword: 'Require the Master Sword for time travel' },
    ],
  },
  {
    title: 'Songs & travel',
    rows: [
      { songEventsShuffleOot: 'OoT song event shuffle', songEventsShuffleMm: 'MM song event shuffle' },
      { freeScarecrowOot: 'Free Scarecrow (OoT)', freeScarecrowMm: 'Free Scarecrow (MM)' },
      { mmPreActivatedOwls: 'Pre-activated owl statues' },
    ],
  },
  {
    title: 'Hyrule access',
    rows: [
      { dekuTree: 'Deku Tree', kakarikoGate: 'Kakariko Gate' },
      { zoraKing: 'King Zora', gerudoFortress: 'Gerudo Fortress' },
      { openZdShortcut: "Open Zora's Domain shortcut" },
      { skipZelda: 'Skip Child Zelda', ootPreplantedBeans: 'Pre-planted beans' },
    ],
  },
  {
    title: 'Dungeons & regions',
    rows: [
      { openDungeonsOot: 'Open dungeons (OoT)', openDungeonsMm: 'Open dungeons (MM)' },
      { clearStateDungeonsMm: 'Clear state (MM)', beneathWell: 'Beneath the Well (MM)' },
      { bossWarpPads: 'Boss warp pads (MM)', regionState: 'Region state' },
    ],
  },
  {
    title: "Ganon's Castle",
    rows: [
      { rainbowBridge: 'Rainbow Bridge' },
      { lacs: 'Light Arrow cutscene' },
      { ganonTrials: "Ganon's trials" },
    ],
  },
  {
    title: 'Termina & the Moon',
    rows: [
      { moonCrash: 'Moon crash', strayFairyRewardCount: 'Fairies per reward' },
      { moon: 'Moon access', majoraChild: 'Majora child requirements' },
      { openMoon: 'Skip Oath to Order' },
    ],
  },
  {
    title: 'Pre-completed dungeons', wide: true,
    rows: [
      { preCompletedDungeons: 'Enable pre-completed dungeons' },
      {
        preCompletedDungeonsMajor: 'Major dungeons',
        preCompletedDungeonsStones: 'Spiritual Stones',
        preCompletedDungeonsMedallions: 'Medallions',
        preCompletedDungeonsRemains: 'Boss Remains',
      },
    ],
  },
]);

const PageCross = settingsPage(['main.cross'], [
  {
    title: 'Age',
    description: "Adult Link stays an adult when entering Termina from Hyrule.",
    rows: [{ crossAge: "Keep Link's age across games" }],
  },
  {
    title: 'Sword jinx',
    description: 'The Blue Bubble curse carries over between games.',
    rows: [{ crossGameSwordJinx: 'Carry sword jinx between games' }],
  },
  {
    title: 'Warp points',
    description: "Return to a warp point in the other game with Farore's Wind.",
    rows: [{ crossGameFw: "Allow cross-game Farore's Wind" }],
  },
]);

const PageWorld = settingsPage(['main.world'], [
  {
    title: 'Ocarina of Time',
    description: 'Choose which dungeons use their Master Quest layouts.',
    rows: [{ mqDungeons: 'Master Quest dungeons' }],
  },
  {
    title: "Majora's Mask",
    description: 'Choose which areas use their Japanese layouts.',
    rows: [{ jpLayouts: 'Japanese layouts' }],
  },
]);

const PageMisc = settingsPage(['main.camc', 'main.qol', 'main.misc', 'main.nologic'], [
  {
    title: 'Container appearance (CAMC)',
    rows: [
      { csmc: 'Match container appearance to contents' },
      { csmcHearts: 'Heart upgrades', csmcMapCompass: 'Maps & compasses' },
      { csmcSkulltula: 'Skulltula tokens', csmcCow: 'Cows' },
    ],
  },
  {
    title: 'Time & cycle resets',
    rows: [
      { autoInvert: 'Auto-invert time (MM)' },
      { mmSongOfDoubleTimeTimeSelector: 'Choose the time with Song of Double Time' },
      { keepItemsReset: 'Keep ammo & rupees', keepBottlesReset: 'Keep bottle contents' },
    ],
  },
  {
    title: 'Quality of life',
    rows: [
      { fastBunnyHood: 'Fast Bunny Hood', fastMasks: 'Fast form transitions' },
      { mmEasierLightblock: 'Easier Sun Blocks', lenientSpikes: 'Lenient Goron spikes' },
      { shadowFastBoat: 'Speed up the Shadow Temple boat' },
      { openMaskShop: 'Open the Mask Shop at night' },
      { bowSlingshotBreakHives: 'Break hives with the Bow or Slingshot' },
      { critWiggleDisable: 'Disable low-health camera movement' },
    ],
  },
  {
    title: 'Movement & interactions',
    rows: [
      { hookshotAnywhereOot: 'Hookshot anywhere (OoT)', hookshotAnywhereMm: 'Hookshot anywhere (MM)' },
      { climbMostSurfacesOot: 'Climb most surfaces (OoT)', blastMaskCooldown: 'Blast Mask cooldown' },
      { alterLostWoodsExits: 'Alter Lost Woods exits', voidWarpMm: 'Void Warp (MM)' },
      { restoreBrokenActors: 'Restore broken actors', mmStyleAirMovementOot: 'MM-style air movement in OoT' },
    ],
  },
  {
    title: 'Damage & enemies',
    description: 'These settings do not affect logic.',
    rows: [
      { damageMultiplierOot: 'Damage multiplier (OoT)', damageMultiplierMm: 'Damage multiplier (MM)' },
      { permadeath: 'Permadeath (erase save on death)', gloomHearts: 'Gloom Hearts' },
      { gloomHeartsOnDeath: 'Gloom Hearts on Death' },
      { ootHyperEnemies: 'Hyper enemies (OoT)', mmHyperEnemies: 'Hyper enemies (MM)' },
    ],
  },
  {
    title: 'Time, forms & movement',
    description: 'These settings do not affect logic.',
    rows: [
      { clockSpeed: 'Clock speed', fierceDeityAnywhere: 'Fierce Deity anywhere' },
      { climbMostSurfacesMm: 'Climb most surfaces (MM)' },
    ],
  },
]);

export function GeneratorSettings() {
  const settings = useStore(state => state.settings);
  const hasAnySpecialConds = useMemo(() => Object.values(SPECIAL_CONDS).some(sc => sc.cond(settings)), [settings]);

  const routes: TabViewRoute[] = [
    { name: 'Main', icon: LuSettings, component: PageMain },
    { name: 'Shuffle', icon: LuShuffle, component: PageShuffle },
    { name: 'Price', icon: LuTag, component: PagePrices },
    { name: 'Events', icon: LuTriangleAlert, component: PageEvents },
    { name: 'Cross-Game', icon: LuLink, component: PageCross, disabled: settings.games !== 'ootmm' },
    { name: 'World', icon: LuGlobe, component: PageWorld },
    { name: 'Special Conditions', icon: LuStar, component: SpecialConds, disabled: !hasAnySpecialConds },
    { name: 'Misc.', icon: LuFlaskConical, component: PageMisc }
  ];

  return <TabView routes={routes} header={<SeedCounter compact />} />;
}
