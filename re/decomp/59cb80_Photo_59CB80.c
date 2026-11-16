// Photo_59CB80 @ 14059cb80

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Photo_59CB80(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  char cVar3;
  int iVar4;
  
  for (lVar1 = *(longlong *)(param_1 + 0x1ea08); lVar1 != 0; lVar1 = *(longlong *)(lVar1 + 0x6f0)) {
    Cam_CopyFrom_808EF0(lVar1);
    FUN_140808970(lVar1);
  }
  _DAT_141805dfc = 0x10000;
  if ((((*(longlong *)(param_1 + 0x1ea00) != 0) &&
       (plVar2 = *(longlong **)(*(longlong *)(param_1 + 0x1ea00) + 0x730), plVar2 != (longlong *)0x0
       )) && (iVar4 = (**(code **)(*plVar2 + 0x20))(plVar2), iVar4 == 0xd6)) &&
     (cVar3 = func_0x00014066e450(plVar2), cVar3 != '\0')) {
    _DAT_141805dfc = 0x20000;
  }
  return;
}

