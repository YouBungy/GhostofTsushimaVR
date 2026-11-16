// Frame_59FA60 @ 14059fa60

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Frame_59FA60(longlong param_1)

{
  longlong *plVar1;
  int iVar2;
  int iVar3;
  undefined8 uVar4;
  longlong *plVar5;
  longlong lVar6;
  ulonglong uVar7;
  ulonglong uVar8;
  undefined4 *puVar9;
  ulonglong uVar10;
  uint uVar11;
  undefined8 *puVar12;
  undefined8 *puVar13;
  ulonglong uVar14;
  longlong lVar15;
  longlong *plVar16;
  ulonglong uVar17;
  uint uVar18;
  uint uVar19;
  longlong unaff_GS_OFFSET;
  bool bVar20;
  undefined1 auStack_438 [32];
  longlong lStack_418;
  ulonglong auStack_410 [3];
  uint uStack_3f8;
  undefined4 uStack_3f0;
  undefined4 uStack_3ec;
  code *pcStack_3e8;
  undefined8 uStack_3e0;
  undefined1 auStack_3d8 [464];
  undefined1 auStack_208 [464];
  ulonglong uStack_38;
  
  uStack_38 = _DAT_141988190 ^ (ulonglong)auStack_438;
  lStack_418 = param_1;
  FUN_1409af920(0x1434d8ea0);
  FUN_1407b5b20(0x1434bbfa0,*(undefined8 *)(param_1 + 0x1ed70));
  if (_DAT_14339bcc0 != 0) {
    puVar12 = (undefined8 *)0x14339be38;
    puVar13 = (undefined8 *)(((longlong)_DAT_14339be98 + 0x2b) * 8 + 0x14339bce0);
    if (puVar13 != (undefined8 *)0x14339be38) {
      do {
        FUN_14062eac0(_DAT_14339bcc0,*puVar12);
        puVar12 = puVar12 + 1;
      } while (puVar12 != puVar13);
    }
  }
  puVar13 = (undefined8 *)(param_1 + 0x1ed70);
  if (*(char *)(param_1 + 0x80f09) == '\0') {
    uVar4 = FUN_1404be830();
    FUN_1404bedd0(uVar4);
    FUN_1409b2dd0(auStack_208,puVar13);
    uVar14 = 0;
    *(undefined1 *)(param_1 + 0x1ed88) = 1;
    plVar16 = (longlong *)(param_1 + 0x1ea18);
    uVar17 = uVar14;
    do {
      iVar3 = (int)uVar17;
      lVar6 = param_1;
      if (*(int *)(param_1 + 0x1ea20) <= iVar3) {
        FUN_14059c6d0(plVar16,0);
        goto LAB_14059fc1f;
      }
      uVar11 = iVar3 + 1;
      uVar17 = (ulonglong)uVar11;
      lVar15 = ((longlong *)*plVar16)[iVar3];
    } while (lVar15 == 0);
    uVar7 = uVar14;
    if (0 < iVar3) {
      *(longlong *)*plVar16 = lVar15;
      *(undefined8 *)(*plVar16 + (longlong)iVar3 * 8) = 0;
      *(undefined4 *)(lVar15 + 8) = 0;
    }
    while (uVar11 != 0xffffffff) {
      iVar3 = (int)uVar7;
      plVar1 = *(longlong **)(*plVar16 + (longlong)iVar3 * 8);
      plVar5 = (longlong *)(**(code **)(*plVar1 + 8))(plVar1);
      if ((plVar5 != (longlong *)0x0) &&
         (iVar2 = (**(code **)(*plVar5 + 0x20))(plVar5), iVar2 - 0x2dU < 0x22)) {
        (**(code **)*plVar1)(plVar1,auStack_208);
      }
      do {
        iVar2 = (int)uVar17;
        if (*(int *)(param_1 + 0x1ea20) <= iVar2) {
          FUN_14059c6d0(plVar16,iVar3 + 1);
          lVar6 = lStack_418;
          goto LAB_14059fc1f;
        }
        uVar11 = iVar2 + 1;
        uVar17 = (ulonglong)uVar11;
        lVar15 = *(longlong *)(*plVar16 + (longlong)iVar2 * 8);
      } while (lVar15 == 0);
      uVar18 = iVar3 + 1;
      uVar7 = (ulonglong)uVar18;
      lVar6 = lStack_418;
      if ((int)uVar18 < iVar2) {
        *(longlong *)(*plVar16 + 8 + (longlong)iVar3 * 8) = lVar15;
        *(undefined8 *)(*plVar16 + (longlong)iVar2 * 8) = 0;
        *(uint *)(lVar15 + 8) = uVar18;
      }
    }
LAB_14059fc1f:
    FUN_1409b4970(auStack_208);
    FUN_1409b77c0(lVar6 + 0x1ed70);
    FUN_1409e62b0(lVar6 + 0x1eab0);
    if (0 < (int)*(uint *)(lVar6 + 0x20398)) {
      uVar17 = (ulonglong)*(uint *)(lVar6 + 0x20398);
      do {
        uVar14 = uVar14 + 8;
        *(undefined1 *)(*(longlong *)(*(longlong *)(lVar6 + 0x20390) + -8 + uVar14) + 0x3b) = 0;
        uVar17 = uVar17 - 1;
      } while (uVar17 != 0);
    }
    *(undefined4 *)(lVar6 + 0x20398) = 0;
    FUN_1409b5180(lVar6 + 0x1ed70,_DAT_141a13dc0);
    _guard_check_icall(auStack_208);
    lVar6 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
    if (*(char *)(lVar6 + 0x160) == '\0') {
      func_0x000140d1a6dc();
    }
    FUN_1404bece0(*(undefined8 *)(lVar6 + 0x18));
    goto LAB_1405a0118;
  }
  _guard_check_icall(0x143376280,0x14339d390);
  FUN_140621260(0x143396840,_DAT_141a13dc0,puVar13);
  FUN_140584510(0x141ebc740,*puVar13);
  uVar4 = FUN_1404be830();
  FUN_1404bedd0(uVar4);
  FUN_1409b2dd0(auStack_3d8,puVar13);
  uVar17 = 0;
  *(undefined1 *)(param_1 + 0x1ed88) = 1;
  plVar16 = _DAT_14347acc0;
  uVar14 = uVar17;
  if ((_DAT_14347ad38 != 0) && (uVar14 = 0, *(char *)(_DAT_14347ad38 + 0x75f) != '\0')) {
    uVar14 = _DAT_14347ad38;
  }
  if (*(char *)(param_1 + 0x80f08) == '\0') {
    if (_DAT_1434bbf60 - 2U < 3) {
      plVar16 = (longlong *)(param_1 + 0x1ea18);
      uVar7 = uVar17;
      do {
        iVar3 = (int)uVar7;
        if (*(int *)(param_1 + 0x1ea20) <= iVar3) {
          FUN_14059c6d0(plVar16,0);
          uVar4 = 1;
          goto LAB_14059ff5b;
        }
        uVar11 = iVar3 + 1;
        uVar7 = (ulonglong)uVar11;
        lVar6 = ((longlong *)*plVar16)[iVar3];
      } while (lVar6 == 0);
      uVar8 = uVar17;
      if (0 < iVar3) {
        *(longlong *)*plVar16 = lVar6;
        *(undefined8 *)(*plVar16 + (longlong)iVar3 * 8) = 0;
        *(undefined4 *)(lVar6 + 8) = 0;
      }
      while (uVar11 != 0xffffffff) {
        iVar3 = (int)uVar8;
        plVar1 = *(longlong **)(*plVar16 + (longlong)iVar3 * 8);
        uVar8 = (**(code **)(*plVar1 + 8))(plVar1);
        if ((uVar8 != 0) &&
           ((*(char *)(**(longlong **)(uVar8 + 0x28) + 0xb8) == '\x13' || (uVar8 == uVar14)))) {
          (**(code **)*plVar1)(plVar1,auStack_3d8);
        }
        do {
          iVar2 = (int)uVar7;
          if (*(int *)(param_1 + 0x1ea20) <= iVar2) {
            FUN_14059c6d0(plVar16,iVar3 + 1);
            uVar4 = 1;
            goto LAB_14059ff5b;
          }
          uVar11 = iVar2 + 1;
          uVar7 = (ulonglong)uVar11;
          lVar6 = *(longlong *)(*plVar16 + (longlong)iVar2 * 8);
        } while (lVar6 == 0);
        uVar18 = iVar3 + 1;
        uVar8 = (ulonglong)uVar18;
        if ((int)uVar18 < iVar2) {
          *(longlong *)(*plVar16 + 8 + (longlong)iVar3 * 8) = lVar6;
          *(undefined8 *)(*plVar16 + (longlong)iVar2 * 8) = 0;
          *(uint *)(lVar6 + 8) = uVar18;
        }
      }
      uVar4 = 1;
      goto LAB_14059ff5b;
    }
    plVar16 = (longlong *)(param_1 + 0x1ea30);
    uVar14 = uVar17;
    do {
      iVar3 = (int)uVar14;
      if (*(int *)(param_1 + 0x1ea38) <= iVar3) {
        FUN_14059c6d0(plVar16,0);
        lVar6 = param_1;
        goto LAB_1405a032c;
      }
      uVar11 = iVar3 + 1;
      uVar14 = (ulonglong)uVar11;
      lVar15 = ((longlong *)*plVar16)[iVar3];
    } while (lVar15 == 0);
    uVar7 = uVar17;
    lVar6 = lStack_418;
    if (0 < iVar3) {
      *(longlong *)*plVar16 = lVar15;
      *(undefined8 *)(*plVar16 + (longlong)iVar3 * 8) = 0;
      *(undefined4 *)(lVar15 + 8) = 0;
    }
    while (lStack_418 = lVar6, uVar11 != 0xffffffff) {
      iVar3 = (int)uVar7;
      puVar13 = *(undefined8 **)(*plVar16 + (longlong)iVar3 * 8);
      (**(code **)*puVar13)(puVar13,auStack_3d8);
      do {
        iVar2 = (int)uVar14;
        if (*(int *)(param_1 + 0x1ea38) <= iVar2) {
          FUN_14059c6d0(plVar16,iVar3 + 1);
          lVar6 = lStack_418;
          goto LAB_1405a032c;
        }
        uVar11 = iVar2 + 1;
        uVar14 = (ulonglong)uVar11;
        lVar15 = *(longlong *)(*plVar16 + (longlong)iVar2 * 8);
      } while (lVar15 == 0);
      uVar18 = iVar3 + 1;
      uVar7 = (ulonglong)uVar18;
      lVar6 = lStack_418;
      if ((int)uVar18 < iVar2) {
        *(longlong *)(*plVar16 + 8 + (longlong)iVar3 * 8) = lVar15;
        *(undefined8 *)(*plVar16 + (longlong)iVar2 * 8) = 0;
        *(uint *)(lVar15 + 8) = uVar18;
      }
    }
LAB_1405a032c:
    FUN_140651b60(0x14339e180);
    FUN_140651b60(0x1433b3670);
    FUN_140651b60(0x14339df50);
    FUN_140651b60(0x1433b3880);
    FUN_14074a240(0x1434873d0,auStack_3d8,0);
    plVar16 = (longlong *)(lVar6 + 0x1ea18);
    uVar14 = uVar17;
    do {
      iVar3 = (int)uVar14;
      if (*(int *)(lVar6 + 0x1ea20) <= iVar3) {
        FUN_14059c6d0(plVar16,0);
        lVar15 = lVar6;
        goto LAB_14059ff71;
      }
      uVar11 = iVar3 + 1;
      uVar14 = (ulonglong)uVar11;
      lVar15 = ((longlong *)*plVar16)[iVar3];
    } while (lVar15 == 0);
    uVar7 = uVar17;
    if (0 < iVar3) {
      *(longlong *)*plVar16 = lVar15;
      *(undefined8 *)(*plVar16 + (longlong)iVar3 * 8) = 0;
      *(undefined4 *)(lVar15 + 8) = 0;
    }
    while (lVar15 = lStack_418, uVar11 != 0xffffffff) {
      iVar3 = (int)uVar7;
      puVar13 = *(undefined8 **)(*plVar16 + (longlong)iVar3 * 8);
      (**(code **)*puVar13)(puVar13,auStack_3d8);
      do {
        iVar2 = (int)uVar14;
        if (*(int *)(lVar6 + 0x1ea20) <= iVar2) {
          FUN_14059c6d0(plVar16,iVar3 + 1);
          lVar15 = lStack_418;
          goto LAB_14059ff71;
        }
        uVar11 = iVar2 + 1;
        uVar14 = (ulonglong)uVar11;
        lVar15 = *(longlong *)(*plVar16 + (longlong)iVar2 * 8);
      } while (lVar15 == 0);
      uVar18 = iVar3 + 1;
      uVar7 = (ulonglong)uVar18;
      if ((int)uVar18 < iVar2) {
        *(longlong *)(*plVar16 + 8 + (longlong)iVar3 * 8) = lVar15;
        *(undefined8 *)(*plVar16 + (longlong)iVar2 * 8) = 0;
        *(uint *)(lVar15 + 8) = uVar18;
      }
    }
  }
  else {
    bVar20 = uVar14 != 0;
    if (bVar20) {
      auStack_410[0] = uVar14;
    }
    uStack_3f8 = (uint)bVar20;
    uVar11 = (uint)bVar20;
    if ((((_DAT_14347acc0 == (longlong *)0x0) ||
         (iVar3 = (**(code **)(*_DAT_14347acc0 + 0x20))(_DAT_14347acc0), 2 < iVar3 - 0x2eU)) ||
        ((char)plVar16[0x102] == '\0')) ||
       ((_DAT_14347ad88 == 0 || ((*(byte *)(_DAT_14347ad88 + 0xe2) & 4) == 0)))) {
      if ((_DAT_14347ad78 != 0) &&
         (((*(byte *)(_DAT_14347ad78 + 0xe2) & 4) != 0 &&
          (*(char *)(_DAT_14347ad78 + 0x75f) != '\0')))) {
        lVar6 = (longlong)(int)uVar11;
        uVar11 = uVar11 + 1;
        auStack_410[lVar6] = _DAT_14347ad78;
        uStack_3f8 = uVar11;
      }
    }
    else {
      iVar3 = uVar11 + 1;
      auStack_410[(int)uVar11] = (ulonglong)plVar16;
      uVar11 = uVar11 + 2;
      auStack_410[iVar3] = _DAT_14347ad88;
      uStack_3f8 = uVar11;
    }
    lVar6 = lStack_418;
    if (_DAT_14347ad80 != 0) {
      uStack_3f8 = uVar11 + 1;
      auStack_410[(int)uVar11] = _DAT_14347ad80;
      uVar11 = uStack_3f8;
    }
    if (uVar11 != 0) {
      plVar16 = (longlong *)(lStack_418 + 0x1ea18);
      uVar14 = uVar17;
      do {
        iVar3 = (int)uVar14;
        if (*(int *)(lStack_418 + 0x1ea20) <= iVar3) {
          FUN_14059c6d0(plVar16,0);
          goto LAB_14059ff55;
        }
        uVar18 = iVar3 + 1;
        uVar14 = (ulonglong)uVar18;
        lVar15 = ((longlong *)*plVar16)[iVar3];
      } while (lVar15 == 0);
      uVar7 = uVar17;
      if (0 < iVar3) {
        *(longlong *)*plVar16 = lVar15;
        *(undefined8 *)(*plVar16 + (longlong)iVar3 * 8) = 0;
        *(undefined4 *)(lVar15 + 8) = 0;
      }
      while (uVar18 != 0xffffffff) {
        iVar3 = (int)uVar7;
        plVar1 = *(longlong **)(*plVar16 + (longlong)iVar3 * 8);
        uVar7 = (**(code **)(*plVar1 + 8))(plVar1);
        if (uVar7 != 0) {
          do {
            uVar8 = uVar17;
            uVar10 = uVar17;
            if (0 < (int)uVar11) {
              do {
                if (auStack_410[uVar8] == uVar7) {
                  if ((int)uVar10 != -1) {
                    if (uVar7 != 0) {
                      (**(code **)*plVar1)(plVar1,auStack_3d8);
                    }
                    goto LAB_14059ff05;
                  }
                  break;
                }
                uVar8 = uVar8 + 1;
                uVar10 = (ulonglong)((int)uVar10 + 1);
              } while ((longlong)uVar8 < (longlong)(int)uVar11);
            }
            uVar7 = *(ulonglong *)(uVar7 + 0x38);
          } while (uVar7 != 0);
        }
LAB_14059ff05:
        do {
          iVar2 = (int)uVar14;
          if (*(int *)(lVar6 + 0x1ea20) <= iVar2) {
            FUN_14059c6d0(plVar16,iVar3 + 1);
            goto LAB_14059ff55;
          }
          uVar18 = iVar2 + 1;
          uVar14 = (ulonglong)uVar18;
          lVar15 = *(longlong *)(*plVar16 + (longlong)iVar2 * 8);
        } while (lVar15 == 0);
        uVar19 = iVar3 + 1;
        uVar7 = (ulonglong)uVar19;
        if ((int)uVar19 < iVar2) {
          *(longlong *)(*plVar16 + 8 + (longlong)iVar3 * 8) = lVar15;
          *(undefined8 *)(*plVar16 + (longlong)iVar2 * 8) = 0;
          *(uint *)(lVar15 + 8) = uVar19;
        }
      }
    }
LAB_14059ff55:
    uVar4 = 2;
LAB_14059ff5b:
    FUN_14074a240(0x1434873d0,auStack_3d8,uVar4);
    lVar15 = lStack_418;
  }
LAB_14059ff71:
  puVar13 = (undefined8 *)0x14339be38;
  FUN_1409b4970(auStack_3d8);
  _guard_check_icall(auStack_3d8);
  lVar6 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
  if (*(char *)(lVar6 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  FUN_1404bece0(*(undefined8 *)(lVar6 + 0x18));
  func_0x00014074d270(0x1434873d0);
  uVar14 = uVar17;
  uVar7 = uVar17;
  if (0 < *(int *)(lVar15 + 0x1ea98)) {
    do {
      FUN_1409b77c0(*(undefined8 *)(uVar14 + *(longlong *)(lVar15 + 0x1ea90)));
      uVar11 = (int)uVar7 + 1;
      uVar14 = uVar14 + 8;
      uVar7 = (ulonglong)uVar11;
    } while ((int)uVar11 < *(int *)(lVar15 + 0x1ea98));
  }
  puVar12 = (undefined8 *)(((longlong)_DAT_14339be98 + 0x2b) * 8 + 0x14339bce0);
  if (puVar12 != (undefined8 *)0x14339be38) {
    do {
      FUN_1409b77c0(*puVar13);
      puVar13 = puVar13 + 1;
    } while (puVar13 != puVar12);
  }
  puVar9 = (undefined4 *)(lVar15 + 0x20578);
  iVar3 = _DAT_141ebae44;
  if (0x10 < _DAT_141ebae44) {
    iVar3 = 0x10;
  }
  *(int *)(lVar15 + 0x20554) = iVar3;
  iVar3 = _DAT_141ebae44;
  if (0x10 < _DAT_141ebae44) {
    iVar3 = 0x10;
  }
  if (0 < iVar3) {
    do {
      uVar11 = (int)uVar17 + 1;
      uVar17 = (ulonglong)uVar11;
      uStack_3f0 = 0;
      pcStack_3e8 = FUN_14059eef0;
      uStack_3e0 = 0;
      *puVar9 = 0;
      puVar9[1] = uStack_3ec;
      puVar9[2] = 0x4059eef0;
      puVar9[3] = 1;
      *(undefined8 *)(puVar9 + 4) = 0;
      iVar3 = _DAT_141ebae44;
      if (0x10 < _DAT_141ebae44) {
        iVar3 = 0x10;
      }
      puVar9 = puVar9 + 6;
    } while ((int)uVar11 < iVar3);
  }
  *(undefined4 *)(lVar15 + 0x2039c) = 0;
  FUN_1405764b0(lVar15 + 0x206f8,lVar15 + 0x20550);
  FUN_14057e7e0(0x14148a530);
  FUN_140780c60(0x1434a26f0);
  FUN_1409e62b0(lVar15 + 0x1eab0);
  func_0x000140787ac0(0x1434a2bc0);
  func_0x000140779e20(0x14348cf00);
  FUN_1409b5180(lVar15 + 0x1ed70,_DAT_141a13dc0);
  FUN_1406a4860();
LAB_1405a0118:
  FUN_140d199e0(uStack_38 ^ (ulonglong)auStack_438);
  return;
}

