// CamDrv_A32DF0 @ 140a32df0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A32DF0(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  int iVar3;
  float *pfVar4;
  longlong lVar5;
  undefined1 auVar6 [16];
  undefined1 auVar7 [12];
  float fVar8;
  float fVar9;
  float fVar10;
  float fVar11;
  float fVar12;
  float fVar13;
  float fVar14;
  undefined1 auStack_298 [32];
  undefined1 auStack_278 [144];
  undefined8 uStack_1e8;
  undefined8 uStack_1e0;
  float fStack_1d8;
  float fStack_1d4;
  float fStack_1d0;
  undefined4 uStack_1cc;
  float fStack_1c8;
  float fStack_1c4;
  float fStack_1c0;
  float fStack_1bc;
  undefined8 uStack_1b8;
  undefined8 uStack_1b0;
  longlong *plStack_1a8;
  undefined8 uStack_1a0;
  float fStack_198;
  float fStack_194;
  float fStack_190;
  float fStack_18c;
  float fStack_188;
  float fStack_184;
  float fStack_180;
  float fStack_17c;
  float fStack_178;
  float fStack_174;
  float fStack_170;
  float fStack_16c;
  float fStack_168;
  float fStack_164;
  float fStack_160;
  float fStack_15c;
  float fStack_158;
  float fStack_154;
  float fStack_150;
  undefined4 uStack_14c;
  undefined1 auStack_148 [16];
  float fStack_138;
  float fStack_134;
  float fStack_130;
  undefined4 uStack_12c;
  undefined4 uStack_128;
  undefined4 uStack_124;
  undefined4 uStack_120;
  undefined4 uStack_11c;
  undefined1 auStack_118 [48];
  undefined4 uStack_e8;
  undefined4 uStack_e4;
  undefined4 uStack_e0;
  undefined1 auStack_d8 [12];
  undefined4 uStack_cc;
  undefined4 uStack_bc;
  undefined4 uStack_ac;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined4 uStack_a0;
  undefined4 uStack_9c;
  ulonglong uStack_98;
  
  uStack_98 = _DAT_141988190 ^ (ulonglong)auStack_298;
  lVar1 = param_1 + -0x290;
  if ((*(longlong *)(param_1 + 0x10) != 0) &&
     (*(longlong *)(*(longlong *)(param_1 + 0x10) + 0x730) == lVar1)) {
    fStack_1d8 = 0.0;
    fStack_1d4 = 0.0;
    fStack_1d0 = 0.0;
    uStack_1cc = 0;
    fStack_1c8 = 0.0;
    fStack_1c4 = 0.0;
    fStack_1c0 = 0.0;
    fStack_1bc = 1.0;
    uStack_1b8 = 0x3f6666663f666666;
    uStack_1b0 = 0x3f6666663f666666;
    plStack_1a8 = (longlong *)0x0;
    uStack_1a0 = 0xffffffffffffffff;
    FUN_140a312b0(lVar1,&fStack_1d8);
    plVar2 = plStack_1a8;
    if (plStack_1a8 == (longlong *)0x0) {
      auVar7._4_4_ = fStack_1d4;
      auVar7._0_4_ = fStack_1d8;
      auVar7._8_4_ = fStack_1d0;
      fVar8 = fStack_1c8;
      fVar10 = fStack_1c4;
      fVar12 = fStack_1c0;
      fVar14 = fStack_1bc;
    }
    else {
      lVar5 = (longlong)(int)uStack_1a0;
      iVar3 = (**(code **)(*plStack_1a8 + 0x20))(plStack_1a8);
      if (iVar3 - 10U < 0xd2) {
        pfVar4 = (float *)((lVar5 + 1) * 0x40 + plVar2[0x4f]);
        fStack_198 = *pfVar4;
        fStack_194 = pfVar4[1];
        fStack_190 = pfVar4[2];
        fStack_18c = pfVar4[3];
        fStack_188 = pfVar4[4];
        fStack_184 = pfVar4[5];
        fStack_180 = pfVar4[6];
        fStack_17c = pfVar4[7];
        fStack_178 = pfVar4[8];
        fStack_174 = pfVar4[9];
        fStack_170 = pfVar4[10];
        fStack_16c = pfVar4[0xb];
        fStack_168 = pfVar4[0xc];
        fStack_164 = pfVar4[0xd];
        fStack_160 = pfVar4[0xe];
        fStack_15c = pfVar4[0xf];
      }
      else {
        FUN_14093aef0(plVar2,&fStack_198);
      }
      auVar7._0_4_ = fStack_1d4 * fStack_188 + fStack_1d8 * fStack_198 + fStack_1d0 * fStack_178 +
                     fStack_168;
      auVar7._4_4_ = fStack_1d4 * fStack_184 + fStack_1d8 * fStack_194 + fStack_1d0 * fStack_174 +
                     fStack_164;
      auVar7._8_4_ = fStack_1d4 * fStack_180 + fStack_1d8 * fStack_190 + fStack_1d0 * fStack_170 +
                     fStack_160;
      fVar8 = fStack_1c8;
      fVar10 = fStack_1c4;
      fVar12 = fStack_1c0;
      fVar14 = fStack_1bc;
      if (plStack_1a8 != (longlong *)0x0) {
        FUN_14093ae40(plStack_1a8,auStack_118,uStack_1a0 & 0xffffffff);
        uStack_a8 = uStack_e8;
        uStack_a4 = uStack_e4;
        uStack_a0 = uStack_e0;
        uStack_9c = 0x3f800000;
        uStack_cc = 0;
        uStack_bc = 0;
        uStack_ac = 0;
        FUN_140ad2e70(&uStack_1e8,auStack_d8);
        fVar8 = (fStack_1bc * (float)uStack_1e8 + uStack_1e0._4_4_ * fStack_1c8 +
                fStack_1c0 * uStack_1e8._4_4_) - fStack_1c4 * (float)uStack_1e0;
        fVar10 = (fStack_1bc * uStack_1e8._4_4_ + uStack_1e0._4_4_ * fStack_1c4 +
                 fStack_1c8 * (float)uStack_1e0) - fStack_1c0 * (float)uStack_1e8;
        fVar12 = (fStack_1bc * (float)uStack_1e0 + uStack_1e0._4_4_ * fStack_1c0 +
                 fStack_1c4 * (float)uStack_1e8) - fStack_1c8 * uStack_1e8._4_4_;
        fVar14 = ((fStack_1bc * uStack_1e0._4_4_ - fStack_1c8 * (float)uStack_1e8) -
                 fStack_1c4 * uStack_1e8._4_4_) - fStack_1c0 * (float)uStack_1e0;
      }
    }
    fVar9 = fVar8 + fVar8;
    fVar11 = fVar10 + fVar10;
    fVar13 = fVar12 + fVar12;
    fVar14 = fVar14 + fVar14;
    uStack_128 = auVar7._0_4_;
    uStack_124 = auVar7._4_4_;
    uStack_120 = auVar7._8_4_;
    uStack_11c = 0x3f800000;
    fStack_138 = fVar9 * fVar12 + fVar14 * fVar10;
    fStack_154 = fVar11 * fVar8 + fVar14 * fVar12;
    fStack_134 = fVar11 * fVar12 - fVar14 * fVar8;
    fStack_150 = fVar13 * fVar8 - fVar14 * fVar10;
    fStack_158 = (1.0 - fVar11 * fVar10) - fVar13 * fVar12;
    fStack_130 = (1.0 - fVar9 * fVar8) - fVar11 * fVar10;
    uStack_14c = 0;
    auStack_148._4_4_ = (1.0 - fVar13 * fVar12) - fVar9 * fVar8;
    auStack_148._0_4_ = fVar9 * fVar10 - fVar14 * fVar12;
    auStack_148._8_4_ = fVar13 * fVar10 + fVar14 * fVar8;
    auStack_148._12_4_ = 0;
    uStack_12c = 0;
    Cam_SetLocalMatrix(*(undefined8 *)(param_1 + 0x10),&fStack_158);
    if ((plStack_1a8 == (longlong *)0x0) || (uStack_1a0._4_4_ == -1)) {
      fVar8 = (float)uStack_1b8;
    }
    else {
      FUN_14093ae40(plStack_1a8,&fStack_158);
      FUN_140976f40(&uStack_1e8,&fStack_158);
      auVar6._0_8_ = CONCAT44((float)uStack_1e0,(float)uStack_1e0) & 0x7fffffff7fffffff;
      auVar6._8_4_ = (uint)(float)uStack_1e0 & 0x7fffffff;
      auVar6._12_4_ = (uint)(float)uStack_1e0 & 0x7fffffff;
      auVar6 = minps(auVar6,_DAT_141216830);
      auVar6 = maxps(auVar6,_DAT_1411231c0);
      fVar8 = auVar6._0_4_;
    }
    if (0.01 <= fVar8) {
      _finite(SUB84((double)fVar8,0));
    }
    Cam_SetFov(*(undefined8 *)(param_1 + 0x10));
    if ((*(byte *)(param_1 + 0xc0) & 1) != 0) {
      uStack_1e8 = 0;
      uStack_1e0 = 0;
      FUN_140806910(*(undefined8 *)(param_1 + 0x10),1,&uStack_1e8);
      func_0x0001404e3e90(auStack_278);
      FUN_1404e4300(auStack_278,lVar1,0xd3);
      FUN_1404e5780(0x141cddd30,0x10,auStack_278);
      FUN_1404e3ff0(auStack_278);
      *(uint *)(param_1 + 0xc0) = *(uint *)(param_1 + 0xc0) & 0xfffffffe;
    }
    if (plStack_1a8 != (longlong *)0x0) {
      func_0x000140842420(plStack_1a8 + 2,&plStack_1a8);
    }
  }
  FUN_140d199e0(uStack_98 ^ (ulonglong)auStack_298);
  return;
}

