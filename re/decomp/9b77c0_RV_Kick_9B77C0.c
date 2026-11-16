// RV_Kick_9B77C0 @ 1409b77c0

ulonglong RV_Kick_9B77C0(longlong param_1)

{
  undefined4 *puVar1;
  int iVar2;
  ulonglong uVar3;
  longlong lStackX_8;
  undefined4 uStack_24;
  
  *(undefined4 *)(param_1 + 0x13c0) = 0;
  if (*(char *)(param_1 + 0x18) == '\0') {
    return (ulonglong)DAT_141f3e1c9;
  }
  iVar2 = *(int *)(param_1 + 0x884);
  puVar1 = (undefined4 *)(param_1 + 0x8a8 + (longlong)iVar2 * 0x18);
  *puVar1 = 0;
  puVar1[1] = uStack_24;
  puVar1[2] = 0x409b7390;
  puVar1[3] = 1;
  *(longlong *)(param_1 + 0x8b8 + (longlong)iVar2 * 0x18) = param_1;
  *(int *)(param_1 + 0x884) = *(int *)(param_1 + 0x884) + 1;
  lStackX_8 = param_1 + 0x880;
  List_Push_4F61F0(param_1 + 0x20,&lStackX_8);
  func_0x000140576af0(param_1 + 0x108,0x45);
  FUN_1405764b0(param_1 + 0xa0,param_1 + 0x880);
  lStackX_8 = param_1 + 0x8c0;
  uVar3 = List_Push_4F61F0(param_1 + 0x20,&lStackX_8);
  return uVar3;
}

