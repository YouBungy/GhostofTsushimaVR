// CamDrv_A332D0 @ 140a332d0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A332D0(longlong param_1)

{
  undefined8 uVar1;
  undefined1 auStack_78 [32];
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  undefined4 uStack_38;
  undefined4 uStack_34;
  undefined4 uStack_30;
  undefined4 uStack_2c;
  undefined4 uStack_28;
  undefined4 uStack_24;
  undefined4 uStack_20;
  undefined4 uStack_1c;
  ulonglong uStack_18;
  
  uStack_18 = _DAT_141988190 ^ (ulonglong)auStack_78;
  uStack_58 = *(undefined8 *)(param_1 + -0x140);
  uStack_50 = *(undefined8 *)(param_1 + -0x138);
  uStack_48 = *(undefined8 *)(param_1 + -0x130);
  uStack_40 = *(undefined8 *)(param_1 + -0x128);
  uVar1 = *(undefined8 *)(param_1 + 0x10);
  uStack_38 = *(undefined4 *)(param_1 + -0x120);
  uStack_34 = *(undefined4 *)(param_1 + -0x11c);
  uStack_30 = *(undefined4 *)(param_1 + -0x118);
  uStack_2c = *(undefined4 *)(param_1 + -0x114);
  uStack_28 = *(undefined4 *)(param_1 + -0x110);
  uStack_24 = *(undefined4 *)(param_1 + -0x10c);
  uStack_20 = *(undefined4 *)(param_1 + -0x108);
  uStack_1c = *(undefined4 *)(param_1 + -0x104);
  Cam_SetLocalMatrix(uVar1,&uStack_58);
  Cam_SetFov(uVar1,*(undefined4 *)(param_1 + 0x20));
  FUN_140d199e0(uStack_18 ^ (ulonglong)auStack_78);
  return;
}

