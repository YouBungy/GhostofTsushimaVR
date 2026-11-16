// Jobs_SubmitGraph_4D7EB0 @ 1404d7eb0

void Jobs_SubmitGraph_4D7EB0(longlong param_1,undefined8 param_2)

{
  undefined8 *puVar1;
  int iVar2;
  bool bVar3;
  undefined8 *puVar4;
  longlong lVar5;
  longlong lVar6;
  undefined4 uStack_44;
  
  if (*(int *)(param_1 + 0x2b5c60) != 0) {
    puVar4 = (undefined8 *)
             FUN_140576e80(0x141ebae48,*(int *)(param_1 + 0x2b5c60) * 0x18 + 0x28,0x10);
    bVar3 = false;
    *puVar4 = 0;
    *(undefined4 *)(puVar4 + 1) = 0;
    *(undefined4 *)((longlong)puVar4 + 0xc) = 1;
    *(undefined4 *)(puVar4 + 2) = 0xffffffff;
    puVar4[3] = 0;
    puVar4[4] = 0;
    lVar5 = (longlong)*(int *)(param_1 + 0x2b5c60);
    if (0 < *(int *)(param_1 + 0x2b5c60)) {
      lVar6 = param_1 + 0x9290;
      do {
        if (*(char *)(lVar6 + 0x2a6c) != '\0') {
          if (*(char *)(lVar6 + 0x2a6d) == '\0') {
            iVar2 = *(int *)((longlong)puVar4 + 4);
            bVar3 = true;
            puVar1 = puVar4 + (longlong)iVar2 * 3 + 5;
            *(undefined4 *)puVar1 = 0;
            *(undefined4 *)((longlong)puVar1 + 4) = uStack_44;
            *(undefined4 *)(puVar1 + 1) = 0x404dadf0;
            *(undefined4 *)((longlong)puVar1 + 0xc) = 1;
            puVar4[(longlong)iVar2 * 3 + 7] = lVar6;
            *(int *)((longlong)puVar4 + 4) = *(int *)((longlong)puVar4 + 4) + 1;
          }
          else {
            FUN_1404da510(param_1,lVar6);
          }
        }
        lVar6 = lVar6 + 0x2b20;
        lVar5 = lVar5 + -1;
      } while (lVar5 != 0);
      if (bVar3) {
        FUN_1404dac80(param_1,puVar4);
        FUN_1405764b0(param_2,puVar4);
      }
    }
  }
  return;
}

