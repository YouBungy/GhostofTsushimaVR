// NxDXGI_CreateSwapchain @ 1404335e0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void NxDXGI_CreateSwapchain
               (longlong *param_1,longlong param_2,undefined8 *param_3,undefined8 param_4)

{
  undefined4 uVar1;
  char cVar2;
  byte bVar3;
  int iVar4;
  undefined4 uVar5;
  int iVar6;
  uint uVar7;
  longlong *plVar8;
  undefined8 uVar9;
  longlong lVar10;
  undefined8 *puVar11;
  undefined8 *puVar12;
  longlong *plVar13;
  undefined8 uVar14;
  undefined8 *puVar15;
  undefined2 *puVar16;
  undefined8 *puVar17;
  undefined4 uVar18;
  undefined4 uVar19;
  longlong lVar20;
  bool bVar21;
  undefined1 auStack_2f8 [32];
  longlong *plStack_2d8;
  longlong *plStack_2d0;
  longlong *plStack_2c8;
  int aiStack_2b8 [2];
  longlong *plStack_2b0;
  longlong lStack_2a8;
  longlong *plStack_2a0;
  undefined8 uStack_298;
  undefined8 uStack_288;
  undefined4 uStack_14c;
  undefined4 uStack_138;
  undefined8 uStack_134;
  undefined4 uStack_12c;
  undefined4 uStack_128;
  undefined4 uStack_124;
  undefined4 uStack_120;
  undefined8 uStack_11c;
  undefined8 uStack_114;
  undefined4 uStack_10c;
  undefined4 uStack_108;
  undefined4 uStack_104;
  undefined4 uStack_100;
  undefined8 uStack_fc;
  undefined4 uStack_f4;
  undefined2 uStack_e8;
  undefined2 uStack_e6;
  undefined4 uStack_e4;
  undefined4 uStack_e0;
  undefined4 uStack_dc;
  undefined8 uStack_d8;
  ulonglong uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined4 uStack_b8;
  undefined8 uStack_b4;
  undefined4 uStack_a8;
  undefined4 uStack_a4;
  undefined4 uStack_a0;
  uint uStack_9c;
  undefined8 uStack_98;
  undefined4 uStack_90;
  undefined4 uStack_8c;
  uint uStack_88;
  undefined4 uStack_84;
  undefined4 uStack_80;
  undefined4 uStack_7c;
  undefined1 uStack_78;
  undefined7 uStack_77;
  undefined8 uStack_68;
  ulonglong uStack_60;
  ulonglong uStack_58;
  
  uStack_58 = _DAT_141988190 ^ (ulonglong)auStack_2f8;
  *(undefined1 *)((longlong)param_1 + 0x44) = 0;
  plStack_2a0 = (longlong *)0x0;
  uStack_298 = param_4;
  iVar4 = (*(code *)**(undefined8 **)param_1[4])
                    ((undefined8 *)param_1[4],&UNK_1410f9ce0,&plStack_2a0);
  if (iVar4 == 0) {
    aiStack_2b8[0] = 0;
    iVar4 = (**(code **)(*plStack_2a0 + 0xe0))(plStack_2a0,0,aiStack_2b8,4);
    if (iVar4 == 0) {
      *(bool *)((longlong)param_1 + 0x44) = aiStack_2b8[0] != 0;
    }
    (**(code **)(*plStack_2a0 + 0x10))();
  }
  plVar8 = (longlong *)func_0x0001404093f0();
  cVar2 = (**(code **)(*plVar8 + 0xb8))(plVar8);
  if ((cVar2 != '\0') || (bVar3 = 0, *(char *)((longlong)param_3 + 0xd1) != '\0')) {
    bVar3 = 1;
  }
  *(byte *)((longlong)param_1 + 0x44) = *(byte *)((longlong)param_1 + 0x44) & bVar3;
  uStack_134 = 0;
  uStack_12c = 0;
  uStack_128 = 0;
  uStack_124 = 0;
  uStack_120 = 0;
  uStack_11c = 0;
  uStack_114 = 0;
  uStack_10c = 0;
  uStack_108 = 0;
  uStack_104 = 0;
  uStack_100 = 0;
  uStack_fc = 0;
  uStack_f4 = 0;
  uVar5 = *(undefined4 *)(param_2 + 8);
  uVar1 = *(undefined4 *)(param_2 + 0xc);
  uVar19 = 2;
  lVar20 = 2;
  if (*(char *)((longlong)param_3 + 0xd1) == '\0') {
    uStack_c8 = 0;
    uStack_c0 = 0;
    uStack_b4 = 0;
    uStack_b8 = 0;
  }
  else {
    uStack_c8 = 0x200000001;
    uStack_b8 = *(undefined4 *)((longlong)param_3 + 0xd4);
    uStack_c0 = 0x38d1b71700000001;
    uStack_b4 = CONCAT44(0x43fa0000,uStack_b8);
  }
  plVar8 = (longlong *)func_0x0001404093f0();
  cVar2 = (**(code **)(*plVar8 + 0xb8))(plVar8);
  if (cVar2 == '\0') {
    plVar8 = (longlong *)func_0x0001404093c0();
    plVar8 = (longlong *)(**(code **)(*plVar8 + 0xa0))(plVar8);
    cVar2 = (**(code **)(*plVar8 + 0x10))(plVar8,3);
    uVar18 = 0x1d;
    if (cVar2 == '\0') goto LAB_140433786;
  }
  else {
LAB_140433786:
    uVar18 = 0x1c;
  }
  if ((int)uStack_c8 == 1) {
    uVar18 = 0x18;
  }
  else if ((int)uStack_c8 == 2) {
    uVar18 = 10;
  }
  uStack_134 = CONCAT44(uStack_134._4_4_,uVar1);
  uStack_138 = uVar5;
  uVar5 = FUN_140461720(param_3);
  uStack_134 = CONCAT44(uVar5,(undefined4)uStack_134);
  uStack_12c = 1;
  iVar4 = 0;
  uStack_124 = 0;
  uStack_120 = 0;
  uStack_11c = 1;
  uStack_114 = CONCAT44(uStack_114._4_4_,0x20);
  uStack_128 = uVar18;
  uVar5 = FUN_140434590(param_1,param_3);
  *(undefined4 *)(param_1 + 7) = uVar5;
  uStack_114 = CONCAT44(uVar5,(undefined4)uStack_114);
  plVar8 = (longlong *)func_0x000140409460();
  uVar9 = (**(code **)(*plVar8 + 8))(plVar8);
  uStack_108 = (undefined4)uVar9;
  uStack_104 = (undefined4)((ulonglong)uVar9 >> 0x20);
  uStack_100 = 1;
  if (*(char *)((longlong)param_1 + 0x44) != '\0') {
    uVar19 = 0x802;
  }
  uStack_fc._4_4_ = uVar19;
  plVar8 = (longlong *)func_0x0001404093f0();
  cVar2 = (**(code **)(*plVar8 + 0xb8))(plVar8);
  if ((cVar2 != '\0') || (uStack_fc._0_4_ = 0, *(char *)((longlong)param_3 + 0xd1) != '\0')) {
    uStack_fc._0_4_ = 4;
  }
  if (*(char *)((longlong)param_3 + 0xaf) == '\0') {
    plVar8 = (longlong *)func_0x0001404094f0();
    cVar2 = (**(code **)(*plVar8 + 0x40))(plVar8);
    if (cVar2 != '\0') {
      plVar8 = (longlong *)func_0x0001404094f0();
      (**(code **)(*plVar8 + 0x50))(plVar8,*(int *)((longlong)param_3 + 0xbc) == 2);
    }
  }
  plStack_2b0 = (longlong *)0x0;
  if (((*(char *)((longlong)param_3 + 0xaf) == '\0') &&
      (*(char *)((longlong)param_3 + 0xd1) == '\0')) ||
     (iVar6 = (*(code *)**(undefined8 **)param_1[4])
                        ((undefined8 *)param_1[4],&UNK_1410f9c58,&plStack_2b0), iVar6 < 0)) {
LAB_140433b5b:
    iVar4 = (**(code **)(*(longlong *)param_1[4] + 0x50))
                      ((longlong *)param_1[4],param_4,&uStack_138,param_1 + 6);
    bVar21 = -1 < iVar4;
    if (-1 < iVar4) goto LAB_140433b82;
    plVar8 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar8 + 0x48))(plVar8,&UNK_1410f96d8,&UNK_1410f96a8,iVar4);
    bVar21 = false;
  }
  else {
    uStack_80 = 0;
    uStack_a8 = uStack_138;
    uStack_a4 = (undefined4)uStack_134;
    uStack_a0 = uStack_128;
    uStack_98 = uStack_11c;
    uStack_90 = (undefined4)uStack_114;
    uStack_8c = uStack_114._4_4_;
    uStack_84 = (undefined4)uStack_fc;
    cVar2 = func_0x0001404617f0(param_3);
    uStack_88 = (uint)(cVar2 != '\0');
    uStack_7c = uStack_fc._4_4_;
    uStack_9c = (uint)(*(int *)((longlong)param_3 + 0xbc) == 2);
    if (*(int *)((longlong)param_3 + 0x13c) == 1) {
      plVar8 = (longlong *)func_0x000140409440();
      lVar10 = (**(code **)(*plVar8 + 0x38))(plVar8,&uStack_a8,plStack_2b0,param_4);
      if (lVar10 == 0) {
        plVar8 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar8 + 0x48))(plVar8,&UNK_1410f95f8,&UNK_1410f9600);
        puVar12 = param_3;
        puVar17 = &uStack_288;
        lVar10 = lVar20;
        do {
          puVar15 = puVar17;
          puVar11 = puVar12;
          uVar9 = puVar11[1];
          *puVar15 = *puVar11;
          puVar15[1] = uVar9;
          uVar9 = puVar11[3];
          puVar15[2] = puVar11[2];
          puVar15[3] = uVar9;
          uVar9 = puVar11[5];
          puVar15[4] = puVar11[4];
          puVar15[5] = uVar9;
          uVar9 = puVar11[7];
          puVar15[6] = puVar11[6];
          puVar15[7] = uVar9;
          uVar9 = puVar11[9];
          puVar15[8] = puVar11[8];
          puVar15[9] = uVar9;
          uVar9 = puVar11[0xb];
          puVar15[10] = puVar11[10];
          puVar15[0xb] = uVar9;
          uVar9 = puVar11[0xd];
          puVar15[0xc] = puVar11[0xc];
          puVar15[0xd] = uVar9;
          uVar9 = puVar11[0xf];
          puVar15[0xe] = puVar11[0xe];
          puVar15[0xf] = uVar9;
          lVar10 = lVar10 + -1;
          puVar12 = puVar11 + 0x10;
          puVar17 = puVar15 + 0x10;
        } while (lVar10 != 0);
        uVar9 = puVar11[0x11];
        puVar15[0x10] = puVar11[0x10];
        puVar15[0x11] = uVar9;
        uVar9 = puVar11[0x13];
        puVar15[0x12] = puVar11[0x12];
        puVar15[0x13] = uVar9;
        uVar5 = *(undefined4 *)((longlong)puVar11 + 0xa4);
        uVar1 = *(undefined4 *)(puVar11 + 0x15);
        uVar19 = *(undefined4 *)((longlong)puVar11 + 0xac);
        *(undefined4 *)(puVar15 + 0x14) = *(undefined4 *)(puVar11 + 0x14);
        *(undefined4 *)((longlong)puVar15 + 0xa4) = uVar5;
        *(undefined4 *)(puVar15 + 0x15) = uVar1;
        *(undefined4 *)((longlong)puVar15 + 0xac) = uVar19;
        uVar5 = *(undefined4 *)((longlong)puVar11 + 0xb4);
        uVar1 = *(undefined4 *)(puVar11 + 0x17);
        uVar19 = *(undefined4 *)((longlong)puVar11 + 0xbc);
        *(undefined4 *)(puVar15 + 0x16) = *(undefined4 *)(puVar11 + 0x16);
        *(undefined4 *)((longlong)puVar15 + 0xb4) = uVar5;
        *(undefined4 *)(puVar15 + 0x17) = uVar1;
        *(undefined4 *)((longlong)puVar15 + 0xbc) = uVar19;
        puVar15[0x18] = puVar11[0x18];
        uStack_14c = 0;
        plVar8 = (longlong *)func_0x0001404093c0();
        (**(code **)(*plVar8 + 0x120))(plVar8,&uStack_288,0);
        goto LAB_140433a68;
      }
      bVar21 = true;
    }
    else {
LAB_140433a68:
      lStack_2a8 = 0;
      plVar8 = (longlong *)func_0x000140409460();
      lVar10 = *plStack_2b0;
      uVar9 = (**(code **)(*plVar8 + 8))(plVar8);
      plStack_2c8 = &lStack_2a8;
      plStack_2d0 = (longlong *)0x0;
      plStack_2d8 = (longlong *)0x0;
      iVar4 = (**(code **)(lVar10 + 0x78))(plStack_2b0,param_4,uVar9,&uStack_a8);
      bVar21 = -1 < iVar4;
      lVar10 = lStack_2a8;
      if (iVar4 < 0) {
        plVar8 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar8 + 0x48))(plVar8,&UNK_1410f967c,&UNK_1410f9658,iVar4);
        plVar8 = (longlong *)func_0x0001404093f0();
        (**(code **)(*plVar8 + 0x180))(plVar8,iVar4);
        lVar10 = lStack_2a8;
      }
    }
    param_1[6] = lVar10;
    (**(code **)(*plStack_2b0 + 0x10))();
    plVar8 = (longlong *)func_0x0001404093f0();
    uVar7 = (**(code **)(*plVar8 + 0xe0))(plVar8);
    if ((1 < uVar7) && (cVar2 = func_0x0001404617d0(param_3), cVar2 == '\0')) {
      plStack_2d8 = (longlong *)CONCAT44(plStack_2d8._4_4_,uStack_7c);
      iVar6 = FUN_140434980(param_1,uStack_a8,uStack_a4,uStack_a0);
      bVar21 = -1 < iVar6;
    }
    param_4 = uStack_298;
    if (bVar21 == false) goto LAB_140433b5b;
