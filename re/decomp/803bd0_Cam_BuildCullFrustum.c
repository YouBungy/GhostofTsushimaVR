// Cam_BuildCullFrustum @ 140803bd0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_BuildCullFrustum
               (longlong param_1,float *param_2,undefined4 *param_3,int param_4,float *param_5)

{
  float *pfVar1;
  float fVar2;
  float fVar3;
  float fVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  float fVar8;
  float fVar9;
  float fVar10;
  float fVar11;
  float fVar12;
  float fVar13;
  float fVar14;
  float fVar15;
  float fVar16;
  float fVar17;
  float fVar18;
  float fVar19;
  float fVar20;
  longlong lVar21;
  longlong lVar22;
  float fVar25;
  undefined1 auVar23 [16];
  undefined1 auVar24 [16];
  float fVar26;
  float fVar27;
  float fVar28;
  float fVar29;
  float fVar30;
  float fVar31;
  float fVar32;
  float fVar33;
  float fVar34;
  float fVar35;
  float afStack_e8 [8];
  undefined4 uStack_c8;
  undefined4 uStack_c4;
  undefined4 uStack_c0;
  float fStack_bc;
  undefined4 uStack_b8;
  undefined4 uStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined4 uStack_a0;
  undefined4 uStack_9c;
  undefined4 uStack_98;
  undefined4 uStack_94;
  undefined4 uStack_90;
  float fStack_8c;
  ulonglong uStack_88;
  
  uStack_88 = _DAT_141988190 ^ (ulonglong)afStack_e8;
  fVar2 = *(float *)(param_1 + 0x430);
  fVar3 = *(float *)(param_1 + 0x434);
  fVar4 = *(float *)(param_1 + 0x438);
  fVar5 = *(float *)(param_1 + 0x43c);
  afStack_e8[0] = 1.0;
  afStack_e8[1] = 0.0;
  afStack_e8[2] = 0.0;
  afStack_e8[3] = 0.0 - *param_2;
  afStack_e8[4] = -1.0;
  afStack_e8[5] = 0.0;
  afStack_e8[6] = 0.0;
  afStack_e8[7] = (float)*param_3;
  uStack_c8 = 0;
  uStack_c4 = 0x3f800000;
  uStack_c0 = 0;
  fStack_bc = 0.0 - param_2[1];
  uStack_b8 = 0;
  uStack_b4 = 0xbf800000;
  uStack_b0 = 0;
  uStack_ac = param_3[1];
  uStack_a8 = 0;
  uStack_a4 = 0;
  uStack_a0 = 0xbf800000;
  uStack_9c = param_3[2];
  fVar6 = *(float *)(param_1 + 0x440);
  fVar7 = *(float *)(param_1 + 0x444);
  fVar8 = *(float *)(param_1 + 0x448);
  fVar9 = *(float *)(param_1 + 0x44c);
  fVar10 = *(float *)(param_1 + 0x460);
  fVar11 = *(float *)(param_1 + 0x464);
  fVar12 = *(float *)(param_1 + 0x468);
  fVar13 = *(float *)(param_1 + 0x46c);
  uStack_98 = 0;
  uStack_94 = 0;
  uStack_90 = 0x3f800000;
  fStack_8c = 0.0 - param_2[2];
  fVar14 = *(float *)(param_1 + 0x450);
  fVar15 = *(float *)(param_1 + 0x454);
  fVar16 = *(float *)(param_1 + 0x458);
  fVar17 = *(float *)(param_1 + 0x45c);
  lVar22 = (longlong)param_4;
  fVar29 = fVar16;
  if (0 < param_4) {
    lVar21 = (longlong)afStack_e8 - (longlong)param_5;
    do {
      pfVar1 = (float *)(lVar21 + (longlong)param_5);
      fVar18 = *pfVar1;
      fVar19 = pfVar1[1];
      fVar29 = pfVar1[2];
      fVar20 = pfVar1[3];
      auVar23._0_4_ = fVar29 * fVar4;
      auVar23._4_4_ = fVar29 * fVar8;
      auVar23._8_4_ = fVar29 * fVar16;
      auVar23._12_4_ = fVar29 * fVar12;
      fVar33 = fVar19 * fVar3 + fVar18 * fVar2 + auVar23._0_4_ + fVar20 * fVar5;
      fVar34 = fVar19 * fVar7 + fVar18 * fVar6 + auVar23._4_4_ + fVar20 * fVar9;
      fVar35 = fVar19 * fVar15 + fVar18 * fVar14 + auVar23._8_4_ + fVar20 * fVar17;
      fVar27 = fVar33 * fVar33 + fVar34 * fVar34;
      fVar29 = fVar35 * fVar35 + 0.0;
      fVar31 = fVar33 * fVar33 + fVar34 * fVar34;
      fVar32 = fVar35 * fVar35 + 0.0;
      fVar28 = fVar27 + fVar29;
      fVar30 = fVar31 + fVar32;
      fVar27 = fVar27 + fVar29;
      fVar31 = fVar31 + fVar32;
      auVar24._4_4_ = fVar30;
      auVar24._0_4_ = fVar28;
      auVar24._8_4_ = fVar27;
      auVar24._12_4_ = fVar31;
      auVar24 = rsqrtps(auVar23,auVar24);
      fVar29 = auVar24._0_4_;
      fVar32 = auVar24._4_4_;
      fVar25 = auVar24._8_4_;
      fVar26 = auVar24._12_4_;
      fVar33 = ((0.0 - (fVar29 * fVar29 * fVar28 - 1.0)) * fVar29 * 0.5 + fVar29) * fVar33;
      fVar34 = ((0.0 - (fVar32 * fVar32 * fVar30 - 1.0)) * fVar32 * 0.5 + fVar32) * fVar34;
      fVar35 = ((0.0 - (fVar25 * fVar25 * fVar27 - 1.0)) * fVar25 * 0.5 + fVar25) * fVar35;
      fVar29 = fVar33 * *(float *)(param_1 + 0x550) + fVar34 * *(float *)(param_1 + 0x554) +
               fVar35 * *(float *)(param_1 + 0x558) + 0.0;
      *param_5 = fVar33;
      param_5[1] = fVar34;
      param_5[2] = fVar35;
      param_5[3] = (0.0 - ((0.0 - (fVar26 * fVar26 * fVar31 - 1.0)) * fVar26 * 0.5 + fVar26) *
                          (fVar19 * fVar11 + fVar18 * fVar10 + auVar23._12_4_ + fVar20 * fVar13)) +
                   fVar29;
      param_5 = param_5 + 4;
      lVar22 = lVar22 + -1;
    } while (lVar22 != 0);
  }
  FUN_140d199e0(uStack_88 ^ (ulonglong)afStack_e8,param_2,fVar29);
  return;
}

