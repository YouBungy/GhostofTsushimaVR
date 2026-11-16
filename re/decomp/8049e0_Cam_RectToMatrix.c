// Cam_RectToMatrix @ 1408049e0

float * Cam_RectToMatrix(float *param_1,float *param_2)

{
  float fVar1;
  float fVar2;
  float fVar3;
  float fVar4;
  float fVar5;
  char cVar6;
  float fVar7;
  float fVar8;
  float fVar9;
  float fVar10;
  
  cVar6 = func_0x0001404d5070(0x1419f2400);
  if (cVar6 == '\0') {
    cVar6 = func_0x0001404d5060(0x1419f2400);
    if (cVar6 == '\0') {
      fVar1 = param_2[3];
      fVar2 = param_2[2];
      fVar3 = *param_2;
      fVar8 = fVar2 - fVar3;
      fVar4 = param_2[1];
      fVar10 = fVar1 - fVar4;
      param_1[0] = 1.0;
      param_1[1] = 0.0;
      param_1[2] = 0.0;
      param_1[3] = 0.0;
      param_1[4] = 0.0;
      param_1[5] = 1.0;
      param_1[6] = 0.0;
      param_1[7] = 0.0;
      param_1[8] = 0.0;
      param_1[9] = 0.0;
      param_1[10] = 1.0;
      param_1[0xb] = 0.0;
      fVar7 = 1.0 / fVar8;
      fVar9 = 1.0 / fVar10;
      fVar5 = param_1[5];
      param_1[4] = param_1[4];
      param_1[5] = fVar9 + fVar9;
      param_1[6] = param_1[6];
      param_1[7] = fVar5;
      fVar5 = param_1[1];
      param_1[0xc] = (-1.0 / fVar8) * (fVar3 + fVar2);
      param_1[0xd] = (-1.0 / fVar10) * (fVar4 + fVar1);
      param_1[0xe] = 0.0;
      param_1[0xf] = 1.0;
      *param_1 = fVar7 + fVar7;
      param_1[1] = param_1[1];
      param_1[2] = param_1[2];
      param_1[3] = fVar5;
      return param_1;
    }
  }
  fVar1 = param_2[3];
  fVar2 = param_2[2];
  param_1[4] = 0.0;
  param_1[5] = 1.0;
  param_1[6] = 0.0;
  param_1[7] = 0.0;
  param_1[8] = 0.0;
  param_1[9] = 0.0;
  param_1[10] = 1.0;
  param_1[0xb] = 0.0;
  param_1[0xc] = fVar2 - 1.0;
  param_1[0xd] = fVar1 - 1.0;
  param_1[0xe] = 0.0;
  param_1[0xf] = 1.0;
  *param_1 = 1.0;
  param_1[1] = 0.0;
  param_1[2] = 0.0;
  param_1[3] = 0.0;
  return param_1;
}

