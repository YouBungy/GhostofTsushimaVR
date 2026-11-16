// CamDrv_A34A80 @ 140a34a80

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A34A80(longlong param_1)

{
  undefined4 uVar1;
  longlong lVar2;
  float fVar3;
  char cVar4;
  int iVar5;
  float *pfVar6;
  undefined8 uVar7;
  float *pfVar8;
  float *pfVar9;
  longlong unaff_GS_OFFSET;
  undefined1 auVar10 [16];
  undefined1 auVar11 [16];
  undefined1 auVar12 [16];
  float fVar13;
  undefined1 auVar14 [16];
  float fVar15;
  float fVar21;
  float fVar22;
  float fVar23;
  undefined1 auVar16 [16];
  undefined1 auVar17 [16];
  undefined1 auVar18 [16];
  undefined1 auVar19 [16];
  undefined1 auVar20 [16];
  float fVar24;
  float fVar25;
  undefined1 auVar26 [12];
  float fVar28;
  float fVar29;
  undefined1 in_XMM3 [16];
  undefined1 auVar27 [16];
  float fVar30;
  float fVar31;
  float fVar33;
  float fVar34;
  float fVar35;
  undefined1 auVar32 [16];
  float fVar36;
  float fVar37;
  undefined1 auVar38 [16];
  undefined1 auStack_1e8 [32];
  float *pfStack_1c8;
  float *pfStack_1c0;
  float fStack_1b8;
  float fStack_1b4;
  float fStack_1b0;
  float fStack_1ac;
  undefined8 uStack_1a8;
  undefined8 uStack_1a0;
  undefined8 uStack_198;
  undefined8 uStack_190;
  undefined8 uStack_188;
  undefined8 uStack_180;
  float fStack_178;
  float fStack_174;
  float fStack_170;
  float fStack_16c;
  undefined1 auStack_168 [8];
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
  float fStack_138;
  float fStack_134;
  float fStack_130;
  float fStack_12c;
  undefined1 auStack_118 [64];
  ulonglong uStack_d8;
  
  uStack_d8 = _DAT_141988190 ^ (ulonglong)auStack_1e8;
  pfVar9 = *(float **)(param_1 + 0xa8);
  iVar5 = *(int *)(param_1 + 0xb0);
  pfVar8 = pfVar9 + iVar5;
  if (pfVar9 != pfVar8) {
    do {
      auVar26._4_8_ = 0;
      auVar26._0_4_ = *(float *)(param_1 + 0x8c);
      fVar13 = *pfVar9;
      if (ABS(*(float *)(param_1 + 0x8c)) < 0.1) {
        *(undefined4 *)(param_1 + 0x8c) = 0x44fa0000;
        auVar26 = ZEXT812(0x44fa0000);
        *(undefined4 *)(param_1 + 0x88) = 0x44fa0000;
      }
      auVar27._12_4_ = 0;
      auVar27._0_12_ = auVar26;
      fVar30 = *(float *)(param_1 + -0x140);
      fVar33 = *(float *)(param_1 + -0x13c);
      fVar34 = *(float *)(param_1 + -0x138);
      fVar35 = *(float *)(param_1 + -0x134);
      fVar15 = *(float *)(param_1 + -0x120);
      fVar21 = *(float *)(param_1 + -0x11c);
      fVar22 = *(float *)(param_1 + -0x118);
      fVar23 = *(float *)(param_1 + -0x114);
      fVar24 = auVar26._0_4_;
      fVar13 = fVar24 * 10.0 * fVar13;
      fVar28 = *(float *)(param_1 + -0x130);
      fVar29 = *(float *)(param_1 + -300);
      fVar36 = *(float *)(param_1 + -0x128);
      fVar37 = *(float *)(param_1 + -0x124);
      pfVar6 = (float *)func_0x00014093bbf0(param_1 + -0x290,&uStack_198);
      fVar25 = *pfVar6;
      fVar31 = pfVar6[1];
      fVar3 = pfVar6[2];
      pfVar6 = (float *)func_0x00014093bbf0(param_1 + -0x290,auStack_168);
      uStack_1a8 = (float *)CONCAT44(fVar13 * fVar33 + fVar29 * 0.0 + fVar21 * 0.0 + pfVar6[1],
                                     fVar13 * fVar30 + fVar28 * 0.0 + fVar15 * 0.0 + *pfVar6);
      uStack_1a0 = CONCAT44(fVar13 * fVar35 + fVar37 * 0.0 + fVar23 * 0.0 + pfVar6[3],
                            fVar13 * fVar34 + fVar36 * 0.0 + fVar22 * 0.0 + pfVar6[2]);
      FUN_14093ec30(param_1 + -0x290,&uStack_1a8);
      fVar13 = (float)uStack_1a8 - (fVar24 * fVar30 + fVar25);
      fVar33 = uStack_1a8._4_4_ - (fVar24 * fVar33 + fVar31);
      fVar35 = (float)uStack_1a0 - (fVar24 * fVar34 + fVar3);
      fVar13 = fVar13 * fVar13;
      fVar33 = fVar33 * fVar33;
      fVar35 = fVar35 * fVar35;
      fVar30 = fVar13 + fVar33;
      fVar34 = fVar35 + 0.0;
      fVar13 = fVar13 + fVar33;
      fVar35 = fVar35 + 0.0;
      auVar38._0_4_ = fVar30 + fVar34;
      auVar38._4_4_ = fVar13 + fVar35;
      auVar38._8_4_ = fVar30 + fVar34;
      auVar38._12_4_ = fVar13 + fVar35;
      in_XMM3 = rsqrtps(auVar27,auVar38);
      fVar13 = in_XMM3._0_4_;
      *(uint *)(param_1 + 0x8c) =
           -(uint)(1.1754944e-38 <= auVar38._0_4_) &
           (uint)(((0.0 - (fVar13 * fVar13 * auVar38._0_4_ - 1.0)) * fVar13 * 0.5 + fVar13) *
                 auVar38._0_4_);
      Cam_SetLocalMatrix(*(undefined8 *)(param_1 + 0x10),param_1 + -0x140);
      pfVar9 = pfVar9 + 1;
    } while (pfVar9 != pfVar8);
    iVar5 = *(int *)(param_1 + 0xb0);
  }
  if ((iVar5 < 0) && (*(int *)(param_1 + 0xbc) < 0)) {
    FUN_1405c1170((undefined8 *)(param_1 + 0xa8),0);
  }
  *(undefined4 *)(param_1 + 0xb0) = 0;
  cVar4 = func_0x0001404d6030(param_1 + 0x20);
  if (cVar4 != '\0') {
    fVar13 = (float)FUN_1404d7bc0(0x1419f2910);
    fStack_1b4 = fVar13;
    fVar30 = (float)FUN_1404d7c10(0x1419f2910);
    iVar5 = *(int *)(param_1 + 0x38);
    fVar33 = (float)*(int *)(param_1 + 0x80);
    fVar34 = (float)*(int *)(param_1 + 0x84);
    if (iVar5 == 0) {
      FUN_140976790(param_1 + 0x40,&fStack_1b4,&fStack_1b8);
      fVar13 = *(float *)(param_1 + 0x8c);
      fVar30 = *(float *)(param_1 + -0x140);
      fVar33 = *(float *)(param_1 + -0x13c);
      fVar34 = *(float *)(param_1 + -0x138);
      fVar35 = *(float *)(param_1 + -0x134);
      pfVar8 = (float *)func_0x00014093bbf0(param_1 + -0x290,&uStack_198);
      auVar27 = ZEXT416(*(uint *)(param_1 + 0x8c));
      fVar15 = fVar13 * fVar30 + *pfVar8;
      fVar21 = fVar13 * fVar33 + pfVar8[1];
      fVar22 = fVar13 * fVar34 + pfVar8[2];
      fVar23 = fVar13 * fVar35 + pfVar8[3];
      pfVar8 = (float *)FUN_1407df280(&uStack_198);
      fVar13 = fVar15 - *pfVar8;
      fVar30 = fVar21 - pfVar8[1];
      fVar33 = fVar22 - pfVar8[2];
      fVar34 = fVar23 - pfVar8[3];
      fVar15 = fVar15 - fVar13;
      fVar21 = fVar21 - fVar30;
      fVar22 = fVar22 - fVar33;
      uStack_188 = CONCAT44(fVar30,fVar13);
      uStack_180 = CONCAT44(fVar34,fVar33);
      fVar13 = fVar15 * fVar15 + fVar21 * fVar21;
      fVar30 = fVar22 * fVar22 + 0.0;
      fVar33 = fVar15 * fVar15 + fVar21 * fVar21;
      fVar35 = fVar22 * fVar22 + 0.0;
      auVar19._0_4_ = fVar13 + fVar30;
      auVar19._4_4_ = fVar33 + fVar35;
      auVar19._8_4_ = fVar13 + fVar30;
      auVar19._12_4_ = fVar33 + fVar35;
      auVar27 = rsqrtps(auVar27,auVar19);
      auVar12._4_4_ = -(uint)(1e-30 < auVar19._4_4_);
      auVar12._0_4_ = -(uint)(1e-30 < auVar19._0_4_);
      auVar12._8_4_ = -(uint)(1e-30 < auVar19._8_4_);
      auVar12._12_4_ = -(uint)(1e-30 < auVar19._12_4_);
      fVar13 = auVar27._0_4_;
      fVar30 = auVar27._4_4_;
      fVar33 = auVar27._8_4_;
      fVar35 = auVar27._12_4_;
      auVar20._0_4_ =
           ((0.0 - (fVar13 * fVar13 * auVar19._0_4_ - 1.0)) * fVar13 * 0.5 + fVar13) * fVar15;
      auVar20._4_4_ =
           ((0.0 - (fVar30 * fVar30 * auVar19._4_4_ - 1.0)) * fVar30 * 0.5 + fVar30) * fVar21;
      auVar20._8_4_ =
           ((0.0 - (fVar33 * fVar33 * auVar19._8_4_ - 1.0)) * fVar33 * 0.5 + fVar33) * fVar22;
      auVar20._12_4_ =
           ((0.0 - (fVar35 * fVar35 * auVar19._12_4_ - 1.0)) * fVar35 * 0.5 + fVar35) *
           (fVar23 - fVar34);
      _auStack_168 = blendvps(ZEXT816(0),auVar20,auVar12);
      uStack_198 = 0;
      uStack_190 = 0x3f800000;
      uVar7 = FUN_140977990(auStack_118,auStack_168,&uStack_198);
      FUN_140976f40(&uStack_1a8,uVar7);
      FUN_14093ec30(param_1 + -0x290,&uStack_188);
      FUN_14093c810(param_1 + -0x290,&uStack_1a8);
    }
    else if (iVar5 == 1) {
      uVar1 = *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x664);
      uStack_180 = CONCAT44(uVar1,uVar1);
      uStack_188 = CONCAT44(1.0 - fVar34 / (float)(_DAT_141a0ab28 / 2),
                            fVar33 / (float)(_DAT_141a0ab24 / 2) - 1.0);
      fVar13 = (float)FUN_1404d7c10(0x1419f2910);
      iVar5 = _DAT_141a0ab28 / 2;
      fVar30 = (float)FUN_1404d7bc0(0x1419f2910);
      uVar1 = *(undefined4 *)(*(longlong *)(param_1 + 0x10) + 0x664);
      uStack_1a0 = CONCAT44(uVar1,uVar1);
      uStack_1a8 = (float *)CONCAT44(1.0 - fVar13 / (float)iVar5,
                                     fVar30 / (float)(_DAT_141a0ab24 / 2) - 1.0);
      func_0x000140805c40(*(longlong *)(param_1 + 0x10),&fStack_178,&uStack_188);
      func_0x000140805c40(*(undefined8 *)(param_1 + 0x10),auStack_168,&uStack_1a8);
      lVar2 = *(longlong *)(param_1 + 0x10);
      fVar13 = *(float *)(param_1 + 0x8c);
      fVar30 = *(float *)(param_1 + -0x140);
      fVar33 = *(float *)(param_1 + -0x13c);
      fVar34 = *(float *)(param_1 + -0x138);
      fVar35 = *(float *)(lVar2 + 0x130);
      fVar15 = *(float *)(lVar2 + 0x134);
      fVar21 = *(float *)(lVar2 + 0x138);
      fVar22 = *(float *)(lVar2 + 0x13c);
      pfVar8 = (float *)func_0x00014093bbf0(param_1 + -0x290,&uStack_198);
      fVar23 = *(float *)(param_1 + -0x140);
      fVar28 = *(float *)(param_1 + -0x13c);
      fVar29 = *(float *)(param_1 + -0x138);
      fVar36 = (fVar13 * fVar30 + *pfVar8) * fVar23 + (fVar13 * fVar33 + pfVar8[1]) * fVar28 +
               (fVar13 * fVar34 + pfVar8[2]) * fVar29 + 0.0;
      fVar31 = (fVar35 * fVar23 + fVar15 * fVar28 + fVar21 * fVar29 + 0.0) - fVar36;
      fVar25 = (fVar23 * fStack_178 + fVar28 * fStack_174 + fVar29 * fStack_170 + 0.0) - fVar36;
      fVar37 = fVar25 - fVar31;
      fVar13 = (float)uStack_198;
      fVar30 = uStack_198._4_4_;
      fVar33 = (float)uStack_190;
      fVar34 = uStack_190._4_4_;
      if (0.0001 <= ABS(fVar37)) {
        fVar25 = fVar25 / fVar37;
        fVar13 = (fVar35 - fStack_178) * fVar25 + fStack_178;
        fVar30 = (fVar15 - fStack_174) * fVar25 + fStack_174;
        fVar33 = (fVar21 - fStack_170) * fVar25 + fStack_170;
        fVar34 = (fVar22 - fStack_16c) * fVar25 + fStack_16c;
      }
      fVar36 = (fVar23 * (float)auStack_168._0_4_ + fVar28 * (float)auStack_168._4_4_ +
               fVar29 * fStack_160 + 0.0) - fVar36;
      fVar31 = fVar36 - fVar31;
      if (0.0001 <= ABS(fVar31)) {
        fVar36 = fVar36 / fVar31;
        uStack_198._0_4_ = (fVar35 - (float)auStack_168._0_4_) * fVar36 + (float)auStack_168._0_4_;
        uStack_198._4_4_ = (fVar15 - (float)auStack_168._4_4_) * fVar36 + (float)auStack_168._4_4_;
        uStack_190._0_4_ = (fVar21 - fStack_160) * fVar36 + fStack_160;
        uStack_190._4_4_ = (fVar22 - fStack_15c) * fVar36 + fStack_15c;
      }
      uStack_198 = CONCAT44(*(float *)(param_1 + 0x74) - (uStack_198._4_4_ - fVar30),
                            *(float *)(param_1 + 0x70) - ((float)uStack_198 - fVar13));
      uStack_190 = CONCAT44(*(float *)(param_1 + 0x7c) - (uStack_190._4_4_ - fVar34),
                            *(float *)(param_1 + 0x78) - ((float)uStack_190 - fVar33));
      FUN_14093ec30(param_1 + -0x290,&uStack_198);
    }
    else if (iVar5 == 2) {
      if (ABS(*(float *)(param_1 + 0x8c)) < 0.1) {
        *(undefined4 *)(param_1 + 0x8c) = 0x44fa0000;
        *(undefined4 *)(param_1 + 0x88) = 0x44fa0000;
      }
      fVar13 = (float)_DAT_141a0ab24;
      fVar35 = -(float)_DAT_141a0ab28;
      fVar15 = fVar13 * fVar13 + 0.0;
      fVar21 = fVar35 * fVar35 + 0.0;
      fVar22 = fVar13 * fVar13 + 0.0;
      fVar23 = fVar35 * fVar35 + 0.0;
      auVar16._0_4_ = fVar15 + fVar21;
      auVar16._4_4_ = fVar22 + fVar23;
      auVar16._8_4_ = fVar15 + fVar21;
      auVar16._12_4_ = fVar22 + fVar23;
      auVar10._4_4_ = -(uint)(1e-30 < auVar16._4_4_);
      auVar10._0_4_ = -(uint)(1e-30 < auVar16._0_4_);
      auVar10._8_4_ = -(uint)(1e-30 < auVar16._8_4_);
      auVar10._12_4_ = -(uint)(1e-30 < auVar16._12_4_);
      auVar27 = rsqrtps(in_XMM3,auVar16);
      fVar15 = auVar27._0_4_;
      fVar21 = auVar27._4_4_;
      fVar22 = auVar27._8_4_;
      fVar23 = auVar27._12_4_;
      auVar14._0_4_ = fVar15 * 0.5;
      auVar14._4_4_ = fVar21 * 0.5;
      auVar14._8_4_ = fVar22 * 0.5;
      auVar14._12_4_ = fVar23 * 0.5;
      auVar17._0_4_ =
           ((0.0 - (fVar15 * fVar15 * auVar16._0_4_ - 1.0)) * auVar14._0_4_ + fVar15) * 0.0;
      auVar17._4_4_ =
           ((0.0 - (fVar21 * fVar21 * auVar16._4_4_ - 1.0)) * auVar14._4_4_ + fVar21) * fVar13;
      auVar17._8_4_ =
           ((0.0 - (fVar22 * fVar22 * auVar16._8_4_ - 1.0)) * auVar14._8_4_ + fVar22) * fVar35;
      auVar17._12_4_ =
           ((0.0 - (fVar23 * fVar23 * auVar16._12_4_ - 1.0)) * auVar14._12_4_ + fVar23) * fVar35;
      auVar38 = blendvps(ZEXT816(0),auVar17,auVar10);
      fVar15 = (auVar38._0_4_ + 0.0) - 0.0;
      fVar36 = (fVar33 + auVar38._4_4_) - fVar33;
      fVar37 = (fVar34 + auVar38._8_4_) - fVar34;
      fVar23 = (fStack_1b4 - fVar33) * fVar36;
      fVar29 = (fVar30 - fVar34) * fVar37;
      fVar22 = fVar15 * 0.0 + fVar23;
      fVar28 = fVar29 + 0.0;
      fVar23 = fVar15 * 0.0 + fVar23;
      fVar29 = fVar29 + 0.0;
      fVar13 = fVar15 * fVar15 + fVar36 * fVar36;
      fVar35 = fVar37 * fVar37 + 0.0;
      fVar15 = fVar15 * fVar15 + fVar36 * fVar36;
      fVar21 = fVar37 * fVar37 + 0.0;
      auVar32._0_4_ = fVar13 + fVar35;
      auVar32._4_4_ = fVar15 + fVar21;
      auVar32._8_4_ = fVar13 + fVar35;
      auVar32._12_4_ = fVar15 + fVar21;
      auVar27 = rcpps(auVar14,auVar32);
      auVar11._4_4_ = -(uint)(auVar32._4_4_ < 0.0001);
      auVar11._0_4_ = -(uint)(auVar32._0_4_ < 0.0001);
      auVar11._8_4_ = -(uint)(auVar32._8_4_ < 0.0001);
      auVar11._12_4_ = -(uint)(auVar32._12_4_ < 0.0001);
      fVar13 = auVar27._0_4_;
      fVar35 = auVar27._4_4_;
      fVar15 = auVar27._8_4_;
      fVar21 = auVar27._12_4_;
      auVar18._0_4_ = ((0.0 - (auVar32._0_4_ * fVar13 - 1.0)) * fVar13 + fVar13) * (fVar22 + fVar28)
      ;
      auVar18._4_4_ = ((0.0 - (auVar32._4_4_ * fVar35 - 1.0)) * fVar35 + fVar35) * (fVar23 + fVar29)
      ;
      auVar18._8_4_ = ((0.0 - (auVar32._8_4_ * fVar15 - 1.0)) * fVar15 + fVar15) * (fVar22 + fVar28)
      ;
      auVar18._12_4_ =
           ((0.0 - (auVar32._12_4_ * fVar21 - 1.0)) * fVar21 + fVar21) * (fVar23 + fVar29);
      auVar27 = blendvps(auVar18,ZEXT816(0),auVar11);
      fVar30 = auVar38._8_4_ * (fStack_1b4 - (auVar27._4_4_ * fVar36 + fVar33)) -
               (fVar30 - (auVar27._8_4_ * fVar37 + fVar34)) * auVar38._4_4_;
      fVar13 = (ABS(fVar30) /
               SQRT((float)(_DAT_141a0ab24 * _DAT_141a0ab24 + _DAT_141a0ab28 * _DAT_141a0ab28))) *
               9.0 + 1.0;
      if ((float)(-(uint)(fVar30 < 0.0) & 0xbf800000 | -(uint)(0.0 <= fVar30) & 0x3f800000) <= 0.0)
      {
        fVar13 = 1.0 / fVar13;
      }
      fVar13 = *(float *)(param_1 + 0x88) * fVar13;
      if (fVar13 <= 0.0) {
        fVar13 = 0.0;
      }
      fVar30 = fVar13 - *(float *)(param_1 + 0x88);
      uStack_188 = CONCAT44(*(float *)(param_1 + 0x74) - fVar30 * *(float *)(param_1 + -0x13c),
                            *(float *)(param_1 + 0x70) - fVar30 * *(float *)(param_1 + -0x140));
      uStack_180 = CONCAT44(*(float *)(param_1 + 0x7c) - fVar30 * *(float *)(param_1 + -0x134),
                            *(float *)(param_1 + 0x78) - fVar30 * *(float *)(param_1 + -0x138));
      FUN_14093ec30(param_1 + -0x290,&uStack_188);
      *(float *)(param_1 + 0x8c) = fVar13;
    }
    else if (iVar5 == 3) {
      uVar7 = FUN_140696130(param_1 + -0x290,auStack_118);
      FUN_140976790(uVar7,&fStack_1b4,&fStack_1b0);
      FUN_1404d7bc0(0x1419f2910);
      FUN_1404d7c10(0x1419f2910);
      if (DAT_1434db2a4 == '\0') {
        DAT_1434db2a4 = '\x01';
        FUN_140a2f2d0(2,0x141804788);
        FUN_140a2f2d0(2,0x1418047b0);
        FUN_140a2f2d0(3,0x1418047d8);
        FUN_140a2f2d0(3,0x141804818);
      }
      pfStack_1c0 = &fStack_178;
      pfStack_1c8 = &fStack_1ac;
      func_0x0001404cfb80(0x14,2,0x1418047b0);
      pfVar8 = (float *)CONCAT44(fStack_174,fStack_178);
      fVar13 = 1.0 - fStack_1ac;
      fVar30 = fVar13 * fStack_1ac * fVar13;
      fVar33 = fVar13 * fStack_1ac * fStack_1ac;
      pfStack_1c0 = (float *)&uStack_1a8;
      pfStack_1c8 = &fStack_1b8;
      fVar34 = (((fVar13 * fVar13 * fVar13 + fVar30 * 3.0) * pfVar8[2] +
                fVar30 * (pfVar8[5] - *pfVar8) * pfVar8[4]) -
               fVar33 * (pfVar8[5] - *pfVar8) * pfVar8[8]) +
               (fStack_1ac * fStack_1ac * fStack_1ac + fVar33 * 3.0) * pfVar8[7];
      func_0x0001404cfb80(0x14,2,0x141804788);
      fVar13 = 1.0 - fStack_1b8;
      fVar30 = fVar13 * fStack_1b8 * fVar13;
      fVar33 = fVar13 * fStack_1b8 * fStack_1b8;
      pfStack_1c0 = (float *)&uStack_1a8;
      pfStack_1c8 = &fStack_1b8;
      fVar13 = (((fVar13 * fVar13 * fVar13 + fVar30 * 3.0) * uStack_1a8[2] +
                fVar30 * (uStack_1a8[5] - *uStack_1a8) * uStack_1a8[4]) -
               fVar33 * (uStack_1a8[5] - *uStack_1a8) * uStack_1a8[8]) +
               (fStack_1b8 * fStack_1b8 * fStack_1b8 + fVar33 * 3.0) * uStack_1a8[7];
      if (fVar34 <= fVar13) {
        fVar13 = fVar34;
      }
      fVar30 = *(float *)(param_1 + 0x90);
      func_0x0001404cfb80(0x14,3,0x1418047d8);
      pfStack_1c0 = (float *)&uStack_1a8;
      pfStack_1c8 = &fStack_1b8;
      func_0x0001404cfb80(0x14,3,0x141804818);
      pfStack_1c8 = (float *)0x0;
      uStack_1a8 = (float *)0x3fa66666;
      uStack_1a0 = 0x3dcccccd;
      FUN_1404d0510();
      uStack_1a8 = (float *)0x3fa66666;
      uStack_1a0 = 0x3dcccccd;
      pfStack_1c8 = (float *)0x0;
      FUN_1404d0510();
      FUN_140977df0(&fStack_158);
      fVar13 = fVar13 * fVar30 * _DAT_141489e08;
      pfVar8 = (float *)func_0x00014093bbf0(param_1 + -0x290,&uStack_198);
      uStack_188 = CONCAT44(fVar13 * fStack_154 + fStack_144 * 0.0 + fStack_134 * 0.0 + pfVar8[1],
                            fVar13 * fStack_158 + fStack_148 * 0.0 + fStack_138 * 0.0 + *pfVar8);
      uStack_180 = CONCAT44(fVar13 * fStack_14c + fStack_13c * 0.0 + fStack_12c * 0.0 + pfVar8[3],
                            fVar13 * fStack_150 + fStack_140 * 0.0 + fStack_130 * 0.0 + pfVar8[2]);
      FUN_14093cbe0(param_1 + -0x290,&fStack_158);
      FUN_14093ec30(param_1 + -0x290,&uStack_188);
    }
    else if ((iVar5 == 4) && (*(longlong *)(param_1 + 0x98) != 0)) {
      lVar2 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
      if ((*(int *)(lVar2 + 0x15c) < _DAT_1434db2ac) &&
         (FUN_140d1a390(&DAT_1434db2ac), _DAT_1434db2ac == -1)) {
        _DAT_1434db2a8 = 12.566371 / (float)_DAT_141a0ab24;
        FUN_140d1a330(&DAT_1434db2ac);
      }
      if ((*(int *)(lVar2 + 0x15c) < _DAT_1434db2b4) &&
         (FUN_140d1a390(&DAT_1434db2b4), _DAT_1434db2b4 == -1)) {
        _DAT_1434db2b0 = -6.2831855 / (float)_DAT_141a0ab24;
        FUN_140d1a330(&DAT_1434db2b4);
      }
      FUN_1404d2780(_DAT_1434db2a8 * (fVar13 - fVar33) + *(float *)(param_1 + 0xa0));
      FUN_1407df280(&fStack_178);
      uStack_1a8 = (float *)0x0;
      uStack_1a0 = 0x3f800000;
      FUN_140977990(&fStack_158,&fStack_178,&uStack_1a8);
      FUN_14093cbe0(*(undefined8 *)(param_1 + 0x98),&fStack_158);
    }
    Cam_SetLocalMatrix(*(undefined8 *)(param_1 + 0x10),param_1 + -0x140);
  }
  FUN_140d199e0(uStack_d8 ^ (ulonglong)auStack_1e8);
  return;
}

