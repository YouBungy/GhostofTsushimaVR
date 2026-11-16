// FrameView_5A0540 @ 1405a0540

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FrameView_5A0540(longlong param_1)

{
  uint uVar1;
  longlong *plVar2;
  undefined8 *puVar3;
  undefined8 uVar4;
  longlong lVar5;
  int iVar6;
  char cVar7;
  uint uVar8;
  undefined8 *puVar9;
  longlong lVar10;
  int iVar11;
  longlong lVar12;
  longlong lVar13;
  bool bVar14;
  bool bVar15;
  longlong lStackX_10;
  
  bVar14 = 1 < DAT_141f3e1c9;
  uVar4 = *(undefined8 *)(param_1 + 0x1ea08);
  bVar15 = DAT_141f3e1c9 != 0;
  FUN_140643040(0x14339e180,bVar14);
  FUN_140643040(0x1433b3670,bVar14);
  FUN_140643040(0x14339df50,bVar14);
  FUN_140643040(0x1433b3880,bVar14);
  iVar11 = 1;
  lVar10 = 8;
  if (bVar14) {
    FUN_140653d50(0x14339e180,uVar4);
    FUN_140653d50(0x1433b3670,uVar4);
    FUN_140653d50(0x14339df50,uVar4);
    FUN_140653d50(0x1433b3880,uVar4);
    CamUser_641C20(&DAT_14339e380);
    FUN_140752910(0x1434873d0,uVar4);
    lStackX_10 = param_1 + 0x1ed70;
    plVar2 = (longlong *)(param_1 + 0x1ea90);
    FUN_1404f61f0(plVar2);
    lVar12 = (longlong)_DAT_14339e5b0;
    if (0 < lVar12) {
      lVar13 = 0;
      do {
        lVar5 = *(longlong *)(lVar13 * 8 + 0x14339e498);
        cVar7 = func_0x00014064ca50(lVar5);
        if (cVar7 != '\0') {
          uVar8 = *(uint *)(param_1 + 0x1ea98);
          uVar4 = *(undefined8 *)(lVar5 + 0xe8);
          uVar1 = uVar8 + 1;
          if (*(int *)(param_1 + 0x1eaa4) < (int)uVar1) {
            if ((int)uVar1 < 0x200) {
              if (((uVar1 != 0) && (uVar8 != 0)) && (iVar6 = 0x1f, uVar8 != 0)) {
                for (; uVar8 >> iVar6 == 0; iVar6 = iVar6 + -1) {
                }
              }
            }
            else if ((uVar1 != 0) && (iVar6 = 0x1f, uVar1 != 0)) {
              for (; uVar1 >> iVar6 == 0; iVar6 = iVar6 + -1) {
              }
            }
            FUN_1404d3ef0(plVar2);
            uVar8 = *(uint *)(param_1 + 0x1ea98);
          }
          *(undefined8 *)(*plVar2 + (longlong)(int)uVar8 * 8) = uVar4;
          *(int *)(param_1 + 0x1ea98) = *(int *)(param_1 + 0x1ea98) + 1;
        }
        lVar13 = lVar13 + 1;
      } while (lVar13 < lVar12);
    }
  }
  else {
    lStackX_10 = param_1 + 0x1ed70;
    FUN_1404f61f0(param_1 + 0x1ea90,&lStackX_10);
  }
  if (1 < *(int *)(param_1 + 0x1ea98)) {
    do {
      FUN_1409b6fb0(*(undefined8 *)(*(longlong *)(param_1 + 0x1ea90) + lVar10));
      iVar11 = iVar11 + 1;
      lVar10 = lVar10 + 8;
    } while (iVar11 < *(int *)(param_1 + 0x1ea98));
  }
  if ((_DAT_14339bcc0 != 0) && (bVar15)) {
    FUN_1406319c0();
    puVar9 = (undefined8 *)0x14339be38;
    puVar3 = (undefined8 *)((longlong)_DAT_14339be98 * 8 + 0x14339be38);
    if (puVar3 != (undefined8 *)0x14339be38) {
      do {
        FUN_1409b6fb0(*puVar9);
        puVar9 = puVar9 + 1;
      } while (puVar9 != puVar3);
    }
  }
  return;
}