LAB_140433b82:
    plVar8 = (longlong *)func_0x000140409460();
    lVar10 = *(longlong *)param_1[4];
    uVar9 = (**(code **)(*plVar8 + 8))(plVar8);
    (**(code **)(lVar10 + 0x40))(param_1[4],uVar9,3);
    plVar8 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar8 + 0x48))(plVar8,&UNK_1410f969c,&UNK_1410f9688);
  }
  if (iVar4 == -0x7ff8fffb) {
    plVar8 = (longlong *)func_0x000140409490();
    puVar12 = (undefined8 *)(**(code **)(*plVar8 + 0x38))(plVar8,&uStack_78,&UNK_1410f96e0,1);
    if (0xf < (ulonglong)puVar12[3]) {
      puVar12 = (undefined8 *)*puVar12;
    }
    lVar10 = -1;
    do {
      lVar10 = lVar10 + 1;
    } while (*(char *)((longlong)puVar12 + lVar10) != '\0');
    FUN_14040d040(&uStack_e8,puVar12);
    if (0xf < uStack_60) {
      func_0x000140409380(CONCAT71(uStack_77,uStack_78));
    }
    uStack_68 = 0;
    uStack_60 = 0xf;
    uStack_78 = 0;
    puVar16 = &uStack_e8;
    if (7 < uStack_d0) {
      puVar16 = (undefined2 *)CONCAT44(uStack_e4,CONCAT22(uStack_e6,uStack_e8));
    }
    iVar4 = wcsncmp(puVar16,&UNK_1410f936c,1);
    if (iVar4 != 0) {
      plVar8 = (longlong *)func_0x0001404094a0();
      puVar16 = &uStack_e8;
      if (7 < uStack_d0) {
        puVar16 = (undefined2 *)CONCAT44(uStack_e4,CONCAT22(uStack_e6,uStack_e8));
      }
      (**(code **)(*plVar8 + 0x50))(plVar8,&UNK_1410f9700,puVar16);
      plVar8 = (longlong *)func_0x0001404093c0();
      plVar13 = (longlong *)func_0x0001404093c0();
      puVar16 = &uStack_e8;
      if (7 < uStack_d0) {
        puVar16 = (undefined2 *)CONCAT44(uStack_e4,CONCAT22(uStack_e6,uStack_e8));
      }
      uVar9 = (**(code **)(*plVar8 + 0xa8))(plVar8);
      uVar14 = (**(code **)(*plVar13 + 0x1a0))(plVar13);
      MessageBoxW(uVar14,puVar16,uVar9,0x10);
    }
    if (7 < uStack_d0) {
      func_0x000140409380(CONCAT44(uStack_e4,CONCAT22(uStack_e6,uStack_e8)));
    }
    uStack_d8 = 0;
    uStack_d0 = 7;
    uStack_e8 = 0;
  }
  plVar8 = param_1 + 6;
  (**(code **)(*param_1 + 0x40))(param_1,&uStack_c8);
  cVar2 = func_0x0001404617d0(param_3);
  if (cVar2 == '\0') goto LAB_140433fde;
  plVar13 = (longlong *)func_0x0001404094d0();
  uVar9 = (**(code **)(*plVar13 + 0x30))(plVar13,*(undefined4 *)((longlong)param_3 + 4));
  FUN_140456550(&lStack_2a8,uVar9);
  uVar9 = func_0x000140458d80(&lStack_2a8);
  *(undefined1 *)((longlong)param_1 + 10) = 1;
  iVar4 = (**(code **)(*(longlong *)*plVar8 + 0x50))((longlong *)*plVar8,1,uVar9);
  *(undefined1 *)((longlong)param_1 + 10) = 0;
  if (iVar4 < 0) {
LAB_140433f04:
    plVar8 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar8 + 0x48))(plVar8,&UNK_1410f9778,&UNK_1410f9780,iVar4);
    puVar12 = &uStack_288;
    do {
      puVar11 = param_3;
      puVar17 = puVar12;
      uVar9 = puVar11[1];
      *puVar17 = *puVar11;
      puVar17[1] = uVar9;
      uVar9 = puVar11[3];
      puVar17[2] = puVar11[2];
      puVar17[3] = uVar9;
      uVar9 = puVar11[5];
      puVar17[4] = puVar11[4];
      puVar17[5] = uVar9;
      uVar9 = puVar11[7];
      puVar17[6] = puVar11[6];
      puVar17[7] = uVar9;
      uVar9 = puVar11[9];
      puVar17[8] = puVar11[8];
      puVar17[9] = uVar9;
      uVar9 = puVar11[0xb];
      puVar17[10] = puVar11[10];
      puVar17[0xb] = uVar9;
      uVar9 = puVar11[0xd];
      puVar17[0xc] = puVar11[0xc];
      puVar17[0xd] = uVar9;
      uVar9 = puVar11[0xf];
      puVar17[0xe] = puVar11[0xe];
      puVar17[0xf] = uVar9;
      lVar20 = lVar20 + -1;
      puVar12 = puVar17 + 0x10;
      param_3 = puVar11 + 0x10;
    } while (lVar20 != 0);
    uVar9 = puVar11[0x11];
    puVar17[0x10] = puVar11[0x10];
    puVar17[0x11] = uVar9;
    uVar9 = puVar11[0x13];
    puVar17[0x12] = puVar11[0x12];
    puVar17[0x13] = uVar9;
    uVar5 = *(undefined4 *)((longlong)puVar11 + 0xa4);
    uVar1 = *(undefined4 *)(puVar11 + 0x15);
    uVar19 = *(undefined4 *)((longlong)puVar11 + 0xac);
    *(undefined4 *)(puVar17 + 0x14) = *(undefined4 *)(puVar11 + 0x14);
    *(undefined4 *)((longlong)puVar17 + 0xa4) = uVar5;
    *(undefined4 *)(puVar17 + 0x15) = uVar1;
    *(undefined4 *)((longlong)puVar17 + 0xac) = uVar19;
    uVar5 = *(undefined4 *)((longlong)puVar11 + 0xb4);
    uVar1 = *(undefined4 *)(puVar11 + 0x17);
    uVar19 = *(undefined4 *)((longlong)puVar11 + 0xbc);
    *(undefined4 *)(puVar17 + 0x16) = *(undefined4 *)(puVar11 + 0x16);
    *(undefined4 *)((longlong)puVar17 + 0xb4) = uVar5;
    *(undefined4 *)(puVar17 + 0x17) = uVar1;
    *(undefined4 *)((longlong)puVar17 + 0xbc) = uVar19;
    puVar17[0x18] = puVar11[0x18];
    uStack_288._1_1_ = 0;
    plVar8 = (longlong *)func_0x0001404093c0();
    (**(code **)(*plVar8 + 0x120))(plVar8,&uStack_288,0);
  }
  else {
    plVar13 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar13 + 0x48))(plVar13,&UNK_1410f9730,&UNK_1410f9710);
    plVar13 = (longlong *)func_0x0001404093f0();
    cVar2 = (**(code **)(*plVar13 + 0xb8))(plVar13);
    if ((cVar2 != '\0') || (*(char *)((longlong)param_3 + 0xd1) != '\0')) {
      plVar13 = (longlong *)func_0x0001404093f0();
      uVar7 = (**(code **)(*plVar13 + 0xe0))(plVar13);
      if (uVar7 < 2) {
        uStack_e8 = (undefined2)uStack_138;
        uStack_e6 = (undefined2)((uint)uStack_138 >> 0x10);
        uStack_e4 = (undefined4)uStack_134;
        uStack_e0 = uStack_134._4_4_;
        uStack_dc = uStack_12c;
        uStack_d8 = CONCAT44(uStack_124,uStack_128);
        uStack_d0 = CONCAT44(uStack_d0._4_4_,uStack_120);
        plVar13 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar13 + 0x48))
                  (plVar13,&UNK_1410f93b4,&UNK_1410f9738,*(undefined4 *)((longlong)param_3 + 0x34));
        uStack_e0 = *(undefined4 *)((longlong)param_3 + 0x34);
        uStack_dc = 1;
        (**(code **)(*(longlong *)*plVar8 + 0x70))((longlong *)*plVar8,&uStack_e8);
        plStack_2d0 = (longlong *)CONCAT44(plStack_2d0._4_4_,uStack_fc._4_4_);
        plStack_2d8 = (longlong *)CONCAT44(plStack_2d8._4_4_,uStack_128);
        iVar4 = (**(code **)(*(longlong *)*plVar8 + 0x68))
                          ((longlong *)*plVar8,(int)param_1[7],uStack_138,uStack_134 & 0xffffffff);
      }
      else {
        plStack_2d8 = (longlong *)CONCAT44(plStack_2d8._4_4_,uStack_fc._4_4_);
        iVar4 = FUN_140434980(param_1,uStack_138,uStack_134 & 0xffffffff,uStack_128);
      }
      if (iVar4 < 0) goto LAB_140433f04;
    }
  }
  FUN_140456bd0(&lStack_2a8);
