// Cam_SetLocalMatrix @ 140806e50

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_SetLocalMatrix(longlong *param_1,longlong *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  float fVar3;
  float fVar4;
  float fVar5;
  longlong lVar6;
  int iVar7;
  float *pfVar8;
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
  float fVar26;
  float fVar27;
  float fVar28;
  float fVar29;
  float fVar30;
  float fVar31;
  float fVar32;
  undefined1 auStack_118 [32];
  float fStack_f8;
  float fStack_f4;
  float fStack_f0;
  float fStack_e8;
  float fStack_e4;
  float fStack_e0;
  float fStack_d8;
  float fStack_d4;
  float fStack_d0;
  float fStack_c8;
  float fStack_c4;
  float fStack_c0;
  float fStack_b8;
  float fStack_b4;
  float fStack_b0;
  float fStack_a8;
  float fStack_a4;
  float fStack_a0;
  float fStack_98;
  float fStack_94;
  float fStack_90;
  float fStack_88;
  float fStack_84;
  float fStack_80;
  ulonglong uStack_78;
  
  lVar6 = param_2[1];
  param_1[0x20] = *param_2;
  param_1[0x21] = lVar6;
  lVar6 = param_2[3];
  param_1[0x22] = param_2[2];
  param_1[0x23] = lVar6;
  lVar6 = param_2[5];
  param_1[0x24] = param_2[4];
  param_1[0x25] = lVar6;
  lVar6 = param_2[7];
  param_1[0x26] = param_2[6];
  param_1[0x27] = lVar6;
  lVar6 = param_2[1];
  param_1[0x112] = *param_2;
  param_1[0x113] = lVar6;
  lVar6 = param_2[3];
  param_1[0x114] = param_2[2];
  param_1[0x115] = lVar6;
  uVar1 = *(undefined4 *)((longlong)param_2 + 0x24);
  lVar6 = param_2[5];
  uVar2 = *(undefined4 *)((longlong)param_2 + 0x2c);
  *(int *)(param_1 + 0x116) = (int)param_2[4];
  *(undefined4 *)((longlong)param_1 + 0x8b4) = uVar1;
  *(int *)(param_1 + 0x117) = (int)lVar6;
  *(undefined4 *)((longlong)param_1 + 0x8bc) = uVar2;
  uVar1 = *(undefined4 *)((longlong)param_2 + 0x34);
  lVar6 = param_2[7];
  uVar2 = *(undefined4 *)((longlong)param_2 + 0x3c);
  *(int *)(param_1 + 0x118) = (int)param_2[6];
  *(undefined4 *)((longlong)param_1 + 0x8c4) = uVar1;
  *(int *)(param_1 + 0x119) = (int)lVar6;
  *(undefined4 *)((longlong)param_1 + 0x8cc) = uVar2;
  uStack_78 = _DAT_141988190 ^ (ulonglong)auStack_118;
  if (((param_1[0xe6] == 0) || (*(char *)(param_1[0xe6] + 0x2ad) == '\0')) &&
     ((int)param_1[0xcc] == 0)) {
    pfVar8 = (float *)FUN_140a17aa0(0x141f3e138,&fStack_f8,param_1);
    fVar16 = *pfVar8;
    fVar18 = pfVar8[1];
    fVar20 = pfVar8[2];
    fVar22 = pfVar8[4];
    fVar24 = pfVar8[5];
    fVar26 = pfVar8[6];
    fVar28 = pfVar8[8];
    fVar30 = pfVar8[9];
    fVar32 = pfVar8[10];
    fVar9 = pfVar8[0xc];
    fVar10 = pfVar8[0xd];
    fVar11 = pfVar8[0xe];
    if ((longlong *)param_1[0xe6] != (longlong *)0x0) {
      iVar7 = (**(code **)(*(longlong *)param_1[0xe6] + 0x20))();
      if ((iVar7 == 0xd6) && (param_1[0xe6] != 0)) {
        FUN_14066c760(param_1[0xe6],&fStack_b8);
        fVar9 = fStack_84 * fVar22 + fStack_88 * fVar16 + fStack_80 * fVar28 + fVar9;
        fVar10 = fStack_84 * fVar24 + fStack_88 * fVar18 + fStack_80 * fVar30 + fVar10;
        fVar11 = fStack_84 * fVar26 + fStack_88 * fVar20 + fStack_80 * fVar32 + fVar11;
        fVar27 = fStack_94 * fVar22 + fStack_98 * fVar16 + fStack_90 * fVar28;
        fVar29 = fStack_94 * fVar24 + fStack_98 * fVar18 + fStack_90 * fVar30;
        fVar31 = fStack_94 * fVar26 + fStack_98 * fVar20 + fStack_90 * fVar32;
        fVar21 = fStack_a4 * fVar22 + fStack_a8 * fVar16 + fStack_a0 * fVar28;
        fVar23 = fStack_a4 * fVar24 + fStack_a8 * fVar18 + fStack_a0 * fVar30;
        fVar25 = fStack_a4 * fVar26 + fStack_a8 * fVar20 + fStack_a0 * fVar32;
        fVar15 = fStack_b4 * fVar22 + fStack_b8 * fVar16 + fStack_b0 * fVar28;
        fVar17 = fStack_b4 * fVar24 + fStack_b8 * fVar18 + fStack_b0 * fVar30;
        fVar19 = fStack_b4 * fVar26 + fStack_b8 * fVar20 + fStack_b0 * fVar32;
        fVar16 = fVar15;
        fVar18 = fVar17;
        fVar20 = fVar19;
        fVar22 = fVar21;
        fVar24 = fVar23;
        fVar26 = fVar25;
        fVar28 = fVar27;
        fVar30 = fVar29;
        fVar32 = fVar31;
        if (_DAT_141f3e1c0 != 0) {
          FUN_140a181a0(_DAT_141f3e1c0,&fStack_f8,param_1);
          fVar16 = fStack_f4 * fVar21 + fStack_f8 * fVar15 + fStack_f0 * fVar27;
          fVar18 = fStack_f4 * fVar23 + fStack_f8 * fVar17 + fStack_f0 * fVar29;
          fVar20 = fStack_f4 * fVar25 + fStack_f8 * fVar19 + fStack_f0 * fVar31;
          fVar22 = fStack_e4 * fVar21 + fStack_e8 * fVar15 + fStack_e0 * fVar27;
          fVar24 = fStack_e4 * fVar23 + fStack_e8 * fVar17 + fStack_e0 * fVar29;
          fVar26 = fStack_e4 * fVar25 + fStack_e8 * fVar19 + fStack_e0 * fVar31;
          fVar28 = fStack_d4 * fVar21 + fStack_d8 * fVar15 + fStack_d0 * fVar27;
          fVar30 = fStack_d4 * fVar23 + fStack_d8 * fVar17 + fStack_d0 * fVar29;
          fVar32 = fStack_d4 * fVar25 + fStack_d8 * fVar19 + fStack_d0 * fVar31;
          fVar9 = fStack_c4 * fVar21 + fStack_c8 * fVar15 + fStack_c0 * fVar27 + fVar9;
          fVar10 = fStack_c4 * fVar23 + fStack_c8 * fVar17 + fStack_c0 * fVar29 + fVar10;
          fVar11 = fStack_c4 * fVar25 + fStack_c8 * fVar19 + fStack_c0 * fVar31 + fVar11;
        }
      }
    }
  }
  else {
    fVar16 = 1.0;
    fVar18 = 0.0;
    fVar20 = 0.0;
    fVar22 = 0.0;
    fVar24 = 1.0;
    fVar26 = 0.0;
    fVar28 = 0.0;
    fVar30 = 0.0;
    fVar32 = 1.0;
    fVar9 = 0.0;
    fVar10 = 0.0;
    fVar11 = 0.0;
  }
  fVar15 = *(float *)(param_1 + 0x20);
  fVar17 = *(float *)((longlong)param_1 + 0x104);
  fVar19 = *(float *)(param_1 + 0x21);
  fVar21 = *(float *)((longlong)param_1 + 0x10c);
  fVar23 = *(float *)(param_1 + 0x22);
  fVar25 = *(float *)((longlong)param_1 + 0x114);
  fVar27 = *(float *)(param_1 + 0x23);
  fVar29 = *(float *)((longlong)param_1 + 0x11c);
  fVar31 = *(float *)(param_1 + 0x24);
  fVar3 = *(float *)((longlong)param_1 + 0x124);
  fVar4 = *(float *)(param_1 + 0x25);
  fVar5 = *(float *)((longlong)param_1 + 300);
  fVar12 = fVar18 * fVar23 + fVar16 * fVar15 + fVar20 * fVar31;
  fVar13 = fVar18 * fVar25 + fVar16 * fVar17 + fVar20 * fVar3;
  fVar14 = fVar18 * fVar27 + fVar16 * fVar19 + fVar20 * fVar4;
  fVar16 = fVar18 * fVar29 + fVar16 * fVar21 + fVar20 * fVar5;
  *(float *)(param_1 + 0x28) = fVar12;
  *(float *)((longlong)param_1 + 0x144) = fVar13;
  *(float *)(param_1 + 0x29) = fVar14;
  *(float *)((longlong)param_1 + 0x14c) = fVar16;
  *(float *)(param_1 + 0x2a) = fVar24 * fVar23 + fVar22 * fVar15 + fVar26 * fVar31;
  *(float *)((longlong)param_1 + 0x154) = fVar24 * fVar25 + fVar22 * fVar17 + fVar26 * fVar3;
  *(float *)(param_1 + 0x2b) = fVar24 * fVar27 + fVar22 * fVar19 + fVar26 * fVar4;
  *(float *)((longlong)param_1 + 0x15c) = fVar24 * fVar29 + fVar22 * fVar21 + fVar26 * fVar5;
  *(float *)(param_1 + 0x2c) = fVar30 * fVar23 + fVar28 * fVar15 + fVar32 * fVar31;
  *(float *)((longlong)param_1 + 0x164) = fVar30 * fVar25 + fVar28 * fVar17 + fVar32 * fVar3;
  *(float *)(param_1 + 0x2d) = fVar30 * fVar27 + fVar28 * fVar19 + fVar32 * fVar4;
  *(float *)((longlong)param_1 + 0x16c) = fVar30 * fVar29 + fVar28 * fVar21 + fVar32 * fVar5;
  *(float *)(param_1 + 0x2e) =
       fVar10 * fVar23 + fVar9 * fVar15 + fVar11 * fVar31 + *(float *)(param_1 + 0x26);
  *(float *)((longlong)param_1 + 0x174) =
       fVar10 * fVar25 + fVar9 * fVar17 + fVar11 * fVar3 + *(float *)((longlong)param_1 + 0x134);
  *(float *)(param_1 + 0x2f) =
       fVar10 * fVar27 + fVar9 * fVar19 + fVar11 * fVar4 + *(float *)(param_1 + 0x27);
  *(float *)((longlong)param_1 + 0x17c) =
       fVar10 * fVar29 + fVar9 * fVar21 + fVar11 * fVar5 + *(float *)((longlong)param_1 + 0x13c);
  *(float *)(param_1 + 0x10a) = fVar12;
  *(float *)((longlong)param_1 + 0x854) = fVar13;
  *(float *)(param_1 + 0x10b) = fVar14;
  *(float *)((longlong)param_1 + 0x85c) = fVar16;
  param_1[0x10c] = param_1[0x2a];
  param_1[0x10d] = param_1[0x2b];
  *(int *)(param_1 + 0x10e) = (int)param_1[0x2c];
  *(undefined4 *)((longlong)param_1 + 0x874) = *(undefined4 *)((longlong)param_1 + 0x164);
  *(int *)(param_1 + 0x10f) = (int)param_1[0x2d];
  *(undefined4 *)((longlong)param_1 + 0x87c) = *(undefined4 *)((longlong)param_1 + 0x16c);
  *(int *)(param_1 + 0x110) = (int)param_1[0x2e];
  *(undefined4 *)((longlong)param_1 + 0x884) = *(undefined4 *)((longlong)param_1 + 0x174);
  *(int *)(param_1 + 0x111) = (int)param_1[0x2f];
  *(undefined4 *)((longlong)param_1 + 0x88c) = *(undefined4 *)((longlong)param_1 + 0x17c);
  (**(code **)(*param_1 + 0x158))(param_1);
  FUN_140d199e0(uStack_78 ^ (ulonglong)auStack_118);
  return;
}

