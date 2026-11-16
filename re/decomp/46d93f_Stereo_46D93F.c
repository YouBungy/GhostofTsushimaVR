// Stereo_46D93F @ 14046d93f

void Stereo_46D93F(void)

{
  uint uVar1;
  int iVar2;
  char cVar3;
  int iVar4;
  longlong *plVar5;
  longlong lVar6;
  char unaff_BL;
  uint uVar7;
  ulonglong uVar8;
  char unaff_SIL;
  ulonglong uVar9;
  longlong unaff_RDI;
  char unaff_R15B;
  float fVar10;
  float fVar11;
  float fVar12;
  float unaff_XMM7_Da;
  float unaff_XMM8_Da;
  float unaff_XMM10_Da;
  float unaff_XMM11_Da;
  float unaff_XMM12_Da;
  float fVar13;
  float unaff_XMM15_Da;
  char in_stack_00000130;
  char in_stack_00000138;
  
  plVar5 = (longlong *)func_0x0001404093c0();
  lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
  if ((*(int *)(lVar6 + 0xbc) == 3) && (unaff_BL == '\0')) {
    unaff_XMM11_Da = 0.0;
    unaff_XMM10_Da = 0.0;
    unaff_XMM7_Da = (float)*(uint *)(unaff_RDI + 0x1c0);
    unaff_XMM8_Da = (float)*(uint *)(unaff_RDI + 0x1c4);
  }
  if (unaff_R15B == '\0') {
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x148))(plVar5,in_stack_00000130);
  }
  if (unaff_BL != '\0') {
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x68))(plVar5,unaff_R15B);
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x60))(plVar5,0);
    uVar7 = *(uint *)(unaff_RDI + 0x160);
    uVar1 = *(uint *)(unaff_RDI + 0x164);
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x50))(plVar5,0,0,(float)uVar7,(float)uVar1);
    goto LAB_14046e03f;
  }
  plVar5 = (longlong *)func_0x0001404093c0();
  lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
  if (*(int *)(lVar6 + 0xbc) == 3) {
    plVar5 = (longlong *)func_0x0001404093c0();
    lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
    if (*(char *)(lVar6 + 0xd0) == '\0') {
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x58))
                (plVar5,unaff_XMM10_Da,unaff_XMM11_Da,unaff_XMM7_Da,unaff_XMM8_Da);
      goto LAB_14046e03f;
    }
  }
  plVar5 = (longlong *)func_0x0001404093c0();
  lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
  if ((*(int *)(lVar6 + 0xbc) == 3) && (unaff_SIL == '\0')) {
    if (unaff_R15B != '\0') {
      fVar11 = unaff_XMM7_Da / unaff_XMM8_Da;
      if (fVar11 < 0.9) {
        unaff_XMM11_Da = (0.5 - fVar11 * 0.5555556) * unaff_XMM8_Da;
        unaff_XMM8_Da = unaff_XMM7_Da * 1.1111112;
      }
      else {
        unaff_XMM10_Da = (0.5 - 0.45 / fVar11) * unaff_XMM7_Da;
        unaff_XMM7_Da = unaff_XMM8_Da * 0.9;
      }
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x50))
                (plVar5,unaff_XMM10_Da,unaff_XMM11_Da,unaff_XMM7_Da,unaff_XMM8_Da);
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x58))(plVar5,0,0,unaff_XMM10_Da);
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x58))
                (plVar5,*plVar5,0,unaff_XMM15_Da - (unaff_XMM7_Da + unaff_XMM10_Da));
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x58))(plVar5,unaff_XMM10_Da,0,unaff_XMM7_Da,unaff_XMM11_Da);
      plVar5 = (longlong *)func_0x0001404093f0();
      (**(code **)(*plVar5 + 0x58))
                (plVar5,unaff_XMM10_Da,unaff_XMM8_Da + unaff_XMM11_Da,unaff_XMM7_Da,
                 unaff_XMM12_Da - (unaff_XMM8_Da + unaff_XMM11_Da));
      goto LAB_14046e0bf;
    }
  }
  else {
    plVar5 = (longlong *)func_0x0001404093c0();
    lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
    if (*(int *)(lVar6 + 0xbc) != 1) {
      plVar5 = (longlong *)func_0x0001404093c0();
      lVar6 = (**(code **)(*plVar5 + 0x118))(plVar5);
      if (*(int *)(lVar6 + 0xbc) != 3) {
        plVar5 = (longlong *)func_0x0001404093f0();
        (**(code **)(*plVar5 + 0x60))(plVar5,0);
        plVar5 = (longlong *)func_0x0001404093f0();
        (**(code **)(*plVar5 + 0x68))(plVar5,unaff_R15B);
        if (in_stack_00000130 == '\0') {
          plVar5 = (longlong *)func_0x0001404093f0();
          (**(code **)(*plVar5 + 0x50))
                    (plVar5,unaff_XMM10_Da,unaff_XMM11_Da,unaff_XMM7_Da,unaff_XMM8_Da);
        }
        plVar5 = (longlong *)func_0x0001404093f0();
        (**(code **)(*plVar5 + 0x58))(plVar5,0,0,unaff_XMM10_Da);
        plVar5 = (longlong *)func_0x0001404093f0();
        fVar11 = unaff_XMM7_Da + unaff_XMM10_Da;
        (**(code **)(*plVar5 + 0x58))(plVar5,fVar11,0,unaff_XMM15_Da - fVar11);
        plVar5 = (longlong *)func_0x0001404093f0();
        (**(code **)(*plVar5 + 0x58))(plVar5,unaff_XMM10_Da,0,unaff_XMM7_Da,unaff_XMM11_Da);
        plVar5 = (longlong *)func_0x0001404093f0();
        fVar13 = unaff_XMM8_Da + unaff_XMM11_Da;
        (**(code **)(*plVar5 + 0x58))
                  (plVar5,unaff_XMM10_Da,fVar13,unaff_XMM7_Da,unaff_XMM12_Da - fVar13);
        if (in_stack_00000138 == '\0') {
          iVar4 = GetTickCount();
          iVar2 = *(int *)(unaff_RDI + 0x26c);
          uVar8 = 0;
          *(int *)(unaff_RDI + 0x26c) = iVar4;
          fVar12 = (float)(uint)(iVar4 - iVar2) * *(float *)(unaff_RDI + 0x280) * 0.001;
          if (*(char *)(unaff_RDI + 0x270) == '\0') {
            fVar12 = *(float *)(unaff_RDI + 0x27c) - fVar12;
            *(float *)(unaff_RDI + 0x27c) = fVar12;
            if (fVar12 < 0.0) {
              *(undefined4 *)(unaff_RDI + 0x27c) = 0;
            }
          }
          else {
            fVar12 = *(float *)(unaff_RDI + 0x27c) + fVar12;
            *(float *)(unaff_RDI + 0x27c) = fVar12;
            if (1.0 < fVar12) {
              *(undefined4 *)(unaff_RDI + 0x27c) = 0x3f800000;
            }
          }
          if (*(float *)(unaff_RDI + 0x27c) != 0.0) {
            if (*(char *)(unaff_RDI + 0x271) == '\0') {
              fVar12 = *(float *)(unaff_RDI + 0x208);
              fVar10 = *(float *)(unaff_RDI + 0x274);
              if (fVar12 < fVar10) {
LAB_14046de84:
                plVar5 = (longlong *)func_0x0001404093f0();
                (**(code **)(*plVar5 + 0x58))(plVar5,0,0);
                plVar5 = (longlong *)func_0x0001404093f0();
                fVar13 = fVar13 - ((1.0 - fVar12 / fVar10) * unaff_XMM8_Da + 1.0) * 0.5;
                fVar11 = 0.0;
              }
              else {
                fVar10 = *(float *)(unaff_RDI + 0x278);
                if (fVar12 <= *(float *)(unaff_RDI + 0x278)) {
                  fVar10 = fVar12;
                }
                if (fVar12 < fVar10) goto LAB_14046de84;
                if (fVar12 <= fVar10) goto LAB_14046df7e;
                fVar13 = ((1.0 - fVar10 / fVar12) * unaff_XMM7_Da + 1.0) * 0.5;
                plVar5 = (longlong *)func_0x0001404093f0();
                (**(code **)(*plVar5 + 0x58))(plVar5,0,0,fVar13 + unaff_XMM10_Da);
                plVar5 = (longlong *)func_0x0001404093f0();
                fVar11 = fVar11 - fVar13;
                fVar13 = 0.0;
              }
              (**(code **)(*plVar5 + 0x58))(plVar5,fVar11,fVar13);
            }
LAB_14046df7e:
            lVar6 = *(longlong *)(unaff_RDI + 0x240) - *(longlong *)(unaff_RDI + 0x238);
            lVar6 = lVar6 / 6 + (lVar6 >> 0x3f);
            iVar2 = (int)(lVar6 >> 3);
            iVar4 = (int)(lVar6 >> 0x3f);
            uVar9 = uVar8;
            if (iVar2 != iVar4) {
              do {
                if ((int)uVar8 != *(int *)(unaff_RDI + 0x218)) {
                  lVar6 = *(longlong *)(unaff_RDI + 0x238);
                  plVar5 = (longlong *)func_0x0001404093f0();
                  (**(code **)(*plVar5 + 0x58))
                            (plVar5,(float)*(uint *)(uVar9 + lVar6),
                             (float)*(uint *)(uVar9 + 4 + lVar6),(float)*(uint *)(uVar9 + 8 + lVar6)
                             ,(float)*(uint *)(uVar9 + 0xc + lVar6));
                }
                uVar7 = (int)uVar8 + 1;
                uVar8 = (ulonglong)uVar7;
                uVar9 = uVar9 + 0x30;
              } while (uVar7 < (uint)(iVar2 - iVar4));
            }
          }
        }
LAB_14046e03f:
        if (unaff_R15B != '\0') goto LAB_14046e0bf;
        goto LAB_14046e0a9;
      }
    }
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x68))(plVar5,unaff_R15B);
    plVar5 = (longlong *)func_0x0001404093f0();
    (**(code **)(*plVar5 + 0x60))(plVar5,0);
    plVar5 = (longlong *)func_0x0001404093f0();
    if (unaff_R15B != '\0') {
      (**(code **)(*plVar5 + 0x50))(plVar5,unaff_XMM7_Da * 0.5 + unaff_XMM10_Da);
      goto LAB_14046e0bf;
    }
    (**(code **)(*plVar5 + 0x50))
              (plVar5,unaff_XMM10_Da,unaff_XMM11_Da,unaff_XMM7_Da * 0.5,unaff_XMM8_Da);
  }
LAB_14046e0a9:
  plVar5 = (longlong *)func_0x0001404093c0();
  cVar3 = (**(code **)(*plVar5 + 0x1e8))(plVar5);
  if (cVar3 != '\0') {
    return;
  }
LAB_14046e0bf:
  plVar5 = (longlong *)func_0x0001404093f0();
  (**(code **)(*plVar5 + 0x150))(plVar5,in_stack_00000130);
  return;
}

