// RV_Submit @ 1409b6fe0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void RV_Submit(longlong param_1,ulonglong param_2)

{
  undefined4 *puVar1;
  longlong lVar2;
  undefined4 uVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined4 uVar9;
  undefined4 uVar10;
  undefined4 uVar11;
  undefined4 uVar12;
  undefined4 uVar13;
  undefined4 uVar14;
  undefined4 uVar15;
  undefined4 uVar16;
  undefined4 uVar17;
  undefined4 *puVar18;
  undefined4 *puVar19;
  int iVar20;
  int iVar21;
  undefined1 auStack_78 [32];
  undefined4 uStack_58;
  undefined4 uStack_54;
  undefined4 uStack_50;
  undefined4 uStack_4c;
  undefined4 uStack_48;
  undefined4 uStack_44;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined8 uStack_30;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  ulonglong uStack_18;
  
  if ((param_2 & 1) != 0) {
    uStack_30 = &LAB_1409b7005;
    func_0x000140b04d20(param_1 + 0x170);
  }
  if ((param_2 & 2) != 0) {
    uStack_30 = &LAB_1409b7021;
    func_0x000140b04b20(param_1 + 0x170);
  }
  lVar2 = param_1 + 0x170;
  uStack_18 = _DAT_141988190 ^ (ulonglong)auStack_78;
  iVar21 = *(int *)(param_1 + 0x574);
  iVar20 = 0;
  if (0 < iVar21 + -3) {
    puVar19 = (undefined4 *)(param_1 + 400);
    do {
      uVar3 = puVar19[-4];
      uVar4 = puVar19[-3];
      uVar5 = puVar19[-2];
      uVar6 = puVar19[-1];
      iVar20 = iVar20 + 4;
      puVar1 = puVar19 + -8;
      uVar7 = puVar19[-7];
      uVar8 = puVar19[-6];
      uVar9 = puVar19[-5];
      uVar10 = *puVar19;
      uVar11 = puVar19[1];
      uVar12 = puVar19[2];
      uVar13 = puVar19[3];
      uVar14 = puVar19[4];
      uVar15 = puVar19[5];
      uVar16 = puVar19[6];
      uVar17 = puVar19[7];
      puVar19 = puVar19 + 0x10;
      puVar18 = (undefined4 *)(((longlong)*(int *)(param_1 + 0x570) + 8) * 0x40 + lVar2);
      *puVar18 = *puVar1;
      puVar18[1] = uVar3;
      puVar18[2] = uVar10;
      puVar18[3] = uVar14;
      puVar18[4] = uVar7;
      puVar18[5] = uVar4;
      puVar18[6] = uVar11;
      puVar18[7] = uVar15;
      puVar18[8] = uVar8;
      puVar18[9] = uVar5;
      puVar18[10] = uVar12;
      puVar18[0xb] = uVar16;
      puVar18[0xc] = uVar9;
      puVar18[0xd] = uVar6;
      puVar18[0xe] = uVar13;
      puVar18[0xf] = uVar17;
      *(int *)(param_1 + 0x570) = *(int *)(param_1 + 0x570) + 1;
      iVar21 = *(int *)(param_1 + 0x574);
    } while (iVar20 < iVar21 + -3);
  }
  if (iVar20 < iVar21) {
    uStack_58 = 0;
    uStack_54 = 0;
    uStack_50 = 0;
    uStack_4c = 0xc9742400;
    uStack_48 = 0;
    uStack_44 = 0;
    uStack_40 = 0;
    uStack_3c = 0xc9742400;
    uStack_38 = 0;
    uStack_34 = 0;
    uStack_30 = (undefined1 *)0xc974240000000000;
    uStack_28 = 0;
    uStack_24 = 0;
    uStack_20 = 0;
    uStack_1c = 0xc9742400;
    func_0x000140d1be2e(&uStack_58,(longlong)iVar20 * 0x10 + lVar2,(longlong)(iVar21 - iVar20) << 4)
    ;
    puVar19 = (undefined4 *)(((longlong)*(int *)(param_1 + 0x570) + 8) * 0x40 + lVar2);
    *puVar19 = uStack_58;
    puVar19[1] = uStack_48;
    puVar19[2] = uStack_38;
    puVar19[3] = uStack_28;
    puVar19[4] = uStack_54;
    puVar19[5] = uStack_44;
    puVar19[6] = uStack_34;
    puVar19[7] = uStack_24;
    puVar19[8] = uStack_50;
    puVar19[9] = uStack_40;
    puVar19[10] = (undefined4)uStack_30;
    puVar19[0xb] = uStack_20;
    puVar19[0xc] = uStack_4c;
    puVar19[0xd] = uStack_3c;
    puVar19[0xe] = uStack_30._4_4_;
    puVar19[0xf] = uStack_1c;
    *(int *)(param_1 + 0x570) = *(int *)(param_1 + 0x570) + 1;
  }
  *(undefined1 *)(param_1 + 0x578) = 1;
  FUN_140d199e0(uStack_18 ^ (ulonglong)auStack_78);
  return;
}

