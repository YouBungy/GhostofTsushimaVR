// Rnd_AddView_787AE0 @ 140787ae0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Rnd_AddView_787AE0(longlong param_1,longlong param_2,longlong param_3)

{
  longlong *plVar1;
  undefined8 *puVar2;
  uint uVar3;
  undefined8 *puVar4;
  longlong lVar5;
  char cVar6;
  uint uVar7;
  ulonglong uVar8;
  uint uVar9;
  int iVar10;
  longlong unaff_GS_OFFSET;
  undefined4 uStack_34;
  
  lVar5 = *(longlong *)(unaff_GS_OFFSET + 0x58);
  plVar1 = (longlong *)(param_3 + 0x730);
  *(undefined8 *)(param_3 + 0x738) = 0;
  *(undefined8 *)(param_3 + 0x740) = 0;
  *(undefined8 *)(param_3 + 0x748) = 0;
  *(undefined8 *)(param_3 + 0x750) = 0;
  *(undefined8 *)(param_3 + 0x758) = 0;
  *(longlong *)(param_3 + 0x738) = param_1;
  uVar8 = (ulonglong)__tls_index;
  *plVar1 = param_2;
  *(longlong *)(param_3 + 0x740) = param_3;
  uVar9 = 0;
  *(undefined4 *)(param_3 + 0x748) = 0;
  if ((*(int *)(*(longlong *)(lVar5 + uVar8 * 8) + 0x15c) < _DAT_1434a6180) &&
     (FUN_140d1a390(&DAT_1434a6180), _DAT_1434a6180 == -1)) {
    _DAT_1434a617c = _DAT_141ebae44;
    FUN_140d1a330(&DAT_1434a6180);
  }
  uVar3 = *(uint *)(param_2 + 0x20);
  if ((int)_DAT_1434a617c < (int)*(uint *)(param_2 + 0x20)) {
    uVar3 = _DAT_1434a617c;
  }
  if (uVar3 == 0) {
    return;
  }
  puVar4 = (undefined8 *)FUN_140576e80(0x141ebae48,uVar3 * 0x18 + 0x28,0x10);
  *puVar4 = 0;
  *(undefined4 *)(puVar4 + 1) = 0;
  *(undefined4 *)((longlong)puVar4 + 0xc) = 1;
  *(undefined4 *)(puVar4 + 2) = 0xffffffff;
  puVar4[3] = 0;
  puVar4[4] = 0;
  uVar8 = (ulonglong)uVar3;
  if (0 < (int)uVar3) {
    do {
      iVar10 = *(int *)((longlong)puVar4 + 4);
      puVar2 = puVar4 + (longlong)iVar10 * 3 + 5;
      *(undefined4 *)puVar2 = 0;
      *(undefined4 *)((longlong)puVar2 + 4) = uStack_34;
      *(undefined4 *)(puVar2 + 1) = 0x40783f20;
      *(undefined4 *)((longlong)puVar2 + 0xc) = 1;
      puVar4[(longlong)iVar10 * 3 + 7] = plVar1;
      *(int *)((longlong)puVar4 + 4) = *(int *)((longlong)puVar4 + 4) + 1;
      uVar8 = uVar8 - 1;
    } while (uVar8 != 0);
  }
  lVar5 = func_0x0001409b6ac0(param_3);
  iVar10 = *(int *)(param_3 + 0x758);
  *(int *)(param_3 + 0x758) = iVar10 + 1;
  plVar1[(longlong)iVar10 + 4] = lVar5;
  func_0x000140576af0(lVar5,(ulonglong)uVar3);
  *(uint *)(param_1 + 0x3060) = *(int *)(param_1 + 0x3060) + uVar3;
  uVar7 = *(uint *)(param_1 + 0x3070);
  uVar3 = uVar7 + 1;
  if ((int)uVar3 <= *(int *)(param_1 + 0x307c)) goto LAB_140787cd2;
  if ((int)uVar3 < 0x200) {
    if (uVar3 != 0) {
      if (uVar7 == 0) {
LAB_140787c68:
        cVar6 = '\0';
      }
      else {
        iVar10 = 0x1f;
        if (uVar7 != 0) {
          for (; uVar7 >> iVar10 == 0; iVar10 = iVar10 + -1) {
          }
        }
        if (uVar7 == 0) goto LAB_140787c68;
        cVar6 = '\x1f' - (char)iVar10;
      }
      uVar9 = 1 << (0x20U - cVar6 & 0x1f);
    }
    if ((int)uVar9 < 8) {
      uVar9 = 8;
    }
  }
  else {
    if (uVar3 == 0) {
LAB_140787c99:
      cVar6 = '\0';
    }
    else {
      iVar10 = 0x1f;
      if (uVar3 != 0) {
        for (; uVar3 >> iVar10 == 0; iVar10 = iVar10 + -1) {
        }
      }
      if (uVar3 == 0) goto LAB_140787c99;
      cVar6 = '\x1f' - (char)iVar10;
    }
    iVar10 = 1 << (0x1fU - cVar6 & 0x1f);
    uVar9 = ((int)(iVar10 + (iVar10 >> 0x1f & 3U)) >> 2) - 1;
    uVar9 = uVar9 + uVar3 & ~uVar9;
  }
  FUN_1404d3ef0((longlong *)(param_1 + 0x3068),uVar9);
  uVar7 = *(uint *)(param_1 + 0x3070);
LAB_140787cd2:
  *(undefined8 **)(*(longlong *)(param_1 + 0x3068) + (longlong)(int)uVar7 * 8) = puVar4;
  *(int *)(param_1 + 0x3070) = *(int *)(param_1 + 0x3070) + 1;
  FUN_1405764b0(param_1 + 0x2f28,puVar4);
  return;
}

