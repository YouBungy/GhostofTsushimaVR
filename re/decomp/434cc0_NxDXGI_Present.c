// NxDXGI_Present @ 140434cc0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void NxDXGI_Present(longlong param_1,undefined4 *param_2)

{
  int iVar1;
  undefined4 uVar2;
  undefined4 *puVar3;
  bool bVar4;
  char cVar5;
  int iVar6;
  uint uVar7;
  uint uVar8;
  int iVar9;
  longlong *plVar10;
  longlong lVar11;
  undefined8 uVar12;
  longlong lVar13;
  longlong *plVar14;
  ulonglong uVar15;
  undefined8 *puVar16;
  undefined1 auStack_3b8 [36];
  undefined4 uStack_394;
  undefined8 uStack_390;
  undefined8 uStack_388;
  undefined8 uStack_380;
  undefined4 uStack_378;
  undefined1 uStack_374;
  undefined1 uStack_373;
  undefined2 uStack_372;
  undefined8 uStack_368;
  undefined4 uStack_360;
  undefined4 uStack_35c;
  undefined4 uStack_358;
  undefined4 uStack_354;
  undefined8 uStack_350;
  undefined1 uStack_348;
  longlong *plStack_340;
  undefined8 uStack_338;
  undefined8 uStack_330;
  undefined4 uStack_328;
  undefined8 uStack_324;
  undefined8 uStack_31c;
  undefined4 uStack_314;
  undefined8 uStack_310;
  undefined8 uStack_304;
  undefined8 uStack_2f8;
  undefined4 uStack_2f0;
  undefined4 uStack_2ec;
  undefined4 uStack_2e8;
  undefined4 uStack_2e4;
  undefined8 uStack_2e0;
  undefined1 uStack_2d8;
  longlong lStack_2d0;
  undefined8 uStack_2c8;
  undefined8 uStack_2c0;
  undefined4 uStack_2b8;
  undefined8 uStack_2b4;
  undefined8 uStack_2ac;
  undefined4 uStack_2a4;
  undefined8 uStack_2a0;
  undefined8 uStack_294;
  undefined8 uStack_288;
  undefined4 uStack_280;
  undefined4 uStack_27c;
  undefined4 uStack_278;
  undefined4 uStack_274;
  undefined8 uStack_270;
  undefined1 uStack_268;
  undefined8 uStack_260;
  undefined8 uStack_258;
  undefined8 uStack_250;
  undefined4 uStack_248;
  undefined8 uStack_244;
  undefined8 uStack_23c;
  undefined4 uStack_234;
  undefined8 uStack_230;
  undefined8 uStack_224;
  undefined8 uStack_218;
  undefined4 uStack_210;
  undefined4 uStack_20c;
  undefined4 uStack_208;
  undefined4 uStack_204;
  undefined8 uStack_200;
  undefined1 uStack_1f8;
  undefined8 uStack_1f0;
  undefined8 uStack_1e8;
  undefined8 uStack_1e0;
  undefined4 uStack_1d8;
  undefined8 uStack_1d4;
  undefined8 uStack_1cc;
  undefined4 uStack_1c4;
  undefined8 uStack_1c0;
  undefined8 uStack_1b4;
  undefined8 uStack_1a8;
  undefined4 uStack_1a0;
  undefined4 uStack_19c;
  undefined4 uStack_198;
  undefined4 uStack_194;
  undefined8 uStack_190;
  undefined4 uStack_188;
  undefined1 auStack_180 [16];
  undefined4 uStack_170;
  undefined4 uStack_168;
  undefined8 uStack_148;
  undefined8 uStack_140;
  undefined8 uStack_138;
  undefined8 uStack_130;
  undefined8 *puStack_128;
  undefined4 uStack_120;
  undefined4 uStack_11c;
  undefined4 uStack_118;
  undefined4 uStack_114;
  undefined4 uStack_110;
  undefined4 uStack_10c;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined8 *puStack_e8;
  undefined4 uStack_e0;
  undefined4 uStack_dc;
  undefined4 uStack_d8;
  undefined4 uStack_d4;
  undefined4 uStack_d0;
  undefined4 uStack_cc;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 *puStack_a8;
  undefined4 uStack_a0;
  undefined8 uStack_9c;
  undefined8 uStack_94;
  undefined4 uStack_8c;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined8 uStack_78;
  undefined8 uStack_70;
  undefined8 *puStack_68;
  undefined4 uStack_60;
  undefined8 uStack_5c;
  undefined8 uStack_54;
  undefined4 uStack_4c;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_141988190 ^ (ulonglong)auStack_3b8;
  puVar16 = (undefined8 *)0x0;
  uStack_394 = 0;
  plVar10 = (longlong *)func_0x0001404093c0();
  lVar11 = (**(code **)(*plVar10 + 0x118))(plVar10);
  iVar1 = *(int *)(lVar11 + 0x38);
  iVar9 = iVar1;
  if ((1 < *(int *)(lVar11 + 0xe0)) && (iVar9 = 1, iVar1 == 0)) {
    iVar9 = iVar1;
  }
  if ((*(char *)(param_1 + 0x44) != '\0') && (iVar9 == 0)) {
    plVar10 = (longlong *)func_0x0001404093c0();
    uVar12 = (**(code **)(*plVar10 + 0x118))(plVar10);
    cVar5 = func_0x0001404617d0(uVar12);
    uStack_394 = 0;
    if (cVar5 == '\0') {
      uStack_394 = 0x200;
    }
  }
  if (*(int *)(lVar11 + 0x13c) == 1) {
    plVar10 = (longlong *)func_0x000140409440();
    cVar5 = (**(code **)(*plVar10 + 0x80))(plVar10);
    if (cVar5 == '\0') goto LAB_140434d8c;
    bVar4 = true;
  }
  else {
LAB_140434d8c:
    bVar4 = false;
  }
  plVar10 = (longlong *)func_0x0001404093f0();
  cVar5 = (**(code **)(*plVar10 + 0xb8))(plVar10);
  if ((cVar5 == '\0') || (bVar4)) {
    *(undefined4 *)(param_1 + 0xc) = 0;
  }
  else {
    iVar6 = (**(code **)(**(longlong **)(param_1 + 0x30) + 0x40))
                      (*(longlong **)(param_1 + 0x30),iVar9,1);
    iVar1 = *(int *)(param_1 + 0xc);
    *(int *)(param_1 + 0xc) = iVar6;
    if (iVar6 != 0) {
      if (iVar6 == 0x87a0001) {
        plVar10 = (longlong *)func_0x0001404093f0();
        cVar5 = (**(code **)(*plVar10 + 0xb8))(plVar10);
        if (cVar5 != '\0') {
          *(undefined1 *)(param_1 + 0x45) = 1;
          if (iVar1 != 0x87a0001) {
            plVar10 = (longlong *)func_0x0001404094a0();
            (**(code **)(*plVar10 + 0x48))(plVar10,&UNK_1410f9a1c,&UNK_1410f99f8);
          }
          goto LAB_140434e17;
        }
      }
      if (iVar1 != iVar6) {
        plVar10 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar10 + 0x48))(plVar10,&UNK_1410f9a50,&UNK_1410f9a28,iVar6);
      }
      plVar10 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar10 + 0x180))(plVar10,0);
      goto LAB_140434e17;
    }
  }
  plVar10 = (longlong *)func_0x0001404093f0();
  cVar5 = (**(code **)(*plVar10 + 0xb8))(plVar10);
  if ((cVar5 != '\0') && (*(char *)(param_1 + 0x45) != '\0')) {
    plVar10 = (longlong *)func_0x0001404093f0();
    uVar7 = (**(code **)(**(longlong **)(param_1 + 0x30) + 0x120))();
    uVar8 = (**(code **)(*plVar10 + 0xe0))(plVar10);
    if ((*(char *)(param_1 + 0x45) != '\0') && (*(uint *)(param_1 + 0x48) == uVar7 % uVar8)) {
      *(undefined1 *)(param_1 + 0x45) = 0;
    }
  }
  plVar10 = (longlong *)func_0x0001404093c0();
  lVar11 = (**(code **)(*plVar10 + 0x330))(plVar10);
  if (lVar11 != 0) {
    plVar10 = (longlong *)func_0x000140409500();
    cVar5 = (**(code **)(*plVar10 + 0x78))(plVar10);
    if (cVar5 != '\0') {
      plVar10 = (longlong *)func_0x000140409500();
      (**(code **)(*plVar10 + 0x98))(plVar10);
    }
  }
  if (*(char *)(param_1 + 0x45) == '\0') {
    plVar10 = (longlong *)func_0x0001404093c0();
    lVar11 = (**(code **)(*plVar10 + 0x330))(plVar10);
    if (lVar11 != 0) {
      plVar10 = (longlong *)func_0x000140409500();
      cVar5 = (**(code **)(*plVar10 + 0x78))(plVar10);
      if (cVar5 != '\0') {
        plVar10 = (longlong *)func_0x0001404093c0();
        lVar13 = (**(code **)(*plVar10 + 0x118))(plVar10);
        plStack_340 = *(longlong **)(param_2 + 2);
        lVar11 = *(longlong *)(param_2 + 6);
        iVar1 = *(int *)(lVar13 + 0x13c);
        uStack_328 = param_2[4];
        uStack_2b8 = param_2[8];
        uStack_260 = *(undefined8 *)(param_2 + 10);
        uStack_248 = param_2[0xc];
        uStack_1f0 = *(undefined8 *)(param_2 + 0xe);
        uStack_1d8 = param_2[0x10];
        uStack_368 = 0;
        uStack_350 = 1;
        uStack_348 = 0;
        uStack_338 = 0;
        uStack_330 = 0;
        uStack_324 = 0;
        uStack_31c = 0;
        uStack_314 = 0;
        uStack_310 = 0;
        uStack_304 = 0;
        uStack_2f8 = 0;
        uStack_2e0 = 1;
        uStack_2d8 = 0;
        uStack_2c8 = 0;
        uStack_2c0 = 0;
        uStack_2b4 = 0;
        uStack_2ac = 0;
        uStack_2a4 = 0;
        uStack_2a0 = 0;
        uStack_294 = 0;
        uStack_288 = 0;
        uStack_270 = 1;
        uStack_268 = 0;
        uStack_258 = 0;
        uStack_250 = 0;
        uStack_244 = 0;
        uStack_23c = 0;
        uStack_234 = 0;
        uStack_230 = 0;
        uStack_224 = 0;
        uStack_218 = 0;
        uStack_200 = 1;
        uStack_1f8 = 0;
        uStack_1e8 = 0;
        uStack_1e0 = 0;
        uStack_1d4 = 0;
        uStack_1cc = 0;
        uStack_1c4 = 0;
        uStack_1c0 = 0;
        uStack_1b4 = 0;
        uStack_390 = 0;
        uStack_388 = 0;
        uStack_360 = 0x3a9d70cf;
        uStack_35c = 0x4b722418;
        uStack_358 = 0xf8139183;
        uStack_354 = 0x61721c72;
        uStack_2f0 = 0x3a9d70cf;
        uStack_2ec = 0x4b722418;
        uStack_2e8 = 0xf8139183;
        uStack_2e4 = 0x61721c72;
        uStack_280 = 0x3a9d70cf;
        uStack_27c = 0x4b722418;
        uStack_278 = 0xf8139183;
        uStack_274 = 0x61721c72;
        uStack_210 = 0x3a9d70cf;
        uStack_20c = 0x4b722418;
        uStack_208 = 0xf8139183;
        uStack_204 = 0x61721c72;
        puStack_128 = puVar16;
        lStack_2d0 = lVar11;
        if ((plStack_340 != (longlong *)0x0) && (iVar1 == 2)) {
          (**(code **)(*plStack_340 + 0x50))(plStack_340,auStack_180);
          uStack_388 = CONCAT44(uStack_168,uStack_170);
          puStack_128 = &uStack_368;
        }
        uStack_148 = 0;
        uStack_130 = 1;
        uStack_120 = 1;
        uStack_11c = 1;
        uStack_140 = 0x496cb4454c6a5aad;
        uStack_138 = 0x53e65b84f31aff87;
        uStack_118 = (undefined4)uStack_390;
        uStack_114 = uStack_390._4_4_;
        uStack_110 = (undefined4)uStack_388;
        uStack_10c = uStack_388._4_4_;
        if ((lVar11 == 0) || (iVar1 != 2)) {
          puStack_e8 = (undefined8 *)0x0;
          if ((lVar11 == 0) || (iVar1 != 2)) {
            puStack_a8 = (undefined8 *)0x0;
          }
          else {
            puStack_a8 = &uStack_288;
          }
        }
        else {
          puStack_e8 = &uStack_2f8;
          puStack_a8 = &uStack_288;
        }
        uStack_cc = uStack_388._4_4_;
        uStack_d0 = (undefined4)uStack_388;
        uStack_d4 = uStack_390._4_4_;
        uStack_d8 = (undefined4)uStack_390;
        uStack_dc = 1;
        uStack_e0 = 0;
        uStack_f0 = 1;
        uStack_f8 = 0x53e65b84f31aff87;
        uStack_100 = 0x496cb4454c6a5aad;
        uStack_108 = 0;
        uStack_c8 = 0;
        uStack_b0 = 1;
        uStack_a0 = 2;
        uStack_9c = 1;
        uStack_94 = 0;
        uStack_8c = 0;
        uStack_c0 = 0x496cb4454c6a5aad;
        uStack_b8 = 0x53e65b84f31aff87;
        if ((lVar11 == 0) || (puStack_68 = &uStack_218, iVar1 != 2)) {
          puStack_68 = puVar16;
        }
        uStack_80 = 0x496cb4454c6a5aad;
        uStack_78 = 0x53e65b84f31aff87;
        uStack_88 = 0;
        uStack_70 = 1;
        uStack_1a0 = 0x171b6435;
        uStack_19c = 0x4fc89b3c;
        uStack_198 = 0xe5fb9499;
        uStack_194 = 0xa4aa6925;
        uStack_60 = 0x17;
        uStack_5c = 1;
        uStack_54 = 0;
        uStack_4c = 0;
        uStack_1a8 = 0;
        uStack_190 = 1;
        uStack_188 = 0;
        func_0x0001404b82bb(&uStack_1a8,&uStack_148,4,*(undefined8 *)(param_2 + 0x12));
      }
    }
    plVar10 = (longlong *)func_0x0001404093f0();
    cVar5 = (**(code **)(*plVar10 + 0xb8))(plVar10);
    plVar10 = (longlong *)0x0;
    if (cVar5 != '\0') {
      plVar10 = *(longlong **)(param_1 + 0x30);
      plVar14 = (longlong *)func_0x0001404093f0();
      uVar7 = (**(code **)(*plVar14 + 0xe0))(plVar14);
      uVar15 = (**(code **)(*plVar10 + 0x120))(plVar10);
      plVar10 = (longlong *)func_0x0001404093f0();
      plVar10 = (longlong *)
                (**(code **)(*plVar10 + 0x110))(plVar10,(uVar15 & 0xffffffff) % (ulonglong)uVar7);
      if (*(char *)(param_1 + 0x68) != '\0') {
        uVar7 = *(uint *)(param_1 + 0x6c) / 1000;
        (**(code **)(*plVar10 + 0x78))
                  (plVar10,*(undefined8 *)(param_1 + 0x90),*(undefined8 *)(param_1 + 0x98));
        EnterCriticalSection(param_1 + 0xa0);
        puVar3 = *(undefined4 **)(param_1 + 0xd0);
        uStack_390 = *(undefined8 *)(param_1 + 0x98);
        uStack_388 = CONCAT44(uStack_388._4_4_,uVar7);
        if (puVar3 == *(undefined4 **)(param_1 + 0xd8)) {
          FUN_140433140(param_1 + 200,puVar3,&uStack_390);
        }
        else {
          uStack_390._4_4_ = (undefined4)((ulonglong)uStack_390 >> 0x20);
          *puVar3 = (undefined4)uStack_390;
          puVar3[1] = uStack_390._4_4_;
          puVar3[2] = uVar7;
          puVar3[3] = uStack_388._4_4_;
          *(longlong *)(param_1 + 0xd0) = *(longlong *)(param_1 + 0xd0) + 0x10;
        }
        LeaveCriticalSection(param_1 + 0xa0);
        *(longlong *)(param_1 + 0x98) = *(longlong *)(param_1 + 0x98) + 1;
        ReleaseSemaphore(*(undefined8 *)(param_1 + 0x88),1);
      }
      if (*(longlong *)(param_1 + 0xe0) != 0) {
        (**(code **)(*plVar10 + 0x78))
                  (plVar10,*(longlong *)(param_1 + 0xe0),*(undefined8 *)(param_1 + 0xe8));
      }
    }
    if (bVar4) {
      uStack_372 = 0;
      uStack_390 = *(undefined8 *)(param_2 + 10);
      uStack_388 = (ulonglong)(uint)param_2[0xc];
      uStack_380 = *(undefined8 *)(param_2 + 0xe);
      uStack_378 = param_2[0x10];
      uStack_373 = *(undefined1 *)(param_2 + 1);
      uStack_374 = 1;
      plVar14 = (longlong *)func_0x000140409440();
      (**(code **)(*plVar14 + 0x58))(plVar14,&uStack_390);
    }
    plVar14 = (longlong *)func_0x000140409440();
    (**(code **)(*plVar14 + 0xb0))(plVar14);
    plVar14 = (longlong *)func_0x000140409500();
    uVar2 = *param_2;
    (**(code **)(*plVar14 + 0x28))(plVar14,4,uVar2);
    iVar9 = (**(code **)(**(longlong **)(param_1 + 0x30) + 0x40))
                      (*(longlong **)(param_1 + 0x30),iVar9,uStack_394);
    plVar14 = (longlong *)func_0x000140409500();
    (**(code **)(*plVar14 + 0x28))(plVar14,5,uVar2);
    plVar14 = (longlong *)func_0x000140409440();
    (**(code **)(*plVar14 + 0x70))(plVar14);
    iVar1 = *(int *)(param_1 + 0x10);
    *(int *)(param_1 + 0x10) = iVar9;
    if ((cVar5 != '\0') && (*(longlong *)(param_1 + 0xe0) != 0)) {
      *(longlong *)(param_1 + 0xe8) = *(longlong *)(param_1 + 0xe8) + 1;
      (**(code **)(*plVar10 + 0x70))
                (plVar10,*(longlong *)(param_1 + 0xe0),*(undefined8 *)(param_1 + 0xe8));
    }
    if (iVar9 != 0) {
      if (iVar9 == 0x87a0001) {
        plVar10 = (longlong *)func_0x0001404093f0();
        cVar5 = (**(code **)(*plVar10 + 0xb8))(plVar10);
        if (cVar5 != '\0') {
          *(undefined1 *)(param_1 + 0x45) = 1;
          goto LAB_140434e17;
        }
      }
      if (iVar1 != iVar9) {
        plVar10 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar10 + 0x48))(plVar10,&UNK_1410f99ec,&UNK_1410f99c8,iVar9);
      }
      plVar10 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar10 + 0x180))(plVar10,0);
    }
  }
LAB_140434e17:
  FUN_140d199e0(uStack_48 ^ (ulonglong)auStack_3b8);
  return;
}

