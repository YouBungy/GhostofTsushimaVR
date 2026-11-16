// NxD3D12_CreateDevice @ 14043801a

void NxD3D12_CreateDevice(undefined8 param_1,undefined4 param_2)

{
  undefined1 uVar1;
  int iVar2;
  int iVar3;
  undefined1 *in_RAX;
  longlong *plVar4;
  undefined8 uVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong *plVar8;
  undefined8 uVar9;
  undefined *puVar10;
  ulonglong uVar11;
  undefined4 *unaff_RBP;
  uint uVar12;
  undefined *puVar14;
  longlong *unaff_R14;
  bool bVar15;
  undefined1 *puStack0000000000000030;
  undefined8 in_stack_00000038;
  undefined4 *in_stack_00000040;
  undefined8 in_stack_00000048;
  undefined4 *in_stack_00000050;
  undefined8 in_stack_00000058;
  undefined4 in_stack_00000060;
  undefined8 in_stack_00000068;
  undefined4 in_stack_00000078;
  ulonglong uVar13;
  
  puStack0000000000000030 = in_RAX;
  plVar4 = (longlong *)func_0x0001404094d0();
  uVar5 = (**(code **)(*plVar4 + 0x30))(plVar4,param_2);
  plVar4 = (longlong *)func_0x000140458d00(uVar5);
  if (*(char *)(unaff_RBP + 0x1e) == '\0') {
    plVar7 = (longlong *)func_0x0001404094a0();
    puVar14 = &UNK_1410fa3f0;
    puVar10 = &UNK_1410f9ff4;
LAB_14043808e:
    (**(code **)(*plVar7 + 0x48))(plVar7,puVar10,puVar14);
  }
  else {
    lVar6 = GetProcAddress(unaff_R14[0x11],&UNK_1410fa3a0);
    if (lVar6 == 0) {
      plVar7 = (longlong *)func_0x0001404094a0();
      puVar14 = &UNK_1410fa3c0;
      puVar10 = &UNK_1410f9fac;
      goto LAB_14043808e;
    }
  }
  plVar7 = (longlong *)func_0x000140409400();
  iVar2 = (**(code **)(*plVar7 + 0xa0))(plVar7);
  if (iVar2 == 1) {
    plVar7 = (longlong *)func_0x0001404094d0();
    plVar8 = (longlong *)func_0x0001404093a0();
    lVar6 = *plVar8;
    uVar5 = (**(code **)(*plVar7 + 0x30))(plVar7,param_2);
    uVar5 = func_0x000140458d00(uVar5);
    iVar2 = (**(code **)(lVar6 + 0x90))(plVar8,uVar5,0xb000,unaff_R14 + 7);
    if (iVar2 != 0) goto LAB_140438101;
  }
  else {
LAB_140438101:
    iVar2 = (*(code *)unaff_R14[0x12])(plVar4,0xb000,&UNK_1410f4b40,unaff_R14 + 7);
  }
  bVar15 = true;
  if (iVar2 < 0) {
    plVar4 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar4 + 0x48))(plVar4,&UNK_1410fa430,&UNK_1410fa410);
  }
  else {
    uVar13 = 0;
    if ((plVar4 != (longlong *)0x0) &&
       (iVar2 = (**(code **)(*plVar4 + 0x70))(plVar4,0,0,unaff_RBP + -0x14), iVar2 == 0)) {
      plVar4 = (longlong *)func_0x0001404094a0();
      (**(code **)(*plVar4 + 0x48))
                (plVar4,&UNK_1410fa05c,&UNK_1410fa440,*(ulonglong *)(unaff_RBP + -0x14) >> 0x14);
      uVar11 = uVar13;
      if (*(ulonglong *)(unaff_RBP + -0x12) < *(ulonglong *)(unaff_RBP + -0x14)) {
        uVar11 = *(ulonglong *)(unaff_RBP + -0x14) - *(longlong *)(unaff_RBP + -0x12) >> 0x14;
      }
      plVar4 = (longlong *)func_0x0001404094a0();
      (**(code **)(*plVar4 + 0x48))(plVar4,&UNK_1410fa1fc,&UNK_1410fa458,uVar11);
    }
    plVar4 = (longlong *)func_0x0001404093c0();
    lVar6 = (**(code **)(*plVar4 + 0x330))(plVar4);
    if ((lVar6 != 0) && (iVar2 = func_0x0001404b82c1(unaff_R14[7]), iVar2 != 0)) {
      plVar4 = (longlong *)func_0x0001404094a0();
      switch(iVar2) {
      case 1:
        puVar10 = &UNK_1410f7b40;
        break;
      case 2:
        puVar10 = &UNK_1410f7b58;
        break;
      case 3:
        puVar10 = &UNK_1410f7b78;
        break;
      case 4:
        puVar10 = &UNK_1410f7b98;
        break;
      case 5:
        puVar10 = &UNK_1410f7bb8;
        break;
      case 6:
        puVar10 = &UNK_1410f7bd8;
        break;
      case 7:
        puVar10 = &UNK_1410f7c00;
        break;
      case 8:
        puVar10 = &UNK_1410f7c28;
        break;
      case 9:
        puVar10 = &UNK_1410f7c40;
        break;
      case 10:
        puVar10 = &UNK_1410f7c58;
        break;
      case 0xb:
        puVar10 = &UNK_1410f7c70;
        break;
      case 0xc:
        puVar10 = &UNK_1410f7c88;
        break;
      case 0xd:
        puVar10 = &UNK_1410f7ca0;
        break;
      case 0xe:
        puVar10 = &UNK_1410f7cb8;
        break;
      case 0xf:
        puVar10 = &UNK_1410f7cd0;
        break;
      case 0x10:
        puVar10 = &UNK_1410f7ce8;
        break;
      case 0x11:
        puVar10 = &UNK_1410f7d08;
        break;
      case 0x12:
        puVar10 = &UNK_1410f7d28;
        break;
      case 0x13:
        puVar10 = &UNK_1410f7d50;
        break;
      case 0x14:
        puVar10 = &UNK_1410f7d78;
        break;
      case 0x15:
        puVar10 = &UNK_1410f7da0;
        break;
      case 0x16:
        puVar10 = &UNK_1410f7dc0;
        break;
      case 0x17:
        puVar10 = &UNK_1410f7de0;
        break;
      case 0x18:
        puVar10 = &UNK_1410f7e00;
        break;
      case 0x19:
        puVar10 = &UNK_1410f7e20;
        break;
      case 0x1a:
        puVar10 = &UNK_1410f7e40;
        break;
      case 0x1b:
        puVar10 = &UNK_1410f7e60;
        break;
      case 0x1c:
        puVar10 = &UNK_1410f7e88;
        break;
      case 0x1d:
        puVar10 = &UNK_1410f7eb0;
        break;
      case 0x1e:
        puVar10 = &UNK_1410f7ed8;
        break;
      case 0x1f:
        puVar10 = &UNK_1410f7f00;
        break;
      case 0x20:
        puVar10 = &UNK_1410f7f20;
        break;
      case 0x21:
        puVar10 = &UNK_1410f7f48;
        break;
      case 0x22:
        puVar10 = &UNK_1410f7f70;
        break;
      case 0x23:
        puVar10 = &UNK_1410f7f98;
        break;
      case 0x24:
        puVar10 = &UNK_1410f7fc0;
        break;
      case 0x25:
        puVar10 = &UNK_1410f7fe8;
        break;
      case 0x26:
        puVar10 = &UNK_1410f8018;
        break;
      default:
        puVar10 = &UNK_1410f7b28;
      }
      (**(code **)(*plVar4 + 0x48))(plVar4,&UNK_1410fa214,&UNK_1410fa470,puVar10);
    }
    *(undefined4 *)(unaff_R14 + 0x10) = 1;
    plVar4 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar4 + 0x48))(plVar4,&UNK_1410fa2c4,&UNK_1410fa498,(int)unaff_R14[0x10]);
    uVar5 = SUB168(ZEXT816(0x40) * ZEXT416(*(uint *)(unaff_R14 + 0x10)),0);
    if (SUB168(ZEXT816(0x40) * ZEXT416(*(uint *)(unaff_R14 + 0x10)),8) != 0) {
      uVar5 = 0xffffffffffffffff;
    }
    lVar6 = FUN_1404be3a0(uVar5);
    unaff_R14[6] = lVar6;
    func_0x000140d1be3a(lVar6,0,(ulonglong)*(uint *)(unaff_R14 + 0x10) << 6);
    if ((int)unaff_R14[0x10] != 0) {
      do {
        if (!bVar15) goto LAB_140438612;
        *(undefined8 *)(unaff_RBP + -0x17) = 0;
        unaff_RBP[-0x18] = 0;
        plVar4 = (longlong *)unaff_R14[7];
        unaff_RBP[-0x15] = 1 << ((byte)uVar13 & 0x1f);
        iVar3 = (**(code **)(*plVar4 + 0x40))
                          (plVar4,unaff_RBP + -0x18,&UNK_1410fb018,uVar13 * 0x40 + unaff_R14[6]);
        iVar2 = 0;
        if (iVar3 != 0) {
          plVar4 = (longlong *)func_0x0001404093f0();
          (**(code **)(*plVar4 + 0x180))(plVar4,iVar3);
          iVar2 = iVar3;
        }
        bVar15 = iVar2 == 0;
        uVar12 = (int)uVar13 + 1;
        uVar13 = (ulonglong)uVar12;
      } while (uVar12 < *(uint *)(unaff_R14 + 0x10));
      if (iVar2 != 0) goto LAB_140438612;
    }
    *(undefined8 *)(unaff_RBP + -9) = 3;
    *(undefined4 **)(unaff_RBP + -0x1c) = unaff_RBP + -0x14;
    in_stack_00000050 = unaff_RBP + -0xc;
    unaff_RBP[-0xb] = 3;
    in_stack_00000040 = &stack0x00000060;
    unaff_RBP[-10] = 3;
    unaff_RBP[-0xc] = 0x15;
    unaff_RBP[-7] = 1;
    *(undefined8 *)(unaff_RBP + -6) = 0;
    *(undefined8 *)(unaff_RBP + -4) = 0;
    *(undefined8 *)(unaff_RBP + -2) = 0;
    *unaff_RBP = 5;
    *(undefined8 *)(unaff_RBP + -0x13) = 1;
    *(undefined8 *)(unaff_RBP + -0x11) = 0;
    unaff_RBP[-0x14] = 0;
    in_stack_00000060 = 2;
    in_stack_00000068 = 0;
    in_stack_00000078 = 5;
    unaff_RBP[-0x20] = 0;
    unaff_RBP[-0x1e] = 1;
    unaff_RBP[-0x1a] = 5;
    in_stack_00000038 = 2;
    in_stack_00000048 = 1;
    in_stack_00000058 = 0x1d;
    *(undefined8 *)(unaff_RBP + -0x18) = 0;
    (*(code *)unaff_R14[0x13])(&stack0x00000038,1,unaff_RBP + -0x18,0);
    lVar6 = *(longlong *)unaff_R14[7];
    uVar5 = (**(code **)(**(longlong **)(unaff_RBP + -0x18) + 0x20))();
    uVar9 = (**(code **)(**(longlong **)(unaff_RBP + -0x18) + 0x18))();
    iVar2 = (**(code **)(lVar6 + 0x80))
                      (unaff_R14[7],(1 << ((byte)(int)unaff_R14[0x10] & 0x1f)) + -1,uVar9,uVar5,
                       &UNK_1410fb028);
    if (-1 < iVar2) {
      plVar4 = (longlong *)func_0x000140409440();
      (**(code **)(*plVar4 + 0x90))(plVar4,unaff_R14[7]);
      goto LAB_140438641;
    }
    plVar4 = (longlong *)func_0x0001404094a0();
    (**(code **)(*plVar4 + 0x48))(plVar4,&UNK_1410fa778,&UNK_1410fa748);
    plVar4 = (longlong *)func_0x000140409440();
    (**(code **)(*plVar4 + 0x90))(plVar4,unaff_R14[7]);
  }
LAB_140438612:
  FUN_14043a3f0();
  (**(code **)(*unaff_R14 + 0x10))();
LAB_140438641:
  plVar4 = (longlong *)func_0x0001404093c0();
  plVar4 = (longlong *)(**(code **)(*plVar4 + 0xa0))(plVar4);
  uVar1 = (**(code **)(*plVar4 + 0x10))(plVar4,2);
  *puStack0000000000000030 = uVar1;
  FUN_140d199e0(*(ulonglong *)(unaff_RBP + 2) ^ (ulonglong)&stack0x00000000);
  return;
}

