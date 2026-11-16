// Cam_vUpdateFrustum43 @ 140807d10

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_vUpdateFrustum43(longlong param_1)

{
  float fVar1;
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
  float fVar21;
  float fVar22;
  float fVar23;
  float fVar24;
  float fVar25;
  undefined1 auStack_108 [32];
  undefined4 uStack_e8;
  undefined4 uStack_e4;
  undefined4 uStack_e0;
  undefined4 uStack_dc;
  float fStack_d8;
  float fStack_d4;
  float fStack_d0;
  float fStack_cc;
  float fStack_c8;
  float fStack_c4;
  float fStack_c0;
  float fStack_bc;
  float fStack_b8;
  float fStack_b4;
  float fStack_b0;
  float fStack_ac;
  float fStack_a8;
  float fStack_a4;
  float fStack_a0;
  float fStack_9c;
  ulonglong uStack_98;
  
  uStack_98 = _DAT_141988190 ^ (ulonglong)auStack_108;
  fVar1 = *(float *)(param_1 + 0x210);
  fVar2 = *(float *)(param_1 + 0x214);
  fVar3 = *(float *)(param_1 + 0x218);
  fVar4 = *(float *)(param_1 + 0x21c);
  fVar5 = *(float *)(param_1 + 0x160);
  fVar6 = *(float *)(param_1 + 0x164);
  fVar7 = *(float *)(param_1 + 0x168);
  fVar8 = *(float *)(param_1 + 0x200);
  fVar9 = *(float *)(param_1 + 0x204);
  fVar10 = *(float *)(param_1 + 0x208);
  fVar11 = *(float *)(param_1 + 0x20c);
  fVar12 = *(float *)(param_1 + 0x140);
  fVar13 = *(float *)(param_1 + 0x144);
  fVar14 = *(float *)(param_1 + 0x148);
  fVar15 = *(float *)(param_1 + 0x220);
  fVar16 = *(float *)(param_1 + 0x224);
  fVar17 = *(float *)(param_1 + 0x228);
  fVar18 = *(float *)(param_1 + 0x22c);
  fVar19 = *(float *)(param_1 + 0x230);
  fVar20 = *(float *)(param_1 + 0x234);
  fVar21 = *(float *)(param_1 + 0x238);
  fVar22 = *(float *)(param_1 + 0x23c);
  uStack_e8 = *(undefined4 *)(param_1 + 0x170);
  uStack_e4 = *(undefined4 *)(param_1 + 0x174);
  uStack_e0 = *(undefined4 *)(param_1 + 0x178);
  fVar23 = 0.0 - *(float *)(param_1 + 0x150);
  fVar24 = 0.0 - *(float *)(param_1 + 0x154);
  fVar25 = 0.0 - *(float *)(param_1 + 0x158);
  fStack_a8 = fVar8 * 0.0 + fVar1 * 0.0 + fVar15 * 0.0 + fVar19 * 1.0;
  fStack_a4 = fVar9 * 0.0 + fVar2 * 0.0 + fVar16 * 0.0 + fVar20 * 1.0;
  fStack_a0 = fVar10 * 0.0 + fVar3 * 0.0 + fVar17 * 0.0 + fVar21 * 1.0;
  fStack_9c = fVar11 * 0.0 + fVar4 * 0.0 + fVar18 * 0.0 + fVar22 * 1.0;
  fStack_b8 = fVar25 * fVar8 + fVar7 * fVar1 + fVar14 * fVar15 + fVar19 * 0.0;
  fStack_b4 = fVar25 * fVar9 + fVar7 * fVar2 + fVar14 * fVar16 + fVar20 * 0.0;
  fStack_b0 = fVar25 * fVar10 + fVar7 * fVar3 + fVar14 * fVar17 + fVar21 * 0.0;
  fStack_ac = fVar25 * fVar11 + fVar7 * fVar4 + fVar14 * fVar18 + fVar22 * 0.0;
  fStack_c8 = fVar24 * fVar8 + fVar6 * fVar1 + fVar13 * fVar15 + fVar19 * 0.0;
  fStack_c4 = fVar24 * fVar9 + fVar6 * fVar2 + fVar13 * fVar16 + fVar20 * 0.0;
  fStack_c0 = fVar24 * fVar10 + fVar6 * fVar3 + fVar13 * fVar17 + fVar21 * 0.0;
  fStack_bc = fVar24 * fVar11 + fVar6 * fVar4 + fVar13 * fVar18 + fVar22 * 0.0;
  fStack_d8 = fVar23 * fVar8 + fVar5 * fVar1 + fVar12 * fVar15 + fVar19 * 0.0;
  fStack_d4 = fVar23 * fVar9 + fVar5 * fVar2 + fVar12 * fVar16 + fVar20 * 0.0;
  fStack_d0 = fVar23 * fVar10 + fVar5 * fVar3 + fVar12 * fVar17 + fVar21 * 0.0;
  fStack_cc = fVar23 * fVar11 + fVar5 * fVar4 + fVar12 * fVar18 + fVar22 * 0.0;
  uStack_dc = 0x3f800000;
  Cam_SetViewProjFrustum(fVar5 * fVar1,&uStack_e8,&fStack_d8);
  FUN_140d199e0(uStack_98 ^ (ulonglong)auStack_108);
  return;
}

