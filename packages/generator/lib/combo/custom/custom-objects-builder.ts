import type { Game } from '@ootmm/data';
import type { DecompressedRoms } from '../decompress';

import { FILES } from '@ootmm/data';
import { DmaData } from '../dma';
import { arrayToIndexMap } from '../util';
import { ObjectEditor } from './object-editor';
import { concatUint8Arrays } from 'uint8array-extras';
import { mat4 } from 'gl-matrix';

const FILES_TO_INDEX = {
  oot: arrayToIndexMap(FILES.oot),
  mm: arrayToIndexMap(FILES.mm),
};

export type CustomObject = {
  name: string;
  data: Uint8Array;
  offsets: number[];
};

export class CustomObjectsBuilder {
  constructor(
    private readonly roms: DecompressedRoms,
  ){
  }

  private getFile(game: Game, filename: string) {
    const rom = this.roms[game].rom;
    const dma = new DmaData(this.roms[game].dma);
    const index = FILES_TO_INDEX[game][filename];
    if (index === undefined) {
      throw new Error(`File ${filename} not found in game ${game}`);
    }
    const dmaEntry = dma.read(index);
    return rom.slice(dmaEntry.virtStart, dmaEntry.virtEnd);
  }

  private async makeEqShieldMirror(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_boy');
    editor.loadSegment(0x06, obj);

    const b = 0x060241c0;
    let list = editor.listData(b)!;
    list = editor.stripList(list, 0x060242c8 - b, 0x060245a8 - b);

    editor.submitList(list);
    return { name: 'EQ_SHIELD_MIRROR', ...editor.build() };
  }

  private async makeEqShieldMirrorMm(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('mm', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);
    const held = editor.processListAddr(0x06016480);
    editor.submitOut(held);
    const sheath = editor.processListAddr(0x0601dc18);
    editor.submitOut(sheath);
    return { name: 'EQ_SHIELD_MIRROR_MM', ...editor.build() };
  }

  private async makeEqShieldDeku(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    const b = 0x06014440;
    let list = editor.listData(b)!;
    //list = editor.stripList(list, 0x060242c8 - b, 0x060245a8 - b);
    editor.submitList(list);

    const bSheath = 0x06015010;
    let listSheath = editor.listData(bSheath)!;
    listSheath = editor.stripList(listSheath, 0x06015130 - bSheath, 0x06015140 - bSheath);
    listSheath = editor.stripList(listSheath, 0x060150b0 - bSheath, 0x06015108 - bSheath);
    listSheath = editor.stripList(listSheath, 0x06015018 - bSheath, 0x06015098 - bSheath);
    editor.submitList(listSheath);

    const shieldOnly = editor.stripList(list, 0x06014580 - b, 0x06014658 - b);
    editor.submitList(shieldOnly);

    return { name: 'EQ_SHIELD_DEKU', ...editor.build() };
  }

