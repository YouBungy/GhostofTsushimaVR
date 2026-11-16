// RCtx_Build_9B2DD0 @ 1409b2dd0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 * RCtx_Build_9B2DD0(undefined8 *param_1,longlong *param_2)

{
  int iVar1;
  undefined1 auVar2 [16];
  undefined1 auVar3 [16];
  undefined1 auVar4 [16];
  undefined1 auVar5 [16];
  undefined1 auVar6 [16];
  undefined1 auVar7 [16];
  undefined1 auVar8 [16];
  float fVar9;
  float fVar10;
  float fVar11;
  undefined4 uVar12;
  undefined8 uVar13;
  longlong lVar14;
  undefined4 *puVar15;
  ulonglong uVar16;
  longlong unaff_GS_OFFSET;
  float fVar17;
  
  *param_1 = param_2;
  *(uint *)(param_1 + 1) = *(uint *)(param_2 + 1) & 0x2aff;
  lVar14 = *param_2;
  param_1[2] = lVar14;
  *(undefined4 *)(param_1 + 0xc) = 0x3f800000;
  param_1[3] = param_2 + 0x10a;
  param_1[4] = param_2 + 0x108;
  *(undefined4 *)((longlong)param_1 + 100) = *(undefined4 *)(lVar14 + 0x840);
  uVar12 = _DAT_141edc01c;
  uVar13 = _DAT_141edc010;
  param_1[0xd] = &DAT_141edc018;
  *(undefined4 *)(param_1 + 0xf) = uVar12;
  param_1[0xe] = uVar13;
  uVar12 = _DAT_141edc00c;
  uVar13 = _DAT_141edc000;
  param_1[0x10] = &DAT_141edc008;
  *(undefined4 *)(param_1 + 0x12) = uVar12;
  param_1[0x11] = uVar13;
  param_1[0x13] = 0;
  param_1[0x14] = 0;
  *(undefined4 *)((longlong)param_1 + 0xac) = 0x800;
  param_1[0x16] = 0;
  param_1[0x17] = 0;
  *(undefined4 *)((longlong)param_1 + 0xc4) = 0x200;
  param_1[0x19] = 0;
  param_1[0x1b] = 0;
  *(undefined4 *)(param_1 + 0x15) = 0;
  *(undefined4 *)(param_1 + 0x18) = 0;
  *(undefined4 *)(param_1 + 0x1a) = 0;
  *(undefined4 *)(param_1 + 0x1c) = 0;
  func_0x000140d1be3a(param_1 + 0x1e,0,0xc0);
  lVar14 = param_1[2];
  param_1[0x37] = 0;
  *(undefined4 *)((longlong)param_1 + 0x1c4) = 0x200;
  *(undefined4 *)(param_1 + 0x36) = 0;
  *(undefined4 *)(param_1 + 0x38) = 0;
  uVar13 = *(undefined8 *)(lVar14 + 0x558);
  param_1[6] = *(undefined8 *)(lVar14 + 0x550);
  param_1[7] = uVar13;
  fVar17 = *(float *)(lVar14 + 0x140);
  fVar9 = *(float *)(lVar14 + 0x144);
  fVar10 = *(float *)(lVar14 + 0x148);
  fVar11 = *(float *)(lVar14 + 0x14c);
  *(float *)(param_1 + 8) = (ABS(fVar17) + fVar17) * 0.5;
  *(float *)((longlong)param_1 + 0x44) = (ABS(fVar9) + fVar9) * 0.5;
  *(float *)(param_1 + 9) = (ABS(fVar10) + fVar10) * 0.5;
  *(float *)((longlong)param_1 + 0x4c) = (ABS(fVar11) + fVar11) * 0.5;
  *(float *)(param_1 + 10) = (fVar17 - ABS(fVar17)) * 0.5;
  *(float *)((longlong)param_1 + 0x54) = (fVar9 - ABS(fVar9)) * 0.5;
  *(float *)(param_1 + 0xb) = (fVar10 - ABS(fVar10)) * 0.5;
  *(float *)((longlong)param_1 + 0x5c) = (fVar11 - ABS(fVar11)) * 0.5;
  fVar17 = (float)func_0x000140805ce0();
  iVar1 = *(int *)((longlong)param_1 + 0xac);
  lVar14 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
  *(float *)(param_1 + 0xc) = 1.0 / fVar17;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar2._8_8_ = 0;
  auVar2._0_8_ = (longlong)iVar1;
  uVar13 = SUB168(ZEXT816(0x80) * auVar2,0);
  if (SUB168(ZEXT816(0x80) * auVar2,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  param_1[0x13] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar3._8_8_ = 0;
  auVar3._0_8_ = (longlong)*(int *)((longlong)param_1 + 0xac);
  uVar13 = SUB168(ZEXT816(4) * auVar3,0);
  if (SUB168(ZEXT816(4) * auVar3,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  param_1[0x14] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar4._8_8_ = 0;
  auVar4._0_8_ = (longlong)*(int *)((longlong)param_1 + 0xc4);
  uVar13 = SUB168(ZEXT816(0x74) * auVar4,0);
  if (SUB168(ZEXT816(0x74) * auVar4,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  param_1[0x16] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar5._8_8_ = 0;
  auVar5._0_8_ = (longlong)*(int *)((longlong)param_1 + 0xc4);
  uVar13 = SUB168(ZEXT816(0x50) * auVar5,0);
  if (SUB168(ZEXT816(0x50) * auVar5,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  param_1[0x17] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar6._8_8_ = 0;
  auVar6._0_8_ = (longlong)*(int *)((longlong)param_1 + 0xc4);
  uVar13 = SUB168(ZEXT816(0x10) * auVar6,0);
  if (SUB168(ZEXT816(0x10) * auVar6,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  param_1[0x19] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar7._8_8_ = 0;
  auVar7._0_8_ = (longlong)*(int *)((longlong)param_1 + 0xc4);
  uVar13 = SUB168(ZEXT816(0x18) * auVar7,0);
  if (SUB168(ZEXT816(0x18) * auVar7,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  uVar13 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  uVar16 = (ulonglong)*(int *)((longlong)param_1 + 0x1c4);
  param_1[0x1b] = uVar13;
  if (*(char *)(lVar14 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  auVar8._8_8_ = 0;
  auVar8._0_8_ = uVar16;
  uVar13 = SUB168(ZEXT816(0x210) * auVar8,0);
  if (SUB168(ZEXT816(0x210) * auVar8,8) != 0) {
    uVar13 = 0xffffffffffffffff;
  }
  lVar14 = FUN_1404be5f0(uVar13,*(undefined8 *)(lVar14 + 0x18));
  if (lVar14 == 0) {
    param_1[0x37] = 0;
  }
  else {
    if (uVar16 != 0) {
      puVar15 = (undefined4 *)(lVar14 + 0x70);
      do {
        *puVar15 = 0;
        puVar15 = puVar15 + 0x84;
        uVar16 = uVar16 - 1;
      } while (uVar16 != 0);
    }
    param_1[0x37] = lVar14;
  }
  return param_1;
}

