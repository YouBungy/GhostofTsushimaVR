// Cam_UpdateWorld @ 1408081f0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Cam_UpdateWorld(longlong *param_1)

{
  float fVar1;
  float fVar2;
  float fVar3;
  int iVar4;
  float *pfVar5;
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
  float fVar26;
  float fVar27;
  float fVar28;
  float fVar29;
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
  
  uStack_78 = _DAT_141988190 ^ (ulonglong)auStack_118;
  if (((param_1[0xe6] == 0) || (*(char *)(param_1[0xe6] + 0x2ad) == '\0')) &&
     ((int)param_1[0xcc] == 0)) {
    pfVar5 = (float *)FUN_140a17aa0(0x141f3e138,&fStack_f8,param_1);
    fVar13 = *pfVar5;
    fVar15 = pfVar5[1];
    fVar17 = pfVar5[2];
    fVar19 = pfVar5[4];
    fVar21 = pfVar5[5];
    fVar23 = pfVar5[6];
    fVar25 = pfVar5[8];
    fVar27 = pfVar5[9];
    fVar29 = pfVar5[10];
    fVar6 = pfVar5[0xc];
    fVar7 = pfVar5[0xd];
    fVar8 = pfVar5[0xe];
    if ((longlong *)param_1[0xe6] != (longlong *)0x0) {
      iVar4 = (**(code **)(*(longlong *)param_1[0xe6] + 0x20))();
      if ((iVar4 == 0xd6) && (param_1[0xe6] != 0)) {
        FUN_14066c760(param_1[0xe6],&fStack_b8);
        fVar6 = fStack_84 * fVar19 + fStack_88 * fVar13 + fStack_80 * fVar25 + fVar6;
        fVar7 = fStack_84 * fVar21 + fStack_88 * fVar15 + fStack_80 * fVar27 + fVar7;
        fVar8 = fStack_84 * fVar23 + fStack_88 * fVar17 + fStack_80 * fVar29 + fVar8;
        fVar24 = fStack_94 * fVar19 + fStack_98 * fVar13 + fStack_90 * fVar25;
        fVar26 = fStack_94 * fVar21 + fStack_98 * fVar15 + fStack_90 * fVar27;
        fVar28 = fStack_94 * fVar23 + fStack_98 * fVar17 + fStack_90 * fVar29;
        fVar18 = fStack_a4 * fVar19 + fStack_a8 * fVar13 + fStack_a0 * fVar25;
        fVar20 = fStack_a4 * fVar21 + fStack_a8 * fVar15 + fStack_a0 * fVar27;
        fVar22 = fStack_a4 * fVar23 + fStack_a8 * fVar17 + fStack_a0 * fVar29;
        fVar12 = fStack_b4 * fVar19 + fStack_b8 * fVar13 + fStack_b0 * fVar25;
        fVar14 = fStack_b4 * fVar21 + fStack_b8 * fVar15 + fStack_b0 * fVar27;
        fVar16 = fStack_b4 * fVar23 + fStack_b8 * fVar17 + fStack_b0 * fVar29;
        fVar13 = fVar12;
        fVar15 = fVar14;
        fVar17 = fVar16;
        fVar19 = fVar18;
        fVar21 = fVar20;
        fVar23 = fVar22;
        fVar25 = fVar24;
        fVar27 = fVar26;
        fVar29 = fVar28;
        if (_DAT_141f3e1c0 != 0) {
          FUN_140a181a0(_DAT_141f3e1c0,&fStack_f8,param_1);
          fVar13 = fStack_f4 * fVar18 + fStack_f8 * fVar12 + fStack_f0 * fVar24;
          fVar15 = fStack_f4 * fVar20 + fStack_f8 * fVar14 + fStack_f0 * fVar26;
          fVar17 = fStack_f4 * fVar22 + fStack_f8 * fVar16 + fStack_f0 * fVar28;
          fVar19 = fStack_e4 * fVar18 + fStack_e8 * fVar12 + fStack_e0 * fVar24;
          fVar21 = fStack_e4 * fVar20 + fStack_e8 * fVar14 + fStack_e0 * fVar26;
          fVar23 = fStack_e4 * fVar22 + fStack_e8 * fVar16 + fStack_e0 * fVar28;
          fVar25 = fStack_d4 * fVar18 + fStack_d8 * fVar12 + fStack_d0 * fVar24;
          fVar27 = fStack_d4 * fVar20 + fStack_d8 * fVar14 + fStack_d0 * fVar26;
          fVar29 = fStack_d4 * fVar22 + fStack_d8 * fVar16 + fStack_d0 * fVar28;
          fVar6 = fStack_c4 * fVar18 + fStack_c8 * fVar12 + fStack_c0 * fVar24 + fVar6;
          fVar7 = fStack_c4 * fVar20 + fStack_c8 * fVar14 + fStack_c0 * fVar26 + fVar7;
          fVar8 = fStack_c4 * fVar22 + fStack_c8 * fVar16 + fStack_c0 * fVar28 + fVar8;
        }
      }
    }
  }
  else {
    fVar13 = 1.0;
    fVar15 = 0.0;
    fVar17 = 0.0;
    fVar19 = 0.0;
    fVar21 = 1.0;
    fVar23 = 0.0;
    fVar25 = 0.0;
    fVar27 = 0.0;
    fVar29 = 1.0;
    fVar6 = 0.0;
    fVar7 = 0.0;
    fVar8 = 0.0;
  }
  fVar12 = *(float *)(param_1 + 0x20);
  fVar14 = *(float *)((longlong)param_1 + 0x104);
  fVar16 = *(float *)(param_1 + 0x21);
  fVar18 = *(float *)((longlong)param_1 + 0x10c);
  fVar20 = *(float *)(param_1 + 0x22);
  fVar22 = *(float *)((longlong)param_1 + 0x114);
  fVar24 = *(float *)(param_1 + 0x23);
  fVar26 = *(float *)((longlong)param_1 + 0x11c);
  fVar28 = *(float *)(param_1 + 0x24);
  fVar1 = *(float *)((longlong)param_1 + 0x124);
  fVar2 = *(float *)(param_1 + 0x25);
  fVar3 = *(float *)((longlong)param_1 + 300);
  fVar9 = fVar15 * fVar20 + fVar13 * fVar12 + fVar17 * fVar28;
  fVar10 = fVar15 * fVar22 + fVar13 * fVar14 + fVar17 * fVar1;
  fVar11 = fVar15 * fVar24 + fVar13 * fVar16 + fVar17 * fVar2;
  fVar13 = fVar15 * fVar26 + fVar13 * fVar18 + fVar17 * fVar3;
  *(float *)(param_1 + 0x28) = fVar9;
  *(float *)((longlong)param_1 + 0x144) = fVar10;
  *(float *)(param_1 + 0x29) = fVar11;
  *(float *)((longlong)param_1 + 0x14c) = fVar13;
  *(float *)(param_1 + 0x2a) = fVar21 * fVar20 + fVar19 * fVar12 + fVar23 * fVar28;
  *(float *)((longlong)param_1 + 0x154) = fVar21 * fVar22 + fVar19 * fVar14 + fVar23 * fVar1;
  *(float *)(param_1 + 0x2b) = fVar21 * fVar24 + fVar19 * fVar16 + fVar23 * fVar2;
  *(float *)((longlong)param_1 + 0x15c) = fVar21 * fVar26 + fVar19 * fVar18 + fVar23 * fVar3;
  *(float *)(param_1 + 0x2c) = fVar27 * fVar20 + fVar25 * fVar12 + fVar29 * fVar28;
  *(float *)((longlong)param_1 + 0x164) = fVar27 * fVar22 + fVar25 * fVar14 + fVar29 * fVar1;
  *(float *)(param_1 + 0x2d) = fVar27 * fVar24 + fVar25 * fVar16 + fVar29 * fVar2;
  *(float *)((longlong)param_1 + 0x16c) = fVar27 * fVar26 + fVar25 * fVar18 + fVar29 * fVar3;
  *(float *)(param_1 + 0x2e) =
       fVar7 * fVar20 + fVar6 * fVar12 + fVar8 * fVar28 + *(float *)(param_1 + 0x26);
  *(float *)((longlong)param_1 + 0x174) =
       fVar7 * fVar22 + fVar6 * fVar14 + fVar8 * fVar1 + *(float *)((longlong)param_1 + 0x134);
  *(float *)(param_1 + 0x2f) =
       fVar7 * fVar24 + fVar6 * fVar16 + fVar8 * fVar2 + *(float *)(param_1 + 0x27);
  *(float *)((longlong)param_1 + 0x17c) =
       fVar7 * fVar26 + fVar6 * fVar18 + fVar8 * fVar3 + *(float *)((longlong)param_1 + 0x13c);
  *(float *)(param_1 + 0x10a) = fVar9;
  *(float *)((longlong)param_1 + 0x854) = fVar10;
  *(float *)(param_1 + 0x10b) = fVar11;
  *(float *)((longlong)param_1 + 0x85c) = fVar13;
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

