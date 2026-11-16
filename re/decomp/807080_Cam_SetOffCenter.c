// Cam_SetOffCenter @ 140807080

void Cam_SetOffCenter(longlong param_1,undefined8 *param_2)

{
  undefined8 uVar1;
  undefined8 uVar2;
  float fVar3;
  float fVar4;
  
  uVar1 = *param_2;
  uVar2 = param_2[1];
  *(undefined1 *)(param_1 + 0x6b7) = 1;
  *(undefined8 *)(param_1 + 0x6a4) = uVar1;
  *(undefined8 *)(param_1 + 0x6ac) = uVar2;
  fVar3 = *(float *)(param_1 + 0x6b0) - *(float *)(param_1 + 0x6a8);
  fVar4 = *(float *)(param_1 + 0x6ac) - *(float *)(param_1 + 0x6a4);
  if (fVar3 <= fVar4) {
    fVar3 = fVar4;
  }
  fVar3 = (float)func_0x000140d1bf2a(fVar3 * *(float *)(param_1 + 0x684) * 0.5);
  *(float *)(param_1 + 0x678) = fVar3 + fVar3;
  return;
}

