// NxGamepad_SetButton @ 1404973d0

longlong NxGamepad_SetButton(undefined8 param_1,char param_2,longlong param_3,int param_4)

{
  uint *puVar1;
  uint uVar2;
  uint7 uVar3;
  
  puVar1 = (uint *)(param_3 + (ulonglong)(param_4 - 400) * 4);
  uVar2 = *(uint *)(param_3 + (ulonglong)(param_4 - 400) * 4);
  if (param_2 != '\0') {
    if ((uVar2 & 4) == 0) {
      uVar2 = 2;
    }
    *puVar1 = uVar2 | 4;
    return CONCAT71((uint7)(uint3)(uVar2 >> 8),1);
  }
  uVar3 = (uint7)(uint3)(uVar2 >> 8);
  if ((uVar2 & 4) != 0) {
    *puVar1 = 9;
    return CONCAT71(uVar3,1);
  }
  return (ulonglong)uVar3 << 8;
}

