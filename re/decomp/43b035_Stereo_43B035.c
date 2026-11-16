// Stereo_43B035 @ 14043b035

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void Stereo_43B035(void)

{
  char *pcVar1;
  float *pfVar2;
  char cVar3;
  undefined4 *puVar4;
  longlong lVar5;
  undefined8 uVar6;
  undefined8 uVar7;
  undefined8 uVar8;
  longlong *plVar9;
  longlong lVar10;
  undefined1 (*pauVar11) [16];
  int iVar12;
  uint uVar13;
  longlong lVar14;
  ulonglong uVar15;
  longlong unaff_RBP;
  longlong unaff_RSI;
  uint uVar16;
  longlong unaff_R14;
  undefined1 auVar17 [16];
  undefined1 auVar18 [16];
  float fVar19;
  float fVar21;
  float fVar22;
  undefined1 auVar20 [16];
  float fVar23;
  float fVar24;
  float fVar25;
  float fVar26;
  float fVar27;
  undefined1 auVar28 [16];
  float unaff_XMM7_Da;
  float unaff_XMM8_Da;
  float fVar29;
  float fVar30;
  float fVar32;
  float fVar33;
  undefined1 unaff_XMM10 [16];
  undefined1 auVar31 [16];
  float fVar34;
  float unaff_XMM12_Da;
  ulonglong in_stack_00000020;
  longlong in_stack_00000030;
  undefined8 in_stack_00000038;
  uint in_stack_00000040;
  uint uStack0000000000000044;
  undefined8 in_stack_00000048;
  float in_stack_00000050;
  float fStack0000000000000054;
  undefined4 in_stack_00000058;
  undefined4 uStack000000000000005c;
  longlong in_stack_00000060;
  undefined4 in_stack_00000068;
  undefined4 uStack000000000000006c;
  undefined8 in_stack_00000078;
  
  plVar9 = (longlong *)func_0x0001404093c0();
  lVar10 = (**(code **)(*plVar9 + 0x118))(plVar9);
  if (*(int *)(lVar10 + 0xbc) == 2) {
    iVar12 = 0;
    if (*(char *)(unaff_RSI + 0x68) != '\0') {
      iVar12 = *(int *)(unaff_RSI + 100);
    }
    in_stack_00000020 = 0;
    in_stack_00000030 =
         (ulonglong)
         (uint)((*(int *)(unaff_RSI + 0x60) + iVar12) *
               *(int *)(*(longlong *)(unaff_R14 + 8) + 0x20)) +
         *(longlong *)(*(longlong *)(unaff_R14 + 8) + 0x10);
    (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0x170))
              (*(longlong **)(unaff_RSI + 0x48),1,&stack0x00000030,1,0);
  }
  if (*(char *)(unaff_RBP + 0xa0) == '\0') {
    pcVar1 = (char *)(unaff_RBP + 0xa8);
    cVar3 = *pcVar1;
    *pcVar1 = -*pcVar1;
    uVar13 = 4 - (cVar3 != '\0');
  }
  else if (*(char *)(unaff_RSI + 0xaa) == '\0') {
    uVar13 = 2;
  }
  else {
    uVar13 = (uint)(*(char *)(lVar10 + 0xd1) == '\0');
  }
  puVar4 = *(undefined4 **)(unaff_RBP + 0x98);
  if ((float)puVar4[3] != 1.0) {
    uVar13 = uVar13 + 5;
  }
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 200))
            (*(longlong **)(unaff_RSI + 0x48),
             *(undefined8 *)(unaff_RSI + 0xc0 + (ulonglong)uVar13 * 8));
  plVar9 = (longlong *)func_0x000140409550();
  pauVar11 = (undefined1 (*) [16])(**(code **)(*plVar9 + 0xa0))(plVar9);
  plVar9 = *(longlong **)(unaff_RSI + 0x48);
  uVar6 = *(undefined8 *)pauVar11[2];
  uVar7 = *(undefined8 *)(pauVar11[2] + 8);
  uVar8 = *(undefined8 *)(pauVar11[1] + 8);
  auVar31 = *pauVar11;
  in_stack_00000048 = 0;
  *(undefined8 *)(unaff_RBP + -0x80) = *(undefined8 *)pauVar11[1];
  *(undefined8 *)(unaff_RBP + -0x78) = uVar8;
  in_stack_00000058 = 0;
  uStack000000000000005c = 0x3f800000;
  *(undefined8 *)(unaff_RBP + -0x70) = uVar6;
  *(undefined8 *)(unaff_RBP + -0x68) = uVar7;
  uVar16 = auVar31._8_4_;
  in_stack_00000050 = (float)(auVar31._8_8_ & 0xffffffff);
  fStack0000000000000054 = (float)(auVar31._8_8_ >> 0x20);
  (**(code **)(*plVar9 + 0xa8))(plVar9,1,&stack0x00000048);
  in_stack_00000038 = 0;
  uVar13 = auVar31._12_4_;
  in_stack_00000040 = uVar16;
  uStack0000000000000044 = uVar13;
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0xb0))
            (*(longlong **)(unaff_RSI + 0x48),1,&stack0x00000038);
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0xa0))(*(longlong **)(unaff_RSI + 0x48),5);
  auVar18 = _DAT_14139cb20;
  fVar29 = unaff_XMM12_Da + *(float *)(unaff_RBP + 0x90);
  auVar17._4_4_ = uVar16;
  auVar17._0_4_ = uVar16;
  auVar17._8_4_ = uVar16;
  auVar17._12_4_ = uVar16;
  in_stack_00000078 = 0;
  *(undefined8 *)(unaff_RBP + -0x78) = 0x3f800000;
  *(undefined4 *)(unaff_RBP + -0x68) = 0;
  *(undefined4 *)(unaff_RBP + -100) = 0x3f800000;
  auVar20._4_4_ = uVar13;
  auVar20._0_4_ = uVar13;
  auVar20._8_4_ = uVar13;
  auVar20._12_4_ = uVar13;
  auVar17 = auVar18 & auVar17;
  *(undefined4 *)(unaff_RBP + -0x58) = 0x3f800000;
  *(undefined4 *)(unaff_RBP + -0x54) = 0x3f800000;
  auVar18 = auVar18 & auVar20;
  fVar24 = (float)(uVar16 >> 8) * 256.0 + (float)auVar17._0_4_;
  fVar25 = (float)(uVar16 >> 8) * 256.0 + (float)auVar17._4_4_;
  fVar26 = (float)(uVar16 >> 8) * 256.0 + (float)auVar17._8_4_;
  fVar27 = (float)(uVar16 >> 8) * 256.0 + (float)auVar17._12_4_;
  auVar31._4_4_ = fVar25;
  auVar31._0_4_ = fVar24;
  auVar31._8_4_ = fVar26;
  auVar31._12_4_ = fVar27;
  auVar31 = rcpps(unaff_XMM10,auVar31);
  auVar28._0_4_ = (float)(uVar13 >> 8) * 256.0 + (float)auVar18._0_4_;
  auVar28._4_4_ = (float)(uVar13 >> 8) * 256.0 + (float)auVar18._4_4_;
  auVar28._8_4_ = (float)(uVar13 >> 8) * 256.0 + (float)auVar18._8_4_;
  auVar28._12_4_ = (float)(uVar13 >> 8) * 256.0 + (float)auVar18._12_4_;
  fVar30 = auVar31._0_4_;
  fVar32 = auVar31._4_4_;
  fVar33 = auVar31._8_4_;
  fVar34 = auVar31._12_4_;
  auVar31 = rcpps(auVar20,auVar28);
  lVar10 = *(longlong *)(unaff_R14 + 0x38);
  lVar14 = (ulonglong)*(uint *)(unaff_R14 + 0x30) * 0x20;
  lVar5 = *(longlong *)(lVar14 + 0x18 + lVar10);
  uVar15 = *(longlong *)(lVar14 + 8 + lVar10) + 0xfU & 0xfffffffffffffff0;
  *(ulonglong *)(lVar14 + 8 + lVar10) = uVar15 + 0x40;
  fVar19 = auVar31._0_4_;
  fVar21 = auVar31._4_4_;
  fVar22 = auVar31._8_4_;
  fVar23 = auVar31._12_4_;
  fVar30 = ((fVar30 + fVar30) - fVar30 * fVar30 * fVar24) * unaff_XMM8_Da;
  fVar32 = ((fVar32 + fVar32) - fVar32 * fVar32 * fVar25) * (unaff_XMM7_Da + unaff_XMM8_Da);
  fVar33 = ((fVar33 + fVar33) - fVar33 * fVar33 * fVar26) * unaff_XMM8_Da;
  fVar27 = ((fVar34 + fVar34) - fVar34 * fVar34 * fVar27) * (unaff_XMM7_Da + unaff_XMM8_Da);
  fVar24 = *(float *)(unaff_RBP + -0x78);
  fVar25 = *(float *)(unaff_RBP + -0x74);
  fVar19 = ((fVar19 + fVar19) - fVar19 * fVar19 * auVar28._0_4_) * unaff_XMM12_Da;
  fVar26 = ((fVar21 + fVar21) - fVar21 * fVar21 * auVar28._4_4_) * unaff_XMM12_Da;
  fVar22 = ((fVar22 + fVar22) - fVar22 * fVar22 * auVar28._8_4_) * fVar29;
  fVar29 = ((fVar23 + fVar23) - fVar23 * fVar23 * auVar28._12_4_) * fVar29;
  pfVar2 = (float *)(uVar15 + lVar5);
  *pfVar2 = (fVar30 + fVar30) - 1.0;
  pfVar2[1] = 1.0 - (fVar19 + fVar19);
  pfVar2[2] = 0.0;
  pfVar2[3] = 0.0;
  fVar19 = *(float *)(unaff_RBP + -0x68);
  fVar21 = *(float *)(unaff_RBP + -100);
  pfVar2 = (float *)(uVar15 + 0x10 + lVar5);
  *pfVar2 = (fVar32 + fVar32) - 1.0;
  pfVar2[1] = 1.0 - (fVar26 + fVar26);
  pfVar2[2] = fVar24;
  pfVar2[3] = fVar25;
  fVar24 = *(float *)(unaff_RBP + -0x58);
  fVar25 = *(float *)(unaff_RBP + -0x54);
  pfVar2 = (float *)(uVar15 + 0x20 + lVar5);
  *pfVar2 = (fVar33 + fVar33) - 1.0;
  pfVar2[1] = 1.0 - (fVar22 + fVar22);
  pfVar2[2] = fVar19;
  pfVar2[3] = fVar21;
  pfVar2 = (float *)(uVar15 + 0x30 + lVar5);
  *pfVar2 = (fVar27 + fVar27) - 1.0;
  pfVar2[1] = 1.0 - (fVar29 + fVar29);
  pfVar2[2] = fVar24;
  pfVar2[3] = fVar25;
  in_stack_00000060 =
       (**(code **)(**(longlong **)
                      ((ulonglong)*(uint *)(unaff_R14 + 0x30) * 0x20 +
                      *(longlong *)(unaff_R14 + 0x38)) + 0x58))();
  in_stack_00000060 = in_stack_00000060 + uVar15;
  in_stack_00000068 = 0x40;
  uStack000000000000006c = 0x10;
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0x160))
            (*(longlong **)(unaff_RSI + 0x48),0,1,&stack0x00000060);
  lVar10 = (ulonglong)*(uint *)(unaff_R14 + 0x30) * 0x20 + *(longlong *)(unaff_R14 + 0x38);
  uVar15 = *(longlong *)(lVar10 + 8) + 0xffU & 0xffffffffffffff00;
  *(ulonglong *)(lVar10 + 8) = uVar15 + 0x10;
  if (*(char *)(unaff_RBP + 0xa0) == '\0') {
    *(undefined4 *)(uVar15 + lVar5) = *puVar4;
    *(undefined4 *)(uVar15 + 4 + lVar5) = puVar4[1];
    *(undefined4 *)(uVar15 + 8 + lVar5) = puVar4[2];
    *(undefined4 *)(uVar15 + 0xc + lVar5) = puVar4[3];
    goto LAB_14043b47e;
  }
  if (*(char *)(unaff_RSI + 0x68) == '\0') {
LAB_14043b426:
    iVar12 = 0;
  }
  else {
    plVar9 = (longlong *)func_0x0001404093c0();
    lVar10 = (**(code **)(*plVar9 + 0x118))(plVar9);
    iVar12 = 1;
    if (*(int *)(lVar10 + 0xbc) == 0) goto LAB_14043b426;
  }
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0x100))
            (*(longlong **)(unaff_RSI + 0x48),1,
             (ulonglong)(uint)(iVar12 * *(int *)(*(longlong *)(unaff_R14 + 0x18) + 0x20)) +
             *(longlong *)(*(longlong *)(unaff_R14 + 0x18) + 0x18));
  if (*(char *)(unaff_RSI + 0xaa) != '\0') {
    uVar6 = *(undefined8 *)(unaff_RSI + 0xb4);
    *(undefined8 *)(uVar15 + lVar5) = *(undefined8 *)(unaff_RSI + 0xac);
    ((undefined8 *)(uVar15 + lVar5))[1] = uVar6;
  }
LAB_14043b47e:
  lVar10 = (**(code **)(**(longlong **)
                          ((ulonglong)*(uint *)(unaff_R14 + 0x30) * 0x20 +
                          *(longlong *)(unaff_R14 + 0x38)) + 0x58))();
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0x130))
            (*(longlong **)(unaff_RSI + 0x48),0,lVar10 + uVar15);
  (**(code **)(**(longlong **)(unaff_RSI + 0x48) + 0x60))
            (*(longlong **)(unaff_RSI + 0x48),4,1,0,in_stack_00000020 & 0xffffffff00000000);
  FUN_140d199e0(*(ulonglong *)(unaff_RBP + -0x50) ^ (ulonglong)&stack0x00000000);
  return;
}

