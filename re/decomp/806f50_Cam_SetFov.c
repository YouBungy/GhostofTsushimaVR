// Cam_SetFov @ 140806f50

void Cam_SetFov(longlong *param_1,float param_2)

{
  float fVar1;
  float fVar2;
  
  if (param_2 != *(float *)(param_1 + 0xce)) {
    if (2.96706 <= param_2) {
      param_2 = 2.96706;
    }
    *(float *)(param_1 + 0xce) = param_2;
    fVar1 = (float)func_0x000140d1bec4(param_2 * 0.5);
    *(float *)((longlong)param_1 + 0x684) = fVar1;
    *(float *)(param_1 + 0xd0) = fVar1 * *(float *)((longlong)param_1 + 0x67c);
    (**(code **)(*param_1 + 0x150))(param_1);
    (**(code **)(*param_1 + 0x158))(param_1);
    if (*(char *)((longlong)param_1 + 0x6b7) != '\0') {
      fVar2 = *(float *)((longlong)param_1 + 0x6ac) - *(float *)((longlong)param_1 + 0x6a4);
      fVar1 = *(float *)(param_1 + 0xd6) - *(float *)(param_1 + 0xd5);
      if (*(float *)(param_1 + 0xd6) - *(float *)(param_1 + 0xd5) <= fVar2) {
        fVar1 = fVar2;
      }
      fVar1 = (float)func_0x000140d1bf2a(fVar1 * *(float *)((longlong)param_1 + 0x684) * 0.5);
      *(float *)(param_1 + 0xcf) = fVar1 + fVar1;
      return;
    }
    *(int *)(param_1 + 0xcf) = (int)param_1[0xce];
  }
  return;
}

