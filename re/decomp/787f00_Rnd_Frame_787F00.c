// Rnd_Frame_787F00 @ 140787f00

void Rnd_Frame_787F00(longlong param_1)

{
  byte bVar1;
  code *pcVar2;
  int iVar3;
  undefined8 uVar4;
  longlong lVar5;
  undefined4 *puVar6;
  longlong lVar7;
  longlong lVar8;
  longlong *plVar9;
  undefined8 *puVar10;
  longlong lVar11;
  longlong lVar12;
  
  FUN_140578080();
  FUN_140578080(param_1 + 0x20);
  FUN_140578080(param_1 + 0x40);
  FUN_140578080(param_1 + 0x60);
  FUN_140578020(param_1 + 0x80,0x8000,6,1,1);
  FUN_1407e3ec0(param_1 + 0x4d0,0);
  uVar4 = FUN_1404be3e0(0xf0000,0x40);
  lVar12 = 2;
  *(undefined8 *)(param_1 + 0x30c0) = uVar4;
  lVar11 = 2;
  plVar9 = (longlong *)(param_1 + 0x30d0);
  do {
    lVar5 = FUN_1404efbc0(0x141cdf2a0,0x104000,8,0x98);
    lVar8 = 0x5000;
    lVar7 = lVar5 + 8;
    do {
      *(undefined8 *)(lVar7 + -4) = 0;
      *(undefined8 *)(lVar7 + 4) = 0;
      *(undefined8 *)(lVar7 + 0xc) = 0;
      *(undefined8 *)(lVar7 + 0x14) = 0;
      *(undefined8 *)(lVar7 + 0x1c) = 0;
      *(undefined8 *)(lVar7 + 0x24) = 0;
      lVar7 = lVar7 + 0x34;
      lVar8 = lVar8 + -1;
    } while (lVar8 != 0);
    *plVar9 = lVar5;
    plVar9 = plVar9 + 1;
    lVar11 = lVar11 + -1;
  } while (lVar11 != 0);
  uVar4 = FUN_1404efbc0(0x141cdf2a0,0x14000,0x10,0x98);
  *(undefined8 *)(param_1 + 0x3330) = uVar4;
  func_0x000140d1be3a(uVar4,0,0x14000);
  FUN_1407e25b0(param_1 + 0x30e0,0x22c,0x5000,0x10,4,0x2d);
  FUN_1407e25b0(param_1 + 0x3100,8,0x5000,0x10,4,0x2d);
  puVar10 = (undefined8 *)(param_1 + 0x3120);
  do {
    uVar4 = FUN_1404be3e0(0xf0000,0x40);
    *puVar10 = uVar4;
    puVar10 = puVar10 + 1;
    lVar12 = lVar12 + -1;
  } while (lVar12 != 0);
  FUN_1407e25b0(param_1 + 0x3338,4,0x5000,4,1,0x2d);
  _guard_check_icall(&UNK_141139b50,param_1 + 0x3338);
  FUN_1407e25b0(param_1 + 0x3360,4,0x5000,4,0x20002,0x2d);
  _guard_check_icall(&UNK_141139b70,param_1 + 0x3360);
  FUN_1407e2430(param_1 + 0x3130,0x2501,0x155555,0x20002,0x2d);
  FUN_1407e25b0(param_1 + 0x3158,4,0x40000,0x10,4,0x2d);
  _guard_check_icall(&UNK_141139b90,param_1 + 0x3130);
  _guard_check_icall(&UNK_141139ba8,param_1 + 0x30e0);
  _guard_check_icall(&UNK_141139bb8,param_1 + 0x3100);
  _guard_check_icall(&UNK_141139bc8,param_1 + 0x3158);
  puVar6 = (undefined4 *)FUN_1404efbc0(0x141cdf2a0,4,0x10,0x98);
  *(undefined4 **)(param_1 + 0x33c0) = puVar6;
  *puVar6 = 0;
  func_0x0001407e17c0(0x1434a6090,0,4,0,1);
  func_0x0001407e17c0(0x1434a60a0,0,0x18,0,0);
  func_0x0001407e17c0(0x1434a60b0,0,0x28,0,0);
  FUN_1407e16d0(0x1434a60c0,0,0x2501,0);
  uVar4 = FUN_140501ce0(&DAT_141cdf6f0,&UNK_141139bd8);
  *(undefined8 *)(param_1 + 0x3468) = uVar4;
  uVar4 = CreateEventA(0,0,0,&UNK_141139be8);
  *(undefined8 *)(param_1 + 0x3470) = uVar4;
  bVar1 = *(byte *)(param_1 + 0x3458);
  if ((bVar1 & 1) < (bVar1 >> 1 & 1)) {
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  if (3 < bVar1) {
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  if ((bVar1 & 1) != 0) {
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  *(code **)(param_1 + 0x3448) = FUN_1407875f0;
  *(longlong *)(param_1 + 0x3450) = param_1;
  *(byte *)(param_1 + 0x3458) = bVar1 & 0xfd | 1;
  iVar3 = FUN_140eed9f0(param_1 + 0x33d0,param_1 + 0x3410,FUN_140eed5c0,param_1 + 0x33c8);
  if (iVar3 < 0) {
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  return;
}

