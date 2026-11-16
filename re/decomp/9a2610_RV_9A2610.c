// RV_9A2610 @ 1409a2610

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void RV_9A2610(ulonglong param_1,float *param_2,int param_3,uint param_4,longlong param_5,
              float *param_6)

{
  uint *puVar1;
  float fVar2;
  byte bVar3;
  char cVar4;
  int iVar5;
  uint uVar6;
  uint uVar7;
  uint uVar8;
  undefined4 uVar9;
  ulonglong uVar10;
  uint uVar11;
  ulonglong uVar12;
  byte bVar13;
  float fVar23;
  float fVar24;
  float fVar25;
  undefined1 auVar14 [16];
  undefined1 auVar15 [16];
  undefined1 auVar16 [16];
  undefined1 auVar17 [16];
  undefined1 auVar18 [16];
  undefined1 auVar19 [16];
  undefined1 auVar20 [16];
  undefined1 auVar21 [16];
  undefined1 auVar22 [16];
  undefined1 auVar26 [16];
  float fVar29;
  float fVar30;
  undefined1 auVar27 [16];
  undefined1 auVar28 [16];
  float fVar31;
  float fVar32;
  float fVar33;
  float fVar34;
  float fVar35;
  float fVar36;
  float fVar37;
  float fVar38;
  float fVar39;
  float fVar40;
  float fVar41;
  float fVar42;
  float fVar43;
  float fVar44;
  float fVar45;
  float fVar46;
  float fVar47;
  float fVar48;
  undefined1 auStack_a8 [32];
  float fStack_88;
  float fStack_84;
  float fStack_80;
  float fStack_7c;
  float fStack_78;
  float fStack_74;
  ulonglong uStack_70;
  
  uStack_70 = _DAT_141988190 ^ (ulonglong)auStack_a8;
  uVar10 = uStack_70;
  uVar12 = param_1;
  if ((param_4 & 1) != 0) {
    if (param_3 == 1) {
      fVar33 = *(float *)(param_1 + 0x430);
      fVar34 = *(float *)(param_1 + 0x434);
      fVar35 = *(float *)(param_1 + 0x438);
      fVar36 = *(float *)(param_1 + 0x43c);
      fVar37 = *(float *)(param_1 + 0x440);
      fVar38 = *(float *)(param_1 + 0x444);
      fVar39 = *(float *)(param_1 + 0x448);
      fVar40 = *(float *)(param_1 + 0x44c);
      fVar41 = *(float *)(param_1 + 0x450);
      fVar42 = *(float *)(param_1 + 0x454);
      fVar43 = *(float *)(param_1 + 0x458);
      fVar44 = *(float *)(param_1 + 0x45c);
      fVar45 = *(float *)(param_1 + 0x460);
      fVar46 = *(float *)(param_1 + 0x464);
      fVar47 = *(float *)(param_1 + 0x468);
      fVar48 = *(float *)(param_1 + 0x46c);
    }
    else {
      fVar33 = *(float *)(param_1 + 0x240);
      fVar34 = *(float *)(param_1 + 0x244);
      fVar35 = *(float *)(param_1 + 0x248);
      fVar36 = *(float *)(param_1 + 0x24c);
      fVar37 = *(float *)(param_1 + 0x250);
      fVar38 = *(float *)(param_1 + 0x254);
      fVar39 = *(float *)(param_1 + 600);
      fVar40 = *(float *)(param_1 + 0x25c);
      fVar41 = *(float *)(param_1 + 0x260);
      fVar42 = *(float *)(param_1 + 0x264);
      fVar43 = *(float *)(param_1 + 0x268);
      fVar44 = *(float *)(param_1 + 0x26c);
      fVar45 = *(float *)(param_1 + 0x270);
      fVar46 = *(float *)(param_1 + 0x274);
      fVar47 = *(float *)(param_1 + 0x278);
      fVar48 = *(float *)(param_1 + 0x27c);
    }
    fVar2 = *param_2;
    auVar26._4_4_ = -(uint)(param_2[1] == 0.0);
    auVar26._0_4_ = -(uint)(fVar2 == 0.0);
    auVar26._8_4_ = -(uint)(param_2[2] == 0.0);
    auVar26._12_4_ = -(uint)(param_2[3] == 0.0);
    iVar5 = movmskps((int)uStack_70,auVar26);
    if (iVar5 != 0xf) {
      fVar31 = fVar34 * 0.0;
      fVar32 = fVar34 * 0.0;
      fVar23 = fVar33 * 0.0;
      fVar24 = fVar33 * 0.0;
      fVar25 = fVar33 * 0.0;
      fVar29 = fVar35 * 0.0;
      fVar30 = fVar39 * 0.0;
      fVar33 = fVar34 * 0.0 + fVar33 * 1.0 + fVar35 * 0.0 + fVar36 * 0.0;
      fVar34 = fVar34 * 1.0 + fVar23 + fVar35 * 0.0 + fVar36 * 0.0;
      fVar35 = fVar31 + fVar24 + fVar35 * 1.0 + fVar36 * fVar2;
      fVar36 = fVar32 + fVar25 + fVar29 + fVar36 * 1.0;
      fVar31 = fVar38 * 0.0;
      fVar32 = fVar38 * 0.0;
      fVar23 = fVar37 * 0.0;
      fVar24 = fVar37 * 0.0;
      fVar25 = fVar37 * 0.0;
      fVar29 = fVar43 * 0.0;
      fVar37 = fVar38 * 0.0 + fVar37 * 1.0 + fVar39 * 0.0 + fVar40 * 0.0;
      fVar38 = fVar38 * 1.0 + fVar23 + fVar39 * 0.0 + fVar40 * 0.0;
      fVar39 = fVar31 + fVar24 + fVar39 * 1.0 + fVar40 * fVar2;
      fVar40 = fVar32 + fVar25 + fVar30 + fVar40 * 1.0;
      fVar31 = fVar42 * 0.0;
      fVar32 = fVar42 * 0.0;
      fVar23 = fVar41 * 0.0;
      fVar24 = fVar41 * 0.0;
      fVar25 = fVar41 * 0.0;
      fVar30 = fVar47 * 0.0;
      fVar41 = fVar42 * 0.0 + fVar41 * 1.0 + fVar43 * 0.0 + fVar44 * 0.0;
      fVar42 = fVar42 * 1.0 + fVar23 + fVar43 * 0.0 + fVar44 * 0.0;
      fVar43 = fVar31 + fVar24 + fVar43 * 1.0 + fVar44 * fVar2;
      fVar44 = fVar32 + fVar25 + fVar29 + fVar44 * 1.0;
      fVar29 = fVar46 * 0.0;
      fVar31 = fVar46 * 0.0;
      fVar23 = fVar45 * 0.0;
      fVar24 = fVar45 * 0.0;
      fVar25 = fVar45 * 0.0;
      fVar45 = fVar46 * 0.0 + fVar45 * 1.0 + fVar47 * 0.0 + fVar48 * 0.0;
      fVar46 = fVar46 * 1.0 + fVar23 + fVar47 * 0.0 + fVar48 * 0.0;
      fVar47 = fVar29 + fVar24 + fVar47 * 1.0 + fVar48 * fVar2;
      fVar48 = fVar31 + fVar25 + fVar30 + fVar48 * 1.0;
    }
    auVar14._4_4_ = -(uint)(param_6[9] == fVar42);
    auVar14._0_4_ = -(uint)(param_6[8] == fVar41);
    auVar14._8_4_ = -(uint)(param_6[10] == fVar43);
    auVar14._12_4_ = -(uint)(param_6[0xb] == fVar44);
    uVar11 = movmskps((int)param_1,auVar14);
    auVar15._4_4_ = -(uint)(param_6[0xd] == fVar46);
    auVar15._0_4_ = -(uint)(param_6[0xc] == fVar45);
    auVar15._8_4_ = -(uint)(param_6[0xe] == fVar47);
    auVar15._12_4_ = -(uint)(param_6[0xf] == fVar48);
    auVar27._4_4_ = -(uint)(param_6[1] == fVar34);
    auVar27._0_4_ = -(uint)(*param_6 == fVar33);
    auVar27._8_4_ = -(uint)(param_6[2] == fVar35);
    auVar27._12_4_ = -(uint)(param_6[3] == fVar36);
    uVar6 = movmskps(iVar5,auVar27);
    *param_6 = fVar33;
    param_6[1] = fVar34;
    param_6[2] = fVar35;
    param_6[3] = fVar36;
    param_6[8] = fVar41;
    param_6[9] = fVar42;
    param_6[10] = fVar43;
    param_6[0xb] = fVar44;
    param_6[0xc] = fVar45;
    param_6[0xd] = fVar46;
    param_6[0xe] = fVar47;
    param_6[0xf] = fVar48;
    uVar7 = movmskps(uVar6,auVar15);
    auVar16._4_4_ = -(uint)(fVar38 == param_6[5]);
    auVar16._0_4_ = -(uint)(fVar37 == param_6[4]);
    auVar16._8_4_ = -(uint)(fVar39 == param_6[6]);
    auVar16._12_4_ = -(uint)(fVar40 == param_6[7]);
    param_6[4] = fVar37;
    param_6[5] = fVar38;
    param_6[6] = fVar39;
    param_6[7] = fVar40;
    uVar8 = movmskps(uVar7,auVar16);
    uVar6 = uVar11 & uVar6 & uVar7 & uVar8;
    uVar12 = (ulonglong)uVar6;
    uVar10 = (ulonglong)CONCAT31((int3)(uVar8 >> 8),uVar6 != 0xf);
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | uVar6 != 0xf;
  }
  if ((param_4 >> 0x10 & 1) != 0) {
    fVar33 = *(float *)(param_1 + 0x340);
    fVar34 = *(float *)(param_1 + 0x344);
    fVar35 = *(float *)(param_1 + 0x348);
    fVar36 = *(float *)(param_1 + 0x34c);
    fVar37 = *(float *)(param_1 + 0x370);
    fVar38 = *(float *)(param_1 + 0x374);
    fVar39 = *(float *)(param_1 + 0x378);
    fVar40 = *(float *)(param_1 + 0x37c);
    auVar28._4_4_ = -(uint)(fVar34 == param_6[0x11]);
    auVar28._0_4_ = -(uint)(fVar33 == param_6[0x10]);
    auVar28._8_4_ = -(uint)(fVar35 == param_6[0x12]);
    auVar28._12_4_ = -(uint)(fVar36 == param_6[0x13]);
    fVar41 = *(float *)(param_1 + 0x350);
    fVar42 = *(float *)(param_1 + 0x354);
    fVar43 = *(float *)(param_1 + 0x358);
    fVar44 = *(float *)(param_1 + 0x35c);
    auVar17._4_4_ = -(uint)(fVar38 == param_6[0x1d]);
    auVar17._0_4_ = -(uint)(fVar37 == param_6[0x1c]);
    auVar17._8_4_ = -(uint)(fVar39 == param_6[0x1e]);
    auVar17._12_4_ = -(uint)(fVar40 == param_6[0x1f]);
    fVar45 = *(float *)(param_1 + 0x360);
    fVar46 = *(float *)(param_1 + 0x364);
    fVar47 = *(float *)(param_1 + 0x368);
    fVar48 = *(float *)(param_1 + 0x36c);
    uVar11 = movmskps((int)uVar12,auVar17);
    auVar18._4_4_ = -(uint)(fVar42 == param_6[0x15]);
    auVar18._0_4_ = -(uint)(fVar41 == param_6[0x14]);
    auVar18._8_4_ = -(uint)(fVar43 == param_6[0x16]);
    auVar18._12_4_ = -(uint)(fVar44 == param_6[0x17]);
    uVar6 = movmskps((int)uVar10,auVar28);
    uVar7 = movmskps(uVar6,auVar18);
    auVar19._4_4_ = -(uint)(param_6[0x19] == fVar46);
    auVar19._0_4_ = -(uint)(param_6[0x18] == fVar45);
    auVar19._8_4_ = -(uint)(param_6[0x1a] == fVar47);
    auVar19._12_4_ = -(uint)(param_6[0x1b] == fVar48);
    uVar8 = movmskps(uVar7,auVar19);
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | (uVar11 & uVar6 & uVar7 & uVar8) != 0xf;
    param_6[0x10] = fVar33;
    param_6[0x11] = fVar34;
    param_6[0x12] = fVar35;
    param_6[0x13] = fVar36;
    param_6[0x14] = fVar41;
    param_6[0x15] = fVar42;
    param_6[0x16] = fVar43;
    param_6[0x17] = fVar44;
    param_6[0x18] = fVar45;
    param_6[0x19] = fVar46;
    param_6[0x1a] = fVar47;
    param_6[0x1b] = fVar48;
    param_6[0x1c] = fVar37;
    param_6[0x1d] = fVar38;
    param_6[0x1e] = fVar39;
    param_6[0x1f] = fVar40;
  }
  if ((param_4 & 2) != 0) {
    uVar9 = func_0x0001407e4bb0(param_5,&fStack_80);
    fVar36 = (fStack_78 - fStack_80) * 0.5;
    fVar34 = (fStack_74 - fStack_7c) * -0.5;
    fVar35 = (fStack_78 + fStack_80) * 0.5;
    fVar33 = (fStack_74 + fStack_7c) * 0.5;
    auVar20._4_4_ = -(uint)(param_6[0x21] == fVar34);
    auVar20._0_4_ = -(uint)(param_6[0x20] == fVar36);
    auVar20._8_4_ = -(uint)(param_6[0x22] == fVar35);
    auVar20._12_4_ = -(uint)(param_6[0x23] == fVar33);
    iVar5 = movmskps(uVar9,auVar20);
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | iVar5 != 0xf;
    param_6[0x20] = fVar36;
    param_6[0x21] = fVar34;
    param_6[0x22] = fVar35;
    param_6[0x23] = fVar33;
  }
  fVar33 = 1.0;
  if ((param_4 >> 0xc & 1) != 0) {
    puVar1 = *(uint **)(param_5 + 0x2940);
    uVar6 = 1;
    uVar7 = 1;
    if (puVar1 != (uint *)0x0) {
      uVar6 = *puVar1;
      uVar7 = puVar1[1];
    }
    *(byte *)(param_6 + 0x52) =
         *(byte *)(param_6 + 0x52) |
         (1.0 / (float)uVar6 != param_6[0x28] || 1.0 / (float)uVar7 != param_6[0x29]);
    param_6[0x28] = 1.0 / (float)uVar6;
    param_6[0x29] = 1.0 / (float)uVar7;
  }
  if ((param_4 >> 0xd & 1) == 0) {
    bVar13 = *(byte *)(param_6 + 0x52);
  }
  else {
    uVar6 = *(int *)(param_5 + 0x2954) - *(int *)(param_5 + 0x294c);
    fVar34 = 1.0 / (float)(uint)(*(int *)(param_5 + 0x2950) - *(int *)(param_5 + 0x2948));
    fStack_80 = fVar34 + fVar34;
    fStack_74 = 1.0 / (float)uVar6;
    fStack_78 = -((float)(uint)(*(int *)(param_5 + 0x2948) + *(int *)(param_5 + 0x2950)) * fVar34);
    fStack_7c = fStack_74 * -2.0;
    fStack_74 = (float)(uint)(*(int *)(param_5 + 0x294c) + *(int *)(param_5 + 0x2954)) * fStack_74;
    auVar21._4_4_ = -(uint)(param_6[0x25] == fStack_7c);
    auVar21._0_4_ = -(uint)(param_6[0x24] == fStack_80);
    auVar21._8_4_ = -(uint)(param_6[0x26] == fStack_78);
    auVar21._12_4_ = -(uint)(param_6[0x27] == fStack_74);
    iVar5 = movmskps(uVar6,auVar21);
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | iVar5 != 0xf;
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x24] = fStack_80;
    param_6[0x25] = fStack_7c;
    param_6[0x26] = fStack_78;
    param_6[0x27] = fStack_74;
  }
  if ((param_4 & 4) != 0) {
    fVar35 = (float)(uint)(*(int *)(param_5 + 0x2950) - *(int *)(param_5 + 0x2948)) * 0.015625;
    fVar36 = (float)(uint)(*(int *)(param_5 + 0x2954) - *(int *)(param_5 + 0x294c)) * 0.015625;
    uVar9 = func_0x0001407e4bb0(param_5,&fStack_80);
    fVar34 = *(float *)(param_1 + 0x69c) - *(float *)(param_1 + 0x694);
    fVar37 = fStack_80 * fVar35;
    if (fVar34 <= 1e-06) {
      fVar34 = 1e-06;
    }
    fVar38 = fStack_74 * fVar36;
    fVar34 = (fStack_78 * fVar35 - fVar37) / fVar34;
    fVar35 = *(float *)(param_1 + 0x6a0) - *(float *)(param_1 + 0x698);
    if (fVar35 <= 1e-06) {
      fVar35 = 1e-06;
    }
    fVar35 = (fStack_7c * fVar36 - fVar38) / fVar35;
    fVar37 = fVar37 - fVar34 * *(float *)(param_1 + 0x694);
    fVar38 = fVar38 - fVar35 * *(float *)(param_1 + 0x698);
    auVar22._4_4_ = -(uint)(param_6[0x31] == fVar35);
    auVar22._0_4_ = -(uint)(param_6[0x30] == fVar34);
    auVar22._8_4_ = -(uint)(param_6[0x32] == fVar37);
    auVar22._12_4_ = -(uint)(param_6[0x33] == fVar38);
    iVar5 = movmskps(uVar9,auVar22);
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | iVar5 != 0xf;
    bVar13 = *(byte *)(param_6 + 0x52);
    *(ulonglong *)(param_6 + 0x30) = CONCAT44(fVar35,fVar34);
    *(ulonglong *)(param_6 + 0x32) = CONCAT44(fVar38,fVar37);
  }
  if ((param_4 >> 0xe & 1) != 0) {
    fVar34 = (float)func_0x0001409b7890();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar34 != param_6[0x3f];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x3f] = fVar34;
  }
  fVar34 = 0.0;
  if ((param_4 & 8) != 0) {
    fStack_80 = 0.0;
    fStack_7c = 0.0;
    fStack_78 = 0.0;
    if (param_3 == 1) {
      fStack_80 = *(float *)(param_1 + 0x550);
      fStack_7c = *(float *)(param_1 + 0x554);
      fStack_78 = *(float *)(param_1 + 0x558);
    }
    bVar13 = bVar13 | (fStack_80 != param_6[0x34] || fStack_78 != param_6[0x36]) |
             fStack_7c != param_6[0x35];
    *(byte *)(param_6 + 0x52) = bVar13;
    *(ulonglong *)(param_6 + 0x34) = CONCAT44(fStack_7c,fStack_80);
    param_6[0x36] = fStack_78;
  }
  if ((param_4 & 0x10) != 0) {
    fVar35 = (float)func_0x0001407cb1c0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x37];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x37] = fVar35;
  }
  if ((param_4 & 0x20) != 0) {
    fVar35 = (float)func_0x0001407cb1f0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x38];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x38] = fVar35;
  }
  if ((param_4 & 0x40) != 0) {
    fVar35 = (float)func_0x0001407cb1d0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x39];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x39] = fVar35;
  }
  if ((char)param_4 < '\0') {
    fVar35 = (float)func_0x0001407cb1d0(0x14179fb10);
    fVar36 = (float)func_0x0001407cadb0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 * fVar36 != param_6[0x3a];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x3a] = fVar35 * fVar36;
  }
  if ((param_4 >> 8 & 1) != 0) {
    fVar35 = (float)func_0x0001407cb1d0(0x14179fb10);
    fVar36 = (float)func_0x0001407cada0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 * fVar36 != param_6[0x3b];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x3b] = fVar35 * fVar36;
  }
  if ((param_4 >> 9 & 1) != 0) {
    fVar35 = (float)func_0x0001407cb1e0();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x3c];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x3c] = fVar35;
  }
  if ((param_4 & 0xc00) != 0) {
    FUN_1407c9e90(param_1,&fStack_84);
    if ((param_4 >> 10 & 1) == 0) {
      bVar13 = *(byte *)(param_6 + 0x52);
    }
    else {
      *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fStack_88 != param_6[0x3d];
      bVar13 = *(byte *)(param_6 + 0x52);
      param_6[0x3d] = fStack_88;
    }
    if ((param_4 >> 0xb & 1) != 0) {
      bVar13 = fStack_84 != param_6[0x3e] | bVar13;
      *(byte *)(param_6 + 0x52) = bVar13;
      param_6[0x3e] = fStack_84;
    }
  }
  if ((param_4 >> 0xf & 1) != 0) {
    fVar35 = (float)func_0x0001409b7980();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x40];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x40] = fVar35;
  }
  fVar35 = _DAT_143394190;
  if ((param_4 >> 0x11 & 1) != 0) {
    bVar13 = _DAT_143394190 != param_6[0x41] | bVar13;
    *(byte *)(param_6 + 0x52) = bVar13;
    param_6[0x41] = fVar35;
  }
  if ((param_4 >> 0x13 & 1) != 0) {
    fVar35 = *(float *)(param_1 + 0x828);
    fVar36 = *(float *)(param_1 + 0x82c);
    if ((fVar35 == param_6[0x2a]) && (fVar36 == param_6[0x2b])) {
      bVar3 = 0;
    }
    else {
      bVar3 = 1;
    }
    *(byte *)(param_6 + 0x52) = bVar3 | bVar13;
    param_6[0x2a] = fVar35;
    param_6[0x2b] = fVar36;
    bVar13 = *(byte *)(param_6 + 0x52);
  }
  if ((param_4 >> 0x14 & 1) != 0) {
    fVar35 = *(float *)(param_1 + 0x830);
    fVar36 = *(float *)(param_1 + 0x834);
    fVar37 = *(float *)(param_1 + 0x838);
    fVar38 = *(float *)(param_1 + 0x83c);
    if ((((fVar35 == param_6[0x2c]) && (fVar36 == param_6[0x2d])) && (fVar37 == param_6[0x2e])) &&
       (fVar38 == param_6[0x2f])) {
      bVar3 = 0;
    }
    else {
      bVar3 = 1;
    }
    bVar13 = bVar3 | bVar13;
    *(byte *)(param_6 + 0x52) = bVar13;
    param_6[0x2c] = fVar35;
    param_6[0x2d] = fVar36;
    param_6[0x2e] = fVar37;
    param_6[0x2f] = fVar38;
  }
  fVar35 = _DAT_14148a3f8;
  if ((param_4 >> 0x17 & 1) != 0) {
    bVar13 = _DAT_14148a3f8 != param_6[0x46] | bVar13;
    *(byte *)(param_6 + 0x52) = bVar13;
    param_6[0x46] = fVar35;
  }
  if ((param_4 >> 0x15 & 1) != 0) {
    fVar35 = (float)func_0x000140667400();
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x47];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x47] = fVar35;
  }
  if ((param_4 >> 0x18 & 1) != 0) {
    fVar35 = (float)func_0x000140d1bf12((float)(_DAT_1419f1a50 & 0xfff) * 0.033333335);
    cVar4 = FUN_140612e80();
    if (cVar4 == '\0') {
      fVar35 = 0.0;
    }
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar35 != param_6[0x43];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x43] = fVar35;
  }
  if ((param_4 >> 0x19 & 1) != 0) {
    cVar4 = FUN_140612e80();
    if (cVar4 == '\0') {
      fVar33 = 0.0;
    }
    else {
      fVar34 = -455.1111;
    }
    if ((fVar34 == param_6[0x44]) && (fVar33 == param_6[0x45])) {
      bVar13 = 0;
    }
    else {
      bVar13 = 1;
    }
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | bVar13;
    param_6[0x44] = fVar34;
    param_6[0x45] = fVar33;
    bVar13 = *(byte *)(param_6 + 0x52);
  }
  fVar33 = _DAT_143395eb0;
  if ((param_4 >> 0x1a & 1) != 0) {
    *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | _DAT_143395eb0 != param_6[0x48];
    bVar13 = *(byte *)(param_6 + 0x52);
    param_6[0x48] = fVar33;
  }
  if ((param_4 >> 0x1b & 1) != 0) {
    fVar33 = *(float *)(_DAT_141edbcc0 + 0x550) - *(float *)(param_1 + 0x550);
    fVar34 = *(float *)(_DAT_141edbcc0 + 0x554) - *(float *)(param_1 + 0x554);
    fVar35 = *(float *)(_DAT_141edbcc0 + 0x558) - *(float *)(param_1 + 0x558);
    *(byte *)(param_6 + 0x52) =
         ((fVar33 != param_6[0x49] || fVar35 != param_6[0x4b]) || fVar34 != param_6[0x4a]) | bVar13;
    *(ulonglong *)(param_6 + 0x49) = CONCAT44(fVar34,fVar33);
    param_6[0x4b] = fVar35;
  }
  fVar33 = (float)FUN_1404da910(0x141a0ab50);
  *(byte *)(param_6 + 0x52) = *(byte *)(param_6 + 0x52) | fVar33 != param_6[0x42];
  param_6[0x42] = fVar33;
  FUN_140d199e0(uStack_70 ^ (ulonglong)auStack_a8);
  return;
}

