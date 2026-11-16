// RV_784420 @ 140784420

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void RV_784420(longlong param_1,longlong param_2,undefined8 *param_3,undefined8 param_4,
              undefined8 param_5,undefined4 *param_6)

{
  undefined1 auVar1 [16];
  ushort uVar2;
  longlong lVar3;
  longlong lVar4;
  longlong lVar5;
  longlong *plVar6;
  longlong lVar7;
  undefined1 auVar8 [16];
  undefined1 auVar9 [16];
  undefined1 auVar10 [16];
  undefined1 auVar11 [16];
  undefined1 auVar12 [16];
  undefined4 uVar13;
  undefined4 uVar14;
  undefined4 uVar15;
  undefined4 uVar16;
  undefined4 uVar17;
  undefined4 uVar18;
  undefined4 uVar19;
  undefined4 uVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  bool bVar24;
  bool bVar25;
  byte *pbVar26;
  char cVar27;
  undefined4 uVar28;
  uint uVar29;
  undefined8 uVar30;
  undefined8 *puVar31;
  longlong lVar32;
  byte bVar33;
  float *pfVar34;
  uint uVar35;
  byte bVar36;
  byte bVar37;
  int iVar38;
  undefined4 uVar39;
  undefined1 auVar40 [16];
  undefined1 auVar41 [16];
  undefined1 auVar42 [16];
  undefined1 auVar43 [16];
  undefined1 auVar44 [16];
  undefined1 auVar45 [16];
  undefined1 auVar46 [16];
  undefined1 auVar47 [16];
  float fVar48;
  float fVar49;
  float fVar50;
  float fVar51;
  float fVar52;
  float fVar53;
  float fVar54;
  float fVar55;
  float fVar58;
  undefined1 auVar56 [16];
  undefined1 auVar57 [16];
  float fVar59;
  float fVar60;
  float fVar61;
  float fVar62;
  float fVar63;
  float fVar64;
  float fVar65;
  float fVar66;
  float fVar67;
  float fVar68;
  float fVar69;
  float fVar70;
  float fVar71;
  float fVar72;
  float fVar73;
  undefined1 auStack_1e8 [32];
  char cStack_1c8;
  char cStack_1c7;
  longlong *plStack_1c0;
  longlong *plStack_1b8;
  byte *pbStack_1b0;
  int iStack_1a8;
  longlong lStack_1a0;
  longlong lStack_198;
  undefined8 *puStack_190;
  undefined4 *puStack_188;
  longlong lStack_180;
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined8 uStack_128;
  undefined8 uStack_120;
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined4 uStack_108;
  undefined4 uStack_104;
  float fStack_100;
  undefined4 uStack_fc;
  undefined1 auStack_f8 [16];
  ulonglong uStack_e8;
  
  uStack_e8 = _DAT_141988190 ^ (ulonglong)auStack_1e8;
  plStack_1c0 = (longlong *)*param_3;
  lVar3 = param_3[3];
  lVar32 = *plStack_1c0;
  plStack_1b8 = (longlong *)param_3[1];
  lVar4 = plStack_1b8[1];
  lVar5 = *plStack_1b8;
  cStack_1c8 = *(char *)(*(longlong *)(lVar32 + 0x6e8) + 0x7dc);
  puStack_190 = param_3;
  func_0x00014056db60(*(undefined8 *)(lVar4 + 0x28),0);
  plVar6 = *(longlong **)(lVar3 + 0x18);
  iStack_1a8 = *(int *)(lVar3 + 0xe4);
  *(int *)((longlong)param_3 + 0x24) = iStack_1a8;
  lStack_180 = (longlong)(int)((longlong)plStack_1b8 - *(longlong *)(lVar3 + 0x60) >> 5);
  lStack_1a0 = lStack_180 * 0x10 + *plVar6;
  uVar30 = FUN_1407869c0(param_1,plStack_1c0);
  uVar28 = func_0x0001404f9bd0(0x141cdf7d8,uVar30);
  plVar6 = plStack_1b8;
  *param_6 = uVar28;
  lVar7 = *(longlong *)(lVar3 + 0x10);
  fVar52 = *(float *)(lVar32 + 0x550);
  fVar53 = *(float *)(lVar32 + 0x554);
  fVar54 = *(float *)(lVar32 + 0x558);
  auVar45 = *(undefined1 (*) [16])(lVar7 + 0x150);
  uVar28 = *(undefined4 *)(lVar7 + 0x168);
  uVar39 = *(undefined4 *)(lVar7 + 0x170);
  uVar13 = *(undefined4 *)(lVar7 + 0x174);
  uVar14 = *(undefined4 *)(lVar7 + 0x178);
  auVar1 = *(undefined1 (*) [16])(lVar7 + 400);
  uVar15 = *(undefined4 *)(lVar7 + 0x1a0);
  uVar16 = *(undefined4 *)(lVar7 + 0x1a4);
  uVar17 = *(undefined4 *)(lVar7 + 0x1a8);
  uVar18 = *(undefined4 *)(lVar7 + 0x1b0);
  uVar19 = *(undefined4 *)(lVar7 + 0x1b4);
  uVar20 = *(undefined4 *)(lVar7 + 0x1b8);
  fVar60 = *(float *)(lVar7 + 0x180);
  fVar61 = *(float *)(lVar7 + 0x184);
  fVar62 = *(float *)(lVar7 + 0x188);
  fVar55 = *(float *)(lVar7 + 0x1c0);
  fVar59 = *(float *)(lVar7 + 0x1c4);
  fVar58 = *(float *)(lVar7 + 0x1c8);
  auVar40._0_8_ = auVar45._0_8_;
  auVar40._8_4_ = auVar45._4_4_;
  auVar40._12_4_ = *(undefined4 *)(lVar7 + 0x164);
  auVar41._0_8_ = auVar1._0_8_;
  *(ulonglong *)(param_6 + 2) = CONCAT44(*(undefined4 *)(lVar7 + 0x160),auVar45._0_4_);
  *(ulonglong *)(param_6 + 4) = CONCAT44(fVar60 - fVar52,uVar39);
  auVar8._8_4_ = uVar13;
  auVar8._0_8_ = auVar40._8_8_;
  auVar8._12_4_ = fVar61 - fVar53;
  *(undefined1 (*) [16])(param_6 + 6) = auVar8;
  auVar41._8_4_ = auVar1._4_4_;
  auVar41._12_4_ = uVar16;
  param_6[10] = auVar45._8_4_;
  param_6[0xb] = uVar28;
  param_6[0xc] = uVar14;
  param_6[0xd] = fVar62 - fVar54;
  *(ulonglong *)(param_6 + 0xe) = CONCAT44(uVar15,auVar1._0_4_);
  *(ulonglong *)(param_6 + 0x10) = CONCAT44(fVar55 - fVar52,uVar18);
  auVar45._8_4_ = uVar19;
  auVar45._0_8_ = auVar41._8_8_;
  auVar45._12_4_ = fVar59 - fVar53;
  *(undefined1 (*) [16])(param_6 + 0x12) = auVar45;
  puStack_188 = (undefined4 *)((longlong)param_3 + 0x14);
  param_6[0x16] = auVar1._8_4_;
  param_6[0x17] = uVar17;
  param_6[0x18] = uVar20;
  param_6[0x19] = fVar58 - fVar54;
  param_6[0x27] = *puStack_188;
  pbStack_1b0 = (byte *)(param_3 + 2);
  param_6[0x26] = *(undefined4 *)pbStack_1b0;
  pfVar34 = (float *)((ulonglong)*(ushort *)(plStack_1b8 + 3) * 0x30 +
                     *(longlong *)(*(longlong *)(lVar3 + 0x18) + 0x10));
  fVar53 = pfVar34[4];
  fVar54 = pfVar34[5];
  fVar60 = pfVar34[6];
  fVar61 = pfVar34[8];
  fVar62 = pfVar34[9];
  fVar55 = pfVar34[10];
  fVar59 = *pfVar34;
  fVar58 = pfVar34[1];
  fVar48 = pfVar34[2];
  fVar52 = *(float *)(lVar5 + 0x44);
  fVar21 = *(float *)(lVar5 + 0x38);
  fVar22 = *(float *)(lVar5 + 0x3c);
  fVar23 = *(float *)(lVar5 + 0x40);
  fVar71 = fVar22 * fVar58 + fVar21 * fVar59 + fVar23 * fVar48 + pfVar34[3];
  fVar72 = fVar22 * fVar54 + fVar21 * fVar53 + fVar23 * fVar60 + pfVar34[7];
  fVar73 = fVar22 * fVar62 + fVar21 * fVar61 + fVar23 * fVar55 + pfVar34[0xb];
  fVar67 = fVar58 * 0.0 + fVar59 * 0.0 + fVar52 * fVar48;
  fVar68 = fVar54 * 0.0 + fVar53 * 0.0 + fVar52 * fVar60;
  fVar69 = fVar62 * 0.0 + fVar61 * 0.0 + fVar52 * fVar55;
  fVar70 = fVar52 * 0.0 + 0.0;
  fVar63 = fVar52 * fVar58 + fVar59 * 0.0 + fVar48 * 0.0;
  fVar64 = fVar52 * fVar54 + fVar53 * 0.0 + fVar60 * 0.0;
  fVar65 = fVar52 * fVar62 + fVar61 * 0.0 + fVar55 * 0.0;
  fVar66 = fVar52 * 0.0 + 0.0 + 0.0;
  fVar59 = fVar58 * 0.0 + fVar52 * fVar59 + fVar48 * 0.0;
  fVar60 = fVar54 * 0.0 + fVar52 * fVar53 + fVar60 * 0.0;
  fVar61 = fVar62 * 0.0 + fVar52 * fVar61 + fVar55 * 0.0;
  fVar62 = fVar52 * 0.0 + 0.0 + 0.0;
  auVar42._4_4_ = fVar60;
  auVar42._0_4_ = fVar59;
  auVar42._8_4_ = fVar60;
  auVar42._12_4_ = fVar64;
  param_6[0x28] = fVar59;
  param_6[0x29] = fVar63;
  param_6[0x2a] = fVar67;
  param_6[0x2b] = fVar71;
  auVar1._8_4_ = fVar68;
  auVar1._0_8_ = auVar42._8_8_;
  auVar1._12_4_ = fVar72;
  *(undefined1 (*) [16])(param_6 + 0x2c) = auVar1;
  *(ulonglong *)(param_6 + 0x30) = CONCAT44(fVar65,fVar61);
  *(ulonglong *)(param_6 + 0x32) = CONCAT44(fVar73,fVar69);
  lVar7 = *(longlong *)(lVar3 + 0x10);
  auVar45 = *(undefined1 (*) [16])(lVar7 + 0x150);
  uVar28 = *(undefined4 *)(lVar7 + 0x168);
  uVar39 = *(undefined4 *)(lVar7 + 0x170);
  uVar13 = *(undefined4 *)(lVar7 + 0x174);
  uVar14 = *(undefined4 *)(lVar7 + 0x178);
  fVar52 = *(float *)(lVar7 + 0x180);
  fVar53 = *(float *)(lVar7 + 0x184);
  fVar54 = *(float *)(lVar7 + 0x188);
  if (param_2 != 0) {
    fVar52 = fVar52 - *(float *)(param_2 + 0x60);
    fVar53 = fVar53 - *(float *)(param_2 + 100);
    fVar54 = fVar54 - *(float *)(param_2 + 0x68);
  }
  auVar43._8_4_ = auVar45._4_4_;
  auVar43._0_8_ = auVar45._0_8_;
  auVar43._12_4_ = *(undefined4 *)(lVar7 + 0x164);
  *(ulonglong *)(param_6 + 0x1a) = CONCAT44(*(undefined4 *)(lVar7 + 0x160),auVar45._0_4_);
  *(ulonglong *)(param_6 + 0x1c) = CONCAT44(fVar52,uVar39);
  auVar9._8_4_ = uVar13;
  auVar9._0_8_ = auVar43._8_8_;
  auVar9._12_4_ = fVar53;
  *(undefined1 (*) [16])(param_6 + 0x1e) = auVar9;
  *(ulonglong *)(param_6 + 0x22) = CONCAT44(uVar28,auVar45._8_4_);
  *(ulonglong *)(param_6 + 0x24) = CONCAT44(fVar54,uVar14);
  fVar52 = *(float *)(lVar5 + 0x2c) - *(float *)(lVar5 + 0x20);
  fVar53 = *(float *)(lVar5 + 0x30) - *(float *)(lVar5 + 0x24);
  fVar54 = *(float *)(lVar5 + 0x34) - *(float *)(lVar5 + 0x28);
  *(ulonglong *)(param_6 + 0x42) = CONCAT44(fVar53 * 0.5,fVar52 * 0.5);
  param_6[0x44] = fVar54 * 0.5;
  auVar46._0_8_ =
       CONCAT44((*(float *)(lVar5 + 0x24) + *(float *)(lVar5 + 0x30)) * 0.5,
                (*(float *)(lVar5 + 0x20) + *(float *)(lVar5 + 0x2c)) * 0.5);
  auVar46._8_4_ = (*(float *)(lVar5 + 0x28) + *(float *)(lVar5 + 0x34)) * 0.5;
  auVar46._12_4_ = (*(float *)(lVar5 + 0x2c) + *(float *)(lVar5 + 0x38)) * 0.5;
  *(undefined8 *)(param_6 + 0x45) = auVar46._0_8_;
  param_6[0x47] = auVar46._8_4_;
  auVar44._0_4_ = fVar52 * fVar59;
  auVar44._4_4_ = fVar52 * fVar60;
  auVar44._8_4_ = fVar52 * fVar61;
  auVar44._12_4_ = fVar52 * fVar62;
  fVar48 = fVar53 * fVar63 + auVar44._0_4_ + fVar54 * fVar67;
  fVar52 = fVar53 * fVar64 + auVar44._4_4_ + fVar54 * fVar68;
  fVar54 = fVar53 * fVar65 + auVar44._8_4_ + fVar54 * fVar69;
  fVar48 = fVar48 * fVar48;
  fVar52 = fVar52 * fVar52;
  fVar54 = fVar54 * fVar54;
  fVar49 = fVar48 + fVar52;
  fVar53 = fVar54 + 0.0;
  fVar48 = fVar48 + fVar52;
  fVar54 = fVar54 + 0.0;
  fVar50 = fVar49 + fVar53;
  fVar51 = fVar48 + fVar54;
  fVar49 = fVar49 + fVar53;
  fVar48 = fVar48 + fVar54;
  auVar10._4_4_ = fVar51;
  auVar10._0_4_ = fVar50;
  auVar10._8_4_ = fVar49;
  auVar10._12_4_ = fVar48;
  auVar45 = rcpps(auVar44,auVar10);
  fVar53 = auVar45._0_4_;
  fVar54 = auVar45._4_4_;
  fVar55 = auVar45._8_4_;
  fVar58 = auVar45._12_4_;
  fVar52 = *(float *)(plStack_1c0 + 0xe5);
  fVar53 = ((0.0 - (fVar50 * fVar53 - 1.0)) * fVar53 + fVar53) * fVar52;
  auVar11._4_4_ = ((0.0 - (fVar51 * fVar54 - 1.0)) * fVar54 + fVar54) * fVar52;
  auVar11._0_4_ = fVar53;
  auVar11._8_4_ = ((0.0 - (fVar49 * fVar55 - 1.0)) * fVar55 + fVar55) * fVar52;
  auVar11._12_4_ = ((0.0 - (fVar48 * fVar58 - 1.0)) * fVar58 + fVar58) * fVar52;
  auVar45 = rsqrtps(auVar46 >> 0x40,auVar11);
  fVar52 = auVar45._0_4_;
  param_6[0x48] =
       (uint)(((0.0 - (fVar52 * fVar52 * fVar53 - 1.0)) * fVar52 * 0.5 + fVar52) * fVar53) &
       -(uint)(1.1754944e-38 <= fVar53);
  if (param_2 == 0) {
    param_6[0x26] = param_6[0x26] | 0x40;
  }
  uStack_178 = *(undefined8 *)(lVar32 + 0x430);
  uStack_170 = *(undefined8 *)(lVar32 + 0x438);
  uStack_168 = *(undefined8 *)(lVar32 + 0x440);
  uStack_160 = *(undefined8 *)(lVar32 + 0x448);
  uStack_158 = *(undefined8 *)(lVar32 + 0x450);
  uStack_150 = *(undefined8 *)(lVar32 + 0x458);
  uStack_148 = *(undefined8 *)(lVar32 + 0x460);
  uStack_140 = *(undefined8 *)(lVar32 + 0x468);
  lStack_198 = *(longlong *)(lVar4 + 0x28);
  fVar52 = (float)func_0x0001405680f0(lStack_198);
  if (fVar52 != 0.0) {
    uStack_128 = 0x3f80000000000000;
    uStack_120 = 0;
    uStack_138 = 0x3f800000;
    uStack_130 = 0;
    uStack_108 = 0;
    uStack_104 = 0;
    uStack_fc = 0x3f800000;
    uStack_118 = 0;
    uStack_110 = 0x3f800000;
    fStack_100 = fVar52;
    FUN_1409a1e20(&uStack_178,&uStack_138,&uStack_178);
  }
  *(undefined8 *)(param_6 + 0x49) = uStack_178;
  *(undefined8 *)(param_6 + 0x4b) = uStack_170;
  *(undefined8 *)(param_6 + 0x4d) = uStack_168;
  *(undefined8 *)(param_6 + 0x4f) = uStack_160;
  plStack_1c0 = (longlong *)0x100000001;
  *(undefined8 *)(param_6 + 0x51) = uStack_158;
  *(undefined8 *)(param_6 + 0x53) = uStack_150;
  *(undefined8 *)(param_6 + 0x55) = uStack_148;
  *(undefined8 *)(param_6 + 0x57) = uStack_140;
  param_6[0x5b] = (uint)*(byte *)((longlong)plVar6 + 0x11);
  *(undefined8 *)(param_6 + 0x59) = 0x100000001;
  param_6[0x5c] = 0x3f000000;
  puVar31 = (undefined8 *)func_0x000140809b70(lVar32,auStack_f8);
  uVar28 = 0;
  *(undefined8 *)(param_6 + 0x34) = *puVar31;
  param_6[0x36] = *(undefined4 *)(puVar31 + 1);
  uVar2 = *(ushort *)(lVar5 + 0x4a);
  bVar33 = *(byte *)(lVar5 + 0x4c);
  if (uVar2 == 0) {
    bVar36 = *(byte *)(lVar5 + 0x4d);
  }
  else {
    bVar36 = *(byte *)(lVar5 + 0x4d);
    if (bVar33 <= *(byte *)((ulonglong)uVar2 + 0x1434c0160)) {
      bVar33 = 0;
    }
    if (bVar36 <= *(byte *)((ulonglong)uVar2 + 0x1434c0160)) {
      bVar36 = 0;
    }
  }
  bVar37 = *(byte *)(lStack_1a0 + 5);
  if (bVar37 == 0xff) {
    bVar37 = 0;
  }
  if (bVar33 < 0xfe) {
    fVar52 = (float)bVar33 * (float)bVar33;
    fVar52 = fVar52 * fVar52 * 393.6272;
  }
  else {
    fVar52 = INFINITY;
  }
  plStack_1b8 = (longlong *)CONCAT44(plStack_1b8._4_4_,(uint)bVar36);
  param_6[0x3a] = (uint)bVar36;
  param_6[0x39] = (uint)bVar37;
  param_6[0x37] = fVar52;
  uVar39 = func_0x0001404d5370(0x1419f2400);
  pbVar26 = pbStack_1b0;
  param_6[0x3b] = uVar39;
  param_6[0x3c] = _DAT_1417a0a60;
  if ((*pbStack_1b0 & 0x20) == 0) {
    if (bVar37 == 0) {
      if (bVar36 < 0xfe) {
        fVar52 = (float)(int)plStack_1b8 * (float)(int)plStack_1b8;
        fVar52 = fVar52 * fVar52 * 393.6272;
      }
      else {
        fVar52 = INFINITY;
      }
    }
    else {
      fVar52 = -256.0;
    }
  }
  else {
    fVar52 = 0.0;
  }
  param_6[0x38] = fVar52;
  fVar52 = (*(float *)(lVar5 + 0x20) + *(float *)(lVar5 + 0x2c)) * 0.5;
  fVar53 = (*(float *)(lVar5 + 0x24) + *(float *)(lVar5 + 0x30)) * 0.5;
  fVar54 = (*(float *)(lVar5 + 0x28) + *(float *)(lVar5 + 0x34)) * 0.5;
  fVar55 = *(float *)(lVar5 + 0x2c) - fVar52;
  fVar58 = *(float *)(lVar5 + 0x30) - fVar53;
  fVar48 = *(float *)(lVar5 + 0x34) - fVar54;
  auVar47._0_4_ = fVar55 * ABS(fVar59);
  auVar47._4_4_ = fVar55 * ABS(fVar60);
  auVar47._8_4_ = fVar55 * ABS(fVar61);
  auVar47._12_4_ = fVar55 * ABS(fVar62);
  fVar71 = fVar53 * fVar63 + fVar52 * fVar59 + fVar54 * fVar67 + fVar71;
  fVar72 = fVar53 * fVar64 + fVar52 * fVar60 + fVar54 * fVar68 + fVar72;
  fVar73 = fVar53 * fVar65 + fVar52 * fVar61 + fVar54 * fVar69 + fVar73;
  fVar61 = fVar53 * fVar66 + fVar52 * fVar62 + fVar54 * fVar70 +
           fVar22 * 0.0 + fVar21 * 0.0 + fVar23 * 0.0 + 1.0;
  fVar52 = fVar58 * ABS(fVar63) + auVar47._0_4_ + fVar48 * ABS(fVar67);
  fVar53 = fVar58 * ABS(fVar64) + auVar47._4_4_ + fVar48 * ABS(fVar68);
  fVar54 = fVar58 * ABS(fVar65) + auVar47._8_4_ + fVar48 * ABS(fVar69);
  fVar60 = fVar58 * ABS(fVar66) + auVar47._12_4_ + fVar48 * ABS(fVar70);
  auVar56._0_8_ = CONCAT44(fVar72 - fVar53,fVar71 - fVar52) & 0x7fffffff7fffffff;
  auVar56._8_4_ = ABS(fVar73 - fVar54);
  auVar56._12_4_ = ABS(fVar61 - fVar60);
  auVar12._8_4_ = ABS(fVar54 + fVar73);
  auVar12._0_8_ = CONCAT44(fVar53 + fVar72,fVar52 + fVar71) & 0x7fffffff7fffffff;
  auVar12._12_4_ = ABS(fVar60 + fVar61);
  auVar45 = maxps(auVar56,auVar12);
  fVar52 = auVar45._0_4_ * auVar45._0_4_;
  fVar54 = auVar45._4_4_ * auVar45._4_4_;
  fVar61 = auVar45._8_4_ * auVar45._8_4_;
  fVar53 = fVar52 + fVar54;
  fVar60 = fVar61 + 0.0;
  fVar52 = fVar52 + fVar54;
  fVar61 = fVar61 + 0.0;
  auVar57._0_4_ = fVar53 + fVar60;
  auVar57._4_4_ = fVar52 + fVar61;
  auVar57._8_4_ = fVar53 + fVar60;
  auVar57._12_4_ = fVar52 + fVar61;
  auVar45 = rsqrtps(auVar47,auVar57);
  fVar52 = auVar45._0_4_;
  param_6[0x3d] =
       (uint)(((0.0 - (fVar52 * fVar52 * auVar57._0_4_ - 1.0)) * fVar52 * 0.5 + fVar52) *
             auVar57._0_4_) & -(uint)(1.1754944e-38 <= auVar57._0_4_);
  *(undefined8 *)(param_6 + 0x3e) = *(undefined8 *)(lVar5 + 0x38);
  param_6[0x40] = *(undefined4 *)(lVar5 + 0x40);
  param_6[0x41] = 1.0 / *(float *)(lVar5 + 0x44);
  uVar35 = (*(uint *)(lVar5 + 0x1c) >> 10 ^ param_6[0x8a]) & 4 ^ param_6[0x8a];
  param_6[0x8a] = uVar35;
  cStack_1c7 = *(char *)((longlong)_DAT_141a13dc8 * 0x14 + 0x141485f80);
  if ((((cStack_1c7 != '\0') || ((*(uint *)(lVar5 + 0x1c) & _DAT_141805dfc & 0x3ffff) == 0)) ||
      ((*pbStack_1b0 & 2) == 0)) || (*(float *)(lVar32 + 0x840) <= 0.0)) {
    uVar29 = 0;
  }
  else {
    uVar29 = 8;
  }
  param_6[0x8a] = uVar35 & 0xfffffff7 | uVar29;
  param_6[0x8a] = (*(byte *)(lStack_198 + 0x2d) & 1) << 4 | uVar35 & 0xffffffc7 | uVar29;
  uVar39 = func_0x0001407e0a70(&DAT_141a0be98);
  param_6[0x73] = uVar39;
  uVar39 = func_0x0001407e0a70(&DAT_141a0be98);
  param_6[0x5d] = uVar39;
  uVar39 = func_0x0001407e0a70(&DAT_141a0be98);
  param_6[0x61] = uVar39;
  if ((*(longlong *)(lVar3 + 0xb0) == 0) || (cVar27 = func_0x0001407e21c0(), cVar27 == '\0')) {
    bVar24 = false;
  }
  else {
    bVar24 = true;
  }
  if ((*(longlong *)(lVar3 + 0xb8) == 0) || (cVar27 = func_0x0001407e21c0(), cVar27 == '\0')) {
    bVar25 = false;
  }
  else {
    bVar25 = true;
  }
  if (bVar24) {
    uVar39 = FUN_1407e1ff0(*(undefined8 *)(lVar3 + 0xb0));
    param_6[0x5d] = uVar39;
  }
  if (bVar25) {
    uVar39 = FUN_1407e1ff0(*(undefined8 *)(lVar3 + 0xb8));
    param_6[0x61] = uVar39;
  }
  param_6[0x65] = iStack_1a8;
  param_6[0x84] = (int)(((longlong)puStack_190 - *(longlong *)(param_1 + 0x30c0)) / 0x30);
  if ((*pbVar26 & 2) == 0) {
    uVar39 = 0xffffffff;
  }
  else {
    uVar39 = *(undefined4 *)(puStack_190 + 4);
  }
  param_6[0x85] = uVar39;
  *(undefined4 *)
   ((((longlong)puStack_190 - *(longlong *)(param_1 + 0x30c0)) / 0x30) * 0x34 +
   *(longlong *)(param_1 + 0x30d0 + (ulonglong)(_DAT_1419f1a50 & 1) * 8)) = *puStack_188;
  if ((*pbVar26 & 4) == 0) {
    iVar38 = *(int *)(*(longlong *)(lVar3 + 0x98) + lStack_180 * 4);
    lVar32 = lVar3 + 0xc0;
  }
  else {
    iVar38 = *(int *)(param_1 + 0x3150);
    lVar32 = param_1 + 0x3130;
    *(int *)(param_1 + 0x3150) = iVar38 + iStack_1a8;
  }
  uVar39 = FUN_1407e20b0(lVar32);
  param_6[0x66] = uVar39;
  param_6[0x6a] = iVar38;
  if ((((*pbVar26 & 4) != 0) || (cStack_1c8 != '\0')) || (uVar35 = 0, cStack_1c7 != '\0')) {
    uVar35 = 2;
  }
  uVar29 = param_6[0x8a];
  param_6[0x8a] = uVar29 & 0xfffffffd | uVar35;
  lVar32 = *(longlong *)(lVar3 + 0x10);
  if (*(int *)(lVar32 + 0x4e8) < 0x21) {
    param_6[0x8a] = uVar29 & 0xfffffffc | uVar35;
    if (0 < *(int *)(lVar32 + 0x4e8)) {
      uVar28 = **(undefined4 **)(lVar32 + 0x4f0);
    }
    param_6[0x6e] = uVar28;
    uVar28 = func_0x0001407e0a70(&DAT_141a0be98);
    param_6[0x6f] = uVar28;
  }
  else {
    lVar4 = *(longlong *)(lVar32 + 0x2f0);
    uVar35 = *(int *)(lVar32 + 0x4e8) + 0x1f;
    uVar35 = (int)((uVar35 & 0xffffffe0) + ((int)uVar35 >> 0x1f & 0x1fU)) >> 5;
    if (*(uint *)(lVar4 + 0x1c) != _DAT_1419f1a50) {
      uVar30 = func_0x0001404da5f0(uVar35 * 4,4);
      func_0x000140d1be2e(uVar30,*(undefined8 *)(lVar32 + 0x4f0),(ulonglong)uVar35 * 4);
      *(undefined8 *)(lVar4 + 0x20) = uVar30;
      *(uint *)(lVar4 + 0x1c) = _DAT_1419f1a50;
    }
    param_6[0x8a] = param_6[0x8a] | 1;
    param_6[0x6e] = 0;
    uVar30 = *(undefined8 *)(lVar4 + 0x20);
    lVar32 = func_0x0001407e2bb0(param_1 + 0x3158);
    func_0x000140d1be2e(lVar32 + (longlong)*(int *)(param_1 + 0x3178) * 4,uVar30,
                        (ulonglong)uVar35 * 4);
    uVar28 = FUN_1407e1ff0(param_1 + 0x3158);
    param_6[0x6f] = uVar28;
    param_6[0x6b] = *(undefined4 *)(param_1 + 0x3178);
    *(int *)(param_1 + 0x3178) = *(int *)(param_1 + 0x3178) + uVar35;
  }
  param_6[0x6c] = *(undefined4 *)(lVar3 + 0x120);
  param_6[0x6d] = *(undefined4 *)(lVar3 + 0x124);
  FUN_140d199e0(uStack_e8 ^ (ulonglong)auStack_1e8);
  return;
}

