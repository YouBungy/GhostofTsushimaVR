// CamDrv_A33720 @ 140a33720

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A33720(longlong param_1)

{
  int *piVar1;
  longlong *plVar2;
  longlong lVar3;
  undefined1 auVar4 [16];
  undefined1 auVar5 [16];
  undefined1 auVar6 [16];
  undefined1 auVar7 [16];
  undefined1 auVar8 [16];
  undefined1 auVar9 [16];
  undefined1 auVar10 [16];
  bool bVar11;
  bool bVar12;
  char cVar13;
  char cVar14;
  int iVar15;
  undefined4 uVar16;
  undefined1 (*pauVar17) [16];
  float *pfVar18;
  undefined8 *puVar19;
  longlong lVar20;
  longlong lVar21;
  longlong lVar22;
  longlong lVar23;
  undefined8 uVar24;
  int iVar25;
  int iVar26;
  int iVar27;
  longlong unaff_GS_OFFSET;
  bool bVar28;
  float fVar29;
  float fVar30;
  float fVar31;
  float fVar32;
  float extraout_XMM0_Da;
  float fVar33;
  float fVar34;
  undefined8 uVar35;
  undefined4 extraout_XMM0_Dc;
  undefined4 extraout_XMM0_Dc_00;
  undefined4 extraout_XMM0_Dc_01;
  undefined4 extraout_XMM0_Dd;
  undefined4 extraout_XMM0_Dd_00;
  undefined4 uVar36;
  undefined4 extraout_XMM0_Dd_01;
  undefined1 auVar37 [12];
  undefined1 auVar38 [16];
  undefined1 auVar39 [16];
  float fVar42;
  undefined1 auVar41 [16];
  float fVar43;
  float fVar44;
  float fVar45;
  float fVar46;
  float fVar47;
  float fVar48;
  float fVar49;
  float fVar50;
  float fVar51;
  float fVar52;
  float fVar53;
  float fVar54;
  float fVar55;
  undefined1 auStack_218 [32];
  char acStack_1f8 [4];
  float fStack_1f4;
  float fStack_1f0;
  float fStack_1ec;
  float fStack_1e8;
  int iStack_1e4;
  float fStack_1e0;
  float fStack_1dc;
  int iStack_1d8;
  float fStack_1c8;
  float fStack_1c4;
  float fStack_1c0;
  float fStack_1bc;
  undefined8 uStack_1b8;
  undefined8 uStack_1b0;
  float fStack_1a8;
  float fStack_1a4;
  float fStack_1a0;
  float fStack_19c;
  undefined8 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  undefined8 uStack_180;
  undefined8 uStack_178;
  undefined8 uStack_170;
  undefined8 uStack_168;
  undefined8 uStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined4 uStack_138;
  undefined4 uStack_134;
  undefined4 uStack_130;
  undefined4 uStack_12c;
  undefined8 uStack_128;
  undefined8 uStack_120;
  undefined1 auStack_118 [64];
  ulonglong uStack_d8;
  undefined1 auVar40 [16];
  
  uStack_d8 = _DAT_141988190 ^ (ulonglong)auStack_218;
  iStack_1e4 = -1;
  iVar26 = -1;
  iVar15 = -1;
  if ((DAT_1434a6234 != '\0') && (iVar26 = 0xad, iVar15 = 0xae, DAT_1434a6238 == '\0')) {
    iVar15 = 0xab;
  }
  iStack_1d8 = 0xab;
  if (DAT_1434a6238 != '\0') {
    iStack_1d8 = 0xae;
  }
  iVar25 = -1;
  if (DAT_1434a6236 != '\0') {
    iStack_1e4 = 0xae;
    iVar25 = 0xab;
  }
  lVar3 = *(longlong *)(param_1 + 0x28);
  iVar27 = -1;
  if (DAT_1434a6237 != '\0') {
    iVar27 = 0xab;
  }
  if (lVar3 != 0) {
    *(int *)(lVar3 + 8) = *(int *)(lVar3 + 8) + 1;
  }
  fVar29 = (float)FUN_1405413a0(lVar3,9);
  fVar29 = ABS(fVar29) * fVar29;
  fStack_1ec = (float)FUN_140541730(lVar3,9);
  fStack_1ec = ABS(fStack_1ec) * fStack_1ec;
  fStack_1f4 = (float)FUN_1405413a0(lVar3,10);
  fStack_1f4 = ABS(fStack_1f4) * fStack_1f4;
  fStack_1f0 = (float)FUN_140541730(lVar3,10);
  fStack_1f0 = ABS(fStack_1f0) * fStack_1f0;
  fVar30 = (float)FUN_14053d6d0(lVar3,0xa3);
  fVar31 = (float)FUN_14053d6d0(lVar3,0xa4);
  fVar30 = ABS(fVar30 - fVar31) * (fVar30 - fVar31);
  if (*(int *)(param_1 + 0x38) == 3) {
    fStack_1e8 = 0.0;
  }
  else {
    fVar31 = (float)FUN_14053d6d0(lVar3,0xa5);
    fStack_1e8 = (float)FUN_14053d6d0(lVar3,0xa6);
    fStack_1e8 = fVar31 - fStack_1e8;
  }
  if (DAT_1434a6238 == '\0') {
    fVar31 = (float)FUN_14053d6d0(lVar3,0xae);
    fVar32 = (float)FUN_14053d6d0(lVar3,0xac);
    fVar31 = ABS(fVar31 - fVar32) * (fVar31 - fVar32);
    uVar35 = FUN_14053d6d0(lVar3,0xad);
    uVar24 = 0xab;
    uVar16 = extraout_XMM0_Dc_00;
    uVar36 = extraout_XMM0_Dd_00;
  }
  else {
    fVar31 = (float)FUN_14053d6d0(lVar3,0xab);
    fVar32 = (float)FUN_14053d6d0(lVar3,0xac);
    fVar31 = ABS(fVar31 - fVar32) * (fVar31 - fVar32);
    uVar35 = FUN_14053d6d0(lVar3,0xad);
    uVar24 = 0xae;
    uVar16 = extraout_XMM0_Dc;
    uVar36 = extraout_XMM0_Dd;
  }
  auVar39._8_4_ = uVar16;
  auVar39._0_8_ = uVar35;
  auVar39._12_4_ = uVar36;
  fVar32 = (float)FUN_14053d6d0(lVar3,uVar24);
  auVar41._4_12_ = auVar39._4_12_;
  auVar41._0_4_ = (float)uVar35 - fVar32;
  fStack_1dc = 0.0;
  bVar28 = false;
  fStack_1e0 = 0.0;
  fVar32 = 0.0;
  fVar54 = 0.0;
  fVar55 = ABS(auVar41._0_4_) * auVar41._0_4_;
  if ((((iVar15 != -1) && (iVar26 != -1)) && (cVar13 = FUN_140536890(lVar3,iVar15), cVar13 != '\0'))
     && (cVar13 = FUN_140536890(lVar3,iVar26), cVar13 == '\0')) {
    bVar28 = true;
  }
  iVar26 = iStack_1e4;
  if (((iVar25 == -1) || (iStack_1e4 == -1)) ||
     ((cVar13 = FUN_140536890(lVar3,iVar25), cVar13 == '\0' ||
      (cVar13 = FUN_140536890(lVar3,iVar26), cVar13 == '\0')))) {
    bVar11 = false;
  }
  else {
    bVar11 = true;
    bVar28 = false;
  }
  cVar13 = FUN_140536890(lVar3);
  if (((iVar27 == -1) || (cVar14 = FUN_140536890(lVar3), cVar14 == '\0')) || (cVar13 != '\0')) {
    bVar12 = false;
  }
  else {
    bVar12 = true;
  }
  fVar50 = 0.0;
  fVar51 = 0.0;
  fVar52 = 0.0;
  fVar53 = 0.0;
  iVar26 = *(int *)(param_1 + 0x38) + 1;
  switch(iVar26) {
  case 0:
  case 1:
    if ((!bVar28) && (!bVar11)) {
      fVar55 = fStack_1ec;
      if (bVar12) {
        fStack_1dc = fStack_1ec;
        fVar55 = 0.0;
        fVar29 = 0.0;
        cVar14 = FUN_140536940(lVar3,0xa7,0);
        if (cVar14 != '\0') {
          *(undefined4 *)(param_1 + 0x3c) = 0x3f59999a;
        }
      }
      fVar53 = fRam00000001434a7b58;
      auVar41._0_4_ = fVar30 + fVar55;
      auVar41._4_4_ = fStack_1e8 + -fVar29;
      auVar41._8_4_ = fVar31 + 0.0;
      auVar41._12_4_ = fVar31 + 0.0;
      if (cVar13 != '\0') {
        cVar13 = FUN_140536890(lVar3,iStack_1d8);
        fVar53 = fRam00000001434a7b5c;
        if (cVar13 == '\0') {
          fVar53 = _DAT_141489e08 * 6.0 + *(float *)(param_1 + 0x40);
          if (fRam00000001434a7b60 <= fVar53) {
            fVar53 = fRam00000001434a7b60;
          }
          *(float *)(param_1 + 0x40) = fVar53;
          fVar29 = _DAT_141489e08 * 3.0 + *(float *)(param_1 + 0x44);
          if (fRam00000001434a7b54 <= fVar29) {
            fVar29 = fRam00000001434a7b54;
          }
          *(float *)(param_1 + 0x44) = fVar29;
        }
        else {
          *(float *)(param_1 + 0x40) = fRam00000001434a7b5c;
          *(undefined4 *)(param_1 + 0x44) = uRam00000001434a7b50;
        }
      }
      else {
        *(float *)(param_1 + 0x40) = fRam00000001434a7b58;
        *(undefined4 *)(param_1 + 0x44) = uRam00000001434a7b4c;
      }
      fVar50 = fVar53 * auVar41._0_4_;
      fVar51 = fVar53 * auVar41._4_4_;
      fVar31 = fVar53 * auVar41._8_4_;
      fVar53 = fVar53 * auVar41._12_4_;
      iVar26 = FUN_140536890(lVar3,0xb1);
      if (((char)iVar26 != '\0') && (fVar29 = fStack_1f4, cRam00000001434a7b48 != '\0'))
      goto code_r0x000140a34132;
      fVar54 = *(float *)(param_1 + 0x44) * fStack_1f0;
      fVar32 = -(*(float *)(param_1 + 0x44) * fStack_1f4);
      fVar52 = fVar31;
    }
    break;
  case 2:
    iVar26 = FUN_140536890(lVar3,0xb1);
    fVar51 = fStack_1f4;
    if ((char)iVar26 != '\0') {
      fStack_1e0 = fStack_1f4;
      fVar51 = 0.0;
    }
    fVar53 = 0.0;
    fVar50 = fStack_1f0;
    fVar32 = fStack_1e8;
    fVar54 = fVar30;
    fVar29 = fStack_1e0;
    goto code_r0x000140a34132;
  case 3:
  case 4:
    iVar26 = *(int *)(param_1 + 0xf8);
    bVar28 = false;
    if (*(int *)(param_1 + 0x38) == 3) {
      cVar13 = FUN_140536940(lVar3,0xa5,0);
      if (cVar13 == '\0') {
        cVar13 = FUN_140536940(lVar3,0xa6,0);
        if (cVar13 != '\0') {
          iVar15 = *(int *)(param_1 + 0xf8) + 1;
          goto code_r0x000140a33e26;
        }
      }
      else {
        iVar15 = *(int *)(param_1 + 0xf8) + -1;
code_r0x000140a33e26:
        uVar16 = func_0x0001404d21f0(iVar15,*(undefined4 *)(param_1 + 0xe8));
        *(undefined4 *)(param_1 + 0xf8) = uVar16;
      }
      bVar28 = *(int *)(param_1 + 0xf8) != iVar26;
      iVar26 = *(int *)(param_1 + 0xf8);
    }
    lVar22 = (longlong)iVar26 * 0x50 + *(longlong *)(param_1 + 0xe0);
    if (*(longlong *)(lVar22 + 8) == 0) {
      pfVar18 = (float *)&uStack_198;
      uStack_198 = 0x3f800000;
      uStack_190 = 0;
      uStack_188 = 0x3f80000000000000;
      uStack_180 = 0;
      uStack_178 = 0;
      uStack_170 = 0x3f800000;
      uStack_168 = 0;
      uStack_160 = 0x3f80000000000000;
    }
    else {
      pfVar18 = (float *)FUN_140a31b90(*(longlong *)(lVar22 + 8),auStack_118,
                                       *(undefined4 *)(lVar22 + 0x18));
    }
    fVar29 = *(float *)(lVar22 + 0x20);
    fVar31 = *(float *)(lVar22 + 0x24);
    fVar55 = *(float *)(lVar22 + 0x28);
    fVar43 = pfVar18[0xc] + fVar29 * *pfVar18 + fVar31 * pfVar18[4] + fVar55 * pfVar18[8];
    fVar33 = pfVar18[0xd] + fVar29 * pfVar18[1] + fVar31 * pfVar18[5] + fVar55 * pfVar18[9];
    fVar34 = pfVar18[0xe] + fVar29 * pfVar18[2] + fVar31 * pfVar18[6] + fVar55 * pfVar18[10];
    fVar29 = pfVar18[0xf] + fVar29 * pfVar18[3] + fVar31 * pfVar18[7] + fVar55 * pfVar18[0xb];
    if (bVar28) {
      fVar31 = *(float *)(lVar22 + 0x30);
      fVar55 = *(float *)(lVar22 + 0x34);
      fVar44 = *(float *)(lVar22 + 0x38);
      auVar7._4_4_ = -(uint)(fVar55 == 0.0);
      auVar7._0_4_ = -(uint)(fVar31 == 0.0);
      auVar7._8_4_ = -(uint)(fVar44 == 0.0);
      auVar7._12_4_ = -(uint)(*(float *)(lVar22 + 0x3c) == 0.0);
      uVar16 = movmskps((int)pfVar18,auVar7);
      if (((byte)uVar16 & 7) != 7) {
        uStack_1b8 = CONCAT44(pfVar18[1] * fVar31 + pfVar18[5] * fVar55 + pfVar18[9] * fVar44 +
                              fVar33,*pfVar18 * fVar31 + pfVar18[4] * fVar55 + pfVar18[8] * fVar44 +
                                     fVar43);
        uStack_1b0 = CONCAT44(pfVar18[3] * fVar31 + pfVar18[7] * fVar55 + pfVar18[0xb] * fVar44 +
                              fVar29,pfVar18[2] * fVar31 + pfVar18[6] * fVar55 +
                                     pfVar18[10] * fVar44 + fVar34);
        FUN_14093ec30(param_1 + -0x290,&uStack_1b8);
        fStack_1a8 = fVar43 - (float)uStack_1b8;
        fStack_1a4 = fVar33 - uStack_1b8._4_4_;
        fStack_1a0 = fVar34 - (float)uStack_1b0;
        fStack_19c = fVar29 - uStack_1b0._4_4_;
        uVar35 = FUN_140977440(auStack_118,&fStack_1a8);
        FUN_14093cbe0(param_1 + -0x290,uVar35);
      }
    }
    plVar2 = (longlong *)(param_1 + -0x290);
    iVar26 = (**(code **)(*plVar2 + 0x20))(plVar2);
    if (iVar26 - 10U < 0xd2) {
      uStack_198 = *(undefined8 *)(param_1 + -0x140);
      uStack_190 = *(undefined8 *)(param_1 + -0x138);
      uStack_188 = *(undefined8 *)(param_1 + -0x130);
      uStack_180 = *(undefined8 *)(param_1 + -0x128);
      uStack_178 = *(undefined8 *)(param_1 + -0x120);
      uStack_170 = *(undefined8 *)(param_1 + -0x118);
      uStack_168 = *(undefined8 *)(param_1 + -0x110);
      uStack_160 = *(undefined8 *)(param_1 + -0x108);
    }
    else {
      FUN_14093aef0(plVar2,&uStack_198);
    }
    FUN_140976820(&uStack_198,0,auStack_118,0);
    FUN_140976f40(&fStack_1c8,auStack_118);
    fVar31 = _DAT_141489e08;
    FUN_1404d2780(fStack_1c4 + _DAT_141489e08 * fStack_1f0);
    fVar55 = (float)func_0x0001404cfc80();
    fStack_1bc = fStack_1c4;
    fStack_1c4 = fVar55;
    fStack_1c0 = (float)FUN_1404d2780(fStack_1c0 + fStack_1f4 * fVar31);
    uVar35 = FUN_140977c50(auStack_118,&fStack_1c8);
    FUN_14093cbe0(plVar2,uVar35);
    lVar20 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
    if ((*(int *)(lVar20 + 0x15c) < iRam00000001434db280) &&
       (FUN_140d1a390(0x1434db280), iRam00000001434db280 == -1)) {
      uRam00000001434db270 = 0x43480000;
      uRam00000001434db274 = 0x44fa0000;
      uRam00000001434db278 = 0x44fa0000;
      uRam00000001434db27c = 0x44fa0000;
      FUN_140d1a330(0x1434db280);
    }
    if ((*(int *)(lVar20 + 0x15c) < iRam00000001434db2a0) &&
       (FUN_140d1a390(0x1434db2a0), iRam00000001434db2a0 == -1)) {
      uRam00000001434db290 = 0x42480000;
      uRam00000001434db294 = 0x7f7fffff;
      uRam00000001434db298 = 0x7f7fffff;
      uRam00000001434db29c = 0x7f7fffff;
      FUN_140d1a330(0x1434db2a0);
    }
    uVar35 = 0x1434db270;
    if (*(int *)(param_1 + 0x38) == 3) {
      uVar35 = 0x1434db290;
    }
    uVar35 = func_0x0001404cfca0(uVar35,*(float *)(lVar22 + 0x40) - fVar30 * 1600.0 * _DAT_141489e08
                                );
    fVar30 = (float)uVar35;
    auVar41._8_4_ = (float)extraout_XMM0_Dc_01;
    auVar41._0_8_ = uVar35;
    auVar41._12_4_ = (float)extraout_XMM0_Dd_01;
    *(float *)(lVar22 + 0x40) = fVar30;
    pfVar18 = (float *)FUN_140696130(plVar2,auStack_118);
    fStack_1a8 = fVar43 - fVar30 * *pfVar18;
    fStack_1a4 = fVar33 - fVar30 * pfVar18[1];
    fStack_1a0 = fVar34 - fVar30 * pfVar18[2];
    fStack_19c = fVar29 - fVar30 * pfVar18[3];
    iVar26 = FUN_14093ec30(plVar2,&fStack_1a8);
    break;
  case 5:
    cVar13 = FUN_140536940(lVar3,0xb0,0);
    if (cVar13 != '\0') {
      *(undefined1 *)(param_1 + 0x48) = 1;
      *(undefined8 *)(param_1 + 0x50) = *(undefined8 *)(param_1 + -0x140);
      *(undefined8 *)(param_1 + 0x58) = *(undefined8 *)(param_1 + -0x138);
      *(undefined8 *)(param_1 + 0x60) = *(undefined8 *)(param_1 + -0x130);
      *(undefined8 *)(param_1 + 0x68) = *(undefined8 *)(param_1 + -0x128);
      *(undefined4 *)(param_1 + 0x70) = *(undefined4 *)(param_1 + -0x120);
      *(undefined4 *)(param_1 + 0x74) = *(undefined4 *)(param_1 + -0x11c);
      *(undefined4 *)(param_1 + 0x78) = *(undefined4 *)(param_1 + -0x118);
      *(undefined4 *)(param_1 + 0x7c) = *(undefined4 *)(param_1 + -0x114);
      *(undefined8 *)(param_1 + 0x80) = *(undefined8 *)(param_1 + -0x110);
      *(undefined8 *)(param_1 + 0x88) = *(undefined8 *)(param_1 + -0x108);
    }
    cVar13 = FUN_140536940(lVar3,0xb1,0);
    if (cVar13 != '\0') {
      *(undefined1 *)(param_1 + 0x48) = 0;
    }
    cVar13 = FUN_140536940(lVar3,0xa3,0);
    auVar41._0_12_ = ZEXT812(0x3dcccccd);
    auVar41._12_4_ = 0.0;
    fVar30 = auVar41._0_4_;
    if (cVar13 != '\0') {
      *(float *)(param_1 + 0x40) = *(float *)(param_1 + 0x40) + fVar30;
    }
    cVar13 = FUN_140536940(lVar3,0xa4,0);
    if (cVar13 != '\0') {
      *(float *)(param_1 + 0x40) = *(float *)(param_1 + 0x40) - fVar30;
    }
    cVar13 = FUN_140536940(lVar3,0xa5,0);
    if (cVar13 != '\0') {
      *(float *)(param_1 + 0x44) = *(float *)(param_1 + 0x44) - fVar30;
    }
    cVar13 = FUN_140536940(lVar3,0xa6,0);
    if (cVar13 != '\0') {
      *(float *)(param_1 + 0x44) = *(float *)(param_1 + 0x44) + fVar30;
    }
    if (((*(longlong *)(param_1 + 0x28) != 0) &&
        (iVar26 = *_DAT_1414877f0, iVar15 = func_0x000140541110(), iVar15 != iVar26)) &&
       (cVar13 = FUN_140536940(lVar3,0xaa,0), cVar13 != '\0')) {
      *(undefined8 *)(param_1 + 0xa0) = 0;
      *(undefined8 *)(param_1 + 0xa8) = 0;
    }
    uStack_1b8 = 0x408000003dcccccd;
    uStack_1b0 = 0x4080000040800000;
    uVar16 = func_0x0001404cfca0(&uStack_1b8);
    uStack_1b8 = 0x404000003e99999a;
    uStack_1b0 = 0x4040000040400000;
    *(undefined4 *)(param_1 + 0x40) = uVar16;
    iVar26 = func_0x0001404cfca0(&uStack_1b8);
    fVar30 = *(float *)(param_1 + 0x40);
    *(float *)(param_1 + 0x44) = extraout_XMM0_Da;
    fVar51 = -fVar29 * fVar30;
    fVar53 = fVar31 * fVar30;
    fVar50 = fStack_1ec * fVar30;
    fVar31 = fVar31 * fVar30;
    fVar32 = -(extraout_XMM0_Da * fStack_1f4);
    fVar54 = extraout_XMM0_Da * fStack_1f0;
    fVar29 = extraout_XMM0_Da * fVar55;
    goto code_r0x000140a34132;
  }
  fVar31 = fVar52;
  fVar29 = 0.0;
code_r0x000140a34132:
  auVar4._4_4_ = -(uint)(fVar51 == 0.0);
  auVar4._0_4_ = -(uint)(fVar50 == 0.0);
  auVar4._8_4_ = -(uint)(fVar31 == 0.0);
  auVar4._12_4_ = -(uint)(fVar53 == 0.0);
  uVar16 = movmskps(iVar26,auVar4);
  if (((byte)uVar16 & 7) == 7) {
    if ((*(int *)(param_1 + 0x38) == 4) && (DAT_1434db1e0 != '\0')) goto LAB_140a3416e;
    if (*(char *)(param_1 + 0xb0) != '\0') goto LAB_140a34168;
  }
  else {
LAB_140a34168:
    if (*(int *)(param_1 + 0x38) == 4) {
LAB_140a3416e:
      pauVar17 = (undefined1 (*) [16])(param_1 + 0x50);
      if (*(char *)(param_1 + 0x48) == '\0') goto LAB_140a34178;
    }
    else {
LAB_140a34178:
      pauVar17 = (undefined1 (*) [16])(param_1 + -0x140);
    }
    auVar41 = *pauVar17;
    fVar30 = *(float *)pauVar17[1];
    fVar55 = *(float *)(pauVar17[1] + 4);
    fVar53 = *(float *)(pauVar17[1] + 8);
    fVar52 = *(float *)(pauVar17[1] + 0xc);
    fVar43 = *(float *)pauVar17[2];
    fVar33 = *(float *)(pauVar17[2] + 4);
    fVar34 = *(float *)(pauVar17[2] + 8);
    fVar44 = *(float *)(pauVar17[2] + 0xc);
    pfVar18 = (float *)func_0x00014093bbf0(param_1 + -0x290,&uStack_1b8);
    if ((*(int *)(param_1 + 0x38) == 4) && (DAT_1434db1e0 != '\0')) {
      if (_DAT_1434c6f20 == 0) {
        fStack_1a8 = *(float *)(param_1 + 0x90) + 0.0;
        fStack_1a4 = *(float *)(param_1 + 0x94) + 0.0;
        fStack_1a0 = *(float *)(param_1 + 0x98) + 0.0;
        fStack_19c = *(float *)(param_1 + 0x9c) + 0.0;
        uStack_1b8 = CONCAT44(fStack_1a4,fStack_1a8);
        uStack_1b0 = CONCAT44(fStack_19c,fStack_1a0);
      }
      else {
        pfVar18 = (float *)func_0x00014093bbf0(_DAT_1434c6f20,&fStack_1c8);
        fStack_1a8 = *pfVar18 + *(float *)(param_1 + 0x90);
        fStack_1a4 = pfVar18[1] + *(float *)(param_1 + 0x94);
        fStack_1a0 = pfVar18[2] + *(float *)(param_1 + 0x98);
        fStack_19c = pfVar18[3] + *(float *)(param_1 + 0x9c);
        uStack_1b8 = CONCAT44(fStack_1a4,fStack_1a8);
        uStack_1b0 = CONCAT44(fStack_19c,fStack_1a0);
      }
    }
    else {
      fStack_1a8 = (float)uStack_1b8;
      fStack_1a4 = uStack_1b8._4_4_;
      fStack_1a0 = (float)uStack_1b0;
      fStack_19c = uStack_1b0._4_4_;
    }
    fVar50 = fVar50 * 1600.0;
    fVar51 = fVar51 * 1600.0;
    fVar31 = fVar31 * 1600.0;
    auVar38._0_4_ = fVar31 * fVar43;
    auVar38._4_4_ = fVar31 * fVar33;
    auVar38._8_4_ = fVar31 * fVar34;
    auVar38._12_4_ = fVar31 * fVar44;
    fVar30 = fVar51 * fVar30 + fVar50 * auVar41._0_4_ + auVar38._0_4_;
    fVar31 = fVar51 * fVar55 + fVar50 * auVar41._4_4_ + auVar38._4_4_;
    fVar55 = fVar51 * fVar53 + fVar50 * auVar41._8_4_ + auVar38._8_4_;
    fVar53 = fVar51 * fVar52 + fVar50 * auVar41._12_4_ + auVar38._12_4_;
    if (*(char *)(param_1 + 0xb0) != '\0') {
      fVar33 = _DAT_141489e08 * *(float *)(param_1 + 0xb4);
      fVar51 = *(float *)(param_1 + 0xc0);
      fVar50 = *(float *)(param_1 + 0xc4);
      fVar52 = *(float *)(param_1 + 200);
      fVar43 = *(float *)(param_1 + 0xcc);
      fVar30 = fVar30 - fVar51;
      fVar31 = fVar31 - fVar50;
      fVar55 = fVar55 - fVar52;
      fVar34 = fVar33 * fVar33;
      auVar41._4_4_ = fVar33;
      auVar41._0_4_ = fVar33;
      auVar41._8_4_ = fVar33;
      auVar41._12_4_ = fVar33;
      fVar44 = fVar30 * fVar30 + fVar31 * fVar31;
      fVar46 = fVar55 * fVar55 + 0.0;
      fVar48 = fVar30 * fVar30 + fVar31 * fVar31;
      fVar49 = fVar55 * fVar55 + 0.0;
      fVar45 = fVar44 + fVar46;
      fVar47 = fVar48 + fVar49;
      fVar44 = fVar44 + fVar46;
      fVar48 = fVar48 + fVar49;
      auVar5._4_4_ = -(uint)(fVar34 < fVar47);
      auVar5._0_4_ = -(uint)(fVar34 < fVar45);
      auVar5._8_4_ = -(uint)(fVar34 < fVar44);
      auVar5._12_4_ = -(uint)(fVar34 < fVar48);
      iVar26 = movmskps((int)pfVar18,auVar5);
      if (iVar26 == 0xf) {
        auVar9._4_4_ = fVar47;
        auVar9._0_4_ = fVar45;
        auVar9._8_4_ = fVar44;
        auVar9._12_4_ = fVar48;
        auVar39 = rsqrtps(auVar38,auVar9);
        fVar34 = auVar39._0_4_;
        fVar46 = auVar39._4_4_;
        fVar49 = auVar39._8_4_;
        fVar42 = auVar39._12_4_;
        fVar30 = fVar51 + ((0.0 - (fVar34 * fVar34 * fVar45 - 1.0)) * fVar34 * 0.5 + fVar34) *
                          fVar33 * fVar30;
        fVar31 = fVar50 + ((0.0 - (fVar46 * fVar46 * fVar47 - 1.0)) * fVar46 * 0.5 + fVar46) *
                          fVar33 * fVar31;
        fVar55 = fVar52 + ((0.0 - (fVar49 * fVar49 * fVar44 - 1.0)) * fVar49 * 0.5 + fVar49) *
                          fVar33 * fVar55;
        fVar53 = fVar43 + ((0.0 - (fVar42 * fVar42 * fVar48 - 1.0)) * fVar42 * 0.5 + fVar42) *
                          fVar33 * (fVar53 - fVar43);
      }
      else {
        fVar30 = fVar51 + fVar30;
        fVar31 = fVar50 + fVar31;
        fVar55 = fVar52 + fVar55;
        fVar53 = fVar43 + (fVar53 - fVar43);
      }
    }
    *(float *)(param_1 + 0xc0) = fVar30;
    *(float *)(param_1 + 0xc4) = fVar31;
    *(float *)(param_1 + 200) = fVar55;
    *(float *)(param_1 + 0xcc) = fVar53;
    fStack_1a8 = _DAT_141489e08 * fVar30 + fStack_1a8;
    fStack_1a4 = _DAT_141489e08 * fVar31 + fStack_1a4;
    fStack_1a0 = _DAT_141489e08 * fVar55 + fStack_1a0;
    fStack_19c = _DAT_141489e08 * fVar53 + fStack_19c;
    FUN_14093ec30(param_1 + -0x290,&fStack_1a8);
  }
  plVar2 = (longlong *)(param_1 + -0x290);
  iVar26 = (**(code **)(*plVar2 + 0x20))(plVar2);
  if (iVar26 - 10U < 0xd2) {
    uStack_198 = *(undefined8 *)(param_1 + -0x140);
    uStack_190 = *(undefined8 *)(param_1 + -0x138);
    uStack_188 = *(undefined8 *)(param_1 + -0x130);
    uStack_180 = *(undefined8 *)(param_1 + -0x128);
    uStack_178 = *(undefined8 *)(param_1 + -0x120);
    uStack_170 = *(undefined8 *)(param_1 + -0x118);
    uStack_168 = *(undefined8 *)(param_1 + -0x110);
    uStack_160 = *(undefined8 *)(param_1 + -0x108);
  }
  else {
    FUN_14093aef0(plVar2,&uStack_198);
  }
  FUN_140976820(&uStack_198,0,&uStack_158,0);
  if ((*(int *)(param_1 + 0x38) == 4) && (DAT_1434db1e1 != '\0')) {
    if (_DAT_1434c6f20 == 0) {
      fVar30 = 0.0;
      fVar31 = 0.0;
      fVar55 = 0.0;
    }
    else {
      pfVar18 = (float *)func_0x00014093bbf0(_DAT_1434c6f20,&fStack_1a8);
      fVar30 = *pfVar18;
      fVar31 = pfVar18[1];
      fVar55 = pfVar18[2];
    }
    pfVar18 = (float *)func_0x00014093bbf0(plVar2,&fStack_1a8);
    fVar53 = pfVar18[2];
    fVar31 = fVar31 - pfVar18[1];
    fVar30 = (fVar30 - *pfVar18) * (fVar30 - *pfVar18) + fVar31 * fVar31;
    auVar10._4_4_ = fVar30;
    auVar10._0_4_ = fVar30;
    auVar10._8_4_ = fVar30;
    auVar10._12_4_ = fVar30;
    rsqrtps(auVar41,auVar10);
    FUN_140976f40(&fStack_1c8,&uStack_158);
    fVar30 = (float)func_0x000140d1bed6(fVar55 - fVar53);
    fVar53 = (float)func_0x0001404cfc80(fVar30 + *(float *)(param_1 + 0xa4));
    fVar55 = fStack_1c4;
    fVar30 = *(float *)(param_1 + 0xa0);
    fStack_1c0 = (float)func_0x000140d1bed6(fVar31);
    fStack_1c0 = fStack_1c0 + fVar30;
    fStack_1bc = fVar55;
    fStack_1c4 = -fVar53;
    puVar19 = (undefined8 *)FUN_140977c50(auStack_118,&fStack_1c8);
    uStack_158 = *puVar19;
    uStack_150 = puVar19[1];
    uStack_148 = puVar19[2];
    uStack_140 = puVar19[3];
    uStack_138 = *(undefined4 *)(puVar19 + 4);
    uStack_134 = *(undefined4 *)((longlong)puVar19 + 0x24);
    uStack_130 = *(undefined4 *)(puVar19 + 5);
    uStack_12c = *(undefined4 *)((longlong)puVar19 + 0x2c);
    uStack_128 = puVar19[6];
    uStack_120 = puVar19[7];
  }
  if ((((fVar54 != 0.0) || (fVar29 != 0.0)) || (fVar32 != 0.0)) ||
     (((*(int *)(param_1 + 0x38) == 4 && (DAT_1434db1e1 != '\0')) ||
      (*(char *)(param_1 + 0xb1) != '\0')))) {
    uVar16 = FUN_140976f40(&fStack_1c8,&uStack_158);
    fVar30 = _DAT_141489e08;
    fVar31 = 1.0;
    if (DAT_1434a6a75 == '\0') {
      auVar37 = ZEXT812(0x3f800000);
    }
    else {
      auVar37 = ZEXT812(0xbf800000);
    }
    auVar40._12_4_ = 0;
    auVar40._0_12_ = auVar37;
    fVar32 = fVar32 * auVar37._0_4_;
    if (DAT_1434a6a76 == '\0') {
      fVar31 = -1.0;
    }
    fVar31 = fVar31 * fVar54;
    fVar54 = fVar32;
    if (*(char *)(param_1 + 0xb1) != '\0') {
      fVar54 = *(float *)(param_1 + 0xd0);
      fVar55 = *(float *)(param_1 + 0xd4);
      fVar53 = *(float *)(param_1 + 0xd8);
      fVar51 = *(float *)(param_1 + 0xdc);
      fVar50 = _DAT_141489e08 * *(float *)(param_1 + 0xb8);
      fVar29 = fVar29 - fVar54;
      fVar31 = fVar31 - fVar55;
      fVar46 = fVar32 - fVar53;
      fVar47 = fVar32 - fVar51;
      fVar32 = fVar50 * fVar50;
      fVar52 = fVar29 * fVar29 + fVar31 * fVar31;
      fVar33 = fVar46 * fVar46 + 0.0;
      fVar44 = fVar29 * fVar29 + fVar31 * fVar31;
      fVar45 = fVar46 * fVar46 + 0.0;
      fVar43 = fVar52 + fVar33;
      fVar34 = fVar44 + fVar45;
      fVar52 = fVar52 + fVar33;
      fVar44 = fVar44 + fVar45;
      auVar6._4_4_ = -(uint)(fVar32 < fVar34);
      auVar6._0_4_ = -(uint)(fVar32 < fVar43);
      auVar6._8_4_ = -(uint)(fVar32 < fVar52);
      auVar6._12_4_ = -(uint)(fVar32 < fVar44);
      iVar26 = movmskps(uVar16,auVar6);
      if (iVar26 == 0xf) {
        auVar8._4_4_ = fVar34;
        auVar8._0_4_ = fVar43;
        auVar8._8_4_ = fVar52;
        auVar8._12_4_ = fVar44;
        auVar41 = rsqrtps(auVar40,auVar8);
        fVar32 = auVar41._0_4_;
        fVar33 = auVar41._4_4_;
        fVar45 = auVar41._8_4_;
        fVar48 = auVar41._12_4_;
        fVar29 = fVar54 + ((0.0 - (fVar32 * fVar32 * fVar43 - 1.0)) * fVar32 * 0.5 + fVar32) *
                          fVar50 * fVar29;
        fVar31 = fVar55 + ((0.0 - (fVar33 * fVar33 * fVar34 - 1.0)) * fVar33 * 0.5 + fVar33) *
                          fVar50 * fVar31;
        fVar32 = fVar53 + ((0.0 - (fVar45 * fVar45 * fVar52 - 1.0)) * fVar45 * 0.5 + fVar45) *
                          fVar50 * fVar46;
        fVar54 = fVar51 + ((0.0 - (fVar48 * fVar48 * fVar44 - 1.0)) * fVar48 * 0.5 + fVar48) *
                          fVar50 * fVar47;
      }
      else {
        fVar29 = fVar54 + fVar29;
        fVar31 = fVar55 + fVar31;
        fVar32 = fVar53 + fVar46;
        fVar54 = fVar51 + fVar47;
      }
    }
    *(float *)(param_1 + 0xd0) = fVar29;
    *(float *)(param_1 + 0xd4) = fVar31;
    *(float *)(param_1 + 0xd8) = fVar32;
    *(float *)(param_1 + 0xdc) = fVar54;
    fVar54 = fVar31 * fVar30 + fStack_1c4;
    fVar31 = (float)FUN_1404d2780(fVar32 * fVar30 + fStack_1c0);
    FUN_1404d2780(fVar54);
    fVar32 = (float)func_0x0001404cfc80();
    fStack_1c8 = (float)FUN_1404d2780(fVar29 * fVar30 + fStack_1c8);
    fStack_1c4 = fVar32;
    fStack_1c0 = fVar31;
    fStack_1bc = fVar31;
    puVar19 = (undefined8 *)FUN_140977c50(auStack_118,&fStack_1c8);
    uStack_158 = *puVar19;
    uStack_150 = puVar19[1];
    uStack_148 = puVar19[2];
    uStack_140 = puVar19[3];
    uStack_138 = *(undefined4 *)(puVar19 + 4);
    uStack_134 = *(undefined4 *)((longlong)puVar19 + 0x24);
    uStack_130 = *(undefined4 *)(puVar19 + 5);
    uStack_12c = *(undefined4 *)((longlong)puVar19 + 0x2c);
    uStack_128 = puVar19[6];
    uStack_120 = puVar19[7];
    FUN_14093cbe0(plVar2,&uStack_158);
  }
  FUN_140a384c0(plVar2);
  fVar30 = *(float *)(param_1 + 0x3c) - _DAT_141489e08 * 0.25 * fStack_1dc;
  fVar29 = 0.01;
  if ((0.01 <= fVar30) && (fVar29 = fVar30, 3.0 <= fVar30)) {
    fVar29 = 3.0;
  }
  *(float *)(param_1 + 0x3c) = fVar29;
  if ((*(int *)(param_1 + 0x38) != 4) && (cVar13 = FUN_140536940(lVar3,0xb0,0), cVar13 != '\0')) {
    func_0x00014093bbf0(plVar2,&fStack_1a8);
    FUN_140976f40(&uStack_1b8,param_1 + -0x140);
  }
  if ((*(longlong *)(param_1 + 0x10) == 0) ||
     (*(longlong **)(*(longlong *)(param_1 + 0x10) + 0x730) != plVar2)) goto LAB_140a34859;
  uVar35 = *(undefined8 *)(param_1 + 0x10);
  Cam_SetLocalMatrix(uVar35,param_1 + -0x140);
  Cam_SetFov(uVar35);
  cVar13 = FUN_140536940(lVar3,0xaa,0);
  if (cVar13 == '\0') {
    cVar13 = FUN_140536940(lVar3,0xa7,0);
    lVar22 = _DAT_141edbcc0;
    if ((cVar13 == '\0') || (_DAT_141edbcc0 == 0)) goto LAB_140a34859;
    lVar20 = *(longlong *)(_DAT_141edbcc0 + 0x730);
    lVar21 = FUN_140805020(_DAT_141edbcc0);
    if (((lVar20 != lVar21) &&
        ((((lVar21 = FUN_1408050d0(lVar22), lVar20 != lVar21 &&
           (lVar22 = FUN_140805180(lVar22), lVar20 == lVar22)) && (*(int *)(lVar22 + 0x2c8) != -1))
         && ((*(int *)(&UNK_141216768 + (longlong)*(int *)(lVar22 + 0x2c8) * 4) == 1 &&
             (*(int *)(param_1 + 0xe8) != 0)))))) &&
       (cVar13 = FUN_140536890(lVar3,0xab), lVar22 = _DAT_141edbcc0, cVar13 != '\0')) {
      if (_DAT_141edbcc0 != 0) {
        lVar20 = FUN_140805180(_DAT_141edbcc0);
        lVar21 = FUN_140805020(lVar22);
        lVar23 = FUN_1408050d0(lVar22);
        *(undefined1 *)(lVar20 + 0x2ad) = 0;
        if (*(longlong *)(lVar21 + 0x2a0) != 0) {
          func_0x000140806170(*(longlong *)(lVar21 + 0x2a0),lVar21);
          *(undefined8 *)(lVar21 + 0x2a0) = 0;
        }
        if (*(longlong *)(lVar23 + 0x2a0) != 0) {
          func_0x000140806170(*(longlong *)(lVar23 + 0x2a0),lVar23);
          *(undefined8 *)(lVar23 + 0x2a0) = 0;
        }
        FUN_140a36b00(lVar20,3);
        if (*(longlong *)(lVar20 + 0x2a0) != 0) {
          func_0x000140806170(*(longlong *)(lVar20 + 0x2a0),lVar20);
        }
        *(longlong *)(lVar20 + 0x2a0) = lVar22;
        FUN_140804650(lVar22,lVar20);
      }
      goto LAB_140a34859;
    }
  }
  else if ((*_DAT_141487808 == 0) ||
          (FUN_140a370c0(plVar2,uVar35,*_DAT_141487808,acStack_1f8), acStack_1f8[0] == '\0'))
  goto LAB_140a34859;
  lVar22 = _DAT_141edbcc0;
  if (_DAT_141edbcc0 != 0) {
    lVar20 = FUN_140805180(_DAT_141edbcc0);
    lVar21 = FUN_140805020(lVar22);
    lVar22 = FUN_1408050d0(lVar22);
    *(undefined1 *)(lVar20 + 0x2ad) = 0;
    if (*(longlong *)(lVar21 + 0x2a0) != 0) {
      func_0x000140806170(*(longlong *)(lVar21 + 0x2a0),lVar21);
      *(undefined8 *)(lVar21 + 0x2a0) = 0;
    }
    if (*(longlong *)(lVar22 + 0x2a0) != 0) {
      func_0x000140806170(*(longlong *)(lVar22 + 0x2a0),lVar22);
      *(undefined8 *)(lVar22 + 0x2a0) = 0;
    }
    if (*(longlong *)(lVar20 + 0x2a0) != 0) {
      func_0x000140806170(*(longlong *)(lVar20 + 0x2a0),lVar20);
      *(undefined8 *)(lVar20 + 0x2a0) = 0;
    }
  }
LAB_140a34859:
  if (lVar3 != 0) {
    piVar1 = (int *)(lVar3 + 8);
    *piVar1 = *piVar1 + -1;
    if (*piVar1 == 0) {
      func_0x0001407e00f0(lVar3);
    }
  }
  FUN_140d199e0(uStack_d8 ^ (ulonglong)auStack_218);
  return;
}

