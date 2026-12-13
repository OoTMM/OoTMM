import { SPECIAL_CONDS, SPECIAL_CONDS_FIELDS } from '@ootmm/generator';

import { InputField, CheckboxField } from './ui';
import { useStore } from '../store';
import { SettingAvailability } from './settings/Setting';
import { SettingsGroup, SettingsSubgroup } from './settings/SettingsGroup';

type Field = keyof typeof SPECIAL_CONDS_FIELDS;

const fieldGroups = [
  { name: 'Dungeon rewards & Triforce', fields: ['stones', 'medallions', 'remains', 'triforce'] },
  { name: 'Skulltula tokens', fields: ['skullsGold', 'skullsSwamp', 'skullsOcean'] },
  { name: 'Stray fairies', fields: ['fairiesWF', 'fairiesSH', 'fairiesGB', 'fairiesST', 'fairyTown'] },
  { name: 'Masks', fields: ['masksOot', 'masksRegular', 'masksTransform'] },
  { name: 'Coins', fields: ['coinsRed', 'coinsGreen', 'coinsBlue', 'coinsYellow'] },
] satisfies { name: string; fields: Field[] }[];

const labels: Record<Field, string> = {
  stones: 'Spiritual Stones', medallions: 'Medallions', remains: 'Boss Remains', triforce: 'Triforce pieces',
  skullsGold: 'Gold', skullsSwamp: 'Swamp', skullsOcean: 'Ocean',
  fairiesWF: 'Woodfall', fairiesSH: 'Snowhead', fairiesGB: 'Great Bay', fairiesST: 'Stone Tower', fairyTown: 'Clock Town',
  masksOot: 'OoT masks', masksRegular: 'Regular (MM)', masksTransform: 'Transformation (MM)',
  coinsRed: 'Red', coinsGreen: 'Green', coinsBlue: 'Blue', coinsYellow: 'Yellow',
};

type SpecialCondsPanelProps = {
  cond: string;
};
function SpecialCondsPanel({ cond }: SpecialCondsPanelProps) {
  const settings = useStore(state => state.settings);
  const patchSettings = useStore(state => state.patchSettings);
  const { specialConds } = settings;
  const c = specialConds[cond as keyof typeof SPECIAL_CONDS];
  const enableCond = SPECIAL_CONDS[cond].cond || (() => true);
  const enabled = enableCond(settings);
  let max = 0;

  for (const f in SPECIAL_CONDS_FIELDS) {
    if (c[f as keyof typeof SPECIAL_CONDS_FIELDS]) {
      const condm = SPECIAL_CONDS_FIELDS[f as keyof typeof SPECIAL_CONDS_FIELDS].max;
      if (typeof condm === 'number')
        max += condm;
      else
        max += condm(settings);
    }
  }
  if (c.masksOot && c.masksRegular) {
    max -= [settings.sharedMaskKeaton, settings.sharedMaskBunny, settings.sharedMaskTruth,
    settings.sharedMaskBlast, settings.sharedMaskStone, settings.sharedMaskKamaro,
    settings.sharedMaskGerudo, settings.sharedMaskSkull, settings.sharedMaskSpooky].filter(Boolean).length;
  }
  if (c.masksOot && c.masksTransform) {
    max -= [settings.sharedMaskDeku, settings.sharedMaskGoron,
    settings.sharedMaskZora, settings.sharedMaskFierceDeity].filter(Boolean).length;
  }

  const label = `Required amount (max ${Math.max(0, max)})`;
  if (enabled)
    c.count = c.count > max ? max : c.count;

  return (
    <SettingAvailability condition={enableCond}>
      <SettingsGroup title={SPECIAL_CONDS[cond].name}>
        <InputField
          type="number" min="0" max={max} label={label} value={c.count.toString()}
          onChange={x => patchSettings({ specialConds: { [cond]: { count: Number(x) } } })}
        />
        {fieldGroups.map(({ name, fields }) => (
          <SettingsSubgroup key={name} name={name}>
            {fields.map(key => {
              const field = SPECIAL_CONDS_FIELDS[key];
              return (
                <SettingAvailability key={key} condition={'cond' in field ? field.cond : undefined}>
                  <CheckboxField
                    label={labels[key]}
                    checked={c[key]}
                    onChange={x => patchSettings({ specialConds: { [cond]: { [key]: x } } })}
                  />
                </SettingAvailability>
              );
            })}
          </SettingsSubgroup>
        ))}
      </SettingsGroup>
    </SettingAvailability>
  );
}

export function SpecialConds() {
  const settings = useStore(state => state.settings);
  const conditions = Object.keys(SPECIAL_CONDS).sort((a, b) =>
    Number(SPECIAL_CONDS[b].cond(settings)) - Number(SPECIAL_CONDS[a].cond(settings)));

  return (
    <main className="mx-auto grid max-w-[90rem] grid-cols-1 gap-5 p-4 xl:grid-cols-2">
      {conditions.map(cond => <SpecialCondsPanel key={cond} cond={cond} />)}
    </main>
  );
}
