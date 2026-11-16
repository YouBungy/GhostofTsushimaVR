// RVSet_9E62B0 @ 1409e62b0

/* WARNING: Removing unreachable block (ram,0x000140577409) */
/* WARNING: Removing unreachable block (ram,0x000140577466) */
/* WARNING: Removing unreachable block (ram,0x00014057746d) */
/* WARNING: Removing unreachable block (ram,0x000140577477) */
/* WARNING: Removing unreachable block (ram,0x0001405774b5) */
/* WARNING: Removing unreachable block (ram,0x000140577494) */

void RVSet_9E62B0(longlong param_1)

{
  int *piVar1;
  int iVar2;
  longlong lVar3;
  undefined8 uVar4;
  int iVar5;
  undefined4 *puVar6;
  longlong lVar7;
  longlong lVar8;
  
  if (*(char *)(param_1 + 0x35) != '\0') {
    return;
  }
  *(undefined1 *)(param_1 + 0x35) = 1;
  FUN_1405773b0(0x141ebae48,param_1 + 0x1f0);
  if ((*(uint *)(param_1 + 0x148) & 0xfffffffb) != 0) {
    FUN_140eed8d0();
    iVar2 = *(int *)(param_1 + 0x154);
    if (*(int *)(param_1 + 0x158) != 0) {
      lVar8 = (longlong)iVar2 * 0x58;
      lVar7 = lVar8 + 0x141ebc250;
      do {
        if (*(longlong *)(lVar8 + 0x141ebc288) == 0) {
LAB_140577526:
          iVar5 = WaitForSingleObject(*(undefined8 *)(lVar8 + 0x141ebc2a0),0xffffffff);
          if (iVar5 == 0) {
            if (*(int *)(param_1 + 0x158) == 0) break;
          }
          else {
            _guard_check_icall(0xfffffc18);
          }
        }
        else {
          if (*(char *)(lVar8 + 0x141ebc280) == '\0') {
            *(undefined1 *)(lVar8 + 0x141ebc280) = 1;
            InitializeCriticalSection(lVar7);
            InitializeConditionVariable(lVar8 + 0x141ebc278);
          }
          EnterCriticalSection(lVar7);
          lVar3 = *(longlong *)(lVar8 + 0x141ebc288);
          if (lVar3 == 0) {
            LeaveCriticalSection(lVar7);
            goto LAB_140577526;
          }
          puVar6 = (undefined4 *)FUN_140576e10(lVar3);
          LeaveCriticalSection(lVar7);
          if (puVar6 == (undefined4 *)0x0) goto LAB_140577526;
          (**(code **)(puVar6 + 2))(*(undefined8 *)(puVar6 + 4));
          *puVar6 = 2;
          uVar4 = *(undefined8 *)((longlong)*(int *)(lVar3 + 0xc) * 0x58 + 0x141ebc2a0);
          LOCK();
          piVar1 = (int *)(lVar3 + 0x10);
          iVar5 = *piVar1;
          *piVar1 = *piVar1 + -1;
          UNLOCK();
          if (iVar5 == 1) {
            SetEvent(uVar4);
          }
        }
      } while (*(int *)(param_1 + 0x158) != 0);
    }
    lVar7 = (longlong)iVar2 * 0x58;
    lVar8 = lVar7 + 0x141ebc250;
    if (*(char *)(lVar7 + 0x141ebc280) == '\0') {
      *(undefined1 *)(lVar7 + 0x141ebc280) = 1;
      InitializeCriticalSection(lVar8);
      InitializeConditionVariable(lVar7 + 0x141ebc278);
    }
    EnterCriticalSection(lVar8);
    *(uint *)(param_1 + 0x148) = 4;
    LeaveCriticalSection(lVar8);
  }
  return;
}

