// Cam_SetViewProjFrustum @ 140806ba0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_SetViewProjFrustum(longlong param_1,float *param_2,float *param_3)

{
  undefined1 auVar1 [16];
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
  undefined8 uVar18;
  int iVar19;
  float *pfVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  undefined1 auStack_e8 [32];
  longlong lStack_c8;
  undefined4 uStack_b8;
  undefined4 uStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  ulonglong uStack_98;
  
  uStack_98 = _DAT_141988190 ^ (ulonglong)auStack_e8;
  uVar18 = *(undefined8 *)(param_2 + 2);
  *(undefined8 *)(param_1 + 0x550) = *(undefined8 *)param_2;
  *(undefined8 *)(param_1 + 0x558) = uVar18;
  uVar18 = *(undefined8 *)(param_3 + 2);
  *(undefined8 *)(param_1 + 0x430) = *(undefined8 *)param_3;
  *(undefined8 *)(param_1 + 0x438) = uVar18;
  uVar18 = *(undefined8 *)(param_3 + 6);
  *(undefined8 *)(param_1 + 0x440) = *(undefined8 *)(param_3 + 4);
  *(undefined8 *)(param_1 + 0x448) = uVar18;
  fVar2 = param_3[9];
  fVar3 = param_3[10];
  fVar4 = param_3[0xb];
  *(float *)(param_1 + 0x450) = param_3[8];
  *(float *)(param_1 + 0x454) = fVar2;
  *(float *)(param_1 + 0x458) = fVar3;
  *(float *)(param_1 + 0x45c) = fVar4;
  fVar2 = param_3[0xd];
  fVar3 = param_3[0xe];
  fVar4 = param_3[0xf];
  *(float *)(param_1 + 0x460) = param_3[0xc];
  *(float *)(param_1 + 0x464) = fVar2;
  *(float *)(param_1 + 0x468) = fVar3;
  *(float *)(param_1 + 0x46c) = fVar4;
  FUN_140977360(param_3,param_1 + 0x4b0);
  pfVar20 = (float *)FUN_1407d82c0(&uStack_a8,param_1 + 0x430);
  auVar1._4_4_ = -(uint)(pfVar20[1] < 0.0);
  auVar1._0_4_ = -(uint)(*pfVar20 < 0.0);
  auVar1._8_4_ = -(uint)(pfVar20[2] < 0.0);
  auVar1._12_4_ = -(uint)(pfVar20[3] < 0.0);
  iVar19 = movmskps((int)pfVar20,auVar1);
  *(bool *)(param_1 + 0x770) = iVar19 == 0xf;
  fVar2 = param_3[4];
  fVar3 = param_3[5];
  fVar4 = param_3[6];
  fVar5 = param_3[7];
  fVar6 = *param_3;
  fVar7 = param_3[1];
  fVar8 = param_3[2];
  fVar9 = param_3[3];
  fVar21 = 0.0 - *param_2;
  fVar22 = 0.0 - param_2[1];
  fVar23 = 0.0 - param_2[2];
  fVar10 = param_3[8];
  fVar11 = param_3[9];
  fVar12 = param_3[10];
  fVar13 = param_3[0xb];
  fVar14 = param_3[0xc];
  fVar15 = param_3[0xd];
  fVar16 = param_3[0xe];
  fVar17 = param_3[0xf];
  *(float *)(param_1 + 0x260) = fVar2 * 0.0 + fVar6 * 0.0 + fVar10 * 1.0 + fVar14 * 0.0;
  *(float *)(param_1 + 0x264) = fVar3 * 0.0 + fVar7 * 0.0 + fVar11 * 1.0 + fVar15 * 0.0;
  *(float *)(param_1 + 0x268) = fVar4 * 0.0 + fVar8 * 0.0 + fVar12 * 1.0 + fVar16 * 0.0;
  *(float *)(param_1 + 0x26c) = fVar5 * 0.0 + fVar9 * 0.0 + fVar13 * 1.0 + fVar17 * 0.0;
  *(float *)(param_1 + 0x270) = fVar22 * fVar2 + fVar21 * fVar6 + fVar23 * fVar10 + fVar14 * 1.0;
  *(float *)(param_1 + 0x274) = fVar22 * fVar3 + fVar21 * fVar7 + fVar23 * fVar11 + fVar15 * 1.0;
  *(float *)(param_1 + 0x278) = fVar22 * fVar4 + fVar21 * fVar8 + fVar23 * fVar12 + fVar16 * 1.0;
  *(float *)(param_1 + 0x27c) = fVar22 * fVar5 + fVar21 * fVar9 + fVar23 * fVar13 + fVar17 * 1.0;
  *(float *)(param_1 + 0x250) = fVar2 * 1.0 + fVar6 * 0.0 + fVar10 * 0.0 + fVar14 * 0.0;
  *(float *)(param_1 + 0x254) = fVar3 * 1.0 + fVar7 * 0.0 + fVar11 * 0.0 + fVar15 * 0.0;
  *(float *)(param_1 + 600) = fVar4 * 1.0 + fVar8 * 0.0 + fVar12 * 0.0 + fVar16 * 0.0;
  *(float *)(param_1 + 0x25c) = fVar5 * 1.0 + fVar9 * 0.0 + fVar13 * 0.0 + fVar17 * 0.0;
  *(float *)(param_1 + 0x240) = fVar2 * 0.0 + fVar6 * 1.0 + fVar10 * 0.0 + fVar14 * 0.0;
  *(float *)(param_1 + 0x244) = fVar3 * 0.0 + fVar7 * 1.0 + fVar11 * 0.0 + fVar15 * 0.0;
  *(float *)(param_1 + 0x248) = fVar4 * 0.0 + fVar8 * 1.0 + fVar12 * 0.0 + fVar16 * 0.0;
  *(float *)(param_1 + 0x24c) = fVar5 * 0.0 + fVar9 * 1.0 + fVar13 * 0.0 + fVar17 * 0.0;
  uStack_b8 = *(undefined4 *)(param_1 + 0x6ac);
  uStack_b4 = *(undefined4 *)(param_1 + 0x6b0);
  uStack_a8 = *(undefined8 *)(param_1 + 0x6a4);
  uStack_b0 = 0x3f800000;
  uStack_ac = 0x3f800000;
  uStack_a0 = 0;
  if (DAT_1434c2dd0 == '\0') {
    lStack_c8 = param_1 + 0x4f0;
    FUN_140803bd0(param_1,&uStack_a8,&uStack_b8,6);
    *(undefined1 *)(param_1 + 0x771) = *(undefined1 *)(param_1 + 0x770);
  }
  FUN_140d199e0(uStack_98 ^ (ulonglong)auStack_e8);
  return;
}

