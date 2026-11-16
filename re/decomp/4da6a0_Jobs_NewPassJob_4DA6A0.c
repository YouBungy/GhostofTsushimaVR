// Jobs_NewPassJob_4DA6A0 @ 1404da6a0

longlong Jobs_NewPassJob_4DA6A0(longlong param_1)

{
  int *piVar1;
  int iVar2;
  
  LOCK();
  piVar1 = (int *)(param_1 + 0x2b5c60);
  iVar2 = *piVar1;
  *piVar1 = *piVar1 + 1;
  UNLOCK();
  param_1 = (longlong)iVar2 * 0x2b20 + param_1;
  FUN_1404dad00(param_1 + 0x9290);
  return param_1 + 0x9290;
}

