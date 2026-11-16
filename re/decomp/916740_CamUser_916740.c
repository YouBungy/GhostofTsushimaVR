// CamUser_916740 @ 140916740

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamUser_916740(longlong param_1)

{
  longlong *plVar1;
  float fVar2;
  char cVar3;
  int iVar4;
  int iVar5;
  undefined8 *puVar6;
  longlong *plVar7;
  float *pfVar8;
  undefined8 uVar9;
  longlong lVar10;
  longlong *plVar11;
  longlong *plVar12;
  longlong *plVar13;
  undefined4 uVar14;
  float fVar15;
  float fVar16;
  float fVar17;
  undefined1 auStack_198 [32];
  longlong *plStack_178;
  undefined8 uStack_170;
  undefined4 auStack_168 [4];
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  undefined1 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined4 uStack_128;
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined4 uStack_f8;
  undefined4 uStack_f4;
  undefined4 uStack_f0;
  undefined4 uStack_ec;
  float fStack_e8;
  float fStack_e4;
  float fStack_e0;
  undefined4 uStack_dc;
  longlong lStack_d8;
  longlong lStack_d0;
  longlong lStack_c8;
  longlong lStack_c0;
  undefined4 uStack_b8;
  undefined4 uStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined4 uStack_a0;
  undefined4 uStack_9c;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined4 uStack_78;
  undefined4 uStack_74;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  float fStack_68;
  float fStack_64;
  float fStack_60;
  undefined4 uStack_5c;
  ulonglong uStack_58;
  
  uStack_58 = _DAT_141988190 ^ (ulonglong)auStack_198;
  DAT_141486c68 = 0;
  puVar6 = (undefined8 *)func_0x000140884260(param_1 + 0x30);
  uStack_118 = *puVar6;
  uStack_110 = puVar6[1];
  uStack_108 = puVar6[2];
  uStack_100 = puVar6[3];
  uStack_f8 = *(undefined4 *)(puVar6 + 4);
  uStack_f4 = *(undefined4 *)((longlong)puVar6 + 0x24);
  uStack_f0 = *(undefined4 *)(puVar6 + 5);
  uStack_ec = *(undefined4 *)((longlong)puVar6 + 0x2c);
  fStack_e8 = *(float *)(puVar6 + 6);
  fStack_e4 = *(float *)((longlong)puVar6 + 0x34);
  fStack_e0 = *(float *)(puVar6 + 7);
  uStack_dc = *(undefined4 *)((longlong)puVar6 + 0x3c);
  puVar6 = (undefined8 *)func_0x00014041cfe0(param_1 + 0x30);
  uStack_98 = *puVar6;
  uStack_90 = puVar6[1];
  uStack_88 = puVar6[2];
  uStack_80 = puVar6[3];
  uStack_78 = *(undefined4 *)(puVar6 + 4);
  uStack_74 = *(undefined4 *)((longlong)puVar6 + 0x24);
  uStack_70 = *(undefined4 *)(puVar6 + 5);
  uStack_6c = *(undefined4 *)((longlong)puVar6 + 0x2c);
  fStack_68 = *(float *)(puVar6 + 6);
  fStack_64 = *(float *)((longlong)puVar6 + 0x34);
  fStack_60 = *(float *)(puVar6 + 7);
  uStack_5c = *(undefined4 *)((longlong)puVar6 + 0x3c);
  FUN_140597e00(0x141eddcc0);
  fVar15 = *(float *)(param_1 + 0x2b0);
  if (0.0 < fVar15) {
    fStack_68 = (0.0 - (float)uStack_118) * fVar15;
    fStack_64 = (0.0 - uStack_118._4_4_) * fVar15;
    fVar15 = (0.0 - (float)uStack_110) * fVar15;
    fStack_e8 = fStack_e8 + fStack_68;
    fStack_e4 = fStack_e4 + fStack_64;
    fStack_e0 = fStack_e0 + fVar15;
    uStack_dc = 0x3f800000;
    fStack_68 = fStack_e8 + fStack_68;
    fStack_64 = fStack_e4 + fStack_64;
    fStack_60 = fStack_e0 + fVar15;
    uStack_5c = 0x3f800000;
  }
  plVar11 = (longlong *)0x0;
  if (*(int *)(param_1 + 0x198) == 1) {
    uStack_170 = 0;
    plStack_178 = (longlong *)0x0;
    uStack_158 = CONCAT44(fStack_e4,fStack_e8);
    uStack_150 = CONCAT44(uStack_dc,fStack_e0);
    cVar3 = FUN_140595b30(0x141eddcc0,&uStack_158,&uStack_158,0);
    if (cVar3 != '\0') {
      fVar15 = (float)uStack_158 - fStack_e8;
      fVar16 = uStack_158._4_4_ - fStack_e4;
      fVar17 = (float)uStack_150 - fStack_e0;
      fStack_e8 = fStack_e8 + fVar15;
      fStack_e4 = fStack_e4 + fVar16;
      fStack_e0 = fStack_e0 + fVar17;
      fStack_68 = fStack_68 + fVar15;
      fStack_64 = fStack_64 + fVar16;
      fStack_60 = fStack_60 + fVar17;
      uStack_dc = 0x3f800000;
      uStack_5c = 0x3f800000;
    }
  }
  plVar12 = (longlong *)*_DAT_141487808;
  if (plVar12 != (longlong *)0x0) {
    FUN_14093ee60(plVar12,&uStack_118);
    uStack_158 = 0;
    uStack_150 = 0;
    (**(code **)(*plVar12 + 0x178))(plVar12,&uStack_158);
    uStack_158 = 0;
    uStack_150 = 0;
    (**(code **)(*plVar12 + 0x180))(plVar12,&uStack_158);
    iVar4 = (**(code **)(*plVar12 + 0x20))(plVar12);
    plVar13 = plVar11;
    if (iVar4 == 0xf) {
      plVar13 = plVar12;
    }
    if ((*(int *)(param_1 + 0xc0) == 2) ||
       (cVar3 = func_0x000140923af0(param_1 + 0x30), cVar3 != '\0')) {
      if ((plVar13 != (longlong *)0x0) &&
         (((plVar7 = (longlong *)func_0x0001409c9e30(plVar13[0x2cd]), plVar7 != (longlong *)0x0 ||
           ((plVar7 = (longlong *)func_0x0001404b1b40(plVar13[0x2cd]), plVar7 != (longlong *)0x0 &&
            (*(int *)((longlong)plVar7 + 0x3dfc) == 0)))) ||
          ((_DAT_1434efd80 != 0 &&
           ((cVar3 = FUN_1408e8330(plVar13,0x1c), cVar3 != '\0' &&
            (plVar7 = (longlong *)FUN_140b934b0(_DAT_1434efd80,plVar13,1), plVar7 != (longlong *)0x0
            )))))))) {
        cVar3 = func_0x000140923af0(param_1 + 0x30);
        if (cVar3 == '\0') {
          FUN_140979db0(&uStack_118,0,&lStack_d8);
          fVar15 = *(float *)(plVar13 + 0x2c);
          fVar16 = *(float *)((longlong)plVar13 + 0x164);
          fVar17 = *(float *)(plVar13 + 0x2d);
          fVar2 = *(float *)((longlong)plVar13 + 0x16c);
          pfVar8 = (float *)func_0x00014093bbf0(plVar13,&uStack_138);
          uStack_158 = CONCAT44(fVar16 * 100.0 + pfVar8[1],fVar15 * 100.0 + *pfVar8);
          uStack_150 = CONCAT44(fVar2 * 100.0 + pfVar8[3],fVar17 * 100.0 + pfVar8[2]);
          if (*(int *)(param_1 + 0x198) == 1) {
            uStack_170 = 0;
            plStack_178 = (longlong *)0x0;
            FUN_140595b30(0x141eddcc0,&uStack_158,&uStack_158,0);
          }
          FUN_14093ec30(plVar13,&uStack_158);
        }
        else {
          uVar9 = func_0x000140924500(param_1 + 0x30);
          FUN_140979db0(uVar9,0,&lStack_d8);
          if (*(int *)(param_1 + 0x198) == 1) {
            uStack_170 = 0;
            uStack_158 = CONCAT44(uStack_a4,uStack_a8);
            uStack_150 = CONCAT44(uStack_9c,uStack_a0);
            plStack_178 = (longlong *)0x0;
            cVar3 = FUN_140595b30(0x141eddcc0,&uStack_158,&uStack_158,0);
            if (cVar3 != '\0') {
              uStack_a8 = (float)uStack_158;
              uStack_a4 = uStack_158._4_4_;
              uStack_a0 = (float)uStack_150;
              uStack_9c = 0x3f800000;
            }
          }
        }
        FUN_14093ee60(plVar7,&lStack_d8);
        uStack_158 = 0;
        uStack_150 = 0;
        (**(code **)(*plVar7 + 0x178))(plVar7,&uStack_158);
        uStack_158 = 0;
        uStack_150 = 0;
        (**(code **)(*plVar7 + 0x180))(plVar7,&uStack_158);
        func_0x000140846160(plVar7);
        (**(code **)(*plVar7 + 0x168))(plVar7);
        if (*(int *)(param_1 + 0xc0) == 2) {
          if (*(longlong **)(plVar7[0x2ce] + 0x1d0) != plVar13) {
            if (*(longlong **)(plVar7[0x2ce] + 0x1d0) != (longlong *)0x0) {
              FUN_140b7e050(plVar7,0);
            }
            plVar1 = (longlong *)plVar7[0x828];
            if (plVar13 != plVar1) {
              if (plVar1 != (longlong *)0x0) {
                func_0x000140842420(plVar1 + 2,plVar7 + 0x828);
              }
              plVar7[0x828] = (longlong)plVar13;
              FUN_140842330(plVar13 + 2,plVar7 + 0x828);
            }
          }
        }
        else {
          FUN_1409c6860(plVar13[0x2cd],plVar7);
        }
      }
    }
    else if (plVar13 != (longlong *)0x0) {
      FUN_1409cbaf0(plVar13[0x2cd],3,0);
    }
    lVar10 = plVar12[0x17];
    if (lVar10 != 0) {
      uVar9 = func_0x0001407034c0();
      lVar10 = FUN_14092d820(lVar10,0xc,uVar9);
      if (lVar10 != 0) {
        lStack_d8 = plVar12[0x2a];
        lStack_d0 = plVar12[0x2b];
        lStack_c8 = plVar12[0x2c];
        lStack_c0 = plVar12[0x2d];
        uStack_b8 = (undefined4)plVar12[0x2e];
        uStack_b4 = *(undefined4 *)((longlong)plVar12 + 0x174);
        uStack_b0 = (undefined4)plVar12[0x2f];
        uStack_ac = *(undefined4 *)((longlong)plVar12 + 0x17c);
        uStack_a8 = (undefined4)plVar12[0x30];
        uStack_a4 = *(undefined4 *)((longlong)plVar12 + 0x184);
        uStack_158 = plVar12[0x30];
        uStack_a0 = (undefined4)plVar12[0x31];
        uStack_9c = *(undefined4 *)((longlong)plVar12 + 0x18c);
        uStack_150 = plVar12[0x31];
        uVar14 = func_0x000140979510(&lStack_d8);
        FUN_140b363e0(lVar10,&uStack_158,uVar14);
      }
    }
    if (((*(byte *)((longlong)plVar12 + 0xe2) & 4) != 0) &&
       ((**(code **)(*plVar12 + 0x168))(plVar12), plVar12 = plVar11, *(int *)(param_1 + 0x140) == 0)
       ) goto LAB_140916c2f;
  }
  plVar12 = (longlong *)0x1;
  if ((_DAT_143483090 != 0) && (plVar12 = (longlong *)0x1, *(int *)(param_1 + 0x140) == 0)) {
    plVar12 = (longlong *)0x0;
  }
LAB_140916c2f:
  if (_DAT_141edbcc0 != 0) {
    Cam_SetLocalMatrix(_DAT_141edbcc0,&uStack_98);
  }
  FUN_140a30cd0(plVar12);
  if (*(int *)(param_1 + 0x1b4) == 0) {
    plVar11 = (longlong *)*_DAT_141487808;
    if ((((plVar11 != (longlong *)0x0) &&
         (iVar4 = (**(code **)(*plVar11 + 0x20))(plVar11), iVar4 == 0xf)) &&
        (*(int *)(param_1 + 0xc0) != 0)) &&
       (((*(int *)(param_1 + 0xc0) == 1 && (plVar11[0x138] != 0)) &&
        ((lVar10 = FUN_14088bb20(plVar11[0x138],0x21e), lVar10 != 0 &&
         (cVar3 = FUN_1408e8330(plVar11,0x78), cVar3 != '\0')))))) {
      func_0x0001408f9530(lVar10,2);
    }
  }
  else {
    uStack_148 = 0;
    uStack_128 = 0;
    uStack_138 = 0;
    uStack_140 = 0;
    uStack_158 = 0;
    uStack_150 = 0;
    uStack_130 = 0xffffffff00000000;
    plVar12 = (longlong *)*_DAT_141487808;
    if ((plVar12 == (longlong *)0x0) ||
       (iVar4 = (**(code **)(*plVar12 + 0x20))(plVar12), 3 < iVar4 - 0xeU)) {
      plVar12 = plVar11;
    }
    plStack_178 = plVar12;
    FUN_140923f80(param_1 + 0x30,&uStack_158,&uStack_138,auStack_168);
    if (uStack_158 != 0) {
      if ((plVar12 != (longlong *)0x0) &&
         (iVar4 = (**(code **)(*plVar12 + 0x20))(plVar12), iVar4 == 0xf)) {
        if (plVar12[0x138] != 0) {
          plVar11 = (longlong *)FUN_14088bb20(plVar12[0x138],0x21e);
        }
        FUN_1408fad90(plVar11,&uStack_158,&uStack_138,auStack_168[0]);
      }
      if (uStack_158 != 0) {
        func_0x000140842420(uStack_158 + 0x10,&uStack_158);
      }
    }
  }
  iVar4 = *(int *)(param_1 + 0xc4);
  if (((iVar4 != -1) && (plVar11 = (longlong *)*_DAT_141487808, plVar11 != (longlong *)0x0)) &&
     (iVar5 = (**(code **)(*plVar11 + 0x20))(plVar11), iVar5 == 0xf)) {
    uVar14 = FUN_1408e37b0(plVar11,iVar4,0);
    plStack_178 = (longlong *)((ulonglong)plStack_178 & 0xffffffffffffff00);
    func_0x0001408f6b00(plVar11,iVar4,uVar14,0x6f0992587958);
  }
  FUN_140919f20(param_1,*(int *)(param_1 + 0x208) + 1);
  FUN_140d199e0(uStack_58 ^ (ulonglong)auStack_198);
  return;
}