  private async makeEqSheathShieldHylianChild(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_child = await this.getFile('oot', 'objects/object_link_child');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x06, object_link_child);
    editor.loadSegment(0x04, gameplay_keep);
    const b = 0x06014C30;
    let list = editor.listData(b)!;
    list = editor.stripList(list, 0x06014C60 - b, 0x06014C70 - b);

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SHIELD_HYLIAN_CHILD', ...editor.build() };
  }

  private async makeEqShieldHero(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('mm', 'objects/object_link_child');

    editor.loadSegment(0x06, obj);
    const held = editor.processListAddr(0x06017458);
    editor.submitOut(held);
    const sheath = editor.processListAddr(0x0601dbc8);
    editor.submitOut(sheath);

    return {
      name: 'EQ_SHIELD_HERO',
      ...editor.build(),
    };
  }

  private async makeEqSheathShieldHylianAdult(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x06020F48;
    let list = editor.listData(b)!;
    list = editor.stripList(list, 0x06020F88 - b, 0x06020FA8 - b);
    list = editor.stripList(list, 0x06020FD8 - b - 0x20, 0x06020FE8 - b - 0x20);

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SHIELD_HYLIAN_ADULT', ...editor.build() };
  }


  private async makeEqhShieldHylianAdult(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x06022970;
    const list = editor.listData(b)!;

    editor.submitList(list);
    const shieldOnly = concatUint8Arrays([list.subarray(0, 0x06022AC8 - b), list.subarray(0x06022C28 - b, 0x06022CB0 - b), list.subarray(0x06022DA0 - b)]);
    editor.submitList(shieldOnly);
    return { name: 'EQ_SHIELD_HYLIAN_ADULT', ...editor.build() };
  }

  private async makeEqSheathShieldMirror(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_boy');
    editor.loadSegment(0x06, obj);

    const b = 0x060216b0;
    let list = editor.listData(b)!;
    list = editor.stripList(list, 0x06021868 - b, 0x060219b8 - b);

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SHIELD_MIRROR', ...editor.build() };
  }

  private async makeEqSheathSwordOotChildFull(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_child = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, object_link_child);

    const b = 0x06015248;
    const list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SWORD_OOT_CHILD_FULL', ...editor.build() };
  }

  private async makeEqSheathSwordOotChildEmpty(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_child = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, object_link_child);

    const b = 0x06015408;
    const list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SWORD_OOT_CHILD_EMPTY', ...editor.build() };
  }

  private async makeEqSheathSwordOotAdultFull(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x06023160;
    const list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SWORD_OOT_ADULT_FULL', ...editor.build() };
  }

  private async makeEqSheathSwordOotAdultEmpty(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x060249d8;
    const list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_SHEATH_SWORD_OOT_ADULT_EMPTY', ...editor.build() };
  }

  private async makeEqSheathSwordRazor(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj_child = await this.getFile('mm', 'objects/object_link_child');
    const obj_keep = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj_keep);
    editor.loadSegment(0x06, obj_child);

    const body = editor.processListAddr(0x06017338);
    const bodyHandle = editor.processListAddr(0x0601db40);
    editor.submitOut(body);
    editor.submitOut(bodyHandle);

    return { name: 'EQ_SHEATH_SWORD_RAZOR', ...editor.build() };
  }

  private async makeEqSheathSwordGilded(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj_child = await this.getFile('mm', 'objects/object_link_child');
    editor.loadSegment(0x06, obj_child);

    const body = editor.processListAddr(0x06016b80);
    const bodyHandle = editor.processListAddr(0x0601db60);
    editor.submitOut(body);
    editor.submitOut(bodyHandle);

    return { name: 'EQ_SHEATH_SWORD_GILDED', ...editor.build() };
  }

  private async makeEqKokiriSword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_child = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, object_link_child);

    const b = 0x06014048;
    let list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_KOKIRI_SWORD', ...editor.build() };
  }

  private async makeEqRazorSword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);

    const b = 0x04003060;
    let list = editor.listData(b)!;
    editor.submitList(list);

    return { name: 'EQ_RAZOR_SWORD', ...editor.build() };
  }

  private async makeEqGildedSword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('mm', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    const b = 0x0601dcb0;
    let list = editor.listData(b)!;

    editor.submitList(list);
    return { name: 'EQ_GILDED_SWORD', ...editor.build() };
  }

  private async makeEqMasterSword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    let ms = editor.listData(0x06021f78)!;
    ms = editor.stripList(ms, 0x2d8, 0x518);

    editor.submitList(ms);
    return { name: 'EQ_MASTER_SWORD', ...editor.build() };
  }

  private async makeEqBiggoronSword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x060238c8;
    let ms = editor.listData(b)!;
    ms = editor.stripList(ms, 0x06023ae8 - b, 0x06023d48 - b);

    editor.submitList(ms);
    return { name: 'EQ_BIGGORON_SWORD', ...editor.build() };
  }

  private async makeEqBiggoronSwordBroken(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x06023d50;
    let ms = editor.listData(b)!;
    ms = editor.stripList(ms, 0x06023f50 - b, 0x060241b8 - b);

    editor.submitList(ms);
    const shard = editor.listData(0x0602ba38)!;
    editor.submitList(shard);
    return { name: 'EQ_BIGGORON_SWORD_BROKEN', ...editor.build() };
  }

  private async makeEqHammer(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const object_link_boy = await this.getFile('oot', 'objects/object_link_boy');
    editor.loadSegment(0x06, object_link_boy);

    const b = 0x060233e0;
    let ms = editor.listData(b)!;
    ms = editor.stripList(ms, 0x06023660 - b, 0x060238C0 - b);

    editor.submitList(ms);
    return { name: 'EQ_HAMMER', ...editor.build() };
  }

  private async makeEqBoomerangFlight(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const gameplay_keep = await this.getFile('oot', 'objects/gameplay_keep');
    editor.loadSegment(0x04, gameplay_keep);

    const b = 0x0400c808;
    let ms = editor.listData(b)!;

    editor.submitList(ms);
    return { name: 'EQ_BOOMERANG_FLIGHT', ...editor.build() };
  }

  private async makeEqGreatFairySword(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);

    const object_link_child = await this.getFile('mm', 'objects/object_link_child');
    editor.loadSegment(0x06, object_link_child);

    const gfs = editor.processListAddr(0x06016898); /* gLinkHumanGreatFairysSwordDL */
    editor.submitOut(gfs);

    return { name: 'EQ_GREAT_FAIRY_SWORD', ...editor.build() };
  }

  private async makeEqOcarinaFairy(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    const b = 0x06015ba8;
    let data = editor.listData(b)!;
    data = editor.stripList(data, 0x06015CB8 - b, 0x06015DE8 - b);

    editor.submitList(data);
    return { name: 'EQ_OCARINA_FAIRY', ...editor.build() };
  }

  private async makeEqBoomerang(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    /* 18580 */
    const b = 0x06016908;
    let data = editor.segData(b, 0x06016998 - b)!;
    const data2 = editor.listData(0x06018580)!;
    const dataCombined = concatUint8Arrays([data, data2]);

    editor.submitList(dataCombined);
    return { name: 'EQ_BOOMERANG', ...editor.build() };
  }

  private async makeEqHookshot(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_boy');
    editor.loadSegment(0x06, obj);

    editor.submitList(editor.listData(0x0602b288)!); /* Pointy end */
    editor.submitList(editor.listData(0x0602aff0)!); /* Chain */
    editor.submitList(editor.listData(0x0602cb48)!); /* Reticle */

    const dataBodyFpAddr = 0x0602a738;
    let dataBodyFp = editor.listData(dataBodyFpAddr)!;
    dataBodyFp = editor.stripList(dataBodyFp, 0x0602AA68 - dataBodyFpAddr, 0x0602ad50 - dataBodyFpAddr);
    editor.submitList(dataBodyFp);

    const dataBodyTpAddr = 0x06024d70;
    let dataBodyTp = editor.listData(dataBodyTpAddr)!;
    dataBodyTp = editor.stripList(dataBodyTp, 0x06025030 - dataBodyTpAddr, 0x06025210 - dataBodyTpAddr);
    editor.submitList(dataBodyTp);

    return { name: 'EQ_HOOKSHOT', ...editor.build() };
  }

  private async makeEqSlingshot(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    const dataFPAddr = 0x06018048;
    let dataFP = editor.listData(dataFPAddr)!;
    dataFP = editor.stripList(dataFP, 0x06018128 - dataFPAddr, 0x06018470 - dataFPAddr);
    editor.submitList(dataFP);

    editor.submitList(editor.listData(0x060221a8)!); /* First person string */

    const dataTPAddr = 0x06015df0;
    let dataTP = editor.listData(dataTPAddr)!;
    editor.submitList(dataTP);

    return { name: 'EQ_SLINGSHOT', ...editor.build() };
  }

  private async makeEqSlingshotRightArmStretched(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_child');
    editor.loadSegment(0x06, obj);

    const dataFPAddr = 0x06018048;
    const dataFP = editor.listData(dataFPAddr)!;

    editor.submitList(dataFP);

    return { name: 'EQ_SLINGSHOT_RIGHT_ARM_STRETCHED', ...editor.build() };
  }

  private async makeEqLinkAdultRightArmOut(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_boy');

    editor.loadSegment(0x06, obj);
    const adultRightArmOut = editor.listData(0x06029918)!;
    const adultRightHandBowPoseNoBow = editor.listData(0x0602a3d0)!;

    editor.submitList(adultRightArmOut);
    editor.submitList(adultRightHandBowPoseNoBow);

    return { name: 'EQ_ADULT_RIGHT_ARM_OUT', ...editor.build() };
  }

  private async makeEqBow(): Promise<CustomObject> {
    const editor = new ObjectEditor(0xa);
    const obj = await this.getFile('oot', 'objects/object_link_boy');
    editor.loadSegment(0x06, obj);

    const dataFPAddr = 0x0602a248;
    let dataFP = editor.listData(dataFPAddr)!;
    dataFP = editor.stripList(dataFP, 0x0602A3F8 - dataFPAddr, 0x0602a730 - dataFPAddr);
    editor.submitList(dataFP);

    editor.submitList(editor.listData(0x0602b108)!); /* First person string */

    const dataTPAddr = 0x06022da8;
    let dataTP = editor.listData(dataTPAddr)!;
    dataTP = editor.stripList(dataTP, 0x06022f00 - dataTPAddr, 0x06023158 - dataTPAddr);
    editor.submitList(dataTP);

    return { name: 'EQ_BOW', ...editor.build() };
  }

  private async makeStrayFairy(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const obj = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);

    const animHeaderAddr = 0x0402b494;
    const newAnimHeaderAddr = editor.processAnimationHeaderAddr(animHeaderAddr, 9);
    editor.submitOut(newAnimHeaderAddr);

    const skeletonHeaderAddr = 0x0402ca98;
    const newSkeletonHeaderAddr = editor.processFlexSkeletonHeaderAddr(skeletonHeaderAddr);
    editor.submitOut(newSkeletonHeaderAddr);

    return { name: 'STRAY_FAIRY', ...editor.build() };
  }

  private async makeEffectShock(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const ovl = await this.getFile('oot', 'actors/ovl_Effect_Ss_Fhg_Flash');
    editor.loadFile(0x80b33550, ovl);
    const dlist = editor.processListAddr(0x80b33f80);
    editor.submitOut(dlist);

    return { name: 'EFFECT_SHOCK', ...editor.build() };
  }

  private async makeSongOfHealingEffect(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const ovl = await this.getFile('mm', 'actors/ovl_Oceff_Wipe7');
    const obj = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);
    editor.loadFile(0x80bcdcb0, ovl);
    editor.submitListAddr(0x80bce950); /* Display List */
    editor.submitListAddr(0xbce7f0); /* Vtx */
    const matAnim = editor.processAnimatedMaterialAddr(0x80bce7e8, 1);
    editor.submitOut(matAnim);

    return { name: 'OCEFF_WIPE7', ...editor.build() };
  }

  private async makeSongEffect(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const ovl = await this.getFile('mm', 'actors/ovl_Oceff_Wipe5');
    const obj = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);
    editor.loadFile(0x80bc7ad0, ovl);
    editor.submitListAddr(0x80bc9080); /* Display List */
    editor.submitListAddr(0xbc8f20); /* Vtx */
    const matAnim = editor.processAnimatedMaterialAddr(0x80bc7f18, 1);
    editor.submitOut(matAnim);

    return { name: 'OCEFF_WIPE5', ...editor.build() };
  }

  private async makePowderKeg(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const ovl = await this.getFile('mm', 'actors/ovl_En_Bom');
    const obj = await this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);
    editor.loadFile(0x80870DB0, ovl);
    editor.submitListAddr(0x80870DB0 + 0x21e8); /* gPowderKegFuseMaterialDL */
    editor.submitListAddr(0x80870DB0 + 0x2270); /* gPowderKegFuseModel1DL */
    editor.submitListAddr(0x80870DB0 + 0x2290); /* gPowderKegFuseModel2DL */
    editor.submitListAddr(0x80870DB0 + 0x2ef0); /* gPowderKegBarrelDL */
    editor.submitListAddr(0x80870DB0 + 0x3548); /* gPowderKegGoronSkullDL */

    return { name: 'POWDER_KEG', ...editor.build() }
  }

  makeClearTag(): CustomObject {
    const editor = new ObjectEditor(0x06);
    const ovl = this.getFile('mm', 'actors/ovl_En_Clear_Tag');
    const obj = this.getFile('mm', 'objects/gameplay_keep');
    editor.loadSegment(0x04, obj);
    editor.loadFile(0x80947F60, ovl);
    editor.submitListAddr(0x80947F60 + 0x3130); /* gClearTagDebrisEffectMaterialDL */
    editor.submitListAddr(0x80947F60 + 0x31b0); /* gClearTagDebrisEffectDL */
    editor.submitListAddr(0x80947F60 + 0x37f8); /* gClearTagFireEffectMaterialDL */
    editor.submitListAddr(0x80947F60 + 0x38a0); /* gClearTagFireEffectDL */
    editor.submitListAddr(0x80947F60 + 0x4900); /* gClearTagFlashEffectDL */
    editor.submitListAddr(0x80947F60 + 0x4bb0); /* gClearTagFlashEffectGroundDL */
    editor.submitListAddr(0x80947F60 + 0x5c78); /* gClearTagLightRayEffectMaterialDL */
    editor.submitListAddr(0x80947F60 + 0x5ce8); /* gClearTagLightRayEffectDL */

    return { name: 'CLEAR_TAG', ...editor.build() }
  }

  private makeWizReflectedBolt(): CustomObject {
    const editor = new ObjectEditor(0x06);
    editor.loadSegment(0x06, this.getFile('mm', 'objects/object_wiz'));
    editor.submitListAddr(0x06002b40);
    return { name: 'WIZ_REFLECTED_BOLT', ...editor.build() };
  }

  private makeArwing(): CustomObject {
    const editor = new ObjectEditor(0x06);
    const overlay = this.getFile('oot', 'actors/ovl_En_Clear_Tag');
    editor.loadSegment(0x04, this.getFile('oot', 'objects/gameplay_keep'));
    editor.loadFile(0x80a929d0, overlay);
    const assetBase = 0x80a94fd0;
    editor.submitListAddr(assetBase);
    editor.submitListAddr(assetBase + 0x3c98);
    editor.submitListAddr(assetBase + 0x3f98);
    editor.submitListAddr(assetBase + 0x4348);
    editor.submitListAddr(assetBase + 0x43c8);
    return { name: 'ARWING', ...editor.build() };
  }

  private async makeDoorLock(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const obj = await this.getFile('oot', 'objects/gameplay_dangeon_keep');
    editor.loadSegment(0x05, obj);

    let b = 0x05001100;
    let data = editor.listData(b)!;
    data = editor.stripList(data, 0x05001170 - b, 0x05001178 - b);
    editor.submitList(data);

    b = 0x050011f0;
    data = editor.listData(b)!;
    data = editor.stripList(data, 0x05001260 - b, 0x05001268 - b);
    editor.submitList(data);

    return { name: 'DOOR_LOCK', ...editor.build() }
  }

  private async makeGiShovel(): Promise<CustomObject> {
    const editor = new ObjectEditor(0x06);
    const obj = await this.getFile('oot', 'objects/object_tk');
    editor.loadSegment(0x06, obj);

    const mat = mat4.create();
    const scale = 0.02;
    mat4.scale(mat, mat, [scale, scale, scale]);
    mat4.rotateZ(mat, mat, Math.PI * -0.75);
    mat4.rotateY(mat, mat, Math.PI * 0.5);
    mat4.translate(mat, mat, [-627.5, -281, -2170]);
    editor.setTransform(mat);

    let b = 0x0600ace0;
    let data = editor.listData(b)!;
    editor.submitList(data);

    return { name: 'GI_SHOVEL', ...editor.build() }
  }

  private makeRedeadDances(): CustomObject {
    const editor = new ObjectEditor(0x0a);
    editor.loadSegment(0x06, this.getFile('mm', 'objects/object_rd'));
    for (const header of [0x0601216c, 0x06011db8, 0x060118d8])
      editor.submitOut(editor.processAnimationHeaderAddr(header, 25));
    const bank = editor.build();
    if (bank.data.length !== 0xd80)
      throw new Error('Dancing ReDead animation budget changed');
    return { name: 'REDEAD_DANCES', ...bank };
  }

  async build(): Promise<CustomObject[]> {
    return [
      await this.makeEqKokiriSword(),
      await this.makeEqRazorSword(),
      await this.makeEqGildedSword(),
      await this.makeEqMasterSword(),
      await this.makeEqBiggoronSword(),
      await this.makeEqBiggoronSwordBroken(),
      await this.makeEqHammer(),
      await this.makeEqBoomerangFlight(),
      await this.makeEqGreatFairySword(),
      await this.makeEqShieldDeku(),
      await this.makeEqShieldHero(),
      await this.makeEqShieldMirror(),
      await this.makeEqSheathShieldHylianChild(),
      await this.makeEqSheathShieldHylianAdult(),
      await this.makeEqhShieldHylianAdult(),
      await this.makeEqSheathShieldMirror(),
      await this.makeEqShieldMirrorMm(),
      await this.makeEqSheathSwordOotChildFull(),
      await this.makeEqSheathSwordOotChildEmpty(),
      await this.makeEqSheathSwordOotAdultFull(),
      await this.makeEqSheathSwordOotAdultEmpty(),
      await this.makeEqSheathSwordRazor(),
      await this.makeEqSheathSwordGilded(),
      await this.makeEqOcarinaFairy(),
      await this.makeEqBoomerang(),
      await this.makeEqHookshot(),
      await this.makeEqSlingshot(),
      await this.makeEqSlingshotRightArmStretched(),
      await this.makeEqLinkAdultRightArmOut(),
      await this.makeEqBow(),
      await this.makeStrayFairy(),
      await this.makeEffectShock(),
      await this.makeSongOfHealingEffect(),
      await this.makeSongEffect(),
      await this.makePowderKeg(),
      this.makeClearTag(),
      await this.makeDoorLock(),
      await this.makeGiShovel(),
      this.makeArwing(),
      this.makeWizReflectedBolt(),
      this.makeRedeadDances(),
      //await this.simpleExtract('LIMB_OOT_CHILD_LHAND_CLOSED', 'oot', 'objects/object_link_child', [], 0x06, 0x0a),
    ];
  }
};
