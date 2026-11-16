// StreamlinePass_cb @ 14060f9e0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void StreamlinePass_cb(undefined8 *param_1)

{
  undefined1 auVar1 [16];
  longlong lVar2;
  longlong lVar3;
  longlong lVar4;
  undefined8 uVar5;
  undefined1 uVar6;
  char cVar7;
  undefined4 uVar8;
  int iVar9;
  undefined8 uVar10;
  longlong lVar11;
  longlong lVar12;
  longlong lVar13;
  undefined4 *puVar14;
  undefined8 *puVar15;
  int *piVar16;
  longlong *plVar17;
  undefined1 (*pauVar18) [16];
  longlong lVar19;
  uint uVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  float fVar24;
  undefined1 auStack_228 [32];
  undefined8 uStack_208;
  undefined4 uStack_200;
  undefined4 uStack_1f8;
  undefined4 uStack_1e8;
  int iStack_1d8;
  int iStack_1d4;
  undefined4 uStack_1d0;
  undefined4 uStack_1cc;
  uint uStack_1c8;
  undefined4 uStack_1c4;
  float fStack_1c0;
  float fStack_1bc;
  float fStack_1b8;
  undefined4 uStack_1b4;
  undefined4 uStack_1b0;
  undefined4 uStack_1ac;
  undefined4 uStack_1a8;
  undefined4 uStack_1a4;
  undefined4 uStack_1a0;
  undefined1 uStack_19c;
  undefined1 uStack_19b;
  undefined2 uStack_19a;
  undefined2 uStack_198;
  undefined2 uStack_196;
  undefined4 uStack_194;
  undefined4 uStack_190;
  undefined4 uStack_18c;
  undefined4 uStack_188;
  undefined4 uStack_184;
  undefined4 uStack_180;
  float fStack_17c;
  float fStack_178;
  float fStack_174;
  undefined4 uStack_170;
  undefined4 uStack_16c;
  undefined4 uStack_168;
  undefined4 uStack_164;
  undefined8 uStack_160;
  undefined8 uStack_158;
  undefined8 uStack_150;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined8 uStack_128;
  undefined8 uStack_120;
  longlong lStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined4 uStack_100;
  undefined4 uStack_fc;
  undefined8 uStack_f8;
  undefined4 uStack_f0;
  undefined4 uStack_ec;
  longlong lStack_e8;
  uint uStack_e0;
  undefined4 uStack_dc;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined4 uStack_c0;
  undefined2 uStack_b8;
  ushort uStack_b6;
  undefined4 uStack_b4;
  undefined4 uStack_b0;
  undefined4 uStack_ac;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined8 uStack_a0;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined4 uStack_78;
  undefined4 uStack_74;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  ulonglong uStack_68;
  
  lVar13 = _DAT_141edbcc0;
  uStack_68 = _DAT_141988190 ^ (ulonglong)auStack_228;
  uStack_b8 = 0;
  uStack_b4 = 0;
  uStack_b0 = 0;
  uStack_ac = 0;
  uStack_a8 = 0;
  lVar19 = 0;
  uStack_d8 = (ulonglong)uStack_b6 << 0x10;
  uStack_d0 = 0;
  uStack_a4 = 0;
  uStack_c8 = 0;
  uStack_c0 = 0;
  FUN_14050dce0(param_1,0,&uStack_d8);
  Cam_BuildSLConstants(lVar13);
  cVar7 = func_0x0001404d5060(0x1419f2400);
  if ((cVar7 != '\0') || (cVar7 = func_0x0001404d5070(0x1419f2400), cVar7 != '\0')) {
    cVar7 = '\x01';
  }
  if (((_DAT_141a0ab5c == 1.0) && (cVar7 == '\0')) &&
     (cVar7 = FUN_1404d4fa0(0x1419f2400), cVar7 == '\0')) {
    FUN_1407e34e0(param_1,0x141a0b848,0,0xffffffff);
  }
  else {
    lVar2 = param_1[0x528];
    if (lVar2 != 0x141a0b848) {
      FUN_1407e34e0(param_1,0x141a0b848,0,0xffffffff);
      func_0x0001404e0580(lVar2,param_1,0);
    }
    cVar7 = func_0x0001404d5070(0x1419f2400);
    if (((cVar7 != '\0') || (cVar7 = func_0x0001404d5060(0x1419f2400), cVar7 != '\0')) ||
       (cVar7 = FUN_1404d4fa0(0x1419f2400), cVar7 != '\0')) {
      uStack_196 = 0;
      uStack_164 = 0;
      uStack_fc = 0;
      uStack_ec = 0;
      uStack_dc = 0;
      cVar7 = func_0x0001405a0450(0x141ebd2c0);
      if (cVar7 == '\0') {
        lVar11 = _DAT_141eba148 + 0x18;
      }
      else {
        lVar11 = lVar2 + 0x88;
      }
      FUN_1407e3e20(param_1,lVar11);
      uVar10 = func_0x0001407e10f0(lVar11);
      uStack_d0 = 0x40;
      lVar11 = func_0x000140501a10(uVar10);
      uStack_158 = *(undefined8 *)(lVar11 + 8);
      iStack_1d8 = (int)_DAT_141cc105c;
      uStack_150 = uStack_d0;
      iStack_1d4 = (int)((ulonglong)_DAT_141cc105c >> 0x20);
      uStack_d8 = uStack_158;
      FUN_1407e3e50(param_1,&DAT_141a0b8d0);
      lVar11 = func_0x0001407e10f0(&DAT_141a0b8d0);
      uStack_d0 = 8;
      lVar12 = func_0x000140501a10(lVar11);
      uStack_148 = *(undefined8 *)(lVar12 + 8);
      uStack_140 = uStack_d0;
      uStack_1d0 = *(undefined4 *)(lVar11 + 0x44);
      uStack_1cc = *(undefined4 *)(lVar11 + 0x48);
      if (cVar7 == '\0') {
        lVar11 = _DAT_141eba148 + 0x18;
      }
      else {
        lVar11 = *(longlong *)(_DAT_1433761e0 + 0x18) + 0x88 +
                 (longlong)*(int *)(*(longlong *)(_DAT_1433761e0 + 0x18) + 0x620) * 0xa8;
      }
      uStack_d8 = uStack_148;
      FUN_1407e3e20(param_1,lVar11);
      uVar10 = func_0x0001407e10f0(lVar11);
      uStack_d0 = 0x40;
      lVar11 = func_0x000140501a10(uVar10);
      uStack_138 = *(undefined8 *)(lVar11 + 8);
      uStack_130 = uStack_d0;
      if (cVar7 == '\0') {
        lVar11 = _DAT_141eba148 + 0x18;
      }
      else {
        lVar11 = 0x143384d10;
      }
      uStack_d8 = uStack_138;
      FUN_1407e3e20(param_1,lVar11);
      uVar10 = func_0x0001407e10f0(lVar11);
      uStack_d0 = 0x40;
      lVar11 = func_0x000140501a10(uVar10);
      uStack_128 = *(undefined8 *)(lVar11 + 8);
      uStack_120 = uStack_d0;
      uStack_d8 = uStack_128;
      uVar10 = func_0x0001407e10f0(_DAT_141eba130 + 0x18);
      uStack_d0 = 0xc0;
      lVar11 = func_0x000140501a10(uVar10);
      uStack_19c = *(int *)(lVar13 + 0x7d8) != 0;
      uStack_1b0 = *(undefined4 *)(lVar13 + 0x668);
      lStack_118 = *(longlong *)(lVar11 + 8);
      uStack_1c8 = _DAT_1419f1a50;
      uStack_110 = uStack_d0;
      uStack_1ac = *(undefined4 *)(lVar13 + 0x664);
      uStack_1a8 = *(undefined4 *)(lVar13 + 0x670);
      uStack_1b4 = _DAT_141489e18;
      uStack_108 = 0;
      uStack_100 = 0x40;
      uStack_f8 = 0;
      uStack_f0 = 0x40;
      uStack_198 = 0x100;
      uStack_1a0 = 0x3f19999a;
      uVar20 = _DAT_1419f1a50 & 0x80000007;
      if ((int)uVar20 < 0) {
        uVar20 = (uVar20 - 1 | 0xfffffff8) + 1;
      }
      uStack_19a = 1;
      uStack_19b = 0;
      uStack_1a4 = 0x3f800000;
      uStack_1c4 = *(undefined4 *)((longlong)(int)uVar20 * 0x10 + 0x14338f520);
      fStack_1c0 = 0.0 - *(float *)((longlong)(int)uVar20 * 0x10 + 0x14338f524);
      fStack_1bc = (float)-iStack_1d8;
      fStack_1b8 = (float)-iStack_1d4;
      uStack_d8 = lStack_118;
      uStack_160 = func_0x000140501a00(*param_1);
      FUN_1404fe780(param_1);
      uVar10 = func_0x0001407e10f0(0x141cdb130);
      cVar7 = func_0x0001404fe2f0(uVar10);
      lVar11 = lVar19;
      if (cVar7 != '\0') {
        lVar11 = func_0x000140501a10(uVar10);
        lVar11 = *(longlong *)(lVar11 + 8);
      }
      cVar7 = func_0x0001404fe2f0();
      uStack_194 = *(undefined4 *)(lVar13 + 0x550);
      uStack_190 = *(undefined4 *)(lVar13 + 0x554);
      uStack_18c = *(undefined4 *)(lVar13 + 0x558);
      fStack_17c = 0.0 - *(float *)(lVar13 + 0x150);
      fStack_178 = 0.0 - *(float *)(lVar13 + 0x154);
      fStack_174 = 0.0 - *(float *)(lVar13 + 0x158);
      uStack_170 = *(undefined4 *)(lVar13 + 0x140);
      uStack_16c = *(undefined4 *)(lVar13 + 0x144);
      uStack_168 = *(undefined4 *)(lVar13 + 0x148);
      uStack_e0 = -(uint)(cVar7 != '\0') & 0x40;
      uStack_188 = *(undefined4 *)(lVar13 + 0x160);
      uStack_184 = *(undefined4 *)(lVar13 + 0x164);
      uStack_180 = *(undefined4 *)(lVar13 + 0x168);
      lStack_e8 = lVar11;
      cVar7 = FUN_1404d4fa0(0x1419f2400);
      if (cVar7 != '\0') {
        func_0x00014050d860(0x141ce0110);
        plVar17 = (longlong *)func_0x000140409440();
        (**(code **)(*plVar17 + 0x50))(plVar17,&iStack_1d8,0);
      }
      cVar7 = func_0x0001404d5070(0x1419f2400);
      if (((cVar7 != '\0') || (cVar7 = func_0x0001404d5060(0x1419f2400), cVar7 != '\0')) &&
         (lVar2 != 0x141a0b848)) {
        plVar17 = (longlong *)func_0x000140409570();
        (**(code **)(*plVar17 + 0x30))(plVar17,&iStack_1d8);
      }
      func_0x0001407e4980(param_1);
    }
    cVar7 = func_0x0001404d5070(0x1419f2400);
    if ((cVar7 == '\0') && (cVar7 = func_0x0001404d5060(0x1419f2400), cVar7 == '\0')) {
      lVar13 = func_0x0001404df320(0x141cc13b0,0x3e,param_1);
      uStack_208 = CONCAT44(uStack_208._4_4_,0x3f19999a);
      FUN_140638280(param_1,lVar2 + 0x88,lVar13 + 0x88,&DAT_141a0b8d0);
    }
  }
  cVar7 = FUN_1404d4f30(0x1419f2400);
  if ((cVar7 != '\0') || (cVar7 = FUN_1404d4fa0(0x1419f2400), cVar7 != '\0')) {
    if (DAT_141cc101f != '\0') {
      cVar7 = FUN_1404da230(0x141a0ab50);
      lVar19 = 3;
      if (cVar7 != '\0') {
        lVar19 = 1;
      }
    }
    lVar13 = *(longlong *)(lVar19 * 8 + 0x141eb9ef0);
    if (lVar13 != 0) {
      puVar14 = (undefined4 *)func_0x0001404f5b30(&DAT_141cdf6f0,0x80);
      uStack_88 = _DAT_141a0b8d0;
      uStack_80 = uRam0000000141a0b8d8;
      uStack_78 = _DAT_141a0b8e0;
      uStack_74 = uRam0000000141a0b8e4;
      uStack_70 = uRam0000000141a0b8e8;
      uStack_6c = uRam0000000141a0b8ec;
      cVar7 = func_0x0001404d4fe0(0x1419f2400);
      if (cVar7 == '\0') {
        func_0x0001407e1ce0(&uStack_88,8);
      }
      FUN_1407e3d00(param_1,&uStack_88);
      uStack_b8 = (undefined2)uStack_88;
      uStack_b6 = (ushort)((ulonglong)uStack_88 >> 0x10);
      uStack_b4 = (undefined4)((ulonglong)uStack_88 >> 0x20);
      uStack_b0 = (undefined4)uStack_80;
      uStack_ac = (undefined4)((ulonglong)uStack_80 >> 0x20);
      uStack_a8 = uStack_78;
      uStack_a4 = uStack_74;
      uStack_a0 = CONCAT44(uStack_6c,uStack_70);
      uVar8 = FUN_1407e0a80(&uStack_b8);
      *puVar14 = uVar8;
      uVar5 = _DAT_141eba198;
      uVar8 = FUN_1407e0a80(_DAT_141eba198);
      puVar14[8] = uVar8;
      puVar15 = (undefined8 *)FUN_1404dbc10(0x141a0ab50,&uStack_b8,_DAT_141ce05ec);
      uVar10 = puVar15[1];
      *(undefined8 *)(puVar14 + 0x12) = *puVar15;
      *(undefined8 *)(puVar14 + 0x14) = uVar10;
      uStack_b8 = (undefined2)_DAT_141cc1040;
      uStack_b6 = (ushort)((uint)_DAT_141cc1040 >> 0x10);
      uStack_b4 = _DAT_141cc1044;
      uStack_b0 = uRam0000000141cc1048;
      uStack_ac = uRam0000000141cc104c;
      *(ulonglong *)(puVar14 + 0x16) = CONCAT44(_DAT_141cc1044,_DAT_141cc1040);
      FUN_14063e220();
      piVar16 = (int *)func_0x0001404df320(0x141cc13b0,0x43,param_1);
      FUN_1407e34e0(param_1,piVar16,0,0xffffffff);
      cVar7 = FUN_1404d4fa0(0x1419f2400);
      if (cVar7 == '\0') {
        uStack_1e8 = 0xffffffff;
      }
      else {
        uStack_1e8 = 0;
      }
      uVar6 = uStack_1e8._1_1_;
      uStack_1e8._0_2_ = CONCAT11(uStack_1e8._2_1_,(undefined1)uStack_1e8);
      uStack_1e8 = CONCAT13(0xff,CONCAT12(uVar6,(undefined2)uStack_1e8));
      FUN_1404dd5c0(piVar16,param_1,0,uStack_1e8);
      puVar15 = (undefined8 *)func_0x0001407e9b20(&uStack_b8,piVar16,uVar5);
      *(undefined8 *)(puVar14 + 0x10) = *puVar15;
      lVar4 = _DAT_141497468;
      lVar3 = lRam0000000141497460;
      lVar12 = _DAT_141497458;
      lVar2 = *(longlong *)((longlong)param_1 + 0x28d4);
      lVar11 = *(longlong *)((longlong)param_1 + 0x28dc);
      lVar19 = *(longlong *)((longlong)param_1 + 0x28e4);
      uStack_a8 = (undefined4)_DAT_141497468;
      uStack_a4 = (undefined4)((ulonglong)_DAT_141497468 >> 0x20);
      if (((((*(byte *)(param_1 + 0x53c) & 0x10) == 0) ||
           (*(longlong *)((longlong)param_1 + 0x297c) != _DAT_141497458)) ||
          (*(longlong *)((longlong)param_1 + 0x2984) != lRam0000000141497460)) ||
         (*(longlong *)((longlong)param_1 + 0x298c) != _DAT_141497468)) {
        *(uint *)(param_1 + 0x516) = *(uint *)(param_1 + 0x516) | 0x10;
      }
      else {
        *(uint *)(param_1 + 0x516) = *(uint *)(param_1 + 0x516) & 0xffffffef;
      }
      *(uint *)(param_1 + 0x527) = *(uint *)(param_1 + 0x527) | 0x10;
      *(longlong *)((longlong)param_1 + 0x28d4) = lVar12;
      *(longlong *)((longlong)param_1 + 0x28dc) = lVar3;
      *(longlong *)((longlong)param_1 + 0x28e4) = lVar4;
      plVar17 = (longlong *)func_0x000140409550();
      pauVar18 = (undefined1 (*) [16])(**(code **)(*plVar17 + 0xa8))(plVar17);
      auVar1 = *pauVar18;
      uStack_a0 = *(undefined8 *)(pauVar18[1] + 8);
      uStack_a8 = (undefined4)*(undefined8 *)pauVar18[1];
      uStack_a4 = (undefined4)((ulonglong)*(undefined8 *)pauVar18[1] >> 0x20);
      uVar20 = (piVar16[1] - auVar1._4_4_) - auVar1._12_4_;
      fVar22 = (float)(auVar1._0_8_ & 0xffffffff) / (float)*piVar16;
      fVar24 = (float)(uint)(auVar1._0_4_ + auVar1._8_4_) / (float)*piVar16;
      fVar23 = (float)(auVar1._12_4_ + uVar20);
      fVar21 = (float)uVar20 / (float)piVar16[1];
      uStack_d8 = CONCAT44((fVar21 + fVar21) - 1.0,(fVar22 + fVar22) - 1.0);
      uStack_d0 = CONCAT44((fVar23 + fVar23) / (float)piVar16[1] - 1.0,(fVar24 + fVar24) - 1.0);
      FUN_14056e5d0(lVar13,param_1);
      FUN_14056df80(lVar13,param_1,0);
      iVar9 = func_0x0001404f9bd0(0x141cdf7d8,puVar14);
      if (iVar9 != *(int *)(param_1 + 0x7c)) {
        *(int *)(param_1 + 0x7c) = iVar9;
        *(uint *)(param_1 + 0x68) = *(uint *)(param_1 + 0x68) | 0x40;
      }
      _guard_check_icall(param_1,1,puVar14);
      uStack_1f8 = 1;
      uStack_200 = 0;
      uStack_1e8 = 0xffffffff;
      uStack_208 = 0;
      FUN_140569d10(lVar13,param_1,0xffffffff,&uStack_d8);
      FUN_1407e3e20(param_1,piVar16 + 0x22);
      uStack_b8 = (undefined2)lVar2;
      uStack_b6 = (ushort)((ulonglong)lVar2 >> 0x10);
      uStack_b4 = (undefined4)((ulonglong)lVar2 >> 0x20);
      uStack_b0 = (undefined4)lVar11;
      uStack_ac = (undefined4)((ulonglong)lVar11 >> 0x20);
      uStack_a8 = (undefined4)lVar19;
      uStack_a4 = (undefined4)((ulonglong)lVar19 >> 0x20);
      if ((((*(byte *)(param_1 + 0x53c) & 0x10) == 0) ||
          (*(longlong *)((longlong)param_1 + 0x297c) != lVar2)) ||
         ((*(longlong *)((longlong)param_1 + 0x2984) != lVar11 ||
          (*(longlong *)((longlong)param_1 + 0x298c) != lVar19)))) {
        *(uint *)(param_1 + 0x516) = *(uint *)(param_1 + 0x516) | 0x10;
      }
      else {
        *(uint *)(param_1 + 0x516) = *(uint *)(param_1 + 0x516) & 0xffffffef;
      }
      *(uint *)(param_1 + 0x527) = *(uint *)(param_1 + 0x527) | 0x10;
      *(longlong *)((longlong)param_1 + 0x28d4) = lVar2;
      *(longlong *)((longlong)param_1 + 0x28dc) = lVar11;
      *(longlong *)((longlong)param_1 + 0x28e4) = lVar19;
    }
  }
  FUN_1407e34e0(param_1,0x141a0b848,0,0xffffffff);
  FUN_1407a1040(0x1434b6fa0,param_1);
  FUN_140d199e0(uStack_68 ^ (ulonglong)auStack_228);
  return;
}

