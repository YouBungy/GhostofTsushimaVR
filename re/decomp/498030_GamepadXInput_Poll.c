// GamepadXInput_Poll @ 140498030

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void GamepadXInput_Poll(longlong *param_1)

{
  char cVar1;
  byte bVar2;
  int iVar3;
  longlong *plVar4;
  undefined1 auStack_58 [32];
  undefined4 uStack_38;
  int iStack_28;
  ushort uStack_24;
  undefined1 uStack_22;
  undefined1 uStack_21;
  undefined2 uStack_20;
  undefined2 uStack_1e;
  undefined2 uStack_1c;
  undefined2 uStack_1a;
  ulonglong uStack_18;
  
  uStack_18 = _DAT_141988190 ^ (ulonglong)auStack_58;
  if ((DAT_1419b2678 != '\0') && (DAT_14148595c != '\0')) {
    cVar1 = *(char *)((longlong)param_1 + 0x79);
    iVar3 = (*_DAT_1419b2688)(*(undefined4 *)((longlong)param_1 + 0x11c),&iStack_28);
    *(bool *)((longlong)param_1 + 0x79) = iVar3 == 0;
    if (iVar3 == 0) {
      if (cVar1 == '\0') {
        plVar4 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar4 + 0x48))
                  (plVar4,&UNK_14110ed30,&UNK_14110ed08,*(undefined4 *)((longlong)param_1 + 0x11c));
      }
      plVar4 = param_1 + 0x10;
      func_0x000140497550(param_1,plVar4);
      if (iStack_28 != (int)param_1[0x23]) {
        *(undefined1 *)(param_1 + 0xf) = 0;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 & 1,plVar4,400);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 1 & 1,plVar4,0x191);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 2 & 1,plVar4,0x192);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 3 & 1,plVar4,0x193);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 4 & 1,plVar4,0x194);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 5 & 1,plVar4,0x195);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 6 & 1,plVar4,0x196);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)uStack_24 >> 7,plVar4,0x197);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)(uStack_24 >> 8) & 1,plVar4,0x198);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)(uStack_24 >> 9) & 1,plVar4,0x199);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)(uStack_24 >> 0xc) & 1,plVar4,0x19a);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)(uStack_24 >> 0xd) & 1,plVar4,0x19b);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,(byte)(uStack_24 >> 0xe) & 1,plVar4,0x19c);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = func_0x0001404973d0(param_1,uStack_24 >> 0xf,plVar4,0x19d);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = FUN_140497a90(param_1,0,uStack_22,0);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = FUN_140497a90(param_1,1,uStack_21);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = FUN_140497a90(param_1,2,uStack_20,uStack_1e);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        bVar2 = FUN_140497a90(param_1,3,uStack_1c,uStack_1a);
        *(byte *)(param_1 + 0xf) = *(byte *)(param_1 + 0xf) | bVar2;
        *(int *)(param_1 + 0x23) = iStack_28;
      }
    }
    else {
      if (cVar1 != '\0') {
        plVar4 = (longlong *)func_0x0001404094a0();
        (**(code **)(*plVar4 + 0x48))
                  (plVar4,&UNK_14110ec1c,&UNK_14110ecd8,*(undefined4 *)((longlong)param_1 + 0x11c));
      }
      FUN_140497410(param_1);
    }
    if (*(char *)((longlong)param_1 + 0xfc) != '\0') {
      uStack_38 = (undefined4)param_1[0x1f];
      (**(code **)(*param_1 + 0x18))
                (param_1,*(undefined4 *)((longlong)param_1 + 0xec),(int)param_1[0x1e],
                 *(undefined4 *)((longlong)param_1 + 0xf4));
      *(undefined1 *)((longlong)param_1 + 0xfc) = 0;
    }
    FUN_140d199e0(uStack_18 ^ (ulonglong)auStack_58);
    return;
  }
  if (*(char *)((longlong)param_1 + 0x79) != '\0') {
    plVar4 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar4 + 0x48))
              (plVar4,&UNK_14110eb64,&UNK_14110eca0,*(undefined4 *)((longlong)param_1 + 0x11c));
  }
  *(undefined1 *)((longlong)param_1 + 0x79) = 0;
  FUN_140497410(param_1);
  FUN_140d199e0(uStack_18 ^ (ulonglong)auStack_58);
  return;
}

