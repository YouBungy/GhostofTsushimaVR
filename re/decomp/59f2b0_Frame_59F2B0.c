// Frame_59F2B0 @ 14059f2b0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Frame_59F2B0(longlong param_1)

{
  undefined8 *puVar1;
  int *piVar2;
  int iVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  uint uVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  int *piVar11;
  undefined8 uStack_20;
  undefined8 uStack_18;
  
  uVar7 = 0;
  for (lVar4 = *(longlong *)(param_1 + 0x1ea08); lVar4 != 0; lVar4 = *(longlong *)(lVar4 + 0x6f0)) {
    *(undefined4 *)(lVar4 + 0x7d8) = 0;
    if (1 < DAT_141f3e1c9) {
      *(undefined1 *)(lVar4 + 0x7dc) = 0;
    }
  }
  if (1 < DAT_141f3e1c9) {
    func_0x000140643200(&DAT_14339e380);
  }
  func_0x000140643240(0x14339e180);
  func_0x000140643240(0x1433b3670);
  func_0x000140643240(0x14339df50);
  func_0x000140643240(0x1433b3880);
  iVar3 = *(int *)(param_1 + 0x1ea98);
  uVar9 = uVar7;
  uVar10 = uVar7;
  if (0 < iVar3) {
    do {
      FUN_1409b6970(*(undefined8 *)(uVar10 + *(longlong *)(param_1 + 0x1ea90)));
      iVar3 = *(int *)(param_1 + 0x1ea98);
      uVar8 = (int)uVar9 + 1;
      uVar9 = (ulonglong)uVar8;
      uVar10 = uVar10 + 8;
    } while ((int)uVar8 < iVar3);
  }
  if ((iVar3 < 0) && (*(int *)(param_1 + 0x1eaa4) < 0)) {
    uStack_18 = 0x10;
    uStack_20 = 0;
    lVar4 = FUN_1404bea30(&uStack_20);
    uVar9 = uVar7;
    if (0 < *(int *)(param_1 + 0x1ea98)) {
      do {
        uVar8 = (int)uVar9 + 1;
        *(undefined8 *)(uVar7 + lVar4) = *(undefined8 *)(uVar7 + *(longlong *)(param_1 + 0x1ea90));
        uVar7 = uVar7 + 8;
        uVar9 = (ulonglong)uVar8;
      } while ((int)uVar8 < *(int *)(param_1 + 0x1ea98));
    }
    if (*(longlong *)(param_1 + 0x1ea90) != 0) {
      FUN_1404be470();
    }
    *(longlong *)(param_1 + 0x1ea90) = lVar4;
    *(undefined4 *)(param_1 + 0x1eaa4) = 0;
  }
  *(undefined4 *)(param_1 + 0x1ea98) = 0;
  puVar6 = (undefined8 *)0x14339be38;
  puVar1 = (undefined8 *)((longlong)_DAT_14339be98 * 8 + 0x14339be38);
  if (puVar1 != (undefined8 *)0x14339be38) {
    do {
      FUN_1409b6970(*puVar6);
      puVar6 = puVar6 + 1;
    } while (puVar6 != puVar1);
  }
  lVar4 = _DAT_14339bcc0;
  _DAT_14339be98 = 0;
  if (_DAT_14339bcc0 != 0) {
    piVar2 = (int *)(_DAT_14339bcc0 + ((longlong)*(int *)(_DAT_14339bcc0 + 0x478) + 0x11c) * 4);
    for (piVar11 = (int *)(_DAT_14339bcc0 + 0x470); piVar11 != piVar2; piVar11 = piVar11 + 1) {
      lVar5 = (longlong)*piVar11 * 0xa0 + *(longlong *)(lVar4 + 0xf0);
      *(undefined4 *)(lVar5 + 0x94) = 0;
      *(undefined4 *)(lVar5 + 0x98) = 0xffffffff;
      *(undefined1 *)(lVar5 + 0x9c) = 0;
      *(undefined4 *)(lVar5 + 0x24) = *(undefined4 *)(lVar5 + 0x14);
      *(undefined4 *)(lVar5 + 0x28) = *(undefined4 *)(lVar5 + 0x18);
      *(undefined4 *)(lVar5 + 0x2c) = *(undefined4 *)(lVar5 + 0x1c);
      *(undefined4 *)(lVar5 + 0x30) = *(undefined4 *)(lVar5 + 0x20);
    }
    *(undefined4 *)(lVar4 + 0x478) = 0;
  }
  if ((DAT_14339bcc9 != '\0') && (DAT_14339bcc9 = '\0', _DAT_14339bcc0 != 0)) {
    FUN_140624b50(_DAT_14339bcc0);
    FUN_1406245a0(0x14339bce0);
  }
  return;
}

