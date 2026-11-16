// Stereo_446405 @ 140446405

void Stereo_446405(void)

{
  int iVar1;
  char cVar2;
  longlong *plVar3;
  longlong lVar4;
  longlong *unaff_RBX;
  char unaff_BPL;
  undefined4 uVar5;
  
  plVar3 = (longlong *)func_0x0001404093c0();
  lVar4 = (**(code **)(*plVar3 + 0x118))(plVar3);
  *(undefined1 *)(unaff_RBX + 0x17) = *(undefined1 *)(lVar4 + 0xd1);
  if (unaff_BPL == '\0') {
    iVar1 = *(int *)(lVar4 + 0xbc);
    *(int *)((longlong)unaff_RBX + 0xb4) = iVar1;
    if ((iVar1 == 2) && (cVar2 = func_0x0001404249c0(lVar4), cVar2 == '\0')) {
      uVar5 = 0;
    }
    else {
      uVar5 = *(undefined4 *)((longlong)unaff_RBX + 0xb4);
    }
    cVar2 = func_0x0001404617d0(lVar4);
    *(char *)(unaff_RBX + 0x16) = cVar2;
    if ((cVar2 != '\0') || (*(int *)((longlong)unaff_RBX + 0xb4) != 0)) {
      plVar3 = (longlong *)func_0x0001404093c0();
      (**(code **)(*plVar3 + 0x170))(plVar3,0,uVar5,(char)unaff_RBX[0x17]);
    }
  }
  else {
    cVar2 = func_0x0001404617d0(lVar4);
    if (((char)unaff_RBX[0x16] != cVar2) ||
       (*(int *)((longlong)unaff_RBX + 0xb4) != *(int *)(lVar4 + 0xbc))) {
      Sleep(100);
      plVar3 = (longlong *)func_0x0001404093c0();
      (**(code **)(*plVar3 + 0x170))
                (plVar3,(char)unaff_RBX[0x16],*(undefined4 *)((longlong)unaff_RBX + 0xb4),
                 (char)unaff_RBX[0x17]);
    }
  }
  plVar3 = (longlong *)func_0x000140409450();
  cVar2 = (**(code **)(*plVar3 + 0x10))(plVar3);
  if (cVar2 != '\0') {
    (**(code **)(*unaff_RBX + 0x90))();
  }
                    /* WARNING: Could not recover jumptable at 0x00014044652b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*(longlong *)unaff_RBX[0x15] + 0x20))((longlong *)unaff_RBX[0x15],unaff_BPL);
  return;
}