LAB_140433fde:
  plVar8 = (longlong *)func_0x0001404093f0();
  cVar2 = (**(code **)(*plVar8 + 0xb8))(plVar8);
  if (cVar2 != '\0') {
    plVar8 = (longlong *)func_0x0001404093f0();
    uVar7 = (**(code **)(*plVar8 + 0xe0))(plVar8);
    if (1 < uVar7) {
      if ((char)param_1[0xd] == '\0') {
        *(undefined1 *)(param_1 + 0xd) = 1;
        plVar8 = (longlong *)func_0x0001404093f0();
        plVar8 = (longlong *)(**(code **)(*plVar8 + 0xf0))(plVar8);
        plStack_2d8 = param_1 + 0x12;
        (**(code **)(*plVar8 + 0x120))(plVar8,param_1[0x13],0,&UNK_1410f9c68);
        param_1[0x13] = param_1[0x13] + 1;
        *(undefined1 *)(param_1 + 0xe) = 0;
        lVar20 = CreateSemaphoreW(0,0,0x7fffffff,0);
        param_1[0x11] = lVar20;
        InitializeCriticalSection(param_1 + 0x14);
        plStack_2d0 = param_1 + 0x10;
        plStack_2d8 = (longlong *)((ulonglong)plStack_2d8 & 0xffffffff00000000);
        lVar20 = _beginthreadex(0,0x20000,FUN_1404358a0,param_1 + 0xe);
        param_1[0xf] = lVar20;
        SetThreadPriority(lVar20,0xf);
      }
      if (param_1[0x1c] == 0) {
        plVar8 = (longlong *)func_0x0001404093f0();
        plVar8 = (longlong *)(**(code **)(*plVar8 + 0xf0))(plVar8);
        plStack_2d8 = param_1 + 0x1c;
        (**(code **)(*plVar8 + 0x120))(plVar8,0,0,&UNK_1410f9c68);
      }
    }
  }
  *(bool *)((longlong)param_1 + 9) = bVar21;
  FUN_140d199e0(uStack_58 ^ (ulonglong)auStack_2f8);
  return;
}

