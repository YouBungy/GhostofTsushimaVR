// RV_Dtor_9B3200 @ 1409b3200

void RV_Dtor_9B3200(longlong param_1)

{
  int *piVar1;
  longlong *plVar2;
  longlong lVar3;
  bool bVar4;
  byte bVar5;
  longlong lVar6;
  undefined8 *puVar7;
  ulonglong uVar8;
  longlong unaff_GS_OFFSET;
  
  FUN_1404be470(*(undefined8 *)(param_1 + 0x13b8));
  if (*(char *)(param_1 + 0x878) != '\0') {
    *(undefined1 *)(param_1 + 0x878) = 0;
    DeleteCriticalSection();
  }
  func_0x0001409b3140(param_1 + 0x840);
  FUN_1405762b0(param_1 + 0x108);
  FUN_1405762b0(param_1 + 0xa0);
  FUN_1405762b0(param_1 + 0x38);
  puVar7 = *(undefined8 **)(param_1 + 0x20);
  lVar6 = FUN_1404d46e0();
  if (*(char *)(lVar6 + 8) == '\0') {
    return;
  }
  if (puVar7 == (undefined8 *)0x0) {
    return;
  }
  uVar8 = (longlong)puVar7 - 1U & 0xfffffffffe000000;
  lVar6 = uVar8 + 0x108 + ((longlong)puVar7 - uVar8 >> 0x10) * 0x50;
  lVar6 = lVar6 - (ulonglong)*(uint *)(lVar6 + 4);
  if (*(longlong *)(unaff_GS_OFFSET + 0x30) == *(longlong *)(uVar8 + 0x100)) {
    if (*(char *)(lVar6 + 0xe) == '\0') {
      *puVar7 = *(undefined8 *)(lVar6 + 0x20);
      piVar1 = (int *)(lVar6 + 0x18);
      *piVar1 = *piVar1 + -1;
      *(undefined8 **)(lVar6 + 0x20) = puVar7;
      if (*piVar1 != 0) {
        return;
      }
      goto FUN_140e85f00;
    }
    bVar4 = true;
  }
  else {
    bVar4 = false;
  }
  if ((*(byte *)(lVar6 + 0xe) & 2) != 0) {
    puVar7 = (undefined8 *)FUN_140e81a70(uVar8,lVar6,puVar7);
  }
  if (bVar4) {
    *puVar7 = *(undefined8 *)(lVar6 + 0x20);
    *(undefined8 **)(lVar6 + 0x20) = puVar7;
    piVar1 = (int *)(lVar6 + 0x18);
    *piVar1 = *piVar1 + -1;
    if (*piVar1 == 0) {
FUN_140e85f00:
      *(byte *)(lVar6 + 0xe) = *(byte *)(lVar6 + 0xe) & 0xfd;
      if ((*(byte *)(lVar6 + 0xe) & 1) == 0) {
        bVar5 = func_0x000140e86160(*(undefined4 *)(lVar6 + 0x1c));
      }
      else {
        bVar5 = 0x4a;
      }
      plVar2 = (longlong *)(*(longlong *)(lVar6 + 0x30) + (ulonglong)bVar5 * 0x18 + 0x410);
      if ((((*(uint *)(lVar6 + 0x1c) < 0x20001) && ((ulonglong)plVar2[2] < 0x20001)) &&
          (plVar2[1] == lVar6)) && (*plVar2 == lVar6)) {
        *(byte *)(lVar6 + 0xf) = *(byte *)(lVar6 + 0xf) & 1;
        bVar5 = 10;
        if (*(uint *)(lVar6 + 0x1c) < 0x4001) {
          bVar5 = 0x22;
        }
        *(byte *)(lVar6 + 0xf) = *(byte *)(lVar6 + 0xf) | bVar5;
        lVar6 = *(longlong *)(lVar6 + 0x30);
        uVar8 = ((longlong)plVar2 + (-0x410 - lVar6)) / 0x18;
        if (uVar8 < *(ulonglong *)(lVar6 + 0xbd8)) {
          *(ulonglong *)(lVar6 + 0xbd8) = uVar8;
        }
        if (*(ulonglong *)(lVar6 + 0xbe0) < uVar8) {
          *(ulonglong *)(lVar6 + 0xbe0) = uVar8;
          return;
        }
      }
      else {
        *(byte *)(lVar6 + 0xe) = *(byte *)(lVar6 + 0xe) & 0xfd;
        lVar3 = **(longlong **)(lVar6 + 0x30);
        FUN_140e86be0(plVar2,lVar6);
        *(undefined8 *)(lVar6 + 0x30) = 0;
        FUN_140e83300(lVar6,0,lVar3 + 0x20);
      }
      return;
    }
    if ((*(byte *)(lVar6 + 0xe) & 1) != 0) {
      FUN_140e86080(lVar6);
      return;
    }
  }
  else {
    FUN_140e81700(lVar6,puVar7);
  }
  return;
}

