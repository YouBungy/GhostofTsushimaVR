// CamUser_673610 @ 140673610

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamUser_673610(longlong param_1)

{
  int *piVar1;
  longlong lVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  char cVar7;
  char cVar8;
  undefined1 uVar9;
  char cVar10;
  int iVar11;
  longlong *plVar12;
  float *pfVar13;
  longlong lVar14;
  longlong lVar15;
  undefined4 uVar16;
  float fVar17;
  float fVar18;
  float fVar19;
  uint uVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  undefined1 auStack_5d8 [32];
  float *pfStack_5b8;
  float *pfStack_5b0;
  float *pfStack_5a8;
  float *pfStack_5a0;
  float *pfStack_598;
  char cStack_588;
  uint auStack_584 [3];
  float fStack_578;
  float fStack_574;
  float fStack_570;
  float fStack_56c;
  undefined4 uStack_568;
  undefined4 uStack_564;
  undefined4 uStack_560;
  undefined4 uStack_55c;
  float fStack_540;
  longlong lStack_538;
  longlong lStack_530;
  undefined1 auStack_528 [848];
  float fStack_1d8;
  undefined4 uStack_1d4;
  float fStack_1d0;
  undefined4 uStack_1cc;
  float fStack_1c8;
  undefined4 uStack_1c4;
  float fStack_1c0;
  undefined4 uStack_1bc;
  undefined8 uStack_1b8;
  undefined8 uStack_1b0;
  float afStack_1a8 [4];
  undefined8 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  undefined8 uStack_180;
  float fStack_178;
  float fStack_174;
  float fStack_170;
  float fStack_16c;
  float fStack_168;
  float fStack_164;
  float fStack_160;
  float fStack_15c;
  float fStack_158;
  float fStack_154;
  float fStack_150;
  float fStack_14c;
  float fStack_148;
  float fStack_144;
  float fStack_140;
  float fStack_13c;
  float fStack_128;
  float fStack_124;
  float fStack_120;
  float fStack_11c;
  float fStack_118;
  float fStack_114;
  float fStack_110;
  float fStack_10c;
  float fStack_108;
  float fStack_104;
  float fStack_100;
  float fStack_fc;
  float fStack_f8;
  float fStack_f4;
  float fStack_f0;
  undefined4 uStack_ec;
  float fStack_e8;
  float fStack_e4;
  float fStack_e0;
  float fStack_d8;
  float fStack_d4;
  float fStack_d0;
  float fStack_c8;
  float fStack_c4;
  float fStack_c0;
  float afStack_a8 [16];
  ulonglong uStack_68;
  
  uStack_68 = _DAT_141988190 ^ (ulonglong)auStack_5d8;
  lVar2 = *(longlong *)(param_1 + 0x10);
  if ((*(int *)(lVar2 + 0x7d8) != 0) && (*(int *)(param_1 + 0x240) != 0)) {
    *(undefined4 *)(param_1 + 0x240) = 0;
    if (*(int *)(lVar2 + 0x7d8) == 1) {
      *(undefined4 *)(param_1 + 0xc4) = 1;
    }
    else if (*(int *)(lVar2 + 0x7d8) == 2) {
      *(undefined4 *)(param_1 + 0xc4) = 3;
      uVar16 = *(undefined4 *)(lVar2 + 0x7e4);
      uVar3 = *(undefined4 *)(lVar2 + 0x7e8);
      uVar4 = *(undefined4 *)(lVar2 + 0x7ec);
      *(undefined4 *)(param_1 + 0xf0) = *(undefined4 *)(lVar2 + 0x7e0);
      *(undefined4 *)(param_1 + 0xf4) = uVar16;
      *(undefined4 *)(param_1 + 0xf8) = uVar3;
      *(undefined4 *)(param_1 + 0xfc) = uVar4;
    }
  }
  plVar12 = *(longlong **)(lVar2 + 0x820);
  if ((((plVar12 != (longlong *)0x0) ||
       (plVar12 = *(longlong **)(lVar2 + 0x808), plVar12 != (longlong *)0x0)) &&
      (iVar11 = (**(code **)(*plVar12 + 0x20))(plVar12), iVar11 - 0xeU < 4)) &&
     (plVar12 = (longlong *)FUN_14088b7e0(plVar12[0x138]), plVar12 != (longlong *)0x0)) {
    func_0x0001406688f0(&fStack_578);
    (**(code **)*plVar12)(plVar12,&fStack_578);
    func_0x000140802820(lVar2);
    if (lStack_538 != 0) {
      FUN_14066db50(lStack_530);
      (**(code **)(*plVar12 + 8))(plVar12,lStack_530,&fStack_578);
      lVar14 = *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x820);
      if (lVar14 == 0) {
        lVar14 = *(longlong *)(*(longlong *)(param_1 + 0x10) + 0x808);
      }
      FUN_140979db0(lVar14 + 0x150,0,afStack_a8);
      lVar14 = param_1 + -0x290;
      FUN_140678650(lVar14);
      FUN_140677210(lVar14,lStack_530,&fStack_578);
      FUN_14067fad0(lVar14,lStack_530,&fStack_578);
      pfStack_5b8 = afStack_a8;
      FUN_140678000(lVar14,lStack_538,lStack_530,&fStack_578);
      FUN_14067f510(lVar14,lStack_538,lStack_530,&fStack_578);
      FUN_1406788f0(lVar14,_DAT_141489e08);
      FUN_140678c10(lVar14,lStack_530,&fStack_578);
      cStack_588 = DAT_141488218;
      if (DAT_141488218 == '\0') {
        pfStack_5b8 = &fStack_1d8;
        FUN_140679310(lVar14,lStack_538,lStack_530,auStack_584);
        fVar17 = fStack_1d8;
        uVar20 = auStack_584[0];
      }
      else {
        FUN_1405381e0(*(undefined8 *)(param_1 + 0x20),1,auStack_584,&fStack_1d8);
        if ((_DAT_1434c6f20 == 0) || (cVar7 = FUN_1408e7e90(), cVar7 == '\0')) {
          cVar7 = FUN_14051c460(0x141ce05a0);
          cVar8 = FUN_14051c4a0(0x141ce05a0);
        }
        else {
          cVar7 = FUN_14051c3e0(0x141ce05a0);
          cVar8 = FUN_14051c420(0x141ce05a0);
        }
        uVar20 = auStack_584[0];
        if (cVar7 != '\0') {
          uVar20 = auStack_584[0] ^ 0x80000000;
        }
        fVar17 = fStack_1d8;
        if (cVar8 != '\0') {
          fVar17 = -fStack_1d8;
        }
      }
      if (DAT_1433b461b == '\0') {
        uVar9 = FUN_14066e490(*(undefined1 *)(param_1 + 0x134),lStack_530 + 0x4c0,auStack_528);
      }
      else {
        uVar9 = 0;
      }
      *(undefined1 *)(param_1 + 0x134) = uVar9;
      cVar7 = *(char *)(param_1 + 0x220);
      cVar8 = FUN_14066e490(cVar7,lStack_530 + 0x7f8,auStack_528);
      cVar10 = FUN_14066e490(*(undefined1 *)(param_1 + 0x221),lStack_530 + 0x7e0,auStack_528);
      if (cVar8 != cVar7) {
        *(char *)(param_1 + 0x220) = cVar8;
        if (cVar8 == '\0') {
          *(undefined4 *)(param_1 + 0x1f0) = 0;
          *(undefined8 *)(param_1 + 0x1e0) = 0;
          *(undefined8 *)(param_1 + 0x1e8) = 0;
        }
        else {
          *(undefined8 *)(param_1 + 0x1e0) = *(undefined8 *)(param_1 + 0x1a0);
          *(undefined8 *)(param_1 + 0x1e8) = *(undefined8 *)(param_1 + 0x1a8);
          *(undefined4 *)(param_1 + 0x1f0) = *(undefined4 *)(param_1 + 0x1b0);
        }
      }
      if (cVar10 != *(char *)(param_1 + 0x221)) {
        *(char *)(param_1 + 0x221) = cVar10;
        if (cVar10 == '\0') {
          *(undefined4 *)(param_1 + 0x210) = 0;
          *(undefined8 *)(param_1 + 0x200) = 0;
          *(undefined8 *)(param_1 + 0x208) = 0;
        }
        else {
          *(undefined8 *)(param_1 + 0x200) = *(undefined8 *)(param_1 + 0x1c0);
          *(undefined8 *)(param_1 + 0x208) = *(undefined8 *)(param_1 + 0x1c8);
          *(undefined4 *)(param_1 + 0x210) = *(undefined4 *)(param_1 + 0x1d0);
        }
      }
      if (*(char *)(param_1 + 0x134) == '\0') {
        uVar16 = 0;
      }
      else {
        uVar16 = 0x3f800000;
      }
      pfStack_5b8 = (float *)0x0;
      lVar15 = 0x340;
      if (*(char *)(param_1 + 0x134) != '\0') {
        lVar15 = 0x330;
      }
      uVar16 = FUN_1404d0510(*(undefined4 *)(param_1 + 0x138),uVar16,_DAT_141489e08,
                             lVar15 + lStack_530);
      piVar1 = (int *)(param_1 + 0x160);
      *(undefined4 *)(param_1 + 0x138) = uVar16;
      FUN_1405773b0(0x141ebae48,piVar1,1);
      if ((*piVar1 != 0) || (*(int *)(param_1 + 0x164) != 0)) {
        lVar15 = *(longlong *)(param_1 + 0x198);
        uVar16 = *(undefined4 *)(lVar15 + 0x24);
        uVar3 = *(undefined4 *)(lVar15 + 0x28);
        uVar4 = *(undefined4 *)(lVar15 + 0x2c);
        *(undefined4 *)(param_1 + 0x140) = *(undefined4 *)(lVar15 + 0x20);
        *(undefined4 *)(param_1 + 0x144) = uVar16;
        *(undefined4 *)(param_1 + 0x148) = uVar3;
        *(undefined4 *)(param_1 + 0x14c) = uVar4;
        uVar5 = *(undefined8 *)(lVar15 + 0x30);
        uVar6 = *(undefined8 *)(lVar15 + 0x38);
        piVar1[0] = 0;
        piVar1[1] = 0;
        *(undefined4 *)(param_1 + 0x168) = 0;
        *(undefined8 *)(param_1 + 0x150) = uVar5;
        *(undefined8 *)(param_1 + 0x158) = uVar6;
        *(undefined4 *)(param_1 + 0x170) = 0xffffffff;
      }
      if (*(char *)(param_1 + 0x13c) != '\0') {
        if (_DAT_141edbcc0 != 0) {
          lVar15 = *(longlong *)(_DAT_141edbcc0 + 0x820);
          if (lVar15 == 0) {
            lVar15 = *(longlong *)(_DAT_141edbcc0 + 0x808);
          }
          func_0x00014093bbf0(lVar15,&uStack_1b8);
          pfStack_5b8 = (float *)(param_1 + 0x150);
          FUN_14066b210(&uStack_1b8,lStack_530 + 0x5e4,lVar15,param_1 + 0x140);
        }
        *(undefined1 *)(param_1 + 0x13c) = 0;
      }
      uStack_1b8 = *(undefined8 *)(param_1 + 0x50);
      uStack_1b0 = *(undefined8 *)(param_1 + 0x58);
      pfStack_598 = afStack_1a8;
      pfStack_5a0 = &fStack_1c8;
      pfStack_5a8 = (float *)CONCAT71(pfStack_5a8._1_7_,cStack_588);
      pfStack_5b8 = (float *)CONCAT44(pfStack_5b8._4_4_,uVar20);
      *(float *)(param_1 + 0x40) = fStack_578 + *(float *)(param_1 + 0x590);
      *(float *)(param_1 + 0x44) = fStack_574 + *(float *)(param_1 + 0x594);
      *(float *)(param_1 + 0x48) = fStack_570 + *(float *)(param_1 + 0x598);
      *(float *)(param_1 + 0x4c) = fStack_56c + *(float *)(param_1 + 0x59c);
      *(undefined4 *)(param_1 + 0x50) = uStack_568;
      *(undefined4 *)(param_1 + 0x54) = uStack_564;
      *(undefined4 *)(param_1 + 0x58) = uStack_560;
      *(undefined4 *)(param_1 + 0x5c) = uStack_55c;
      pfStack_5b0._0_4_ = fVar17;
      FUN_140679bb0(lVar14,lStack_538,lStack_530,&fStack_578);
      pfStack_598 = (float *)auStack_584;
      pfStack_5a0 = &fStack_1d8;
      pfStack_5a8 = (float *)CONCAT44(pfStack_5a8._4_4_,fVar17);
      pfStack_5b8 = (float *)&uStack_1b8;
      pfStack_5b0 = (float *)CONCAT44(pfStack_5b0._4_4_,uVar20);
      FUN_14067dcd0(lVar14,lStack_538,lStack_530,&fStack_578);
      fStack_1c8 = fStack_1d8;
      afStack_1a8[0] = (float)auStack_584[0];
      afStack_1a8[3] = afStack_1a8[1];
      if (_DAT_1414990d0 != 1) {
        if (*(int *)(param_1 + 0x4f8) == 0) {
          lVar15 = *(longlong *)(param_1 + 0x10);
          fVar17 = *(float *)(lVar15 + 0x130);
          fVar18 = *(float *)(lVar15 + 0x134);
          fVar19 = *(float *)(lVar15 + 0x138);
          fVar21 = *(float *)(lVar15 + 0x13c);
          pfVar13 = (float *)FUN_14093bc70(param_1 + 0x510,&uStack_198);
          uStack_1b8 = CONCAT44(pfVar13[1] - fVar18,*pfVar13 - fVar17);
          uStack_1b0 = CONCAT44(pfVar13[3] - fVar21,pfVar13[2] - fVar19);
          FUN_1407d9960(&fStack_1d8,&uStack_1b8);
          if (*(int *)(param_1 + 0x240) == 0) {
            fStack_1c8 = fStack_1d8;
            uStack_1c4 = uStack_1d4;
            fStack_1c0 = fStack_1d0;
            uStack_1bc = uStack_1cc;
            afStack_1a8[0] = 0.0;
            afStack_1a8[1] = 0.0;
            afStack_1a8[2] = 0.0;
            afStack_1a8[3] = 0.0;
          }
          else {
            pfStack_5a0 = afStack_1a8;
            pfStack_5a8 = &fStack_1c8;
            uStack_188 = 0;
            uStack_180 = 0;
            pfStack_5b0 = (float *)&uStack_188;
            pfStack_5b8 = &fStack_1d8;
            FUN_1404d3670(&UNK_14112ca68,_DAT_141489e08,param_1 + 0x60,param_1 + 0x70);
          }
        }
        if (*(char *)(param_1 + 0x280) != '\0') {
          lVar15 = *(longlong *)(param_1 + 0x10);
          fVar17 = *(float *)(lVar15 + 0x130);
          fVar18 = *(float *)(lVar15 + 0x134);
          fVar19 = *(float *)(lVar15 + 0x138);
          fVar21 = *(float *)(lVar15 + 0x13c);
          FUN_14093bc70(param_1 + 0x250,&uStack_188);
          fStack_178 = (float)uStack_188 - fVar17;
          fStack_174 = uStack_188._4_4_ - fVar18;
          fStack_170 = (float)uStack_180 - fVar19;
          fStack_16c = uStack_180._4_4_ - fVar21;
          FUN_1407d9960(&uStack_1b8,&fStack_178);
          if (*(int *)(param_1 + 0x240) == 0) {
            afStack_1a8[0] = 0.0;
            afStack_1a8[1] = 0.0;
            afStack_1a8[2] = 0.0;
            afStack_1a8[3] = 0.0;
            fStack_1c8 = (float)uStack_1b8;
            uStack_1c4 = uStack_1b8._4_4_;
            fStack_1c0 = (float)uStack_1b0;
            uStack_1bc = uStack_1b0._4_4_;
          }
          else {
            fStack_1d8 = *(float *)(param_1 + 0x244);
            pfStack_5a0 = afStack_1a8;
            pfStack_5a8 = &fStack_1c8;
            uStack_198 = 0;
            uStack_190 = 0;
            pfStack_5b0 = (float *)&uStack_198;
            uStack_1d4 = 0x3f800000;
            pfStack_5b8 = (float *)&uStack_1b8;
            FUN_1404d3670(&fStack_1d8,_DAT_141489e08,param_1 + 0x60,param_1 + 0x70);
          }
        }
      }
      pfStack_5b0 = afStack_a8;
      fStack_540 = fStack_540 * _DAT_141489df8;
      pfStack_5b8 = &fStack_578;
      *(float *)(param_1 + 0x70) = afStack_1a8[0];
      *(float *)(param_1 + 0x74) = afStack_1a8[1];
      *(float *)(param_1 + 0x78) = afStack_1a8[2];
      *(float *)(param_1 + 0x7c) = afStack_1a8[3];
      fStack_1c0 = fStack_540 + fStack_1c0;
      *(float *)(param_1 + 0x60) = fStack_1c8;
      *(undefined4 *)(param_1 + 100) = uStack_1c4;
      *(float *)(param_1 + 0x68) = fStack_1c0;
      *(undefined4 *)(param_1 + 0x6c) = uStack_1bc;
      FUN_140678e20(lVar14,1,lStack_538,lStack_530);
      FUN_140679630(lVar14,&fStack_578);
      cVar7 = func_0x000140a30ca0(lVar14);
      if (cVar7 != '\0') {
        uStack_198 = CONCAT44(*(float *)(param_1 + 0x104) + *(float *)(param_1 + 100),
                              *(float *)(param_1 + 0x100) + *(float *)(param_1 + 0x60));
        uStack_190 = CONCAT44(*(float *)(param_1 + 0x10c) + *(float *)(param_1 + 0x6c),
                              *(float *)(param_1 + 0x108) + *(float *)(param_1 + 0x68));
        FUN_140977c50(&fStack_168,&uStack_198);
        FUN_140977c50(&fStack_e8,param_1 + 0x580);
        fVar17 = *(float *)(param_1 + 0xa0) + *(float *)(param_1 + 0x80);
        fVar18 = *(float *)(param_1 + 0xa4) + *(float *)(param_1 + 0x84);
        fVar19 = *(float *)(param_1 + 0xa8) + *(float *)(param_1 + 0x88);
        fVar21 = fVar18 * fStack_158 + fVar17 * fStack_168 + fVar19 * fStack_148 +
                 *(float *)(param_1 + 0x40);
        fVar22 = fVar18 * fStack_154 + fVar17 * fStack_164 + fVar19 * fStack_144 +
                 *(float *)(param_1 + 0x44);
        fVar23 = fVar18 * fStack_150 + fVar17 * fStack_160 + fVar19 * fStack_140 +
                 *(float *)(param_1 + 0x48);
        uStack_198 = CONCAT44(fVar22,fVar21);
        uStack_190 = CONCAT44(fVar18 * fStack_14c + fVar17 * fStack_15c + fVar19 * fStack_13c +
                              *(float *)(param_1 + 0x4c),fVar23);
        func_0x000140665bc0(0x1433b40b0,*(undefined4 *)(param_1 + 0x57c),&uStack_198);
        fStack_1d8 = -3.4028235e+38;
        cVar7 = FUN_140662a40(0x1433b40b0,*(undefined4 *)(param_1 + 0x57c),&fStack_1d8);
        fStack_f0 = fVar23;
        if ((cVar7 != '\0') && (fVar23 <= fStack_1d8 + 35.0)) {
          fStack_f0 = fStack_1d8 + 35.0;
        }
        fStack_128 = fStack_e4 * fStack_158 + fStack_e8 * fStack_168 + fStack_e0 * fStack_148;
        fStack_124 = fStack_e4 * fStack_154 + fStack_e8 * fStack_164 + fStack_e0 * fStack_144;
        fStack_120 = fStack_e4 * fStack_150 + fStack_e8 * fStack_160 + fStack_e0 * fStack_140;
        fStack_11c = fStack_e4 * fStack_14c + fStack_e8 * fStack_15c + fStack_e0 * fStack_13c;
        fStack_118 = fStack_d4 * fStack_158 + fStack_d8 * fStack_168 + fStack_d0 * fStack_148;
        fStack_114 = fStack_d4 * fStack_154 + fStack_d8 * fStack_164 + fStack_d0 * fStack_144;
        fStack_110 = fStack_d4 * fStack_150 + fStack_d8 * fStack_160 + fStack_d0 * fStack_140;
        fStack_10c = fStack_d4 * fStack_14c + fStack_d8 * fStack_15c + fStack_d0 * fStack_13c;
        fStack_108 = fStack_c4 * fStack_158 + fStack_c8 * fStack_168 + fStack_c0 * fStack_148;
        fStack_104 = fStack_c4 * fStack_154 + fStack_c8 * fStack_164 + fStack_c0 * fStack_144;
        fStack_100 = fStack_c4 * fStack_150 + fStack_c8 * fStack_160 + fStack_c0 * fStack_140;
        fStack_fc = fStack_c4 * fStack_14c + fStack_c8 * fStack_15c + fStack_c0 * fStack_13c;
        uStack_ec = 0x3f800000;
        fStack_f8 = fVar21;
        fStack_f4 = fVar22;
        Cam_SetLocalMatrix(lVar2,&fStack_128);
        fVar17 = (float)func_0x000140d1bf2a(1.0 / *(float *)(param_1 + 0x5e0));
        Cam_SetFov(lVar2,fVar17 + fVar17);
        FUN_14067dfb0(lVar14,&fStack_128);
      }
      *(undefined4 *)(param_1 + 0x240) = 0xffffffff;
      FUN_140676cb0(param_1 + 0x290,0);
      FUN_140676cb0(param_1 + 0x2a8,0);
    }
  }
  FUN_140d199e0(uStack_68 ^ (ulonglong)auStack_5d8);
  return;
}

