// MainLoop_4C5380 @ 1404c5380

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void MainLoop_4C5380(void)

{
  char *pcVar1;
  code *pcVar2;
  char cVar3;
  int iVar4;
  int *piVar5;
  longlong *plVar6;
  longlong lVar7;
  longlong lVar8;
  longlong lVar9;
  undefined1 auStack_b8 [32];
  undefined1 auStack_98 [4];
  uint uStack_94;
  int *piStack_90;
  int *piStack_88;
  int *piStack_80;
  int *piStack_78;
  int *piStack_70;
  int *piStack_68;
  longlong lStack_60;
  int *piStack_58;
  longlong lStack_50;
  int *piStack_48;
  int *piStack_40;
  longlong lStack_38;
  undefined *puStack_30;
  longlong lStack_28;
  undefined *puStack_20;
  ulonglong uStack_18;
  
  uStack_18 = _DAT_141988190 ^ (ulonglong)auStack_b8;
  piVar5 = (int *)__p___argc();
  iVar4 = *piVar5;
  lVar8 = (longlong)iVar4;
  plVar6 = (longlong *)__p___argv();
  lVar7 = *plVar6;
  MXCSR = MXCSR | 0x8000;
  uStack_94 = MXCSR;
  FUN_140577af0();
  FUN_1404be130(auStack_98,0x300000,0x8000);
  func_0x0001404e7ea0(&DAT_1414864e8,1);
  lVar9 = 1;
  _DAT_141485cb0 = iVar4;
  _DAT_141485cb8 = lVar7;
  if (1 < lVar8) {
    do {
      pcVar1 = *(char **)(lVar7 + lVar9 * 8);
      if ((((*pcVar1 == '-') && (iVar4 = _stricmp(pcVar1,&UNK_141114d58), iVar4 == 0)) &&
          (lVar9 = lVar9 + 1, lVar9 < lVar8)) &&
         (cVar3 = func_0x0001405c0a80(*(undefined8 *)(lVar7 + lVar9 * 8),&DAT_141485cd0,0),
         cVar3 == '\0')) {
        _DAT_141485cd0 = 0xffffffff;
      }
      lVar9 = lVar9 + 1;
    } while (lVar9 < lVar8);
  }
  cVar3 = FUN_1404c3150();
  if (cVar3 != '\0') {
    FUN_1404c3760(&lStack_50);
    piStack_80 = piStack_48;
    if (*piStack_48 != 0) {
      LOCK();
      *piStack_48 = *piStack_48 + 1;
      UNLOCK();
    }
    piStack_78 = piStack_40;
    if (*piStack_40 != 0) {
      LOCK();
      *piStack_40 = *piStack_40 + 1;
      UNLOCK();
    }
    piStack_70 = (int *)&DAT_1419f1770;
    piStack_68 = (int *)&DAT_1419f1770;
    puStack_30 = &UNK_141114d40;
    lStack_28 = lStack_50 + 4;
    puStack_20 = &UNK_141114d48;
    FUN_1404bff20(&piStack_90,&UNK_14138b070,3,&puStack_30);
    if (*piStack_90 != 0) {
      LOCK();
      *piStack_90 = *piStack_90 + 1;
      UNLOCK();
    }
    if (*piStack_70 != 0) {
      LOCK();
      iVar4 = *piStack_70;
      *piStack_70 = *piStack_70 + -1;
      UNLOCK();
      if (iVar4 == 1) {
        FUN_1404be470(piStack_70);
      }
    }
    piStack_70 = piStack_90;
    if (*piStack_90 != 0) {
      LOCK();
      iVar4 = *piStack_90;
      *piStack_90 = *piStack_90 + -1;
      UNLOCK();
      if (iVar4 == 1) {
        FUN_1404be470(piStack_90);
      }
    }
    lStack_60 = lStack_38 + 4;
    piStack_58 = piStack_70 + 1;
    FUN_1404bff20(&piStack_88,&UNK_14138b070,2,&lStack_60);
    if (*piStack_88 != 0) {
      LOCK();
      *piStack_88 = *piStack_88 + 1;
      UNLOCK();
    }
    if (*piStack_68 != 0) {
      LOCK();
      iVar4 = *piStack_68;
      *piStack_68 = *piStack_68 + -1;
      UNLOCK();
      if (iVar4 == 1) {
        FUN_1404be470(piStack_68);
      }
    }
    piStack_68 = piStack_88;
    if (*piStack_88 != 0) {
      LOCK();
      iVar4 = *piStack_88;
      *piStack_88 = *piStack_88 + -1;
      UNLOCK();
      if (iVar4 == 1) {
        FUN_1404be470(piStack_88);
      }
    }
    FUN_140557710(0x141df9060,&piStack_80);
    FUN_1404e7ec0(&DAT_1414864e8);
    FUN_1404e9ef0(0x1414867e8);
    FUN_1404e1d40(0x141cdb958);
    cVar3 = FUN_1407a80d0(0x1434bbc80);
    if (cVar3 != '\0') {
      FUN_14078b8d0(0x1434a9640);
      FUN_140530aa0(0x141ce05a0);
      FUN_140577200(0x141ebae48);
      _guard_check_icall(0x141cddd30);
      cVar3 = FUN_1404fe3b0();
      if (cVar3 != '\0') {
        FUN_140577a40(0x14148a3f0);
        cVar3 = FUN_1404c4620();
        if (cVar3 != '\0') {
          FUN_1404c49b0();
          cVar3 = func_0x0001404c4610(&DAT_14149ed08);
          if (cVar3 == '\0') {
            FUN_1407a0530(&DAT_14149ed08);
          }
          FUN_1407a4c00(0x14149ed90);
          FUN_1407a5ba0(0x1434b73e0);
          _guard_check_icall(&DAT_14179fc50);
          FUN_1407c96d0(0x14179f910);
          FUN_1407d3090(0x1434c27b0);
          lVar7 = func_0x000140409540();
          if (lVar7 != 0) {
            plVar6 = (longlong *)func_0x000140409540();
            cVar3 = (**(code **)(*plVar6 + 0x28))(plVar6);
            if (cVar3 != '\0') {
              FUN_1407d5c60(0x14179fe30);
            }
          }
          func_0x00014054bda0(&DAT_141deb7a8);
          func_0x0001405707c0(0x14148a060);
          FUN_140508020();
          FUN_140408ee0();
          ExitProcess(0);
          pcVar2 = (code *)swi(3);
          (*pcVar2)();
          return;
        }
        FUN_14056ebe0(&UNK_141114d80);
        pcVar2 = (code *)swi(3);
        (*pcVar2)();
        return;
      }
    }
    FUN_14056ebe0(&UNK_141114d68);
    pcVar2 = (code *)swi(3);
    (*pcVar2)();
    return;
  }
  ExitProcess(1);
  pcVar2 = (code *)swi(3);
  (*pcVar2)();
  return;
}

