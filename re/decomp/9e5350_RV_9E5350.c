// RV_9E5350 @ 1409e5350

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void RV_9E5350(longlong param_1)

{
  char cVar1;
  ushort uVar2;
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
  longlong lVar19;
  uint uVar20;
  undefined8 uVar21;
  uint uVar22;
  longlong lVar23;
  char cVar24;
  uint *puVar25;
  bool bVar26;
  float fVar27;
  undefined4 uVar28;
  undefined4 uVar29;
  undefined4 uVar30;
  undefined4 uVar31;
  float fVar32;
  float fVar33;
  
  lVar19 = _DAT_141edbcc0;
  if ((_DAT_141edbcc0 == 0) || (*(int *)(_DAT_141edbcc0 + 0x7d8) != 0)) {
    *(int *)(param_1 + 0x30) = _DAT_14339366c;
  }
  lVar23 = (longlong)(1 - _DAT_14148a3f8) * 0x34;
  puVar25 = (uint *)(lVar23 + 0x1433891a4);
  if ((uint)*(ushort *)(lVar23 + 0x1433891a6) != *(uint *)(param_1 + 0x2b8)) {
    *(uint *)(param_1 + 0x2b8) = (uint)*(ushort *)(lVar23 + 0x1433891a6);
  }
  bVar26 = *(int *)(param_1 + 0x30) != _DAT_14339366c;
  cVar1 = *(char *)(param_1 + 0x34);
  *(undefined1 *)(param_1 + 0x35) = 0;
  *(bool *)(param_1 + 0x34) = bVar26;
  cVar24 = DAT_141804010;
  if ((cVar1 == '\0') && (bVar26)) {
    bVar26 = true;
    if (DAT_141804010 != '\0') {
      uVar22 = (uint)*(ushort *)puVar25;
      lVar23 = (longlong)_DAT_14148a3f8 * 0x20 + 0x143389240;
      cVar24 = '\0';
      goto LAB_1409e546c;
    }
LAB_1409e5728:
    uVar2 = *(ushort *)puVar25;
    uVar22 = (uint)uVar2;
    uVar20 = (uint)uVar2;
    if ((bVar26) && (DAT_141804010 != '\0')) {
      lVar23 = (longlong)_DAT_14148a3f8 * 0x20 + 0x143389240;
      goto LAB_1409e546c;
    }
  }
  else {
    bVar26 = false;
    if (DAT_141804010 == '\0') goto LAB_1409e5728;
    puVar25 = (uint *)((longlong)_DAT_14148a3f8 * 0x34 + 0x1433891a4);
    uVar20 = (uint)*(ushort *)puVar25;
  }
  uVar22 = uVar20;
  lVar23 = 0;
LAB_1409e546c:
  *(longlong *)(param_1 + 0x118) = lVar23;
  lVar23 = (longlong)(1 - _DAT_14148a3f8) * 0x20 + 0x143389240;
  uVar21 = func_0x0001407e2bb0(lVar23);
  *(undefined8 *)(param_1 + 0x40) = uVar21;
  if (cVar24 != '\0') {
    lVar23 = (longlong)_DAT_14148a3f8 * 0x20 + 0x143389240;
  }
  *(longlong *)(param_1 + 0x110) = lVar23;
  *(bool *)(param_1 + 0x120) = cVar24 == '\0';
  *(uint *)(param_1 + 0x50) = uVar22 + 3 >> 2;
  *(uint *)(param_1 + 0x48) = (ushort)*puVar25 - 1;
  *(uint *)(param_1 + 0x4c) = *(ushort *)((longlong)puVar25 + 2) - 1;
  lVar23 = (longlong)(1 - _DAT_14148a3f8) * 0x34;
  uVar21 = *(undefined8 *)(lVar23 + 0x1433891ac);
  *(undefined8 *)(param_1 + 0xf0) = *(undefined8 *)(lVar23 + 0x1433891a4);
  *(undefined8 *)(param_1 + 0xf8) = uVar21;
  uVar21 = *(undefined8 *)(lVar23 + 0x1433891bc);
  *(undefined8 *)(param_1 + 0x100) = *(undefined8 *)(lVar23 + 0x1433891b4);
  *(undefined8 *)(param_1 + 0x108) = uVar21;
  fVar27 = (float)(*puVar25 & 0xffff) * 0.5;
  fVar32 = (float)(*puVar25 >> 0x10) * 0.5;
  fVar33 = -fVar32;
  if (cVar24 == '\0') {
    fVar3 = *(float *)(lVar19 + 0x460);
    fVar4 = *(float *)(lVar19 + 0x464);
    fVar5 = *(float *)(lVar19 + 0x468);
    fVar6 = *(float *)(lVar19 + 0x46c);
    fVar7 = *(float *)(lVar19 + 0x450);
    fVar8 = *(float *)(lVar19 + 0x454);
    fVar9 = *(float *)(lVar19 + 0x458);
    fVar10 = *(float *)(lVar19 + 0x45c);
    fVar11 = *(float *)(lVar19 + 0x440);
    fVar12 = *(float *)(lVar19 + 0x444);
    fVar13 = *(float *)(lVar19 + 0x448);
    fVar14 = *(float *)(lVar19 + 0x44c);
    fVar15 = *(float *)(lVar19 + 0x430);
    fVar16 = *(float *)(lVar19 + 0x434);
    fVar17 = *(float *)(lVar19 + 0x438);
    fVar18 = *(float *)(lVar19 + 0x43c);
    *(float *)(param_1 + 0x80) = fVar8 * 0.0 + fVar7 * fVar27 + fVar9 * 0.0 + fVar10 * fVar27;
    *(float *)(param_1 + 0x84) = fVar8 * fVar33 + fVar7 * 0.0 + fVar9 * 0.0 + fVar10 * fVar32;
    *(float *)(param_1 + 0x88) = fVar8 * 0.0 + fVar7 * 0.0 + fVar9 * 1.0 + fVar10 * 0.0;
    *(float *)(param_1 + 0x8c) = fVar8 * 0.0 + fVar7 * 0.0 + fVar9 * 0.0 + fVar10 * 1.0;
    *(float *)(param_1 + 0x70) = fVar12 * 0.0 + fVar11 * fVar27 + fVar13 * 0.0 + fVar14 * fVar27;
    *(float *)(param_1 + 0x74) = fVar12 * fVar33 + fVar11 * 0.0 + fVar13 * 0.0 + fVar14 * fVar32;
    *(float *)(param_1 + 0x78) = fVar12 * 0.0 + fVar11 * 0.0 + fVar13 * 1.0 + fVar14 * 0.0;
    *(float *)(param_1 + 0x7c) = fVar12 * 0.0 + fVar11 * 0.0 + fVar13 * 0.0 + fVar14 * 1.0;
    *(float *)(param_1 + 0x90) = fVar4 * 0.0 + fVar3 * fVar27 + fVar5 * 0.0 + fVar6 * fVar27;
    *(float *)(param_1 + 0x94) = fVar4 * fVar33 + fVar3 * 0.0 + fVar5 * 0.0 + fVar6 * fVar32;
    *(float *)(param_1 + 0x98) = fVar4 * 0.0 + fVar3 * 0.0 + fVar5 * 1.0 + fVar6 * 0.0;
    *(float *)(param_1 + 0x9c) = fVar4 * 0.0 + fVar3 * 0.0 + fVar5 * 0.0 + fVar6 * 1.0;
    *(float *)(param_1 + 0x60) = fVar16 * 0.0 + fVar15 * fVar27 + fVar17 * 0.0 + fVar18 * fVar27;
    *(float *)(param_1 + 100) = fVar16 * fVar33 + fVar15 * 0.0 + fVar17 * 0.0 + fVar18 * fVar32;
    *(float *)(param_1 + 0x68) = fVar16 * 0.0 + fVar15 * 0.0 + fVar17 * 1.0 + fVar18 * 0.0;
    *(float *)(param_1 + 0x6c) = fVar16 * 0.0 + fVar15 * 0.0 + fVar17 * 0.0 + fVar18 * 1.0;
    uVar21 = *(undefined8 *)(lVar19 + 0x558);
    *(undefined8 *)(param_1 + 0xa0) = *(undefined8 *)(lVar19 + 0x550);
    *(undefined8 *)(param_1 + 0xa8) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x438);
    *(undefined8 *)(param_1 + 0xb0) = *(undefined8 *)(lVar19 + 0x430);
    *(undefined8 *)(param_1 + 0xb8) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x448);
    *(undefined8 *)(param_1 + 0xc0) = *(undefined8 *)(lVar19 + 0x440);
    *(undefined8 *)(param_1 + 200) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x458);
    *(undefined8 *)(param_1 + 0xd0) = *(undefined8 *)(lVar19 + 0x450);
    *(undefined8 *)(param_1 + 0xd8) = uVar21;
    uVar28 = *(undefined4 *)(lVar19 + 0x460);
    uVar29 = *(undefined4 *)(lVar19 + 0x464);
    uVar30 = *(undefined4 *)(lVar19 + 0x468);
    uVar31 = *(undefined4 *)(lVar19 + 0x46c);
  }
  else {
    fVar3 = *(float *)(lVar19 + 0x3b0);
    fVar4 = *(float *)(lVar19 + 0x3b4);
    fVar5 = *(float *)(lVar19 + 0x3b8);
    fVar6 = *(float *)(lVar19 + 0x3bc);
    fVar7 = *(float *)(lVar19 + 0x3a0);
    fVar8 = *(float *)(lVar19 + 0x3a4);
    fVar9 = *(float *)(lVar19 + 0x3a8);
    fVar10 = *(float *)(lVar19 + 0x3ac);
    fVar11 = *(float *)(lVar19 + 0x390);
    fVar12 = *(float *)(lVar19 + 0x394);
    fVar13 = *(float *)(lVar19 + 0x398);
    fVar14 = *(float *)(lVar19 + 0x39c);
    fVar15 = *(float *)(lVar19 + 0x380);
    fVar16 = *(float *)(lVar19 + 900);
    fVar17 = *(float *)(lVar19 + 0x388);
    fVar18 = *(float *)(lVar19 + 0x38c);
    *(float *)(param_1 + 0x80) = fVar8 * 0.0 + fVar7 * fVar27 + fVar9 * 0.0 + fVar10 * fVar27;
    *(float *)(param_1 + 0x84) = fVar8 * fVar33 + fVar7 * 0.0 + fVar9 * 0.0 + fVar10 * fVar32;
    *(float *)(param_1 + 0x88) = fVar8 * 0.0 + fVar7 * 0.0 + fVar9 * 1.0 + fVar10 * 0.0;
    *(float *)(param_1 + 0x8c) = fVar8 * 0.0 + fVar7 * 0.0 + fVar9 * 0.0 + fVar10 * 1.0;
    *(float *)(param_1 + 0x70) = fVar12 * 0.0 + fVar11 * fVar27 + fVar13 * 0.0 + fVar14 * fVar27;
    *(float *)(param_1 + 0x74) = fVar12 * fVar33 + fVar11 * 0.0 + fVar13 * 0.0 + fVar14 * fVar32;
    *(float *)(param_1 + 0x78) = fVar12 * 0.0 + fVar11 * 0.0 + fVar13 * 1.0 + fVar14 * 0.0;
    *(float *)(param_1 + 0x7c) = fVar12 * 0.0 + fVar11 * 0.0 + fVar13 * 0.0 + fVar14 * 1.0;
    *(float *)(param_1 + 0x90) = fVar4 * 0.0 + fVar3 * fVar27 + fVar5 * 0.0 + fVar6 * fVar27;
    *(float *)(param_1 + 0x94) = fVar4 * fVar33 + fVar3 * 0.0 + fVar5 * 0.0 + fVar6 * fVar32;
    *(float *)(param_1 + 0x98) = fVar4 * 0.0 + fVar3 * 0.0 + fVar5 * 1.0 + fVar6 * 0.0;
    *(float *)(param_1 + 0x9c) = fVar4 * 0.0 + fVar3 * 0.0 + fVar5 * 0.0 + fVar6 * 1.0;
    *(float *)(param_1 + 0x60) = fVar16 * 0.0 + fVar15 * fVar27 + fVar17 * 0.0 + fVar18 * fVar27;
    *(float *)(param_1 + 100) = fVar16 * fVar33 + fVar15 * 0.0 + fVar17 * 0.0 + fVar18 * fVar32;
    *(float *)(param_1 + 0x68) = fVar16 * 0.0 + fVar15 * 0.0 + fVar17 * 1.0 + fVar18 * 0.0;
    *(float *)(param_1 + 0x6c) = fVar16 * 0.0 + fVar15 * 0.0 + fVar17 * 0.0 + fVar18 * 1.0;
    uVar21 = *(undefined8 *)(lVar19 + 0x568);
    *(undefined8 *)(param_1 + 0xa0) = *(undefined8 *)(lVar19 + 0x560);
    *(undefined8 *)(param_1 + 0xa8) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x388);
    *(undefined8 *)(param_1 + 0xb0) = *(undefined8 *)(lVar19 + 0x380);
    *(undefined8 *)(param_1 + 0xb8) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x398);
    *(undefined8 *)(param_1 + 0xc0) = *(undefined8 *)(lVar19 + 0x390);
    *(undefined8 *)(param_1 + 200) = uVar21;
    uVar21 = *(undefined8 *)(lVar19 + 0x3a8);
    *(undefined8 *)(param_1 + 0xd0) = *(undefined8 *)(lVar19 + 0x3a0);
    *(undefined8 *)(param_1 + 0xd8) = uVar21;
    uVar28 = *(undefined4 *)(lVar19 + 0x3b0);
    uVar29 = *(undefined4 *)(lVar19 + 0x3b4);
    uVar30 = *(undefined4 *)(lVar19 + 0x3b8);
    uVar31 = *(undefined4 *)(lVar19 + 0x3bc);
  }
  *(undefined4 *)(param_1 + 0xe0) = uVar28;
  *(undefined4 *)(param_1 + 0xe4) = uVar29;
  *(undefined4 *)(param_1 + 0xe8) = uVar30;
  *(undefined4 *)(param_1 + 0xec) = uVar31;
  return;
}

