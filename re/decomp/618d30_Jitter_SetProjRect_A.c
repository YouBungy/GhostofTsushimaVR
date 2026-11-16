// Jitter_SetProjRect_A @ 140618d30

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Jitter_SetProjRect_A(longlong param_1)

{
  float *pfVar1;
  undefined1 auVar2 [16];
  bool bVar3;
  longlong lVar4;
  byte bVar5;
  char cVar6;
  uint uVar7;
  float fVar8;
  float fVar9;
  float fVar10;
  undefined1 in_XMM1 [16];
  undefined1 auVar11 [16];
  float fVar12;
  float fVar13;
  undefined1 auStack_58 [32];
  float fStack_38;
  float fStack_34;
  float fStack_30;
  float fStack_2c;
  ulonglong uStack_28;
  
  uStack_28 = _DAT_141988190 ^ (ulonglong)auStack_58;
  FUN_140af9850();
  lVar4 = _DAT_141edbcc0;
  *(undefined1 *)(param_1 + 0x1d40d) = 0;
  if (DAT_14149af90 == '\0') {
    bVar5 = func_0x0001404d5170(0x1419f2400);
  }
  else {
    bVar5 = 0;
  }
  DAT_14339368e = bVar5 ^ 1;
  if ((*(int *)(param_1 + 0x1c010) == _DAT_1419f1a50 - 1) &&
     ((lVar4 == 0 || (*(int *)(lVar4 + 0x7d8) == 0)))) {
    bVar5 = 0;
  }
  else {
    bVar5 = 1;
  }
  *(byte *)(param_1 + 0x1d40e) = *(byte *)(param_1 + 0x1d40e) | bVar5;
  cVar6 = func_0x0001404d5070(0x1419f2400);
  if (cVar6 == '\0') {
    cVar6 = func_0x0001404d5060(0x1419f2400);
    if (cVar6 == '\0') {
      bVar5 = 0;
      goto LAB_140618dd7;
    }
  }
  bVar5 = 1;
LAB_140618dd7:
  *(byte *)(param_1 + 0x1d40d) = *(byte *)(param_1 + 0x1d40d) | bVar5;
  cVar6 = func_0x0001404d4ee0(0x1419f2400);
  *(byte *)(param_1 + 0x1d40d) = *(byte *)(param_1 + 0x1d40d) | cVar6 == '\0';
  if (lVar4 != 0) {
    if ((DAT_141497441 == '\0') || (*(char *)(param_1 + 0x1a599) == '\0')) {
      bVar3 = false;
    }
    else {
      bVar3 = true;
    }
    if (bVar3 || bVar5 != 0) {
      if ((DAT_141497441 == '\0') || (bVar5 != 0)) {
        uVar7 = _DAT_1419f1a50 & 0x80000007;
        if ((int)uVar7 < 0) {
          uVar7 = (uVar7 - 1 | 0xfffffff8) + 1;
        }
        pfVar1 = (float *)(param_1 + ((longlong)(int)uVar7 + 0x192a) * 0x10);
        fVar12 = *pfVar1;
        fVar13 = pfVar1[1];
      }
      else if (_DAT_14148a3f8 == 1) {
        fVar12 = -0.25;
        fVar13 = 0.25;
      }
      else {
        fVar12 = 0.25;
        fVar13 = -0.25;
      }
      fVar8 = (float)(_DAT_141cc105c & 0xffffffff);
      auVar11._4_4_ = fVar8;
      auVar11._0_4_ = fVar8;
      auVar11._8_4_ = fVar8;
      auVar11._12_4_ = fVar8;
      auVar11 = rcpps(in_XMM1,auVar11);
      fVar10 = auVar11._0_4_;
      fVar9 = (float)(_DAT_141cc105c >> 0x20);
      auVar2._4_4_ = fVar9;
      auVar2._0_4_ = fVar9;
      auVar2._8_4_ = fVar9;
      auVar2._12_4_ = fVar9;
      auVar11 = rcpps(auVar11,auVar2);
      fStack_30 = ((0.0 - (fVar8 * fVar10 - 1.0)) * fVar10 + fVar10) * (fVar12 + fVar12);
      fVar12 = auVar11._0_4_;
      fStack_38 = fStack_30 - 1.0;
      fStack_30 = fStack_30 + 1.0;
      fStack_34 = ((0.0 - (fVar9 * fVar12 - 1.0)) * fVar12 + fVar12) * (fVar13 + fVar13);
      fStack_2c = fStack_34 + 1.0;
      fStack_34 = fStack_34 - 1.0;
      Cam_SetProjRect(lVar4,&fStack_38);
    }
    else {
      Cam_ResetProjRect(lVar4);
    }
  }
  FUN_140d199e0(uStack_28 ^ (ulonglong)auStack_58);
  return;
}

