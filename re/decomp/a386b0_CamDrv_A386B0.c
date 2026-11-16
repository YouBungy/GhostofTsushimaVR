// CamDrv_A386B0 @ 140a386b0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A386B0(longlong param_1,float *param_2,float *param_3,undefined4 *param_4)

{
  longlong lVar1;
  undefined4 uVar2;
  float *pfVar3;
  undefined8 uVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  undefined1 auStack_158 [32];
  float fStack_138;
  float fStack_134;
  float fStack_130;
  float fStack_12c;
  undefined4 uStack_128;
  undefined4 uStack_124;
  undefined4 uStack_120;
  float fStack_118;
  float fStack_114;
  float fStack_110;
  float fStack_10c;
  undefined1 auStack_108 [16];
  undefined1 auStack_f8 [64];
  undefined1 auStack_b8 [64];
  ulonglong uStack_78;
  
  uStack_78 = _DAT_141988190 ^ (ulonglong)auStack_158;
  if (*(longlong *)(param_1 + 0x2c8) == 0) {
    fStack_138 = *(float *)(param_1 + 0x2e0);
    fStack_134 = *(float *)(param_1 + 0x2e4);
    fStack_130 = *(float *)(param_1 + 0x2e8);
    fStack_12c = *(float *)(param_1 + 0x2ec);
  }
  else {
    FUN_140a31150(param_1 + 0x300,&fStack_138);
    pfVar3 = (float *)func_0x00014093bbf0(*(undefined8 *)(param_1 + 0x2c8),auStack_108);
    fStack_138 = ((*(float *)(param_1 + 0x2f0) + *pfVar3) - *(float *)(param_1 + 0x2e0)) *
                 fStack_138 + *(float *)(param_1 + 0x2e0);
    fStack_134 = ((*(float *)(param_1 + 0x2f4) + pfVar3[1]) - *(float *)(param_1 + 0x2e4)) *
                 fStack_134 + *(float *)(param_1 + 0x2e4);
    fStack_130 = ((*(float *)(param_1 + 0x2f8) + pfVar3[2]) - *(float *)(param_1 + 0x2e8)) *
                 fStack_130 + *(float *)(param_1 + 0x2e8);
    fStack_12c = ((*(float *)(param_1 + 0x2fc) + pfVar3[3]) - *(float *)(param_1 + 0x2ec)) *
                 fStack_12c + *(float *)(param_1 + 0x2ec);
  }
  fStack_138 = fStack_138 - *param_2;
  fStack_134 = fStack_134 - param_2[1];
  fStack_130 = fStack_130 - param_2[2];
  fStack_12c = fStack_12c - param_2[3];
  uVar4 = FUN_140977440(auStack_b8,&fStack_138);
  FUN_140976f40(&uStack_128,uVar4);
  fVar7 = *param_3;
  fVar6 = param_3[1];
  fVar5 = (float)FUN_1404d27d0(uStack_120,param_3[2]);
  fVar6 = (float)FUN_1404d27d0(uStack_124,fVar6);
  fVar7 = (float)FUN_1404d27d0(uStack_128,fVar7);
  FUN_140a31150(param_1 + 0x350,&fStack_138);
  fStack_118 = (fVar7 - *param_3) * fStack_138 + *param_3;
  fStack_114 = (fVar6 - param_3[1]) * fStack_134 + param_3[1];
  fStack_110 = (fVar5 - param_3[2]) * fStack_130 + param_3[2];
  fStack_10c = (fVar5 - param_3[3]) * fStack_12c + param_3[3];
  FUN_140977c50(auStack_f8,&fStack_118);
  uVar2 = *param_4;
  FUN_14093ca90(param_1,auStack_f8);
  FUN_14093ec30(param_1,param_2);
  lVar1 = *(longlong *)(param_1 + 0x2a0);
  if ((lVar1 != 0) && (*(longlong *)(lVar1 + 0x730) == param_1)) {
    Cam_SetLocalMatrix(lVar1,param_1 + 0x150);
    Cam_SetFov(*(undefined8 *)(param_1 + 0x2a0),uVar2);
  }
  FUN_140d199e0(uStack_78 ^ (ulonglong)auStack_158);
  return;
}

