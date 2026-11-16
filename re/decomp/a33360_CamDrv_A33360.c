// CamDrv_A33360 @ 140a33360

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamDrv_A33360(longlong param_1)

{
  int iVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  int *piVar4;
  bool bVar5;
  undefined1 auStack_88 [32];
  int *piStack_68;
  int *piStack_60;
  undefined1 auStack_58 [64];
  ulonglong uStack_18;
  
  uStack_18 = _DAT_141988190 ^ (ulonglong)auStack_88;
  if (*(longlong *)(param_1 + 0x20) == 0) {
    puVar3 = (undefined8 *)func_0x0001404c0ce0(&piStack_60,&UNK_1412167f8);
    piVar4 = (int *)*puVar3;
    if (*piVar4 != 0) {
      LOCK();
      *piVar4 = *piVar4 + 1;
      UNLOCK();
    }
    if (_DAT_1419f1770 != 0) {
      LOCK();
      iVar1 = _DAT_1419f1770 + -1;
      UNLOCK();
      bVar5 = _DAT_1419f1770 == 1;
      _DAT_1419f1770 = iVar1;
      if (bVar5) {
        FUN_1404be470(&DAT_1419f1770);
      }
    }
    piVar4 = (int *)*puVar3;
    if (*piStack_60 == 0) goto LAB_140a33480;
    LOCK();
    iVar1 = *piStack_60;
    *piStack_60 = *piStack_60 + -1;
    UNLOCK();
  }
  else {
    uVar2 = FUN_14093a660(auStack_58,*(longlong *)(param_1 + 0x20),0,param_1 + 0x30);
    Cam_SetLocalMatrix(*(undefined8 *)(param_1 + 0x10),uVar2);
    puVar3 = (undefined8 *)func_0x0001404c0ce0(&piStack_68,&UNK_1412167d8);
    piVar4 = (int *)*puVar3;
    if (*piVar4 != 0) {
      LOCK();
      *piVar4 = *piVar4 + 1;
      UNLOCK();
    }
    if (_DAT_1419f1770 != 0) {
      LOCK();
      iVar1 = _DAT_1419f1770 + -1;
      UNLOCK();
      bVar5 = _DAT_1419f1770 == 1;
      _DAT_1419f1770 = iVar1;
      if (bVar5) {
        FUN_1404be470(&DAT_1419f1770);
      }
    }
    piVar4 = (int *)*puVar3;
    if (*piStack_68 == 0) goto LAB_140a33480;
    LOCK();
    iVar1 = *piStack_68;
    *piStack_68 = *piStack_68 + -1;
    UNLOCK();
    piStack_60 = piStack_68;
  }
  if (iVar1 == 1) {
    FUN_1404be470(piStack_60);
  }
LAB_140a33480:
  if (*piVar4 != 0) {
    LOCK();
    iVar1 = *piVar4;
    *piVar4 = *piVar4 + -1;
    UNLOCK();
    if (iVar1 == 1) {
      FUN_1404be470(piVar4);
    }
  }
  FUN_140d199e0(uStack_18 ^ (ulonglong)auStack_88);
  return;
}

