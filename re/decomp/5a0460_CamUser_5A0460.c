// CamUser_5A0460 @ 1405a0460

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamUser_5A0460(undefined8 param_1,char param_2)

{
  longlong lVar1;
  
  if ((DAT_1434c2dd0 != param_2) &&
     (lVar1 = _DAT_141edbcc8, DAT_1434c2dd0 = param_2, _DAT_141edbcc8 != 0)) {
    do {
      if (DAT_1434c2dd0 == '\0') {
        Cam_SetLocalMatrix(lVar1,lVar1 + 0x890);
        FUN_140803a30(lVar1);
      }
      else {
        *(undefined8 *)(lVar1 + 0x850) = *(undefined8 *)(lVar1 + 0x140);
        *(undefined8 *)(lVar1 + 0x858) = *(undefined8 *)(lVar1 + 0x148);
        *(undefined8 *)(lVar1 + 0x860) = *(undefined8 *)(lVar1 + 0x150);
        *(undefined8 *)(lVar1 + 0x868) = *(undefined8 *)(lVar1 + 0x158);
        *(undefined8 *)(lVar1 + 0x870) = *(undefined8 *)(lVar1 + 0x160);
        *(undefined8 *)(lVar1 + 0x878) = *(undefined8 *)(lVar1 + 0x168);
        *(undefined8 *)(lVar1 + 0x880) = *(undefined8 *)(lVar1 + 0x170);
        *(undefined8 *)(lVar1 + 0x888) = *(undefined8 *)(lVar1 + 0x178);
        *(undefined8 *)(lVar1 + 0x890) = *(undefined8 *)(lVar1 + 0x100);
        *(undefined8 *)(lVar1 + 0x898) = *(undefined8 *)(lVar1 + 0x108);
        *(undefined8 *)(lVar1 + 0x8a0) = *(undefined8 *)(lVar1 + 0x110);
        *(undefined8 *)(lVar1 + 0x8a8) = *(undefined8 *)(lVar1 + 0x118);
        *(undefined4 *)(lVar1 + 0x8b0) = *(undefined4 *)(lVar1 + 0x120);
        *(undefined4 *)(lVar1 + 0x8b4) = *(undefined4 *)(lVar1 + 0x124);
        *(undefined4 *)(lVar1 + 0x8b8) = *(undefined4 *)(lVar1 + 0x128);
        *(undefined4 *)(lVar1 + 0x8bc) = *(undefined4 *)(lVar1 + 300);
        *(undefined8 *)(lVar1 + 0x8c0) = *(undefined8 *)(lVar1 + 0x130);
        *(undefined8 *)(lVar1 + 0x8c8) = *(undefined8 *)(lVar1 + 0x138);
      }
      lVar1 = *(longlong *)(lVar1 + 0x6f0);
    } while (lVar1 != 0);
  }
  return;
}

