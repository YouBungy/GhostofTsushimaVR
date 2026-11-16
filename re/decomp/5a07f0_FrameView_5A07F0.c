// FrameView_5A07F0 @ 1405a07f0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FrameView_5A07F0(longlong param_1)

{
  int *piVar1;
  int iVar2;
  longlong *plVar3;
  longlong lVar4;
  longlong lVar5;
  undefined8 *puVar6;
  ulonglong uVar7;
  uint uVar8;
  ulonglong uVar9;
  longlong *plVar10;
  undefined8 *puVar11;
  undefined1 auStack_68 [32];
  undefined8 uStack_48;
  undefined4 uStack_40;
  undefined4 uStack_3c;
  ulonglong uStack_38;
  
  uStack_38 = _DAT_141988190 ^ (ulonglong)auStack_68;
  if (*(longlong *)(param_1 + 0x1a688) == 0) {
    lVar4 = (*_DAT_1417de118)();
    if (lVar4 != 0) {
      func_0x00014091e970(lVar4);
    }
    *(undefined8 *)(lVar4 + 0x18) = 0xe4b4dc6205760f0c;
    lVar5 = FUN_140848430(lVar4,0,0,0);
    FUN_1408462e0(lVar4,lVar5);
    if (lVar5 != 0) {
      *(int *)(lVar5 + 8) = *(int *)(lVar5 + 8) + 1;
    }
    if (*(longlong *)(param_1 + 0x1ea00) != 0) {
      piVar1 = (int *)(*(longlong *)(param_1 + 0x1ea00) + 8);
      *piVar1 = *piVar1 + -1;
      if (*piVar1 == 0) {
        func_0x0001407e00f0();
      }
    }
    *(longlong *)(param_1 + 0x1ea00) = lVar5;
    func_0x00014091e980(lVar4);
  }
  func_0x0001409b6ad0(param_1 + 0x1ed70,*(undefined8 *)(param_1 + 0x1ea08));
  FUN_1409b6fb0(param_1 + 0x1ed70);
  lVar4 = param_1 + 0x1eab0;
  RV_9E5350(lVar4);
  if (1 < *(byte *)(param_1 + 0x80f09)) {
    FUN_1409e5a00(lVar4,param_1 + 0x1ed70);
  }
  FUN_140608900(0x143376280,_DAT_141a13dc0);
  FUN_140618f80(0x143376280);
  FUN_140abb5a0();
  uVar7 = 0;
  uStack_3c = ((undefined4 *)*_DAT_1433761e0)[1];
  uStack_40 = *(undefined4 *)*_DAT_1433761e0;
  uStack_48 = 0;
  FUN_1405836f0(0x141ebc740,*(undefined8 *)(param_1 + 0x1ea08),&uStack_48);
  uStack_3c = ((undefined4 *)*_DAT_1433761e0)[1];
  uStack_40 = *(undefined4 *)*_DAT_1433761e0;
  uStack_48 = 0;
  FUN_140780e40(0x1434a26f0,*(undefined8 *)(param_1 + 0x1ea08),&uStack_48);
  FUN_1409afb70(0x1434d8ea0,*(undefined8 *)(param_1 + 0x1ea08),&DAT_1434bcc50);
  FUN_140775370(0x14348a790,&DAT_1434bcc50);
  FUN_1407aae40(0x14149f330,&DAT_1434bcc50);
  func_0x0001407a3380(0x1434b6fa0);
  func_0x0001409e58d0(lVar4);
  DAT_14339df15 = *(byte *)(param_1 + 0x80f09) < 2;
  FUN_1405a0540(param_1);
  if (*(char *)(param_1 + 0x80f09) != '\0') {
    FUN_14065ef20(*(undefined8 *)(param_1 + 0x1ea08));
    FUN_14065f210(*(undefined8 *)(param_1 + 0x1ea08));
    FUN_140ab9b50(0x141805ec0);
    plVar10 = (longlong *)0x14339be38;
    puVar6 = (undefined8 *)0x14339be38;
    puVar11 = (undefined8 *)((longlong)_DAT_14339be98 * 8 + 0x14339be38);
    if (puVar11 != (undefined8 *)0x14339be38) {
      do {
        FUN_1409b6fe0(*puVar6,3);
        puVar6 = puVar6 + 1;
      } while (puVar6 != puVar11);
    }
    FUN_1409b6fe0(param_1 + 0x1ed70,3);
    if (1 < *(byte *)(param_1 + 0x80f09)) {
      uStack_48 = 0;
      uStack_40 = 3;
      uVar9 = uVar7;
      if (0 < *(int *)(param_1 + 0x1ea98)) {
        do {
          plVar3 = *(longlong **)(uVar7 + *(longlong *)(param_1 + 0x1ea90));
          iVar2 = *(int *)(*plVar3 + 0x660);
          if (iVar2 != 0) {
            FUN_1409b6fe0(plVar3,*(undefined4 *)((longlong)&uStack_48 + (longlong)iVar2 * 4));
          }
          uVar8 = (int)uVar9 + 1;
          uVar7 = uVar7 + 8;
          uVar9 = (ulonglong)uVar8;
        } while ((int)uVar8 < *(int *)(param_1 + 0x1ea98));
      }
    }
    func_0x000140576af0(0x1434a5ae8,1);
    func_0x000140576af0(0x1434a5b50,1);
    func_0x000140576af0(0x1434a5bb8,1);
    FUN_1405762f0(0x1434a5b50,0x1434a5bb8);
    if (1 < *(byte *)(param_1 + 0x80f09)) {
      puVar11 = *(undefined8 **)(param_1 + 0x1ea90);
      puVar6 = puVar11 + *(int *)(param_1 + 0x1ea98);
      for (; puVar11 != puVar6; puVar11 = puVar11 + 1) {
        FUN_140787ae0(0x1434a2bc0,lVar4,*puVar11);
      }
    }
    puVar6 = (undefined8 *)0x14339be38;
    puVar11 = (undefined8 *)((longlong)_DAT_14339be98 * 8 + 0x14339be38);
    if (puVar11 != (undefined8 *)0x14339be38) {
      do {
        FUN_140787ae0(0x1434a2bc0,lVar4,*puVar6);
        puVar6 = puVar6 + 1;
      } while (puVar6 != puVar11);
    }
    if (_DAT_1434a5c20 == 0) {
      FUN_1405769f0(0x1434a5b50);
    }
    FUN_1405769f0(0x1434a5ae8);
    if (1 < *(byte *)(param_1 + 0x80f09)) {
      func_0x0001409e5de0(lVar4,param_1 + 0x1ed70);
      FUN_1406537b0(0x14339e180);
      FUN_1406537b0(0x1433b3670);
      FUN_1406537b0(0x14339df50);
      FUN_1406537b0(0x1433b3880);
    }
    plVar3 = (longlong *)((longlong)_DAT_14339be98 * 8 + 0x14339be38);
    if (plVar3 != (longlong *)0x14339be38) {
      do {
        FUN_1409e5e40(0x141edbd70,*plVar10,*(undefined4 *)(*plVar10 + 0x14));
        plVar10 = plVar10 + 1;
      } while (plVar10 != plVar3);
    }
  }
  FUN_140d199e0(uStack_38 ^ (ulonglong)auStack_68);
  return;
}

