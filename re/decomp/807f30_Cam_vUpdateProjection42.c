// Cam_vUpdateProjection42 @ 140807f30

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_vUpdateProjection42(longlong param_1)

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
  undefined1 auStack_e8 [32];
  undefined4 uStack_c8;
  undefined4 uStack_c4;
  undefined4 uStack_c0;
  undefined4 uStack_bc;
  float fStack_b8;
  float fStack_b4;
  float fStack_b0;
  float fStack_ac;
  float fStack_a8;
  float fStack_a4;
  float fStack_a0;
  float fStack_9c;
  float fStack_98;
  float fStack_94;
  float fStack_90;
  float fStack_8c;
  float fStack_88;
  float fStack_84;
  float fStack_80;
  float fStack_7c;
  ulonglong uStack_78;
  
  uStack_78 = _DAT_141988190 ^ (ulonglong)auStack_e8;
  *(undefined8 *)(param_1 + 0x200) = 0;
  *(undefined8 *)(param_1 + 0x208) = 0;
  *(undefined8 *)(param_1 + 0x210) = 0;
  *(undefined8 *)(param_1 + 0x218) = 0;
  *(undefined8 *)(param_1 + 0x220) = 0;
  *(undefined8 *)(param_1 + 0x228) = 0;
  *(undefined8 *)(param_1 + 0x230) = 0;
  *(undefined8 *)(param_1 + 0x238) = 0;
  *(float *)(param_1 + 0x200) = 1.0 / *(float *)(param_1 + 0x680);
  *(undefined4 *)(param_1 + 0x204) = *(undefined4 *)(param_1 + 0x204);
  *(undefined4 *)(param_1 + 0x208) = *(undefined4 *)(param_1 + 0x208);
  *(undefined4 *)(param_1 + 0x20c) = *(undefined4 *)(param_1 + 0x20c);
  *(undefined4 *)(param_1 + 0x210) = *(undefined4 *)(param_1 + 0x210);
  *(float *)(param_1 + 0x214) = 1.0 / *(float *)(param_1 + 0x684);
  *(undefined4 *)(param_1 + 0x218) = *(undefined4 *)(param_1 + 0x218);
  *(undefined4 *)(param_1 + 0x21c) = *(undefined4 *)(param_1 + 0x21c);
  fVar1 = *(float *)(param_1 + 0x664);
  fVar16 = *(float *)(param_1 + 0x668) - fVar1;
  *(undefined4 *)(param_1 + 0x230) = *(undefined4 *)(param_1 + 0x230);
  *(undefined4 *)(param_1 + 0x234) = *(undefined4 *)(param_1 + 0x234);
  *(float *)(param_1 + 0x238) = (fVar1 * *(float *)(param_1 + 0x668)) / fVar16;
  *(undefined4 *)(param_1 + 0x23c) = *(undefined4 *)(param_1 + 0x23c);
  *(undefined4 *)(param_1 + 0x220) = *(undefined4 *)(param_1 + 0x220);
  *(undefined4 *)(param_1 + 0x224) = *(undefined4 *)(param_1 + 0x224);
  *(float *)(param_1 + 0x228) = (-1.0 / fVar16) * fVar1;
  *(undefined4 *)(param_1 + 0x22c) = 0x3f800000;
  uStack_c8 = *(undefined4 *)(param_1 + 0x694);
  uStack_c4 = *(undefined4 *)(param_1 + 0x698);
  uStack_c0 = *(undefined4 *)(param_1 + 0x69c);
  uStack_bc = *(undefined4 *)(param_1 + 0x6a0);
  FUN_1408049e0(&fStack_b8,&uStack_c8);
  fVar1 = *(float *)(param_1 + 0x230);
  fVar16 = *(float *)(param_1 + 0x234);
  fVar2 = *(float *)(param_1 + 0x238);
  fVar3 = *(float *)(param_1 + 0x23c);
  fVar4 = *(float *)(param_1 + 0x220);
  fVar5 = *(float *)(param_1 + 0x224);
  fVar6 = *(float *)(param_1 + 0x228);
  fVar7 = *(float *)(param_1 + 0x22c);
  fVar8 = *(float *)(param_1 + 0x210);
  fVar9 = *(float *)(param_1 + 0x214);
  fVar10 = *(float *)(param_1 + 0x218);
  fVar11 = *(float *)(param_1 + 0x21c);
  fVar12 = *(float *)(param_1 + 0x200);
  fVar13 = *(float *)(param_1 + 0x204);
  fVar14 = *(float *)(param_1 + 0x208);
  fVar15 = *(float *)(param_1 + 0x20c);
  *(float *)(param_1 + 0x220) =
       fVar5 * fStack_a8 + fVar4 * fStack_b8 + fVar6 * fStack_98 + fVar7 * fStack_88;
  *(float *)(param_1 + 0x224) =
       fVar5 * fStack_a4 + fVar4 * fStack_b4 + fVar6 * fStack_94 + fVar7 * fStack_84;
  *(float *)(param_1 + 0x228) =
       fVar5 * fStack_a0 + fVar4 * fStack_b0 + fVar6 * fStack_90 + fVar7 * fStack_80;
  *(float *)(param_1 + 0x22c) =
       fVar5 * fStack_9c + fVar4 * fStack_ac + fVar6 * fStack_8c + fVar7 * fStack_7c;
  *(float *)(param_1 + 0x210) =
       fVar9 * fStack_a8 + fVar8 * fStack_b8 + fVar10 * fStack_98 + fVar11 * fStack_88;
  *(float *)(param_1 + 0x214) =
       fVar9 * fStack_a4 + fVar8 * fStack_b4 + fVar10 * fStack_94 + fVar11 * fStack_84;
  *(float *)(param_1 + 0x218) =
       fVar9 * fStack_a0 + fVar8 * fStack_b0 + fVar10 * fStack_90 + fVar11 * fStack_80;
  *(float *)(param_1 + 0x21c) =
       fVar9 * fStack_9c + fVar8 * fStack_ac + fVar10 * fStack_8c + fVar11 * fStack_7c;
  *(float *)(param_1 + 0x230) =
       fVar16 * fStack_a8 + fVar1 * fStack_b8 + fVar2 * fStack_98 + fVar3 * fStack_88;
  *(float *)(param_1 + 0x234) =
       fVar16 * fStack_a4 + fVar1 * fStack_b4 + fVar2 * fStack_94 + fVar3 * fStack_84;
  *(float *)(param_1 + 0x238) =
       fVar16 * fStack_a0 + fVar1 * fStack_b0 + fVar2 * fStack_90 + fVar3 * fStack_80;
  *(float *)(param_1 + 0x23c) =
       fVar16 * fStack_9c + fVar1 * fStack_ac + fVar2 * fStack_8c + fVar3 * fStack_7c;
  *(float *)(param_1 + 0x200) =
       fVar13 * fStack_a8 + fVar12 * fStack_b8 + fVar14 * fStack_98 + fVar15 * fStack_88;
  *(float *)(param_1 + 0x204) =
       fVar13 * fStack_a4 + fVar12 * fStack_b4 + fVar14 * fStack_94 + fVar15 * fStack_84;
  *(float *)(param_1 + 0x208) =
       fVar13 * fStack_a0 + fVar12 * fStack_b0 + fVar14 * fStack_90 + fVar15 * fStack_80;
  *(float *)(param_1 + 0x20c) =
       fVar13 * fStack_9c + fVar12 * fStack_ac + fVar14 * fStack_8c + fVar15 * fStack_7c;
  *(float *)(param_1 + 0x66c) =
       SQRT(*(float *)(param_1 + 0x67c) * *(float *)(param_1 + 0x67c) + 1.0) *
       *(float *)(param_1 + 0x684) * *(float *)(param_1 + 0x664) + 1.0;
  FUN_140d199e0(uStack_78 ^ (ulonglong)auStack_e8);
  return;
}

