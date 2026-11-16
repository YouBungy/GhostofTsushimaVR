// RenderSubmit @ 140509fb0

void RenderSubmit(longlong param_1)

{
  undefined4 uVar1;
  int iVar2;
  longlong *plVar3;
  int *piVar4;
  longlong lVar5;
  int *piVar6;
  longlong lVar7;
  undefined8 uStack_68;
  undefined8 uStack_60;
  undefined8 uStack_58;
  undefined8 uStack_50;
  undefined8 uStack_48;
  undefined8 uStack_40;
  int iStack_38;
  int iStack_34;
  int iStack_30;
  int iStack_2c;
  int iStack_28;
  int iStack_24;
  int iStack_20;
  int iStack_1c;
  
  WaitForSingleObject(*(undefined8 *)(param_1 + 0x328),0xffffffff);
  if (*(char *)(param_1 + 0x330) == '\0') {
    do {
      uVar1 = *(undefined4 *)(param_1 + 0x334);
      plVar3 = (longlong *)func_0x000140409500();
      (**(code **)(*plVar3 + 0x28))(plVar3,2,uVar1);
      piVar4 = *(int **)(param_1 + 0x230);
      piVar6 = piVar4 + (longlong)*(int *)(param_1 + 0x238) * 0x20;
      for (; piVar4 != piVar6; piVar4 = piVar4 + 0x20) {
        iVar2 = *piVar4;
        plVar3 = *(longlong **)((longlong)piVar4[1] * 8 + 0x141ce01f0);
        if (iVar2 == 0) {
          (**(code **)(*plVar3 + 0x50))(plVar3,piVar4[4],*(undefined8 *)(piVar4 + 2));
        }
        else if (iVar2 == 1) {
          (**(code **)(*plVar3 + 0x70))
                    (plVar3,*(undefined8 *)(piVar4 + 8),*(undefined8 *)(piVar4 + 10));
        }
        else if (iVar2 == 2) {
          (**(code **)(*plVar3 + 0x78))
                    (plVar3,*(undefined8 *)(piVar4 + 8),*(undefined8 *)(piVar4 + 10));
        }
        else if (iVar2 == 3) {
          plVar3 = (longlong *)func_0x0001404093c0();
          uStack_68 = *(undefined8 *)(piVar4 + 0xc);
          uStack_60 = *(undefined8 *)(piVar4 + 0xe);
          uStack_58 = *(undefined8 *)(piVar4 + 0x10);
          uStack_50 = *(undefined8 *)(piVar4 + 0x12);
          uStack_48 = *(undefined8 *)(piVar4 + 0x14);
          uStack_40 = *(undefined8 *)(piVar4 + 0x16);
          iStack_38 = piVar4[0x18];
          iStack_34 = piVar4[0x19];
          iStack_30 = piVar4[0x1a];
          iStack_2c = piVar4[0x1b];
          iStack_28 = piVar4[0x1c];
          iStack_24 = piVar4[0x1d];
          iStack_20 = piVar4[0x1e];
          iStack_1c = piVar4[0x1f];
          (**(code **)(*plVar3 + 0x78))(plVar3,&uStack_68);
        }
      }
      plVar3 = (longlong *)func_0x000140409500();
      (**(code **)(*plVar3 + 0x28))(plVar3,3,uVar1);
      plVar3 = (longlong *)func_0x000140409440();
      (**(code **)(*plVar3 + 0xa8))(plVar3);
      lVar7 = (longlong)*(int *)(param_1 + 0x238);
      lVar5 = 0;
      if (0 < lVar7) {
        do {
          FUN_1404be470(*(undefined8 *)(lVar5 + 8 + *(longlong *)(param_1 + 0x230)));
          lVar7 = lVar7 + -1;
          lVar5 = lVar5 + 0x80;
        } while (lVar7 != 0);
      }
      FUN_1404be470(*(undefined8 *)(param_1 + 0x230));
      *(undefined4 *)(param_1 + 0x244) = 0;
      *(undefined8 *)(param_1 + 0x230) = 0;
      *(undefined4 *)(param_1 + 0x238) = 0;
      SetEvent(*(undefined8 *)(param_1 + 800));
      WaitForSingleObject(*(undefined8 *)(param_1 + 0x328),0xffffffff);
    } while (*(char *)(param_1 + 0x330) == '\0');
  }
  return;
}

