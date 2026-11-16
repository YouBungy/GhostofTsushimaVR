// List2_Build_6319C0 @ 1406319c0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void List2_Build_6319C0(longlong param_1)

{
  char cVar1;
  int iVar2;
  int iVar3;
  longlong lVar4;
  int iVar5;
  float *pfVar6;
  undefined8 uVar7;
  longlong lVar8;
  int iVar9;
  undefined4 *puVar10;
  int iVar11;
  int iVar12;
  int iVar13;
  int *piVar14;
  uint uVar15;
  longlong unaff_GS_OFFSET;
  bool bVar16;
  float fVar17;
  float fVar18;
  int iVar19;
  float fVar20;
  float fVar23;
  uint uVar24;
  float fVar25;
  uint uVar26;
  undefined1 in_XMM2 [16];
  undefined1 auVar21 [16];
  float fVar27;
  undefined1 auVar22 [16];
  uint uVar28;
  undefined1 in_XMM4 [16];
  float fVar29;
  float fVar30;
  float fVar31;
  float fVar32;
  float fVar33;
  float fVar34;
  float fVar35;
  undefined1 auStack_168 [32];
  int iStack_148;
  undefined8 uStack_138;
  undefined8 uStack_130;
  int *piStack_128;
  undefined8 uStack_120;
  undefined1 auStack_118 [16];
  float fStack_108;
  float fStack_104;
  float fStack_100;
  float fStack_fc;
  uint uStack_f8;
  uint uStack_f4;
  uint uStack_f0;
  uint uStack_ec;
  undefined1 auStack_e8 [16];
  uint uStack_d8;
  uint uStack_d4;
  uint uStack_d0;
  uint uStack_cc;
  undefined4 uStack_c8;
  undefined4 uStack_c4;
  undefined4 uStack_c0;
  undefined4 uStack_bc;
  ulonglong uStack_b8;
  
  uStack_b8 = _DAT_141988190 ^ (ulonglong)auStack_168;
  *(undefined4 *)(param_1 + 0x478) = 0;
  if ((_DAT_14339bda0 < 1) || (*_DAT_14339bd98 == 0)) goto LAB_1406323ef;
  bVar16 = DAT_143395e30 != '\0';
  if ((bool)*(char *)(param_1 + 0x47c) != bVar16) {
    iVar9 = 0;
    *(bool *)(param_1 + 0x47c) = bVar16;
    lVar4 = 0;
    do {
      fVar17 = (float)FUN_14062ef30(iVar9,bVar16);
      lVar8 = *(longlong *)(param_1 + 0xf0);
      iVar9 = iVar9 + 1;
      *(undefined1 *)(lVar4 + 0x9c + lVar8) = 1;
      *(float *)(lVar4 + 0x10 + lVar8) = fVar17 / (float)*(int *)(lVar4 + 8 + lVar8);
      lVar4 = lVar4 + 0xa0;
    } while (iVar9 < 3);
    *(undefined1 *)(param_1 + 0x47d) = 1;
  }
  lVar4 = _DAT_1434c6f20;
  fVar17 = 0.0;
  fVar33 = 0.0;
  fVar34 = 0.0;
  fVar35 = 0.0;
  piStack_128 = (int *)0x0;
  uStack_120 = 0;
  if ((_DAT_14339bde8 < 1) ||
     (pfVar6 = (float *)(_DAT_14339bde0 + 4 + (longlong)(_DAT_14339bde8 + -1) * 0x10),
     pfVar6 == (float *)0x0)) {
    fVar29 = *(float *)(_DAT_141edbcc0 + 0x8c0);
    fVar30 = *(float *)(_DAT_141edbcc0 + 0x8c4);
    uStack_138 = *(int **)(_DAT_141edbcc0 + 0x8c0);
    fVar31 = *(float *)(_DAT_141edbcc0 + 0x8c8);
    fVar32 = *(float *)(_DAT_141edbcc0 + 0x8cc);
    uStack_130 = *(undefined8 *)(_DAT_141edbcc0 + 0x8c8);
    if ((_DAT_1414990d0 != 1) &&
       (((_DAT_1434c6f20 != 0 && (*(longlong *)(_DAT_1434c6f20 + 0x5b0) != 0)) &&
        (cVar1 = func_0x000140a30ca0(), cVar1 != '\0')))) {
      pfVar6 = (float *)func_0x00014093bbf0(lVar4,&fStack_108);
      fVar29 = *pfVar6;
      fVar30 = pfVar6[1];
      uStack_138 = *(int **)pfVar6;
      fVar31 = pfVar6[2];
      fVar32 = pfVar6[3];
      uStack_130 = *(undefined8 *)(pfVar6 + 2);
    }
    fVar17 = *(float *)(_DAT_141edbcc0 + 0x140);
    fVar33 = *(float *)(_DAT_141edbcc0 + 0x144);
    piStack_128 = *(int **)(_DAT_141edbcc0 + 0x140);
    fVar34 = *(float *)(_DAT_141edbcc0 + 0x148);
    fVar35 = *(float *)(_DAT_141edbcc0 + 0x14c);
    uStack_120 = *(undefined8 *)(_DAT_141edbcc0 + 0x148);
  }
  else {
    fVar31 = pfVar6[2];
    fVar29 = *pfVar6;
    fVar30 = pfVar6[1];
    uStack_138 = *(int **)pfVar6;
    uStack_130 = CONCAT44(fVar31,pfVar6[2]);
    fVar32 = fVar31;
  }
  *(int *)(param_1 + 0x480) = (*(int *)(param_1 + 0x480) + 1) % *(int *)(param_1 + 0xf8);
  if ((*(char *)(param_1 + 0x47d) == '\0') && (*(int *)(_DAT_141edbcc0 + 0x7d8) == 0)) {
    bVar16 = false;
    *(undefined1 *)(param_1 + 0x47d) = 0;
  }
  else {
    *(undefined1 *)(param_1 + 0x47d) = 0;
    bVar16 = true;
    *(undefined4 *)(param_1 + 0x480) = 1;
  }
  iVar9 = *(int *)(param_1 + 0xf8) + -1;
  if (-1 < iVar9) {
    auVar21 = rcpps(in_XMM2,_DAT_14112a580);
    lVar4 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
    fVar20 = auVar21._0_4_;
    fVar23 = auVar21._4_4_;
    fVar25 = auVar21._8_4_;
    fVar27 = auVar21._12_4_;
    do {
      iVar5 = (*(int *)(param_1 + 0x480) + iVar9) % *(int *)(param_1 + 0xf8);
      lVar8 = (longlong)iVar5 * 0xa0 + *(longlong *)(param_1 + 0xf0);
      if ((*(int *)(lVar4 + 0x15c) < _DAT_14339cdf0) &&
         (FUN_140d1a390(&DAT_14339cdf0), _DAT_14339cdf0 == -1)) {
        _DAT_14339cde0 = ZEXT816(0);
        FUN_140d1a330(&DAT_14339cdf0);
      }
      _DAT_14339cde0 = (fVar17 - _DAT_14339cde0) * 0.02 + _DAT_14339cde0;
      DAT_14339cde0_4 = (fVar33 - DAT_14339cde0_4) * 0.02 + DAT_14339cde0_4;
      fRam000000014339cde8 = (fVar34 - fRam000000014339cde8) * 0.02 + fRam000000014339cde8;
      fRam000000014339cdec = (fVar35 - fRam000000014339cdec) * 0.02 + fRam000000014339cdec;
      if (DAT_143395e30 == '\0') {
        fVar18 = 100.0;
      }
      else {
        fVar18 = 300.0;
      }
      fVar18 = (float)*(int *)(lVar8 + 8) * *(float *)(lVar8 + 0x10) * fVar18;
      auStack_118._0_4_ =
           fVar18 * _DAT_14339cde0 * ((0.0 - (fVar20 * 750.0 - 1.0)) * fVar20 + fVar20) + fVar29;
      auStack_118._4_4_ =
           fVar18 * DAT_14339cde0_4 * ((0.0 - (fVar23 * 750.0 - 1.0)) * fVar23 + fVar23) + fVar30;
      auStack_118._8_4_ =
           fVar18 * fRam000000014339cde8 * ((0.0 - (fVar25 * 750.0 - 1.0)) * fVar25 + fVar25) +
           fVar31;
      auStack_118._12_4_ =
           fVar18 * fRam000000014339cdec * ((0.0 - (fVar27 * 750.0 - 1.0)) * fVar27 + fVar27) +
           fVar32;
      FUN_1406317d0();
      if (0 < *(int *)(lVar8 + 0x94)) {
        iVar9 = *(int *)(param_1 + 0x478);
        *(int *)(param_1 + 0x478) = iVar9 + 1;
        *(int *)(param_1 + 0x470 + (longlong)iVar9 * 4) = iVar5;
        break;
      }
      iVar9 = iVar9 + -1;
    } while (-1 < iVar9);
  }
  uVar15 = 0xffffffff;
  if (bVar16) {
    iVar9 = func_0x0001404d55f0(0x1419f2400);
    if (iVar9 == 0) {
      iVar9 = 2;
    }
    else if (iVar9 == 1) {
      iVar9 = 3;
    }
    else {
      iVar9 = -1;
    }
    cVar1 = func_0x0001407ca300();
    if (cVar1 == '\0') {
      *(undefined4 *)((longlong)iVar9 * 0xa0 + 0x94 + *(longlong *)(param_1 + 0xf0)) = 0;
      lVar4 = (longlong)iVar9 * 0xa0 + *(longlong *)(param_1 + 0xf0);
      uStack_138 = *(int **)(lVar4 + 0x14);
      uStack_130 = *(undefined8 *)(lVar4 + 0x1c);
      FUN_140622ad0(lVar4,&uStack_138);
      iVar5 = *(int *)(param_1 + 0x478);
      *(int *)(param_1 + 0x478) = iVar5 + 1;
      *(int *)(param_1 + 0x470 + (longlong)iVar5 * 4) = iVar9;
      func_0x0001407cb200();
      goto LAB_140631df2;
    }
    iVar5 = *(int *)(param_1 + 0x478);
    if (0 < iVar5) {
      if ((*(int *)(param_1 + 0x470) != iVar9) &&
         (cVar1 = FUN_140627300(param_1,iVar9,&uStack_138,&piStack_128), cVar1 != '\0')) {
        iVar5 = *(int *)(param_1 + 0x478);
        *(int *)(param_1 + 0x478) = iVar5 + 1;
        *(int *)(param_1 + 0x470 + (longlong)iVar5 * 4) = iVar9;
      }
      goto LAB_140631df2;
    }
  }
  else {
LAB_140631df2:
    iVar5 = *(int *)(param_1 + 0x478);
  }
  if (iVar5 == 0) {
    cVar1 = func_0x0001407ca300(0x14179fb10);
    if (cVar1 == '\0') {
      iVar9 = func_0x0001404d55f0(0x1419f2400);
      if (iVar9 == 0) {
        _DAT_14339cdf4 = 2;
      }
      else if (iVar9 == 1) {
        _DAT_14339cdf4 = 3;
      }
      else {
        _DAT_14339cdf4 = 0xffffffff;
      }
    }
    iVar5 = _DAT_14339cdf8;
    iVar9 = *(int *)(param_1 + 0x478);
    *(int *)(param_1 + 0x478) = iVar9 + 1;
    *(uint *)(param_1 + 0x470 + (longlong)iVar9 * 4) = _DAT_14339cdf4;
    lVar4 = (longlong)(int)_DAT_14339cdf4 * 0xa0 + *(longlong *)(param_1 + 0xf0);
    iVar9 = iVar5 / 6;
    auVar21 = *(undefined1 (*) [16])(lVar4 + 0x14);
    iVar19 = auVar21._0_4_;
    iVar5 = iVar5 % 6;
    iVar11 = auVar21._8_4_ - iVar19;
    iVar2 = iVar5 * iVar11;
    iVar13 = auVar21._4_4_;
    iVar12 = auVar21._12_4_ - iVar13;
    iVar3 = iVar12 * iVar9;
    iVar11 = (iVar5 + 1) * iVar11;
    uStack_138 = (int *)CONCAT44(iVar3 / 6 + (iVar3 >> 0x1f) +
                                 (int)(((longlong)iVar3 / 6 + ((longlong)iVar3 >> 0x3f) &
                                       0xffffffffU) >> 0x1f) + iVar13,
                                 iVar2 / 6 + (iVar2 >> 0x1f) +
                                 (int)(((longlong)iVar2 / 6 + ((longlong)iVar2 >> 0x3f) &
                                       0xffffffffU) >> 0x1f) + iVar19);
    iVar12 = (iVar9 + 1) * iVar12;
    uStack_130 = CONCAT44(iVar12 / 6 + (iVar12 >> 0x1f) +
                          (int)(((longlong)iVar12 / 6 + ((longlong)iVar12 >> 0x3f) & 0xffffffffU) >>
                               0x1f) + iVar13,
                          iVar11 / 6 + (iVar11 >> 0x1f) +
                          (int)(((longlong)iVar11 / 6 + ((longlong)iVar11 >> 0x3f) & 0xffffffffU) >>
                               0x1f) + iVar19);
    FUN_140622ad0(lVar4,&uStack_138);
    iVar9 = *(int *)(lVar4 + 0x94);
    iVar5 = iVar9 + -1;
    if (_DAT_14339cdfc < iVar5) {
      iVar5 = _DAT_14339cdfc;
    }
    auVar21 = *(undefined1 (*) [16])(lVar4 + 0x34 + (longlong)iVar5 * 0x10);
    *(undefined4 *)(lVar4 + 0x94) = 0;
    iVar5 = *(int *)(lVar4 + 0x94);
    iVar2 = _DAT_14339cdfc + 1;
    *(int *)(lVar4 + 0x94) = iVar5 + 1;
    _DAT_14339cdfc = iVar2;
    *(undefined1 (*) [16])(lVar4 + 0x34 + (longlong)iVar5 * 0x10) = auVar21;
    if (iVar9 <= iVar2) {
      _DAT_14339cdf8 = _DAT_14339cdf8 + 1;
      _DAT_14339cdfc = 0;
      if (0x23 < _DAT_14339cdf8) {
        _DAT_14339cdf8 = 0;
        cVar1 = func_0x0001407ca300();
        if (cVar1 == '\0') {
          iVar9 = func_0x0001404d55f0();
          if (iVar9 == 0) {
            uVar15 = 2;
          }
          else if (iVar9 == 1) {
            uVar15 = 3;
          }
          if (_DAT_14339cdf4 == uVar15) {
            func_0x0001407cb200();
          }
        }
        _DAT_14339cdf4 = _DAT_14339cdf4 + 1 & 0x80000007;
        if ((int)_DAT_14339cdf4 < 0) {
          _DAT_14339cdf4 = (_DAT_14339cdf4 - 1 | 0xfffffff8) + 1;
        }
      }
    }
  }
  piStack_128 = (int *)(param_1 + 0x470);
  iVar9 = 0;
  iStack_148 = 0;
  uStack_138 = piStack_128 + *(int *)(param_1 + 0x478);
  if (piStack_128 != uStack_138) {
    lVar4 = 0;
    do {
      iVar5 = *piStack_128;
      iVar3 = 0;
      puVar10 = (undefined4 *)((longlong)iVar5 * 0xa0 + *(longlong *)(param_1 + 0xf0));
      puVar10[0x26] = iVar9;
      iVar2 = iStack_148;
      if (0 < (int)puVar10[0x25]) {
        piVar14 = puVar10 + 0xd;
        iVar9 = iStack_148;
        do {
          fVar17 = (float)puVar10[3];
          uStack_c8 = 0;
          uStack_c4 = 0;
          uStack_c0 = 0;
          uStack_bc = 0x3f800000;
          iVar9 = iVar9 + 1;
          auStack_118._0_8_ = lVar4 + 1;
          auVar22._0_4_ = (float)piVar14[2] * fVar17 - (float)*piVar14 * fVar17;
          fVar34 = (float)piVar14[3] * fVar17 - (float)piVar14[1] * fVar17;
          auVar21._4_4_ = fVar34;
          auVar21._0_4_ = fVar34;
          auVar21._8_4_ = fVar34;
          auVar21._12_4_ = fVar34;
          in_XMM4 = rcpps(in_XMM4,auVar21);
          auVar22._4_4_ = auVar22._0_4_;
          auVar22._8_4_ = auVar22._0_4_;
          auVar22._12_4_ = auVar22._0_4_;
          fStack_108 = ((float)piVar14[2] * fVar17 + (float)*piVar14 * fVar17) * 0.5 + 0.0;
          fStack_104 = ((float)piVar14[3] * fVar17 + (float)piVar14[1] * fVar17) * 0.5 + 0.0;
          fStack_100 = (fVar17 * 0.0 + fVar17 * 0.0) * 0.5 + 500000.0;
          fStack_fc = (fVar17 * 0.0 + fVar17 * 0.0) * 0.5 + 500000.0;
          auVar21 = rcpps(ZEXT816(0),auVar22);
          fVar17 = auVar21._0_4_;
          uVar15 = (uint)DAT_141129cf0;
          uVar24 = DAT_141129cf0._4_4_;
          uVar26 = DAT_141129cf0._8_4_;
          uVar28 = DAT_141129cf0._12_4_;
          fVar33 = in_XMM4._0_4_;
          uStack_d8 = uVar15 & 0x80000000;
          uStack_d4 = uVar24 & 0x80000000;
          uStack_d0 = uVar26 & 0xb58637bd;
          uStack_cc = uVar28 & 0x80000000;
          fVar17 = (0.0 - (fVar17 * auVar22._0_4_ - 1.0)) * fVar17 + fVar17;
          fVar17 = fVar17 + fVar17;
          fVar33 = (0.0 - (fVar33 * fVar34 - 1.0)) * fVar33 + fVar33;
          fVar33 = fVar33 + fVar33;
          uStack_f8 = (uint)(fVar17 * 1.0) & uVar15;
          uStack_f4 = (uint)(fVar17 * 0.0) & uVar24;
          uStack_f0 = (uint)(fVar17 * 0.0) & uVar26;
          uStack_ec = (uint)(fVar17 * 0.0) & uVar28;
          auStack_e8._0_4_ = (uint)(fVar33 * 0.0) & uVar15;
          auStack_e8._4_4_ = (uint)(fVar33 * 1.0) & uVar24;
          auStack_e8._8_4_ = (uint)(fVar33 * 0.0) & uVar26;
          auStack_e8._12_4_ = (uint)(fVar33 * 0.0) & uVar28;
          FUN_140806b20(*(undefined8 *)(param_1 + 0x230 + lVar4 * 8),&uStack_f8,&fStack_108);
          lVar4 = *(longlong *)(param_1 + 0x298 + lVar4 * 8);
          iVar2 = func_0x0001404d55f0(0x1419f2400);
          if (iVar2 == 0) {
            iVar2 = 8;
          }
          else if (iVar2 == 1) {
            iVar2 = 0xb;
          }
          else {
            iVar2 = -2;
          }
          uVar7 = 0x2000;
          if (iVar5 != iVar2) {
            uVar7 = 0x800;
          }
          func_0x0001404bee50(lVar4,uVar7);
          iVar2 = func_0x0001404d55f0(0x1419f2400);
          if (iVar2 == 0) {
            iVar2 = 8;
          }
          else if (iVar2 == 1) {
            iVar2 = 0xb;
          }
          else {
            iVar2 = -2;
          }
          iVar3 = iVar3 + 1;
          piVar14 = piVar14 + 4;
          *(uint *)(lVar4 + 0x14) = (iVar5 == iVar2) + 4;
          *(undefined4 *)(lVar4 + 0x10) = *puVar10;
          lVar8 = (longlong)_DAT_14339be98;
          _DAT_14339be98 = _DAT_14339be98 + 1;
          *(longlong *)(lVar8 * 8 + 0x14339be38) = lVar4;
          lVar4 = auStack_118._0_8_;
          iVar2 = iVar9;
        } while (iVar3 < (int)puVar10[0x25]);
      }
      iStack_148 = iVar2;
      piStack_128 = piStack_128 + 1;
    } while (piStack_128 != uStack_138);
  }
  *(undefined8 *)(param_1 + 0x4b0) = *(undefined8 *)(param_1 + 0x490);
  *(undefined8 *)(param_1 + 0x4b8) = *(undefined8 *)(param_1 + 0x498);
  *(undefined8 *)(param_1 + 0x4c0) = *(undefined8 *)(param_1 + 0x4a0);
  *(undefined8 *)(param_1 + 0x4c8) = *(undefined8 *)(param_1 + 0x4a8);
  iVar9 = func_0x0001404d55f0(0x1419f2400);
  if (iVar9 == 0) {
    lVar8 = 0x334;
    lVar4 = 0x32c;
  }
  else if (iVar9 == 1) {
    lVar8 = 0x514;
    lVar4 = 0x50c;
  }
  else {
    lVar8 = -0x8c;
    lVar4 = -0x94;
  }
  piVar14 = (int *)(lVar8 + *(longlong *)(param_1 + 0xf0));
  iVar9 = *piVar14;
  iVar5 = piVar14[1];
  iVar2 = piVar14[3];
  fVar17 = *(float *)(lVar4 + *(longlong *)(param_1 + 0xf0));
  *(float *)(param_1 + 0x4a0) = (float)piVar14[2] * fVar17;
  *(float *)(param_1 + 0x4a4) = (float)iVar2 * fVar17;
  *(float *)(param_1 + 0x4a8) = fVar17 * 0.0;
  *(float *)(param_1 + 0x4ac) = fVar17 * 0.0;
  *(float *)(param_1 + 0x490) = (float)iVar9 * fVar17;
  *(float *)(param_1 + 0x494) = (float)iVar5 * fVar17;
  *(float *)(param_1 + 0x498) = fVar17 * 0.0;
  *(float *)(param_1 + 0x49c) = fVar17 * 0.0;
LAB_1406323ef:
  FUN_140d199e0(uStack_b8 ^ (ulonglong)auStack_168);
  return;
}

