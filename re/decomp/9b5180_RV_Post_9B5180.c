// RV_Post_9B5180 @ 1409b5180

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void RV_Post_9B5180(longlong param_1,longlong param_2)

{
  bool bVar1;
  char cVar2;
  int iVar3;
  ulonglong uVar4;
  ulonglong uVar5;
  code *pcVar6;
  ulonglong uVar7;
  int iVar8;
  ulonglong uVar9;
  ulonglong uVar10;
  longlong *plVar11;
  undefined1 auStack_118 [32];
  undefined8 uStack_f8;
  undefined8 uStack_f0;
  undefined8 uStack_e8;
  undefined8 uStack_e0;
  undefined8 uStack_d8;
  undefined8 uStack_d0;
  undefined8 uStack_c8;
  undefined8 uStack_c0;
  undefined8 uStack_b8;
  undefined8 uStack_b0;
  undefined8 uStack_a8;
  undefined8 uStack_a0;
  undefined8 uStack_98;
  undefined8 uStack_90;
  undefined8 uStack_88;
  undefined8 uStack_80;
  undefined4 uStack_78;
  undefined4 uStack_74;
  undefined4 uStack_70;
  undefined4 uStack_6c;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  ulonglong uStack_48;
  
  uStack_48 = _DAT_141988190 ^ (ulonglong)auStack_118;
  uStack_f8 = *(undefined8 *)(param_2 + 0x28b8);
  uStack_f0 = *(undefined8 *)(param_2 + 0x28c0);
  uVar10 = 0;
  uStack_e8 = *(undefined8 *)(param_2 + 0x28c8);
  uStack_e0 = *(undefined8 *)(param_2 + 0x28d0);
  uStack_d8 = *(undefined8 *)(param_2 + 0x28d8);
  uStack_d0 = *(undefined8 *)(param_2 + 0x28e0);
  uStack_c8 = *(undefined8 *)(param_2 + 0x28e8);
  uStack_c0 = *(undefined8 *)(param_2 + 0x28f0);
  uStack_b8 = *(undefined8 *)(param_2 + 0x28f8);
  uStack_b0 = *(undefined8 *)(param_2 + 0x2900);
  uStack_a8 = *(undefined8 *)(param_2 + 0x2908);
  uStack_a0 = *(undefined8 *)(param_2 + 0x2910);
  uStack_98 = *(undefined8 *)(param_2 + 0x2918);
  uStack_90 = *(undefined8 *)(param_2 + 0x2920);
  uStack_78 = *(undefined4 *)(param_2 + 0x2938);
  uStack_74 = *(undefined4 *)(param_2 + 0x293c);
  uStack_70 = *(undefined4 *)(param_2 + 0x2940);
  uStack_6c = *(undefined4 *)(param_2 + 0x2944);
  uStack_88 = *(undefined8 *)(param_2 + 0x2928);
  uStack_80 = *(undefined8 *)(param_2 + 0x2930);
  uStack_68 = *(undefined8 *)(param_2 + 0x2948);
  uStack_60 = *(undefined8 *)(param_2 + 0x2950);
  uStack_58 = *(undefined8 *)(param_2 + 0x2958);
  cVar2 = func_0x0001405a0450(0x141ebd2c0);
  uVar9 = uVar10;
  if (cVar2 == '\0') {
    uVar9 = 0x3b;
  }
  if (DAT_141803b60 != '\0') {
    FUN_1405773b0(0x141ebae48,param_1 + 0x880,0);
  }
  FUN_1406336b0(0x14339bce0,_DAT_141edbcc0);
  uVar7 = 1L << (sbyte)uVar9 | 1UL >> 0x40 - (sbyte)uVar9;
  plVar11 = (longlong *)(&UNK_141210948 + uVar9 * 0x20);
  uVar5 = uVar10;
  do {
    uVar4 = uVar5;
    if (uVar5 == 0) {
      uVar4 = FUN_1404da6a0(0x141a0ab50);
      *(undefined8 *)(uVar4 + 0x2a70) = uStack_f8;
      *(undefined8 *)(uVar4 + 0x2a78) = uStack_f0;
      *(undefined8 *)(uVar4 + 0x2a80) = uStack_e8;
      *(undefined8 *)(uVar4 + 0x2a88) = uStack_e0;
      *(undefined8 *)(uVar4 + 0x2a90) = uStack_d8;
      *(undefined8 *)(uVar4 + 0x2a98) = uStack_d0;
      *(undefined8 *)(uVar4 + 0x2aa0) = uStack_c8;
      *(undefined8 *)(uVar4 + 0x2aa8) = uStack_c0;
      *(undefined8 *)(uVar4 + 0x2ab0) = uStack_b8;
      *(undefined8 *)(uVar4 + 0x2ab8) = uStack_b0;
      *(undefined8 *)(uVar4 + 0x2ac0) = uStack_a8;
      *(undefined8 *)(uVar4 + 0x2ac8) = uStack_a0;
      *(undefined8 *)(uVar4 + 0x2ad0) = uStack_98;
      *(undefined8 *)(uVar4 + 0x2ad8) = uStack_90;
      *(undefined8 *)(uVar4 + 0x2ae0) = uStack_88;
      *(undefined8 *)(uVar4 + 0x2ae8) = uStack_80;
      *(undefined4 *)(uVar4 + 0x2af0) = uStack_78;
      *(undefined4 *)(uVar4 + 0x2af4) = uStack_74;
      *(undefined4 *)(uVar4 + 11000) = uStack_70;
      *(undefined4 *)(uVar4 + 0x2afc) = uStack_6c;
      *(undefined4 *)(uVar4 + 0x2b00) = (undefined4)uStack_68;
      *(undefined4 *)(uVar4 + 0x2b04) = uStack_68._4_4_;
      *(undefined4 *)(uVar4 + 0x2b08) = (undefined4)uStack_60;
      *(undefined4 *)(uVar4 + 0x2b0c) = uStack_60._4_4_;
      *(undefined8 *)(uVar4 + 0x2b10) = uStack_58;
      FUN_1407e5170(uVar4,&uStack_f8);
    }
    iVar8 = (int)uVar9;
    *(int *)(uVar4 + 0x2a50) = iVar8;
    *(undefined4 *)(uVar4 + 0x2a54) = 0;
    *(undefined **)(uVar4 + 0x2a58) = &UNK_1409b55b0;
    *(longlong *)(uVar4 + 0x2a60) = param_1;
    *(undefined2 *)(uVar4 + 0x2a6c) = 1;
    if ((code *)plVar11[-3] != (code *)0x0) {
      (*(code *)plVar11[-3])(uVar4);
    }
    uStack_f8 = *(undefined8 *)(uVar4 + 0x28b8);
    uStack_f0 = *(undefined8 *)(uVar4 + 0x28c0);
    uStack_e8 = *(undefined8 *)(uVar4 + 0x28c8);
    uStack_e0 = *(undefined8 *)(uVar4 + 0x28d0);
    uStack_d8 = *(undefined8 *)(uVar4 + 0x28d8);
    uStack_d0 = *(undefined8 *)(uVar4 + 0x28e0);
    uStack_c8 = *(undefined8 *)(uVar4 + 0x28e8);
    uStack_c0 = *(undefined8 *)(uVar4 + 0x28f0);
    uStack_b8 = *(undefined8 *)(uVar4 + 0x28f8);
    uStack_b0 = *(undefined8 *)(uVar4 + 0x2900);
    uStack_a8 = *(undefined8 *)(uVar4 + 0x2908);
    uStack_a0 = *(undefined8 *)(uVar4 + 0x2910);
    uStack_98 = *(undefined8 *)(uVar4 + 0x2918);
    uStack_90 = *(undefined8 *)(uVar4 + 0x2920);
    uStack_88 = *(undefined8 *)(uVar4 + 0x2928);
    uStack_80 = *(undefined8 *)(uVar4 + 0x2930);
    uStack_78 = *(undefined4 *)(uVar4 + 0x2938);
    uStack_74 = *(undefined4 *)(uVar4 + 0x293c);
    uStack_70 = *(undefined4 *)(uVar4 + 0x2940);
    uStack_6c = *(undefined4 *)(uVar4 + 0x2944);
    uStack_68 = *(undefined8 *)(uVar4 + 0x2948);
    uStack_60 = *(undefined8 *)(uVar4 + 0x2950);
    uStack_58 = *(undefined8 *)(uVar4 + 0x2958);
    if (DAT_141803b60 == '\0') {
LAB_1409b5453:
      bVar1 = false;
    }
    else {
      iVar3 = iVar8;
      if (iVar8 < 0) {
        iVar3 = iVar8 + 0x3f;
      }
      if (((*(ulonglong *)(param_1 + 0x15f0 + (longlong)(iVar3 >> 6) * 8) & uVar7) == 0) ||
         (*(char *)(uVar4 + 0x2a6e) != '\0')) goto LAB_1409b5453;
      pcVar6 = *(code **)(uVar4 + 0x2a58);
      bVar1 = true;
      if (pcVar6 == (code *)0x0) {
LAB_1409b544a:
        *(undefined1 *)(uVar4 + 0x2a6d) = 1;
      }
      else {
        if (pcVar6 != (code *)&UNK_1409b55b0) {
          (*pcVar6)(uVar4);
          *(undefined8 *)(uVar4 + 0x2a58) = 0;
          goto LAB_1409b544a;
        }
        pcVar6 = FUN_1409b5c20;
        if (*(int *)(uVar4 + 0x2a50) != 0xf) {
          pcVar6 = FUN_1409b5b40;
        }
        FUN_1409b55d0(uVar4,pcVar6);
        *(undefined8 *)(uVar4 + 0x2a58) = 0;
        *(undefined1 *)(uVar4 + 0x2a6d) = 1;
      }
    }
    pcVar6 = (code *)*plVar11;
    if (pcVar6 != (code *)0x0) {
      if (!bVar1) {
        uVar4 = FUN_1404da7e0(0x141a0ab50,uVar4,&uStack_f8);
        *(undefined4 *)(uVar4 + 0x2a54) = 0x7ffffc17;
        *(undefined8 *)(uVar4 + 0x2a58) = 0;
        *(longlong *)(uVar4 + 0x2a60) = param_1;
        *(undefined1 *)(uVar4 + 0x2a6c) = 1;
        pcVar6 = (code *)*plVar11;
      }
      (*pcVar6)(uVar4);
      uStack_f8 = *(undefined8 *)(uVar4 + 0x28b8);
      uStack_f0 = *(undefined8 *)(uVar4 + 0x28c0);
      uStack_e8 = *(undefined8 *)(uVar4 + 0x28c8);
      uStack_e0 = *(undefined8 *)(uVar4 + 0x28d0);
      uStack_d8 = *(undefined8 *)(uVar4 + 0x28d8);
      uStack_d0 = *(undefined8 *)(uVar4 + 0x28e0);
      uStack_c8 = *(undefined8 *)(uVar4 + 0x28e8);
      uStack_c0 = *(undefined8 *)(uVar4 + 0x28f0);
      uStack_b8 = *(undefined8 *)(uVar4 + 0x28f8);
      uStack_b0 = *(undefined8 *)(uVar4 + 0x2900);
      uStack_a8 = *(undefined8 *)(uVar4 + 0x2908);
      uStack_a0 = *(undefined8 *)(uVar4 + 0x2910);
      uStack_98 = *(undefined8 *)(uVar4 + 0x2918);
      uStack_90 = *(undefined8 *)(uVar4 + 0x2920);
      uStack_88 = *(undefined8 *)(uVar4 + 0x2928);
      uStack_80 = *(undefined8 *)(uVar4 + 0x2930);
      uStack_78 = *(undefined4 *)(uVar4 + 0x2938);
      uStack_74 = *(undefined4 *)(uVar4 + 0x293c);
      uStack_70 = *(undefined4 *)(uVar4 + 0x2940);
      uStack_6c = *(undefined4 *)(uVar4 + 0x2944);
      uStack_68 = *(undefined8 *)(uVar4 + 0x2948);
      uStack_60 = *(undefined8 *)(uVar4 + 0x2950);
      uStack_58 = *(undefined8 *)(uVar4 + 0x2958);
      if ((bVar1) || ((*(char *)(uVar4 + 0x2a6e) == '\0' && (*(longlong *)(uVar4 + 0x2a58) == 0))))
      {
        bVar1 = true;
      }
      else {
        bVar1 = false;
      }
    }
    uVar9 = (ulonglong)(iVar8 + 1U);
    uVar7 = uVar7 << 1 | (ulonglong)((longlong)uVar7 < 0);
    plVar11 = plVar11 + 4;
    uVar5 = uVar10;
    if (bVar1) {
      uVar5 = uVar4;
    }
    if (0x44 < (int)(iVar8 + 1U)) {
      _DAT_141a13dc0 = 0x141a11370;
      FUN_1404d7eb0(0x141a0ab50,param_1 + 0x108);
      FUN_140d199e0(uStack_48 ^ (ulonglong)auStack_118);
      return;
    }
  } while( true );
}

