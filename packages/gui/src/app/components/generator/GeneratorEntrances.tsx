import { Setting } from '../settings/Setting';
import { SettingsGroup, SettingsSubgroup } from '../settings/SettingsGroup';

export function GeneratorEntrances() {
  return (
    <main className="mx-auto flex max-w-[90rem] flex-col gap-5 p-8">
      <header className="flex flex-wrap items-center justify-between gap-x-6 gap-y-4">
        <h1 className="text-xl font-bold">Entrance rules</h1>
        <div className="flex flex-wrap gap-x-8 gap-y-3">
          <Setting setting="erDecoupled" label="Decoupled entrances" />
          <Setting setting="erSelfLoops" label="Allow self-loops" />
          <Setting setting="erNoPolarity" label="Ignore entrance polarity" />
        </div>
      </header>

      <div className="grid grid-cols-1 gap-5 xl:grid-cols-2">
        <SettingsGroup title="Dungeons & bosses">
          <div className="grid grid-cols-2 gap-4">
            <Setting setting="erDungeons" label="Dungeon entrances" />
            <Setting setting="erBoss" label="Boss entrances" />
          </div>
          <SettingsSubgroup name="Include in the dungeon shuffle">
            <Setting setting="erMajorDungeons" label="Major dungeons" />
            <Setting setting="erMinorDungeons" label="OoT minor dungeons" />
            <Setting setting="erGanonCastle" label="Ganon's Castle" />
            <Setting setting="erGanonTower" label="Ganon's Tower" />
            <Setting setting="erMoon" label="Clock Tower roof" />
            <Setting setting="erSpiderHouses" label="Spider Houses" />
            <Setting setting="erPirateFortress" label="Pirates' Fortress" />
            <Setting setting="erBeneathWell" label="Beneath the Well" />
            <Setting setting="erIkanaCastle" label="Ikana Castle interior" />
            <Setting setting="erSecretShrine" label="Secret Shrine" />
          </SettingsSubgroup>
        </SettingsGroup>

        <SettingsGroup title="Interiors, doors & grottos">
          <Setting setting="erIndoors" label="Interior entrances" />
          <SettingsSubgroup name="Include in the interior shuffle">
            <Setting setting="erIndoorsMajor" label="Standard interiors" />
            <Setting setting="erIndoorsExtra" label="Extra interiors" />
            <Setting setting="erIndoorsTelescopes" label="Telescopes" />
            <Setting setting="erIndoorsGameLinks" label="Mask Shop & Clock Tower" />
          </SettingsSubgroup>
          <div className="mt-auto grid grid-cols-2 items-end gap-4 border-t border-gray-400 pt-4 dark:border-slate-700">
            <Setting setting="erDoors" label="Room doors" />
            <Setting setting="erGrottos" label="Grottos & graves" />
          </div>
          <Setting setting="erDoorsSameRoom" label="Allow connections between different doors in the same room" />
          <SettingsSubgroup name="Include in the door shuffle">
            <Setting setting="erDoorsOverworld" label="Overworld" />
            <Setting setting="erDoorsVerticalHoles" label="Include Vertical Holes" />
            <Setting setting="erDoorsConvertOneWayDrops" />
            <Setting setting="erDoorsHorizontalHoles" label="Include Horizontal Holes" />
            <Setting setting="erDoorsLostWoods" label="Include Lost Woods" />
            <Setting setting="erDoorsWoodsOfMystery" label="Include Woods of Mystery" />
            <Setting setting="erDoorsStaircases" label="Include Staircases" />
            <Setting setting="erDoorsMoon" label="Moon trials" />
          </SettingsSubgroup>
        </SettingsGroup>

        <SettingsGroup title="Overworld & regions">
          <div className="grid grid-cols-2 gap-4">
            <Setting setting="erOverworld" label="Overworld" />
            <Setting setting="erRegions" label="Major regions" />
          </div>
          <p className="text-sm text-gray-600 dark:text-gray-300">Choose either the entire overworld or just the major regions.</p>
          <SettingsSubgroup name="Include in the region shuffle">
            <Setting setting="erRegionsExtra" label="Market entrance" />
            <Setting setting="erRegionsShortcuts" label="Regional shortcuts" />
          </SettingsSubgroup>
          <div className="mt-auto border-t border-gray-400 pt-4 dark:border-slate-700">
            <Setting setting="erPiratesWorld" label="Shuffle Pirates' Fortress entrances" />
          </div>
        </SettingsGroup>

        <SettingsGroup title="Mixed pools">
          <Setting setting="erMixed" label="Mix entrance types" />
          <p className="text-sm text-gray-600 dark:text-gray-300">Only pools with the same shuffle mode can mix.</p>
          <SettingsSubgroup name="Mix these pools together">
            <Setting setting="erMixedDungeons" label="Dungeons" />
            <Setting setting="erMixedIndoors" label="Interiors" />
            <Setting setting="erMixedDoors" label="Room doors" />
            <Setting setting="erMixedGrottos" label="Grottos & graves" />
            <Setting setting="erMixedOverworld" label="Overworld" />
            <Setting setting="erMixedRegions" label="Major regions" />
          </SettingsSubgroup>
        </SettingsGroup>

        <SettingsGroup title="One-way entrances">
          <Setting setting="erOneWays" label="One-way shuffle" />
          <SettingsSubgroup name="Include in the one-way shuffle">
            <Setting setting="erOneWaysMajor" label="Standard one-ways" />
            <Setting setting="erOneWaysIkana" label="Ikana Castle" />
            <Setting setting="erOneWaysPirateCurrents" label="Pirates' Fortress currents" />
            <Setting setting="erOneWaysSongs" label="Warp songs" />
            <Setting setting="erOneWaysStatues" label="Soaring spots" />
            <Setting setting="erOneWaysOwls" label="Child owl flights" />
            <Setting setting="erOneWaysWoods" label="Altered Lost Woods exits" />
            <Setting setting="erOneWaysWaterVoids" label="MM water voids" />
          </SettingsSubgroup>
          <div className="mt-auto border-t border-gray-400 pt-4 dark:border-slate-700">
            <Setting setting="erOneWaysAnywhere" label="Allow any shuffled destination" />
          </div>
        </SettingsGroup>

        <SettingsGroup title="Spawns & warps">
          <Setting setting="erSpawns" label="OoT starting positions" />
          <Setting setting="erWallmasters" label="Wallmaster destinations" />
          <Setting setting="erWarps" label="Warp songs & soaring spots" />
          <p className="text-sm text-gray-600 dark:text-gray-300">Warp songs and soaring spots can each join the one-way shuffle or be shuffled here.</p>
        </SettingsGroup>
      </div>
    </main>
  );
}
