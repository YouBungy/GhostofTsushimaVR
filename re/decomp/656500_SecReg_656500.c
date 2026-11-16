// SecReg_656500 @ 140656500

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void SecReg_656500(longlong param_1,undefined8 param_2,int param_3)

{
  int iVar1;
  longlong lVar2;
  float fVar3;
  undefined8 uVar4;
  undefined8 uVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  char cVar12;
  uint uVar13;
  longlong lVar14;
  longlong lVar15;
  uint uVar16;
  longlong lVar17;
  uint uVar18;
  undefined8 *puVar19;
  longlong unaff_GS_OFFSET;
  float fVar20;
  float fVar21;
  float fVar22;
  undefined1 auVar24 [16];
  float fVar23;
  undefined1 auVar25 [16];
  undefined1 auVar26 [16];
  float fVar27;
  float fVar28;
  float fVar29;
  float afStack_128 [32];
  int iStack_a8;
  
  lVar14 = _DAT_1433b3ea0;
  uVar18 = 1;
  if ((*(ulonglong *)
        (*(longlong *)(param_1 + 0x1d0) +
        (longlong)((int)(param_3 + (param_3 >> 0x1f & 0x3fU)) >> 6) * 8) &
      1L << ((byte)param_3 & 0x3f)) != 0) {
    func_0x00014065e480(_DAT_1433b3ea0);
    uVar4 = *(undefined8 *)(lVar14 + 0x150);
    uVar5 = *(undefined8 *)(lVar14 + 0x158);
    uVar6 = *(undefined8 *)(lVar14 + 0x160);
    uVar7 = *(undefined8 *)(lVar14 + 0x168);
    uVar8 = *(undefined8 *)(lVar14 + 0x170);
    uVar9 = *(undefined8 *)(lVar14 + 0x178);
    uVar10 = *(undefined8 *)(lVar14 + 0x180);
    uVar11 = *(undefined8 *)(lVar14 + 0x188);
    if (_DAT_14339bcc0 == 0) {
      fVar22 = 10000.0;
    }
    else {
      fVar20 = (float)*(int *)(_DAT_14339bcc0 + 0x464) * 39.0625;
      fVar22 = (float)*(int *)(_DAT_14339bcc0 + 0x460) * 39.0625;
      auVar26._4_4_ = fVar20;
      auVar26._0_4_ = fVar22;
      auVar26._8_8_ = 0;
      auVar26 = rcpps(auVar26,_DAT_14112bc10);
      fVar29 = auVar26._0_4_;
      auVar24._0_4_ = (float)DAT_14112bc10 * fVar29 - 1.0;
      auVar24._4_4_ = DAT_14112bc10._4_4_ * auVar26._4_4_ - 1.0;
      auVar24._8_4_ = DAT_14112bc10._8_4_ * auVar26._8_4_ - 1.0;
      auVar24._12_4_ = DAT_14112bc10._12_4_ * auVar26._12_4_ - 1.0;
      fVar22 = ((float)(*(int *)(_DAT_14339bcc0 + 0x468) + -1) * 39.0625 - fVar22) *
               ((0.0 - auVar24._0_4_) * fVar29 + fVar29);
      auVar24 = rcpps(auVar24,_DAT_141122160);
      fVar29 = auVar24._0_4_;
      fVar20 = ((float)(*(int *)(_DAT_14339bcc0 + 0x46c) + -1) * 39.0625 - fVar20) *
               ((0.0 - ((float)DAT_141122160 * fVar29 - 1.0)) * fVar29 + fVar29);
      if (fVar22 <= fVar20) {
        fVar22 = fVar20;
      }
    }
    if ((*(int *)(*(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8)
                 + 0x15c) < _DAT_1433b3aa0) && (FUN_140d1a390(&DAT_1433b3aa0), _DAT_1433b3aa0 == -1)
       ) {
      _DAT_1433b3a90 = 0;
      uRam00000001433b3a98 = 0;
      FUN_140d1a330(&DAT_1433b3aa0);
    }
    uVar16 = param_3 >> 0x1f & 7;
    uVar13 = param_3 + uVar16;
    iStack_a8 = 0;
    fVar20 = 0.0;
    fVar29 = 0.0;
    fVar27 = (float)(int)((uVar13 & 7) - uVar16) * fVar22 + (_DAT_1433b3a90 - fVar22 * 4.0);
    fVar28 = (float)((int)uVar13 >> 3) * fVar22 + (DAT_1433b3a90_4 - fVar22 * 16.0);
    if ((_DAT_14339bcc0 != 0) && (0 < *(int *)(_DAT_14339bcc0 + 0x3a8))) {
      lVar14 = *(longlong *)(*(longlong *)(_DAT_14339bcc0 + 0x3a0) + 8);
      fVar20 = *(float *)(lVar14 + 0x198);
      fVar29 = *(float *)(lVar14 + 0x19c);
    }
    do {
      uVar13 = uVar18 - 1;
      fVar23 = fVar27;
      if ((uVar13 & 1) != 0) {
        fVar23 = fVar27 + fVar22;
      }
      fVar21 = fVar28;
      if ((uVar13 & 2) != 0) {
        fVar21 = fVar28 + fVar22;
      }
      auVar25._4_4_ = fVar21;
      auVar25._0_4_ = fVar23;
      fVar23 = fVar29;
      if ((uVar13 & 4) != 0) {
        fVar23 = fVar20;
      }
      lVar14 = (longlong)iStack_a8;
      iStack_a8 = iStack_a8 + 1;
      auVar25._8_4_ = fVar23;
      auVar25._12_4_ = 0x3f800000;
      *(undefined1 (*) [16])(afStack_128 + lVar14 * 4) = auVar25;
      fVar23 = fVar27;
      if ((uVar18 & 1) != 0) {
        fVar23 = fVar27 + fVar22;
      }
      fVar21 = fVar28;
      if ((uVar18 & 2) != 0) {
        fVar21 = fVar28 + fVar22;
      }
      fVar3 = fVar29;
      if ((uVar18 & 4) != 0) {
        fVar3 = fVar20;
      }
      lVar14 = (longlong)iStack_a8;
      iStack_a8 = iStack_a8 + 1;
      afStack_128[lVar14 * 4] = fVar23;
      afStack_128[lVar14 * 4 + 1] = fVar21;
      afStack_128[lVar14 * 4 + 2] = fVar3;
      afStack_128[lVar14 * 4 + 3] = 1.0;
      fVar23 = fVar27;
      if ((uVar13 & 1) != 0) {
        fVar23 = fVar27 + fVar22;
      }
      fVar21 = fVar28;
      if ((uVar18 + 1 & 2) != 0) {
        fVar21 = fVar28 + fVar22;
      }
      fVar3 = fVar29;
      if ((uVar18 + 1 & 4) != 0) {
        fVar3 = fVar20;
      }
      lVar14 = (longlong)iStack_a8;
      iStack_a8 = iStack_a8 + 1;
      uVar13 = uVar18 + 2;
      afStack_128[lVar14 * 4] = fVar23;
      afStack_128[lVar14 * 4 + 1] = fVar21;
      afStack_128[lVar14 * 4 + 2] = fVar3;
      afStack_128[lVar14 * 4 + 3] = 1.0;
      fVar23 = fVar27;
      if ((uVar13 & 1) != 0) {
        fVar23 = fVar27 + fVar22;
      }
      fVar21 = fVar28;
      if ((uVar13 & 2) != 0) {
        fVar21 = fVar28 + fVar22;
      }
      fVar3 = fVar29;
      if ((uVar13 & 4) != 0) {
        fVar3 = fVar20;
      }
      lVar14 = (longlong)iStack_a8;
      uVar18 = uVar18 + 4;
      iStack_a8 = iStack_a8 + 1;
      afStack_128[lVar14 * 4] = fVar23;
      afStack_128[lVar14 * 4 + 1] = fVar21;
      afStack_128[lVar14 * 4 + 2] = fVar3;
      afStack_128[lVar14 * 4 + 3] = 1.0;
    } while ((int)uVar18 < 9);
    lVar17 = (longlong)param_3 * 0x100 + *(longlong *)(param_1 + 0x18);
    *(undefined8 *)(lVar17 + 0x10) = uVar4;
    *(undefined8 *)(lVar17 + 0x18) = uVar5;
    *(undefined8 *)(lVar17 + 0x20) = uVar6;
    *(undefined8 *)(lVar17 + 0x28) = uVar7;
    *(undefined8 *)(lVar17 + 0x30) = uVar8;
    *(undefined8 *)(lVar17 + 0x38) = uVar9;
    *(undefined8 *)(lVar17 + 0x40) = uVar10;
    *(undefined8 *)(lVar17 + 0x48) = uVar11;
    FUN_1406482b0(lVar17);
    FUN_14064e590(lVar17,*(undefined8 *)(lVar17 + 0xb8));
    lVar14 = *(longlong *)(lVar17 + 0xb8);
    lVar2 = *(longlong *)(lVar17 + 0xe0);
    lVar15 = (longlong)*(int *)(lVar14 + 0x620) * 0xa8;
    puVar19 = (undefined8 *)(lVar15 + 0x88 + lVar14);
    uVar4 = puVar19[1];
    *(undefined8 *)(lVar17 + 0xc0) = *puVar19;
    *(undefined8 *)(lVar17 + 200) = uVar4;
    puVar19 = (undefined8 *)(lVar15 + 0x98 + lVar14);
    uVar4 = puVar19[1];
    *(undefined8 *)(lVar17 + 0xd0) = *puVar19;
    *(undefined8 *)(lVar17 + 0xd8) = uVar4;
    cVar12 = FUN_14064aeb0(lVar2,lVar17,param_2,afStack_128,0);
    if (cVar12 == '\0') {
      FUN_140645aa0(lVar17);
    }
    else {
      *(int *)(lVar17 + 0x58) = _DAT_14339e5b0;
      lVar14 = (longlong)_DAT_14339e5b0;
      _DAT_14339e5b0 = _DAT_14339e5b0 + 1;
      *(longlong *)(lVar14 * 8 + 0x14339e498) = lVar17;
      iVar1 = *(int *)(param_1 + 0x1b8);
      *(int *)(param_1 + 0x1b8) = iVar1 + 1;
      *(longlong *)(param_1 + 0x198 + (longlong)iVar1 * 8) = lVar17;
      puVar19 = (undefined8 *)((longlong)param_3 * 0x40 + _DAT_1433b32f8);
      uVar4 = *(undefined8 *)(lVar2 + 0x928);
      uVar5 = *(undefined8 *)(lVar2 + 0x930);
      uVar6 = *(undefined8 *)(lVar2 + 0x938);
      uVar7 = *(undefined8 *)(lVar2 + 0x940);
      uVar8 = *(undefined8 *)(lVar2 + 0x948);
      uVar9 = *(undefined8 *)(lVar2 + 0x950);
      uVar10 = *(undefined8 *)(lVar2 + 0x958);
      *puVar19 = *(undefined8 *)(lVar2 + 0x920);
      puVar19[1] = uVar4;
      puVar19[2] = uVar5;
      puVar19[3] = uVar6;
      puVar19[4] = uVar7;
      puVar19[5] = uVar8;
      puVar19[6] = uVar9;
      puVar19[7] = uVar10;
    }
  }
  return;
}

