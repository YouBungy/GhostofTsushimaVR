// CamUser_653D50 @ 140653d50

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamUser_653D50(longlong param_1,longlong param_2)

{
  undefined4 *puVar1;
  float *pfVar2;
  undefined1 auVar3 [16];
  undefined1 auVar4 [16];
  bool bVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  undefined8 uVar12;
  undefined8 uVar13;
  undefined8 uVar14;
  undefined8 uVar15;
  undefined8 uVar16;
  char cVar17;
  int iVar18;
  undefined4 uVar19;
  int iVar20;
  undefined8 *puVar21;
  float *pfVar22;
  ulonglong uVar23;
  uint uVar24;
  longlong lVar25;
  ulonglong uVar26;
  longlong *plVar27;
  undefined1 *puVar28;
  undefined1 *puVar29;
  uint uVar30;
  undefined1 *puVar31;
  undefined1 *puVar32;
  longlong lVar33;
  uint uVar34;
  undefined1 *puVar35;
  longlong lVar36;
  undefined4 *puVar37;
  undefined1 *puVar38;
  float fVar39;
  float fVar40;
  float extraout_XMM0_Da;
  float fVar41;
  float fVar42;
  float fVar43;
  float fVar44;
  float fVar45;
  float fVar46;
  undefined1 auStack_298 [32];
  undefined4 uStack_278;
  int iStack_268;
  uint uStack_264;
  uint uStack_260;
  longlong *plStack_258;
  undefined1 *puStack_250;
  undefined8 uStack_238;
  undefined8 uStack_230;
  undefined8 uStack_228;
  undefined8 uStack_220;
  undefined8 uStack_218;
  undefined8 uStack_210;
  undefined1 auStack_208 [128];
  int iStack_188;
  float afStack_180 [4];
  float fStack_170;
  int iStack_16c;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined4 auStack_158 [4];
  undefined4 uStack_148;
  undefined4 uStack_144;
  undefined4 uStack_140;
  undefined4 uStack_13c;
  undefined8 uStack_138;
  undefined8 uStack_130;
  int iStack_f8;
  ulonglong uStack_e8;
  
  lVar36 = _DAT_1433b3ea0;
  fVar39 = _DAT_141498848;
  iVar20 = _DAT_141498828;
  uStack_e8 = _DAT_141988190 ^ (ulonglong)auStack_298;
  if (*(char *)(param_1 + 0x1f0) == '\0') {
    if (0 < (int)*(uint *)(param_1 + 0x20)) {
      lVar36 = 0;
      uVar26 = (ulonglong)*(uint *)(param_1 + 0x20);
      do {
        FUN_140645aa0(*(longlong *)(param_1 + 0x18) + lVar36);
        lVar36 = lVar36 + 0x100;
        uVar26 = uVar26 - 1;
      } while (uVar26 != 0);
    }
    goto LAB_1406545da;
  }
  iVar18 = *(int *)(param_1 + 0x1c0);
  if (iVar18 == 3) {
    FUN_1406560c0(param_1);
    goto LAB_1406545da;
  }
  bVar5 = true;
  if (iVar18 == 0) {
    *(longlong *)(param_1 + 0x68) = _DAT_1433b3ea0;
    iVar18 = *(int *)((longlong)_DAT_141a13dc8 * 0x14 + 0x141485f88);
    iVar20 = func_0x0001404d53f0(0x1419f2400);
    iVar20 = iVar18 + 1 + iVar20;
    iStack_268 = iVar20;
    fVar39 = (float)func_0x00014065e480(lVar36);
    uStack_238 = *(undefined8 *)(lVar36 + 0x150);
    uStack_230 = *(undefined8 *)(lVar36 + 0x158);
    uStack_228 = *(undefined8 *)(lVar36 + 0x160);
    uStack_220 = *(undefined8 *)(lVar36 + 0x168);
    uStack_218 = *(undefined8 *)(lVar36 + 0x170);
    uStack_210 = *(undefined8 *)(lVar36 + 0x178);
    uStack_168 = *(undefined8 *)(lVar36 + 0x180);
    uStack_160 = *(undefined8 *)(lVar36 + 0x188);
    func_0x00014065d8b0(afStack_180 + 2);
    *(float *)(param_1 + 0x1e0) = afStack_180[2];
    *(float *)(param_1 + 0x1e4) = afStack_180[3];
    *(float *)(param_1 + 0x1e8) = fStack_170;
    *(int *)(param_1 + 0x1ec) = iStack_16c;
    *(undefined4 *)(param_1 + 0x30) = 2;
    if (((3 < iVar20) && (iVar18 = func_0x00014065d890(), iVar18 != 1)) &&
       (((_DAT_1414990d0 == 1 || (_DAT_143483090 != 0)) ||
        (((*(longlong *)(param_2 + 0x730) != 0 &&
          (*(char *)(*(longlong *)(param_2 + 0x730) + 0x2ac) != '\0')) &&
         (cVar17 = func_0x0001404d4f20(0x1419f2400), cVar17 == '\0')))))) {
      bVar5 = false;
    }
  }
  else {
    if ((iVar18 != 1) && (iVar18 != 2)) goto LAB_1406545da;
    iStack_268 = _DAT_141498828;
    uStack_168 = 0;
    uStack_160 = 0xbf800000;
    puVar21 = (undefined8 *)FUN_140977440(auStack_158,&uStack_168);
    uStack_238 = *puVar21;
    uStack_230 = puVar21[1];
    uStack_228 = puVar21[2];
    uStack_220 = puVar21[3];
    uStack_218 = puVar21[4];
    uStack_210 = puVar21[5];
    uStack_168 = puVar21[6];
    uStack_160 = puVar21[7];
    uVar19 = 8;
    if (*(int *)(param_1 + 0x1c0) == 2) {
      uVar19 = 0x200;
    }
    *(undefined4 *)(param_1 + 0x30) = uVar19;
  }
  pfVar22 = (float *)&UNK_14112afa8;
  do {
    fVar46 = *pfVar22;
    if (*(float *)(param_2 + 0x678) <= *pfVar22) break;
    pfVar22 = pfVar22 + 1;
    fVar46 = *(float *)(param_2 + 0x678);
  } while ((longlong)pfVar22 < 0x14112afb8);
  iStack_16c = *(int *)(param_1 + 0x100);
  if (0 < iStack_16c) {
    func_0x000140d1be2e(afStack_180 + 2,param_1 + 0xf4,(longlong)iStack_16c << 2);
  }
  iStack_f8 = *(int *)(param_1 + 0xf0);
  if (0 < iStack_f8) {
    func_0x000140d1be2e(auStack_158,param_1 + 0x90,(longlong)iStack_f8 << 4);
  }
  if (*(int *)(param_1 + 0x1c0) == 0) {
    iVar18 = func_0x0001404d53f0(0x1419f2400);
    if (iVar18 == 2) {
      uStack_148 = *(undefined4 *)(param_1 + 0xb0);
      uStack_144 = *(undefined4 *)(param_1 + 0xb4);
      uStack_140 = *(undefined4 *)(param_1 + 0xb8);
      uStack_13c = *(undefined4 *)(param_1 + 0xbc);
      uStack_138 = *(undefined8 *)(param_1 + 0xd0);
      uStack_130 = *(undefined8 *)(param_1 + 0xd8);
      afStack_180[2] = afStack_180[3] * 0.7692308;
    }
    iVar18 = func_0x0001404d53f0(0x1419f2400);
    if (iVar18 == 4) {
      fStack_170 = afStack_180[3];
      afStack_180[3] = afStack_180[2] * 2.0;
    }
  }
  iStack_188 = 0;
  fVar40 = 0.9 / fVar46;
  afStack_180[2] = afStack_180[2] * fVar40;
  afStack_180[3] = afStack_180[3] * fVar40;
  fStack_170 = fStack_170 * fVar40;
  if (bVar5) {
LAB_140654128:
    bVar5 = true;
  }
  else {
    FUN_1406557a0(param_1,param_2,410.0 / fVar46);
    FUN_14064df00(param_1,param_2,410.0 / fVar46,auStack_208);
    if (iStack_188 == 0) goto LAB_140654128;
  }
  puVar29 = (undefined1 *)(ulonglong)bVar5;
  plVar27 = (longlong *)(param_1 + 0x18);
  uVar24 = (uint)bVar5;
  uStack_260 = uVar24;
  plStack_258 = plVar27;
  FUN_140653680(plVar27,iVar20);
  fVar46 = 0.001;
  fVar40 = 0.001;
  fVar44 = 0.001;
  fVar42 = 0.001;
  uVar30 = (uint)bVar5;
  uVar26 = (ulonglong)uVar30;
  puVar32 = (undefined1 *)(ulonglong)uVar30;
  uStack_264 = uVar24;
  puStack_250 = puVar29;
  if ((longlong)puVar29 < (longlong)iVar20) {
    lVar36 = (ulonglong)uVar30 << 8;
    pfVar22 = afStack_180 + (longlong)puVar29;
    puVar37 = auStack_158 + (ulonglong)uVar30 * 4;
    do {
      lVar33 = *(longlong *)(param_1 + 0x18);
      uVar19 = *puVar37;
      uVar6 = puVar37[1];
      uVar7 = puVar37[2];
      uVar8 = puVar37[3];
      *(longlong *)(lVar36 + 0xa0 + lVar33) = param_1;
      *(uint *)(lVar36 + 0xa8 + lVar33) = uVar24;
      puVar1 = (undefined4 *)(lVar36 + 0x90 + lVar33);
      *puVar1 = uVar19;
      puVar1[1] = uVar6;
      puVar1[2] = uVar7;
      puVar1[3] = uVar8;
      fVar43 = 1.0;
      uStack_264 = uVar24;
      if (uVar24 == 0) {
        uVar23 = 1;
      }
      else {
        uVar23 = uVar26;
        if (1 < (longlong)uVar26) {
          fVar43 = (float)func_0x000140807ab0(param_2,*pfVar22);
        }
      }
      if ((int)uStack_264 < iStack_268 + -1) {
        uVar19 = func_0x000140807ab0(param_2,afStack_180[uVar23 + 1]);
        fVar45 = extraout_XMM0_Da;
      }
      else {
        lVar25 = *(longlong *)(lVar36 + 0xa0 + lVar33);
        if (*(longlong *)(lVar25 + 0x68) == 0) {
          pfVar2 = (float *)(lVar36 + 0x70 + lVar33);
          fVar45 = *pfVar2;
          fVar41 = pfVar2[1];
          auVar4._4_4_ = -(uint)(0.0 < fVar41 - fVar45);
          auVar4._0_4_ = -(uint)(0.0 < fVar41 - fVar45);
          auVar4._8_4_ = -(uint)(0.0 < fVar41 - fVar45);
          auVar4._12_4_ = -(uint)(0.0 < fVar41 - fVar45);
          iVar20 = movmskps((int)lVar25,auVar4);
          if (iVar20 != 0xf) {
            fVar41 = _DAT_141498844;
          }
        }
        else {
          fVar41 = (float)func_0x00014065e480();
        }
        fVar45 = (float)func_0x000140807ab0(param_2,fVar41);
        uVar19 = func_0x000140807ab0(param_2,fVar41 * 0.9);
      }
      pfVar2 = (float *)(lVar36 + 0x80 + lVar33);
      *pfVar2 = fVar45;
      pfVar2[1] = fVar43;
      pfVar2[2] = 1.0;
      pfVar2[3] = 1.0;
      if (fVar45 <= 0.0) {
        fVar45 = 0.0;
      }
      if (1.0 <= fVar43) {
        fVar43 = 1.0;
      }
      fVar43 = fVar43 - fVar45;
      auVar3._4_4_ = -(uint)(fVar43 < fVar40);
      auVar3._0_4_ = -(uint)(fVar43 < fVar46);
      auVar3._8_4_ = -(uint)(fVar43 < fVar44);
      auVar3._12_4_ = -(uint)(fVar43 < fVar42);
      iVar20 = movmskps(uVar19,auVar3);
      if (iVar20 == 0xf) {
        fVar46 = fVar43;
        fVar40 = fVar43;
        fVar44 = fVar43;
        fVar42 = fVar43;
      }
      uVar26 = uVar26 + 1;
      uVar24 = uStack_264 + 1;
      pfVar22 = pfVar22 + 1;
      lVar36 = lVar36 + 0x100;
      puVar37 = puVar37 + 4;
    } while ((longlong)uVar26 < (longlong)iStack_268);
    uVar34 = iStack_268 - 1;
    lVar33 = (longlong)iStack_268 - (longlong)puStack_250;
    lVar36 = (longlong)puStack_250 << 8;
    uVar30 = uStack_260;
    uStack_264 = uVar24;
    do {
      lVar25 = *plStack_258;
      pfVar22 = (float *)(lVar36 + 0x80 + lVar25);
      fVar40 = *pfVar22;
      fVar44 = pfVar22[1];
      fVar42 = pfVar22[2];
      fVar43 = pfVar22[3];
      *(float *)(lVar36 + 0x50 + lVar25) = fVar46;
      if (1 < (int)uVar30) {
        fVar44 = fVar46 * 0.5 + fVar44;
      }
      if ((int)uVar30 < (int)uVar34) {
        fVar40 = fVar40 - fVar46 * 0.5;
      }
      pfVar22 = (float *)(lVar36 + 0x80 + lVar25);
      *pfVar22 = fVar40;
      pfVar22[1] = fVar44;
      pfVar22[2] = fVar42;
      pfVar22[3] = fVar43;
      fVar42 = 0.0;
      if (((uVar30 != 0) && (1 < (int)uVar30)) && (uVar30 != uVar34)) {
        fVar42 = (float)func_0x000140806760(param_2,fVar44);
      }
      if (fVar42 <= *(float *)(param_2 + 0x664)) {
        fVar42 = *(float *)(param_2 + 0x664);
      }
      fVar44 = fVar39;
      if ((int)uVar30 < (int)uVar34) {
        fVar44 = (float)func_0x000140806760(param_2,fVar40);
      }
      pfVar22 = (float *)(lVar36 + 0x70 + lVar25);
      *pfVar22 = fVar42;
      pfVar22[1] = fVar44;
      pfVar22[2] = fVar39;
      pfVar22[3] = fVar39;
      uVar30 = uVar30 + 1;
      lVar36 = lVar36 + 0x100;
      lVar33 = lVar33 + -1;
      plVar27 = plStack_258;
      puVar32 = puStack_250;
    } while (lVar33 != 0);
  }
  uVar16 = uStack_160;
  uVar15 = uStack_168;
  uVar14 = uStack_210;
  uVar13 = uStack_218;
  uVar12 = uStack_220;
  uVar11 = uStack_228;
  uVar10 = uStack_230;
  uVar9 = uStack_238;
  puVar38 = (undefined1 *)0x0;
  lVar36 = (longlong)iStack_268;
  puVar29 = puVar38;
  puVar31 = puVar38;
  puVar35 = puVar38;
  if (0 < iStack_268) {
    do {
      puVar28 = puVar29 + *plVar27;
      if (puVar31 < puVar32) {
        FUN_140645aa0();
      }
      else {
        *(undefined8 *)(puVar28 + 0x10) = uVar9;
        *(undefined8 *)(puVar28 + 0x18) = uVar10;
        *(undefined8 *)(puVar28 + 0x20) = uVar11;
        *(undefined8 *)(puVar28 + 0x28) = uVar12;
        *(undefined8 *)(puVar28 + 0x30) = uVar13;
        *(undefined8 *)(puVar28 + 0x38) = uVar14;
        *(undefined8 *)(puVar28 + 0x40) = uVar15;
        *(undefined8 *)(puVar28 + 0x48) = uVar16;
        FUN_1406482b0(puVar28);
        FUN_14064e590(puVar28,*(undefined8 *)(puVar28 + 0xb8));
        lVar33 = *(longlong *)(puVar28 + 0xb8);
        lVar25 = (longlong)*(int *)(lVar33 + 0x620) * 0xa8;
        uStack_278 = *(undefined4 *)(&UNK_14112b610 + (longlong)puVar31 * 4);
        puVar32 = auStack_208;
        if ((int)puVar35 != 0) {
          puVar32 = puVar38;
        }
        puVar37 = (undefined4 *)(lVar25 + 0x88 + lVar33);
        uVar19 = puVar37[1];
        uVar6 = puVar37[2];
        uVar7 = puVar37[3];
        *(undefined4 *)(puVar28 + 0xc0) = *puVar37;
        *(undefined4 *)(puVar28 + 0xc4) = uVar19;
        *(undefined4 *)(puVar28 + 200) = uVar6;
        *(undefined4 *)(puVar28 + 0xcc) = uVar7;
        puVar37 = (undefined4 *)(lVar25 + 0x98 + lVar33);
        uVar19 = puVar37[1];
        uVar6 = puVar37[2];
        uVar7 = puVar37[3];
        *(undefined4 *)(puVar28 + 0xd0) = *puVar37;
        *(undefined4 *)(puVar28 + 0xd4) = uVar19;
        *(undefined4 *)(puVar28 + 0xd8) = uVar6;
        *(undefined4 *)(puVar28 + 0xdc) = uVar7;
        cVar17 = FUN_14064aeb0(*(undefined8 *)(puVar28 + 0xe0),puVar28,param_2,puVar32);
        if (cVar17 != '\0') {
          *(int *)(puVar28 + 0x58) = _DAT_14339e5b0;
          lVar33 = (longlong)_DAT_14339e5b0;
          _DAT_14339e5b0 = _DAT_14339e5b0 + 1;
          *(undefined1 **)(lVar33 * 8 + 0x14339e498) = puVar28;
        }
      }
      puVar31 = puVar31 + 1;
      plVar27 = plStack_258;
      puVar29 = puVar29 + 0x100;
      puVar32 = puStack_250;
      puVar35 = (undefined1 *)(ulonglong)((int)puVar35 + 1);
    } while ((longlong)puVar31 < lVar36);
  }
LAB_1406545da:
  FUN_140d199e0(uStack_e8 ^ (ulonglong)auStack_298);
  return;
}

