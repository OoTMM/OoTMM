import { SPECIAL_CONDS, SPECIAL_CONDS_FIELDS } from '@ootmm/generator';

import { InputField, CheckboxField, Card } from './ui';
import { useStore } from '../store';
import { SettingAvailability } from './settings/Setting';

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

  const label = `Amount (max: ${max > 0 ? max : 0})`
  if (enabled)
    c.count = c.count > max ? max : c.count;

  return (
    <SettingAvailability condition={enableCond}>
      <Card>
        <h2 className="mx-auto font-bold text-xl">{SPECIAL_CONDS[cond].name}</h2>
        {Object.keys(SPECIAL_CONDS_FIELDS).map(key => (
          <SettingAvailability key={key} condition={(SPECIAL_CONDS_FIELDS as any)[key].cond}>
            <CheckboxField
              label={(SPECIAL_CONDS_FIELDS as any)[key].name}
              checked={(c as any)[key]}
              onChange={x => patchSettings({ specialConds: { [cond]: { [key]: x } }} as any)}
            />
          </SettingAvailability>
        ))}
        <InputField type="number" min="0" max={max} label={label} value={c.count.toString()} onChange={x => patchSettings({ specialConds: { [cond]: { count: Number(x) } }})}/>
      </Card>
    </SettingAvailability>
  );
}

export function SpecialConds() {
  return (
    <main className="p-8 flex flex-wrap gap-8">
      {Object.keys(SPECIAL_CONDS).map(x => <SpecialCondsPanel key={x} cond={x}/>)}
    </main>
  );
}
