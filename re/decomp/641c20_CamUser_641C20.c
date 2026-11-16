// CamUser_641C20 @ 140641c20

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void CamUser_641C20(longlong *param_1)

{
  longlong lVar1;
  uint *puVar2;
  undefined8 uVar3;
  bool bVar4;
  char cVar5;
  undefined1 (*pauVar6) [16];
  undefined8 uVar7;
  int *piVar8;
  longlong lVar9;
  undefined8 *puVar10;
  undefined8 *puVar11;
  float *pfVar12;
  longlong lVar13;
  int iVar14;
  longlong *plVar15;
  undefined8 *puVar16;
  uint uVar17;
  int iVar18;
  int iVar19;
  undefined8 *puVar20;
  longlong lVar21;
  undefined8 *puVar22;
  int iVar23;
  uint uVar24;
  undefined8 *puVar25;
  longlong *plVar26;
  uint uVar27;
  longlong unaff_GS_OFFSET;
  undefined1 auVar28 [16];
  undefined1 auVar29 [16];
  undefined1 auVar30 [16];
  undefined1 auVar31 [16];
  uint uVar32;
  uint uVar38;
  uint uVar39;
  uint uVar41;
  undefined1 auVar33 [16];
  undefined1 auVar34 [16];
  undefined1 auVar35 [16];
  float fVar40;
  undefined1 auVar36 [16];
  undefined1 auVar37 [16];
  float fVar42;
  float fVar43;
  float fVar44;
  float fVar45;
  float fVar46;
  float fVar47;
  float fVar48;
  float fVar49;
  undefined1 auVar50 [16];
  float fVar52;
  undefined1 unaff_XMM6 [16];
  float fVar53;
  undefined1 auVar51 [16];
  float fVar54;
  undefined1 unaff_XMM7 [16];
  float fVar55;
  float fVar56;
  float fVar57;
  float fVar58;
  float fVar59;
  float fVar60;
  undefined1 auStack_2c8 [32];
  undefined4 uStack_2a8;
  char cStack_298;
  uint uStack_294;
  undefined8 uStack_290;
  int iStack_288;
  int iStack_284;
  undefined8 *puStack_280;
  longlong lStack_278;
  longlong *plStack_270;
  ulonglong uStack_268;
  longlong lStack_260;
  ulonglong uStack_258;
  longlong alStack_250 [33];
  uint uStack_148;
  undefined1 auStack_138 [12];
  float fStack_12c;
  undefined8 *apuStack_128 [2];
  undefined8 uStack_118;
  undefined8 uStack_110;
  undefined8 uStack_108;
  undefined8 uStack_100;
  undefined8 uStack_f8;
  ulonglong uStack_f0;
  undefined8 uStack_e8;
  ulonglong uStack_e0;
  float fStack_d8;
  float fStack_d4;
  float fStack_d0;
  undefined4 uStack_cc;
  ulonglong uStack_c8;
  
  lVar13 = _DAT_141edbcc8;
  uStack_c8 = _DAT_141988190 ^ (ulonglong)auStack_2c8;
  puVar22 = (undefined8 *)0x0;
  uVar24 = 0;
  uVar27 = 0;
  fVar55 = *(float *)(_DAT_141edbcc8 + 0x8c0);
  fVar56 = *(float *)(_DAT_141edbcc8 + 0x8c4);
  fVar57 = *(float *)(_DAT_141edbcc8 + 0x8c8);
  uRam000000014339df4c = *(undefined4 *)(_DAT_141edbcc8 + 0x8cc);
  lVar9 = *param_1;
  lStack_260 = _DAT_141edbcc8;
  uStack_148 = 0;
  uStack_258 = 4;
  iStack_284 = 1;
  puVar10 = puVar22;
  _DAT_14339df40 = fVar55;
  fRam000000014339df44 = fVar56;
  fRam000000014339df48 = fVar57;
  plStack_270 = param_1;
  if (lVar9 != 0) {
    do {
      uVar17 = (uint)puVar10;
      lVar21 = *(longlong *)(lVar9 + 0x68);
      lVar1 = *(longlong *)(lVar21 + 0x370);
      if (0 < *(int *)(*(longlong *)(lVar1 + 0x48) + 8)) {
        plVar26 = *(longlong **)(lVar1 + 0x70);
        _auStack_138 = ZEXT816(0);
        FUN_140ab3e70(lVar1,&uStack_118,plVar26,auStack_138);
        fVar55 = (float)uStack_e8 - *(float *)(lVar13 + 0x550);
        fVar57 = uStack_e8._4_4_ - *(float *)(lVar13 + 0x554);
        fVar60 = (float)uStack_e0 - *(float *)(lVar13 + 0x558);
        fVar55 = fVar55 * fVar55;
        fVar57 = fVar57 * fVar57;
        fVar60 = fVar60 * fVar60;
        fVar56 = fVar55 + fVar57;
        fVar58 = fVar60 + 0.0;
        fVar55 = fVar55 + fVar57;
        fVar60 = fVar60 + 0.0;
        fVar57 = fVar56 + fVar58;
        fVar59 = fVar55 + fVar60;
        fVar56 = fVar56 + fVar58;
        fVar55 = fVar55 + fVar60;
        auVar50._4_4_ = fVar59;
        auVar50._0_4_ = fVar57;
        auVar50._8_4_ = fVar56;
        auVar50._12_4_ = fVar55;
        unaff_XMM6 = rsqrtps(unaff_XMM6,auVar50);
        unaff_XMM7._4_4_ = -(uint)(1.1754944e-38 <= fVar59);
        unaff_XMM7._0_4_ = -(uint)(1.1754944e-38 <= fVar57);
        unaff_XMM7._8_4_ = -(uint)(1.1754944e-38 <= fVar56);
        unaff_XMM7._12_4_ = -(uint)(1.1754944e-38 <= fVar55);
        func_0x000140805ce0(lVar13);
        fVar56 = (float)func_0x0001404d5280(0x1419f2400);
        lVar1 = *plVar26;
        fVar55 = *(float *)(lVar1 + 0x108);
        auStack_138._8_4_ = *(float *)(lVar1 + 0x110);
        auStack_138._0_8_ = *(undefined8 *)(lVar1 + 0x10c);
        fStack_12c = (float)auStack_138._8_4_;
        auVar31._0_4_ = fVar56 * *(float *)(lVar1 + 0x104) + *(float *)(lVar1 + 0x10c);
        auVar31._4_4_ = fVar56 * fVar55 + (float)auStack_138._8_4_;
        auVar31._8_4_ = fVar56 * fVar55 + (float)auStack_138._8_4_;
        auVar31._12_4_ = fVar56 * fVar55 + (float)auStack_138._8_4_;
        auVar50 = minps(auVar31,_DAT_1410fb0d0);
        auVar50 = maxps(auVar50,ZEXT816(0));
        fVar55 = _DAT_14339df40;
        fVar56 = fRam000000014339df44;
        fVar57 = fRam000000014339df48;
        if ((0.0 < auVar50._4_4_) && (0.0 < auVar50._0_4_)) goto LAB_140641e7f;
        goto LAB_1406422f5;
      }
LAB_140641e7f:
      lVar1 = *(longlong *)(lVar21 + 0x28);
      fVar59 = *(float *)(lVar21 + 0x150);
      fVar60 = *(float *)(lVar21 + 0x154);
      fVar52 = *(float *)(lVar21 + 0x158);
      fVar53 = *(float *)(lVar21 + 0x160);
      fVar40 = *(float *)(lVar21 + 0x164);
      fVar42 = *(float *)(lVar21 + 0x168);
      fVar43 = *(float *)(lVar21 + 0x170);
      fVar45 = *(float *)(lVar21 + 0x174);
      fVar47 = *(float *)(lVar21 + 0x178);
      iVar14 = *(int *)(lVar1 + 0x130);
      unaff_XMM7 = *(undefined1 (*) [16])(lVar21 + 0x180);
      fVar54 = unaff_XMM7._0_4_;
      fVar58 = *(float *)(lVar1 + 0xb8);
      unaff_XMM6 = ZEXT416((uint)fVar58);
      if (iVar14 == 1) {
        _auStack_138 = unaff_XMM7;
        cVar5 = func_0x000140802e00(lVar13,auStack_138,fVar58,2);
LAB_1406420d2:
        fVar55 = _DAT_14339df40;
        fVar56 = fRam000000014339df44;
        fVar57 = fRam000000014339df48;
        if (cVar5 == '\0') {
          *(undefined4 *)(lVar9 + 0x60) = 0;
          fVar55 = _DAT_14339df40;
          fVar56 = fRam000000014339df44;
          fVar57 = fRam000000014339df48;
          goto LAB_1406422f5;
        }
      }
      else {
        fVar48 = unaff_XMM7._4_4_;
        fVar49 = unaff_XMM7._8_4_;
        if (iVar14 == 2) {
          fVar55 = (float)func_0x000140d1bee2(*(float *)(lVar1 + 0xe4) * 0.5);
          fVar55 = fVar55 * fVar58;
          fVar56 = -fVar58;
          puVar11 = (undefined8 *)func_0x00014093bbf0(lVar21,apuStack_128,fVar56);
          uStack_118 = *puVar11;
          uStack_110 = (undefined1 *)puVar11[1];
          pauVar6 = (undefined1 (*) [16])&uStack_108;
          uStack_108 = CONCAT44(fVar55,fVar55);
          uStack_100 = CONCAT44(fVar58,fVar58) ^ 0x8000000080000000;
          unaff_XMM6._4_4_ = fVar55;
          unaff_XMM6._0_4_ = fVar55;
          unaff_XMM6._8_4_ = fVar56;
          unaff_XMM6._12_4_ = 0x3f800000;
          fStack_d8 = fVar55 * 1.0;
          fStack_d4 = fVar55 * -1.0;
          fStack_d0 = fVar56 * 1.0;
          uStack_cc = 0;
          uStack_f8 = CONCAT44(fVar55 * 1.0,fVar55 * -1.0);
          uStack_f0 = (ulonglong)(uint)(fVar56 * 1.0);
          uStack_e8 = CONCAT44(fVar55 * -1.0,fVar55 * -1.0);
          uStack_e0 = (ulonglong)(uint)(fVar56 * 1.0);
          unaff_XMM7._12_4_ = 0x3f800000;
          lVar21 = 4;
          do {
            fVar55 = *(float *)*pauVar6;
            fVar56 = *(float *)((longlong)*pauVar6 + 4);
            fVar57 = *(float *)((longlong)*pauVar6 + 8);
            auVar33._0_4_ = fVar56 * fVar53 + fVar55 * fVar59 + fVar57 * fVar43 + fVar54;
            auVar33._4_4_ = fVar56 * fVar40 + fVar55 * fVar60 + fVar57 * fVar45 + fVar48;
            auVar33._8_4_ = fVar56 * fVar42 + fVar55 * fVar52 + fVar57 * fVar47 + fVar49;
            auVar33._12_4_ = fVar56 * 0.0 + fVar55 * 0.0 + fVar57 * 0.0 + 1.0;
            *pauVar6 = auVar33;
            pauVar6 = pauVar6 + 1;
            lVar21 = lVar21 + -1;
          } while (lVar21 != 0);
          uStack_2a8 = 2;
          cVar5 = FUN_140802e70(lVar13,&uStack_118,5,0);
          goto LAB_1406420d2;
        }
        if (iVar14 == 6) {
          fVar55 = *(float *)(lVar1 + 0x110);
          fVar56 = *(float *)(lVar1 + 0x114);
          fVar57 = *(float *)(lVar1 + 0x118);
          fVar58 = ((0.0 - fVar55) + fVar55) * 0.5;
          fVar44 = ((0.0 - fVar56) + fVar56) * 0.5;
          fVar46 = ((0.0 - fVar57) + fVar57) * 0.5;
          fVar55 = fVar55 - fVar58;
          fVar56 = fVar56 - fVar44;
          fVar57 = fVar57 - fVar46;
          uVar32 = (uint)DAT_14112af30;
          uVar38 = DAT_14112af30._4_4_;
          uVar39 = DAT_14112af30._8_4_;
          uVar41 = DAT_14112af30._12_4_;
          fVar54 = fVar58 * fVar59 + fVar44 * fVar53 + fVar46 * fVar43 + fVar54;
          fVar48 = fVar58 * fVar60 + fVar44 * fVar40 + fVar46 * fVar45 + fVar48;
          fVar49 = fVar58 * fVar52 + fVar44 * fVar42 + fVar46 * fVar47 + fVar49;
          fVar44 = fVar58 * *(float *)(lVar21 + 0x15c) + fVar44 * *(float *)(lVar21 + 0x16c) +
                   fVar46 * *(float *)(lVar21 + 0x17c) + unaff_XMM7._12_4_;
          fVar58 = fVar56 * (float)((uint)fVar53 & uVar32) + fVar55 * (float)((uint)fVar59 & uVar32)
                   + fVar57 * (float)((uint)fVar43 & uVar32);
          fVar59 = fVar56 * (float)((uint)fVar40 & uVar38) + fVar55 * (float)((uint)fVar60 & uVar38)
                   + fVar57 * (float)((uint)fVar45 & uVar38);
          fVar60 = fVar56 * (float)((uint)fVar42 & uVar39) + fVar55 * (float)((uint)fVar52 & uVar39)
                   + fVar57 * (float)((uint)fVar47 & uVar39);
          fVar55 = fVar56 * (float)((uint)*(float *)(lVar21 + 0x16c) & uVar41) +
                   fVar55 * (float)((uint)*(float *)(lVar21 + 0x15c) & uVar41) +
                   fVar57 * (float)((uint)*(float *)(lVar21 + 0x17c) & uVar41);
          uStack_118 = CONCAT44(fVar48 - fVar59,fVar54 - fVar58);
          uStack_110 = (undefined1 *)CONCAT44(fVar44 - fVar55,fVar49 - fVar60);
          uStack_108 = CONCAT44(fVar59 + fVar48,fVar58 + fVar54);
          uStack_100 = CONCAT44(fVar55 + fVar44,fVar60 + fVar49);
          cVar5 = FUN_140802cd0(lVar13,&uStack_118,0,2);
          goto LAB_1406420d2;
        }
      }
      if ((int)uVar17 < 0x20) {
LAB_140642163:
        if (0 < (int)uVar17) {
          iVar14 = *(int *)(lVar9 + 0x34);
          lVar21 = alStack_250[(longlong)(int)(uVar17 - 1) + 1];
          if (*(int *)(lVar21 + 0x34) == iVar14) {
            fVar40 = fVar55 - *(float *)(lVar21 + 0x50);
            fVar59 = fVar56 - *(float *)(lVar21 + 0x54);
            fVar45 = fVar57 - *(float *)(lVar21 + 0x58);
            fVar58 = fVar55 - *(float *)(lVar9 + 0x50);
            fVar60 = fVar56 - *(float *)(lVar9 + 0x54);
            fVar53 = fVar57 - *(float *)(lVar9 + 0x58);
            fVar40 = fVar40 * fVar40;
            fVar59 = fVar59 * fVar59;
            fVar45 = fVar45 * fVar45;
            fVar58 = fVar58 * fVar58;
            fVar60 = fVar60 * fVar60;
            fVar53 = fVar53 * fVar53;
            fVar42 = fVar40 + fVar59;
            fVar43 = fVar45 + 0.0;
            fVar40 = fVar40 + fVar59;
            fVar45 = fVar45 + 0.0;
            fVar59 = fVar58 + fVar60;
            fVar52 = fVar53 + 0.0;
            fVar58 = fVar58 + fVar60;
            fVar53 = fVar53 + 0.0;
            auVar35._4_4_ = -(uint)(fVar40 + fVar45 < fVar58 + fVar53);
            auVar35._0_4_ = -(uint)(fVar42 + fVar43 < fVar59 + fVar52);
            auVar35._8_4_ = -(uint)(fVar42 + fVar43 < fVar59 + fVar52);
            auVar35._12_4_ = -(uint)(fVar40 + fVar45 < fVar58 + fVar53);
            iVar14 = movmskps(iVar14,auVar35);
            if (iVar14 == 0xf) goto LAB_1406421fd;
          }
          else if (iVar14 - *(int *)(lVar21 + 0x34) < 0) {
LAB_1406421fd:
            uStack_148 = uVar17 + 1;
            alStack_250[(longlong)(int)uVar17 + 1] = lVar9;
            puVar10 = (undefined8 *)(ulonglong)uStack_148;
            goto LAB_1406422f5;
          }
        }
        iVar14 = uVar17 - 1;
        uVar32 = uVar27;
        uVar38 = uVar27;
        if (-1 < iVar14) {
          puVar10 = puVar22;
          iVar19 = iVar14;
          do {
            uVar38 = (int)(iVar19 + (uint)puVar10) / 2;
            lVar21 = alStack_250[(longlong)(int)uVar38 + 1];
            if (*(int *)(lVar9 + 0x34) == *(int *)(lVar21 + 0x34)) {
              fVar58 = fVar55 - *(float *)(lVar21 + 0x50);
              fVar60 = fVar56 - *(float *)(lVar21 + 0x54);
              fVar40 = fVar57 - *(float *)(lVar21 + 0x58);
              fVar42 = fVar55 - *(float *)(lVar9 + 0x50);
              fVar53 = fVar56 - *(float *)(lVar9 + 0x54);
              fVar47 = fVar57 - *(float *)(lVar9 + 0x58);
              fVar58 = fVar58 * fVar58;
              fVar60 = fVar60 * fVar60;
              fVar40 = fVar40 * fVar40;
              fVar42 = fVar42 * fVar42;
              fVar53 = fVar53 * fVar53;
              fVar47 = fVar47 * fVar47;
              fVar59 = fVar58 + fVar60;
              fVar52 = fVar40 + 0.0;
              fVar58 = fVar58 + fVar60;
              fVar40 = fVar40 + 0.0;
              fVar43 = fVar42 + fVar53;
              fVar45 = fVar47 + 0.0;
              fVar42 = fVar42 + fVar53;
              fVar47 = fVar47 + 0.0;
              fVar60 = fVar59 + fVar52;
              fVar53 = fVar58 + fVar40;
              fVar59 = fVar59 + fVar52;
              fVar58 = fVar58 + fVar40;
              fVar52 = fVar43 + fVar45;
              fVar40 = fVar42 + fVar47;
              fVar43 = fVar43 + fVar45;
              fVar42 = fVar42 + fVar47;
              auVar28._4_4_ = -(uint)(fVar40 < fVar53);
              auVar28._0_4_ = -(uint)(fVar52 < fVar60);
              auVar28._8_4_ = -(uint)(fVar43 < fVar59);
              auVar28._12_4_ = -(uint)(fVar42 < fVar58);
              iVar23 = movmskps((int)lVar21,auVar28);
              if (iVar23 == 0xf) {
                uVar32 = 0xffffffff;
              }
              else {
                auVar36._4_4_ = -(uint)(fVar53 < fVar40);
                auVar36._0_4_ = -(uint)(fVar60 < fVar52);
                auVar36._8_4_ = -(uint)(fVar59 < fVar43);
                auVar36._12_4_ = -(uint)(fVar58 < fVar42);
                iVar23 = movmskps(iVar23,auVar36);
                uVar32 = uVar27;
                if (iVar23 != 0xf) break;
                uVar32 = 1;
              }
            }
            else {
              uVar32 = *(int *)(lVar21 + 0x34) - *(int *)(lVar9 + 0x34);
              if (uVar32 == 0) break;
            }
            if ((int)uVar32 < 1) {
              iVar19 = uVar38 - 1;
            }
            uVar39 = uVar38 + 1;
            if ((int)uVar32 < 1) {
              uVar39 = (uint)puVar10;
            }
            puVar10 = (undefined8 *)(ulonglong)uVar39;
          } while ((int)uVar39 <= iVar19);
        }
        uVar39 = uVar38 + 1;
        if ((int)uVar32 < 1) {
          uVar39 = uVar38;
        }
        if (uVar39 == uVar17) {
          uStack_148 = uVar17 + 1;
          alStack_250[(longlong)(int)uVar17 + 1] = lVar9;
          puVar10 = (undefined8 *)(ulonglong)uStack_148;
        }
        else {
          alStack_250[(longlong)(int)uVar17 + 1] = alStack_250[(longlong)iVar14 + 1];
          for (lVar21 = (longlong)(int)(uStack_148 - 1); (int)uVar39 < lVar21; lVar21 = lVar21 + -1)
          {
            alStack_250[lVar21 + 1] = alStack_250[lVar21];
          }
          alStack_250[(longlong)(int)uVar39 + 1] = lVar9;
          puVar10 = (undefined8 *)(ulonglong)(uStack_148 + 1);
          uStack_148 = uStack_148 + 1;
        }
      }
      else {
        uVar17 = uVar17 - 1;
        lVar21 = alStack_250[(longlong)(int)uVar17 + 1];
        iVar14 = *(int *)(lVar21 + 0x34);
        if (*(int *)(lVar9 + 0x34) == iVar14) {
          fVar40 = fVar55 - *(float *)(lVar9 + 0x50);
          fVar59 = fVar56 - *(float *)(lVar9 + 0x54);
          fVar45 = fVar57 - *(float *)(lVar9 + 0x58);
          fVar58 = fVar55 - *(float *)(lVar21 + 0x50);
          fVar60 = fVar56 - *(float *)(lVar21 + 0x54);
          fVar53 = fVar57 - *(float *)(lVar21 + 0x58);
          fVar40 = fVar40 * fVar40;
          fVar59 = fVar59 * fVar59;
          fVar45 = fVar45 * fVar45;
          fVar58 = fVar58 * fVar58;
          fVar60 = fVar60 * fVar60;
          fVar53 = fVar53 * fVar53;
          fVar42 = fVar40 + fVar59;
          fVar43 = fVar45 + 0.0;
          fVar40 = fVar40 + fVar59;
          fVar45 = fVar45 + 0.0;
          fVar59 = fVar58 + fVar60;
          fVar52 = fVar53 + 0.0;
          fVar58 = fVar58 + fVar60;
          fVar53 = fVar53 + 0.0;
          auVar34._4_4_ = -(uint)(fVar40 + fVar45 < fVar58 + fVar53);
          auVar34._0_4_ = -(uint)(fVar42 + fVar43 < fVar59 + fVar52);
          auVar34._8_4_ = -(uint)(fVar42 + fVar43 < fVar59 + fVar52);
          auVar34._12_4_ = -(uint)(fVar40 + fVar45 < fVar58 + fVar53);
          iVar14 = movmskps(iVar14,auVar34);
          if (iVar14 == 0xf) goto LAB_14064215b;
        }
        else if (iVar14 - *(int *)(lVar9 + 0x34) < 0) {
LAB_14064215b:
          uStack_148 = uVar17;
          goto LAB_140642163;
        }
      }
LAB_1406422f5:
      lVar9 = *(longlong *)(lVar9 + 0x38);
    } while (lVar9 != 0);
  }
  uVar17 = (uint)puVar10;
  iVar23 = 1;
  iVar19 = 4;
  lStack_278 = 8;
  iVar14 = 8;
  if (_DAT_143394950 < 8) {
    iVar14 = _DAT_143394950;
  }
  uStack_290 = (ulonglong)uStack_290._4_4_ << 0x20;
  uVar32 = 0;
  if (0 < (int)uVar17) {
    plVar26 = alStack_250 + 2;
    puVar11 = puVar22;
    do {
      iVar18 = (int)puVar11;
      uVar39 = (uint)puVar10;
      plVar15 = (longlong *)plVar26[-1];
      uVar17 = *(uint *)(plVar15 + 2);
      uVar38 = uVar27;
      if (uVar17 < 2) {
        uVar38 = *(uint *)(plVar15 + 4);
      }
      if (iVar14 < (int)(uVar38 + iVar18)) {
LAB_1406423f5:
        plVar15 = plVar26;
        iVar18 = iVar23;
        if (iVar23 < (int)uVar39) {
          do {
            iVar18 = iVar18 + 1;
            plVar15[-1] = *plVar15;
            plVar15 = plVar15 + 1;
            uVar39 = uStack_148;
          } while (iVar18 < (int)uStack_148);
        }
LAB_140642417:
        puVar11 = (undefined8 *)(uStack_290 & 0xffffffff);
        puVar10 = (undefined8 *)(ulonglong)(uVar39 - 1);
        uStack_148 = uVar39 - 1;
      }
      else {
        uVar38 = uVar27;
        if (uVar17 == 3) {
          uVar38 = *(uint *)(plVar15 + 4);
        }
        if (0xd < (int)(uVar38 + iVar19)) goto LAB_1406423f5;
        if ((uVar17 < 2) && ((int)plVar15[4] != 0)) {
          cVar5 = (**(code **)(*plVar15 + 0x20))(plVar15);
          if (cVar5 == '\0') {
            iVar18 = (int)uStack_290;
            goto LAB_1406423c0;
          }
          plVar15 = plVar26;
          iVar18 = iVar23;
          if (iVar23 < (int)uVar39) {
            do {
              iVar18 = iVar18 + 1;
              plVar15[-1] = *plVar15;
              plVar15 = plVar15 + 1;
              uVar39 = uStack_148;
            } while (iVar18 < (int)uStack_148);
          }
          goto LAB_140642417;
        }
LAB_1406423c0:
        uVar17 = uVar32;
        if (*(uint *)(plVar15 + 2) < 2) {
          uVar17 = *(uint *)(plVar15 + 4);
        }
        puVar11 = (undefined8 *)(ulonglong)(iVar18 + uVar17);
        uStack_290 = CONCAT44(uStack_290._4_4_,iVar18 + uVar17);
        if (*(uint *)(plVar15 + 2) == 3) {
          iVar23 = iVar23 + 1;
          iVar19 = iVar19 + (int)plVar15[4];
          plVar26 = plVar26 + 1;
        }
        else {
          iVar23 = iVar23 + 1;
          plVar26 = plVar26 + 1;
        }
      }
      uVar17 = (uint)puVar10;
    } while (iVar23 + -1 < (int)uVar17);
  }
  plVar26 = plStack_270;
  cStack_298 = *(char *)(lStack_260 + 0x7dc);
  uVar7 = FUN_1404be830();
  FUN_1404bedd0(uVar7);
  puStack_280 = (undefined8 *)0x0;
  uStack_294 = 0;
  iStack_288 = 0;
  lVar9 = *(longlong *)(*(longlong *)(unaff_GS_OFFSET + 0x58) + (ulonglong)__tls_index * 8);
  uStack_290 = 0;
  alStack_250[0] = lVar9;
  if (*(char *)(lVar9 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  lVar9 = *(longlong *)(lVar9 + 0x18);
  piVar8 = (int *)func_0x0001404be980(lVar9);
  lVar21 = alStack_250[0];
  lVar13 = _DAT_143483090;
  if (piVar8 != (int *)0x0) {
    uStack_294 = *(int *)(lVar9 + 0x48) + -1;
    iStack_288 = *piVar8;
    uStack_290 = *(ulonglong *)(piVar8 + 2);
  }
  puVar10 = puVar22;
  uVar38 = uVar32;
  if (_DAT_143483090 != 0) {
    *(int *)(_DAT_143483090 + 8) = *(int *)(_DAT_143483090 + 8) + 1;
    uVar38 = uVar24;
    if (0 < (int)*(uint *)(lVar13 + 0x230)) {
      puStack_280 = (undefined8 *)0x0;
      puVar11 = puVar22;
      puVar20 = puVar22;
      puVar25 = puVar22;
      uStack_268 = (ulonglong)*(uint *)(lVar13 + 0x230);
      do {
        uVar17 = (uint)puVar25;
        lVar9 = FUN_140722210((longlong)puStack_280 + *(longlong *)(lVar13 + 0x228));
        auStack_138._0_8_ = lVar9;
        puVar10 = puVar20;
        if (lVar9 != 0) {
          iVar14 = uVar17 + 1;
          if ((int)puVar11 < iVar14) {
            if (iVar14 < 0x200) {
              if (iVar14 == 0) {
                puVar11 = (undefined8 *)0x8;
              }
              else {
                if (uVar17 == 0) {
                  cVar5 = (char)puVar25 + -0x20;
                }
                else {
                  iVar14 = 0x1f;
                  if (uVar17 != 0) {
                    for (; uVar17 >> iVar14 == 0; iVar14 = iVar14 + -1) {
                    }
                  }
                  if (uVar17 != 0) {
                    cVar5 = (char)iVar14 + -0x1f;
                  }
                  else {
                    cVar5 = '\0';
                  }
                }
                uVar38 = 1 << (cVar5 + 0x20U & 0x1f);
                if ((int)uVar38 < 8) {
                  uVar38 = 8;
                }
                puVar11 = (undefined8 *)(ulonglong)uVar38;
              }
            }
            else {
              puVar11 = (undefined8 *)
                        (ulonglong)(uint)(((int)((iVar14 >> 0x1f & 3U) + iVar14) >> 2) + iVar14);
            }
            if (*(char *)(lVar21 + 0x160) == '\0') {
              func_0x000140d1a6dc();
            }
            apuStack_128[0] = *(undefined8 **)(lVar21 + 0x18);
            piVar8 = (int *)func_0x0001404be980(apuStack_128[0]);
            if ((((piVar8 == (int *)0x0) || (*(int *)(apuStack_128[0] + 9) + -1 != uStack_294)) ||
                (*piVar8 != iStack_288)) || (*(longlong *)(piVar8 + 2) != uStack_290)) {
              if (*(char *)(lVar21 + 0x160) == '\0') {
                func_0x000140d1a6dc();
              }
              (**(code **)(**(longlong **)(lVar21 + 0x18) + 0x10))
                        (*(longlong **)(lVar21 + 0x18),puVar20);
              puVar11 = puVar22;
              puVar10 = puVar22;
              uVar17 = uVar32;
            }
            else {
              if (*(char *)(lVar21 + 0x160) == '\0') {
                func_0x000140d1a6dc();
              }
              uStack_108 = (longlong)((int)puVar11 * 8);
              uStack_110 = &SUB_1404be490;
              uStack_100 = 0x10;
              uStack_118 = *(undefined8 *)(lVar21 + 0x18);
              puVar10 = (undefined8 *)func_0x0001404be490(uStack_118,&uStack_108);
              apuStack_128[0] = puVar10;
              if (0 < (int)uVar17) {
                lVar9 = (longlong)puVar20 - (longlong)puVar10;
                do {
                  *puVar10 = *(undefined8 *)(lVar9 + (longlong)puVar10);
                  puVar10 = puVar10 + 1;
                  puVar25 = (undefined8 *)((longlong)puVar25 + -1);
                } while (puVar25 != (undefined8 *)0x0);
              }
              puVar10 = apuStack_128[0];
              if (puVar20 != (undefined8 *)0x0) {
                if (*(char *)(lVar21 + 0x160) == '\0') {
                  func_0x000140d1a6dc();
                }
                (**(code **)(**(longlong **)(lVar21 + 0x18) + 0x10))
                          (*(longlong **)(lVar21 + 0x18),puVar20);
                puVar10 = apuStack_128[0];
              }
            }
          }
          puVar25 = (undefined8 *)(ulonglong)(uVar17 + 1);
          puVar10[(int)uVar17] = auStack_138._0_8_;
        }
        uVar38 = (uint)puVar25;
        puStack_280 = (undefined8 *)((longlong)puStack_280 + 0x18);
        uStack_268 = uStack_268 - 1;
        puVar20 = puVar10;
      } while (uStack_268 != 0);
      uStack_268 = 0;
      plVar26 = plStack_270;
      uVar17 = uStack_148;
      puStack_280 = puVar10;
    }
    if (lVar13 != 0) {
      piVar8 = (int *)(lVar13 + 8);
      *piVar8 = *piVar8 + -1;
      if (*piVar8 == 0) {
        func_0x0001407e00f0(lVar13);
      }
    }
  }
  fVar55 = _DAT_141489e18;
  auVar50 = _DAT_1410fb0d0;
  uStack_294 = 0;
  uStack_290._0_4_ = 4;
  iStack_288 = 0;
  puVar11 = puVar22;
  if (0 < (int)plVar26[0xc]) {
    unaff_XMM7 = ZEXT816(0);
    plVar15 = plVar26 + 2;
    do {
      lVar9 = *plVar15;
      if (cStack_298 == '\0') {
        puVar11 = puVar22;
        puVar20 = puVar22;
        if ((int)uVar38 < 1) {
LAB_1406427a9:
          bVar4 = false;
        }
        else {
          do {
            if (puVar10[(longlong)puVar11] == *(longlong *)(lVar9 + 0x68)) {
              if (-1 < (int)puVar20) goto LAB_1406427ae;
              goto LAB_1406427a9;
            }
            puVar20 = (undefined8 *)(ulonglong)((int)puVar20 + 1);
            puVar11 = (undefined8 *)((longlong)puVar11 + 1);
          } while ((longlong)puVar11 < (longlong)(int)uVar38);
          bVar4 = false;
        }
      }
      else {
LAB_1406427ae:
        bVar4 = true;
      }
      puVar11 = puVar22;
      puVar20 = puVar22;
      if (0 < (longlong)(int)uVar17) {
        do {
          if (alStack_250[(longlong)puVar11 + 1] == lVar9) {
            if ((int)puVar20 != -1) {
              if (bVar4) {
                fVar56 = 1.0;
              }
              else {
                fVar56 = fVar55 + *(float *)(lVar9 + 0x60);
              }
              auVar29._4_4_ = fVar56;
              auVar29._0_4_ = fVar56;
              auVar29._8_4_ = fVar56;
              auVar29._12_4_ = fVar56;
              auVar31 = minps(auVar29,auVar50);
              auVar31 = maxps(auVar31,unaff_XMM7);
              *(int *)(lVar9 + 0x60) = auVar31._0_4_;
              goto LAB_140642804;
            }
            break;
          }
          puVar20 = (undefined8 *)(ulonglong)((int)puVar20 + 1);
          puVar11 = (undefined8 *)((longlong)puVar11 + 1);
        } while ((longlong)puVar11 < (longlong)(int)uVar17);
      }
      if (bVar4) {
        fVar56 = 0.0;
      }
      else {
        fVar56 = *(float *)(lVar9 + 0x60) - fVar55;
      }
      auVar30._4_4_ = fVar56;
      auVar30._0_4_ = fVar56;
      auVar30._8_4_ = fVar56;
      auVar30._12_4_ = fVar56;
      auVar31 = minps(auVar30,auVar50);
      auVar31 = maxps(auVar31,unaff_XMM7);
      *(float *)(lVar9 + 0x60) = auVar31._0_4_;
      if (0.0001 <= ABS(auVar31._0_4_)) {
LAB_140642804:
        uVar39 = uVar24;
        if (*(uint *)(lVar9 + 0x10) < 2) {
          uVar39 = *(uint *)(lVar9 + 0x20);
        }
        uStack_294 = uStack_294 + uVar39;
        uVar39 = uVar27;
        if (*(uint *)(lVar9 + 0x10) == 3) {
          uVar39 = *(uint *)(lVar9 + 0x20);
        }
        uStack_290._0_4_ = (int)uStack_290 + uVar39;
      }
      else {
        FUN_140645980();
        iVar14 = (int)plVar26[0xc];
        if (iStack_284 < iVar14) {
          puVar11 = (undefined8 *)(lStack_278 + (longlong)(plVar26 + 2));
          iVar19 = iStack_284;
          do {
            iVar19 = iVar19 + 1;
            puVar11[-1] = *puVar11;
            puVar11 = puVar11 + 1;
            iVar14 = (int)plVar26[0xc];
          } while (iVar19 < iVar14);
        }
        iStack_284 = iStack_284 + -1;
        *(int *)(plVar26 + 0xc) = iVar14 + -1;
        plVar15 = plVar15 + -1;
        iStack_288 = iStack_288 + -1;
        lStack_278 = lStack_278 + -8;
      }
      iStack_288 = iStack_288 + 1;
      iStack_284 = iStack_284 + 1;
      lStack_278 = lStack_278 + 8;
      plVar15 = plVar15 + 1;
    } while (iStack_288 < (int)plVar26[0xc]);
    puVar11 = (undefined8 *)(ulonglong)uStack_294;
  }
  lVar9 = lStack_260;
  if (0 < (int)uVar17) {
    plVar15 = alStack_250;
    puVar20 = puVar22;
    do {
      plVar15 = plVar15 + 1;
      lVar13 = *plVar15;
      puVar25 = puVar22;
      puVar16 = puVar22;
      if (0 < (longlong)(int)plVar26[0xc]) {
        do {
          if (plVar26[(longlong)puVar25 + 2] == lVar13) {
            if ((int)puVar16 != -1) goto LAB_1406429f5;
            break;
          }
          puVar16 = (undefined8 *)(ulonglong)((int)puVar16 + 1);
          puVar25 = (undefined8 *)((longlong)puVar25 + 1);
        } while ((longlong)puVar25 < (longlong)(int)plVar26[0xc]);
      }
      if (9 < (int)plVar26[0xc]) break;
      uVar39 = *(uint *)(lVar13 + 0x10);
      uVar41 = uVar24;
      if (uVar39 < 2) {
        uVar41 = *(uint *)(lVar13 + 0x20);
      }
      if (8 < (int)(uVar41 + (int)puVar11)) break;
      uVar41 = uVar27;
      if (uVar39 == 3) {
        uVar41 = *(uint *)(lVar13 + 0x20);
      }
      if (0xd < (int)(uVar41 + (int)uStack_290)) break;
      uVar41 = uVar24;
      if (uVar39 < 2) {
        uVar41 = *(uint *)(lVar13 + 0x20);
      }
      puVar11 = (undefined8 *)(ulonglong)((int)puVar11 + uVar41);
      uVar41 = uVar27;
      if (uVar39 == 3) {
        uVar41 = *(uint *)(lVar13 + 0x20);
      }
      uStack_290._0_4_ = (int)uStack_290 + uVar41;
      if (cStack_298 == '\0') {
        puVar25 = puVar22;
        puVar16 = puVar22;
        fVar56 = fVar55;
        if (0 < (int)uVar38) {
          do {
            if (puVar10[(longlong)puVar25] == *(longlong *)(lVar13 + 0x68)) {
              if (-1 < (int)puVar16) goto LAB_1406429c6;
              break;
            }
            puVar16 = (undefined8 *)(ulonglong)((int)puVar16 + 1);
            puVar25 = (undefined8 *)((longlong)puVar25 + 1);
          } while ((longlong)puVar25 < (longlong)(int)uVar38);
        }
      }
      else {
LAB_1406429c6:
        fVar56 = 1.0;
      }
      auVar37._4_4_ = fVar56;
      auVar37._0_4_ = fVar56;
      auVar37._8_4_ = fVar56;
      auVar37._12_4_ = fVar56;
      auVar50 = minps(auVar37,_DAT_1410fb0d0);
      auVar50 = maxps(auVar50,ZEXT816(0));
      *(int *)(lVar13 + 0x60) = auVar50._0_4_;
      lVar21 = plVar26[0xc];
      *(int *)(plVar26 + 0xc) = (int)lVar21 + 1;
      plVar26[(longlong)(int)lVar21 + 2] = lVar13;
LAB_1406429f5:
      uVar39 = (int)puVar20 + 1;
      puVar20 = (undefined8 *)(ulonglong)uVar39;
    } while ((int)uVar39 < (int)uVar17);
  }
  *(undefined4 *)(plVar26 + 0x22) = 0;
  if (0 < (int)plVar26[0xc]) {
    plVar15 = plVar26 + 2;
    puVar11 = puVar22;
    do {
      lVar13 = *plVar15;
      puVar20 = puVar22;
      if (0 < *(int *)(lVar13 + 0x20)) {
        do {
          lVar1 = plVar26[0x22];
          iVar14 = (int)puVar20;
          uVar24 = iVar14 + 1;
          puVar20 = (undefined8 *)(ulonglong)uVar24;
          lVar21 = *(longlong *)(lVar13 + 0x18);
          *(int *)(plVar26 + 0x22) = (int)lVar1 + 1;
          plVar26[(longlong)(int)lVar1 + 0xd] = (longlong)iVar14 * 0x100 + lVar21;
        } while ((int)uVar24 < *(int *)(lVar13 + 0x20));
      }
      *(int *)(lVar13 + 0x70) = (int)puVar11;
      plVar15 = plVar15 + 1;
      uVar24 = (int)puVar11 + 1;
      puVar11 = (undefined8 *)(ulonglong)uVar24;
    } while ((int)uVar24 < (int)plVar26[0xc]);
    uVar32 = *(uint *)(plVar26 + 0x22);
  }
  if (0 < (int)uVar32) {
    plVar15 = plVar26 + 0xd;
    puVar11 = puVar22;
    do {
      puVar2 = (uint *)*plVar15;
      FUN_1406482b0(puVar2);
      puVar2[0x2b] = (uint)puVar22;
      if (*puVar2 < 2) {
        puVar2[0x2c] = (uint)puVar11;
        puVar11 = (undefined8 *)(ulonglong)((uint)puVar11 + 1);
        lVar13 = *(longlong *)(*(longlong *)(puVar2 + 0x28) + 0x68);
        if (*(int *)(*(longlong *)(lVar13 + 0x28) + 0x130) == 2) {
          fVar56 = *(float *)(lVar13 + 0x170);
          fVar57 = *(float *)(lVar13 + 0x174);
          fVar58 = *(float *)(lVar13 + 0x178);
          fVar55 = *(float *)(*(longlong *)(lVar13 + 0x28) + 0xb8);
          fVar59 = fVar56 * fVar56 + fVar57 * fVar57;
          fVar60 = fVar58 * fVar58 + 0.0;
          fVar52 = fVar56 * fVar56 + fVar57 * fVar57;
          fVar53 = fVar58 * fVar58 + 0.0;
          auVar51._0_4_ = fVar59 + fVar60;
          auVar51._4_4_ = fVar52 + fVar53;
          auVar51._8_4_ = fVar59 + fVar60;
          auVar51._12_4_ = fVar52 + fVar53;
          unaff_XMM7 = rsqrtps(unaff_XMM7,auVar51);
          pfVar12 = (float *)func_0x00014093bbf0(lVar13,auStack_138);
          fVar59 = fVar55 * 0.5;
          fVar60 = unaff_XMM7._0_4_;
          fVar52 = unaff_XMM7._4_4_;
          fVar53 = unaff_XMM7._8_4_;
          fVar60 = _DAT_14339df40 -
                   (*pfVar12 -
                   ((0.0 - (fVar60 * fVar60 * auVar51._0_4_ - 1.0)) * fVar60 * 0.5 + fVar60) *
                   fVar56 * fVar59);
          fVar57 = fRam000000014339df44 -
                   (pfVar12[1] -
                   ((0.0 - (fVar52 * fVar52 * auVar51._4_4_ - 1.0)) * fVar52 * 0.5 + fVar52) *
                   fVar57 * fVar59);
          fVar58 = fRam000000014339df48 -
                   (pfVar12[2] -
                   ((0.0 - (fVar53 * fVar53 * auVar51._8_4_ - 1.0)) * fVar53 * 0.5 + fVar53) *
                   fVar58 * fVar59);
          fVar56 = *(float *)(lVar9 + 0x680);
          *(bool *)(puVar2 + 0x17) =
               fVar55 * fVar55 * 0.64000005 <
               (fVar60 * fVar60 + fVar57 * fVar57 + fVar58 * fVar58 + 0.0) * fVar56 * fVar56;
        }
      }
      else {
        puVar2[0x2d] = (uint)uStack_258;
        uStack_258 = (ulonglong)((uint)uStack_258 + 1);
      }
      uStack_118 = *(undefined8 *)(puVar2 + 4);
      uStack_110 = *(undefined1 **)(puVar2 + 6);
      uStack_108 = *(longlong *)(puVar2 + 8);
      uStack_100 = *(ulonglong *)(puVar2 + 10);
      uVar7 = *(undefined8 *)(puVar2 + 0x38);
      uStack_f8 = *(undefined8 *)(puVar2 + 0xc);
      uStack_f0 = *(ulonglong *)(puVar2 + 0xe);
      uStack_e8 = *(undefined8 *)(puVar2 + 0x10);
      uStack_e0 = *(ulonglong *)(puVar2 + 0x12);
      Cam_SetLocalMatrix(uVar7,&uStack_118);
      FUN_14064e590(puVar2,*(undefined8 *)(puVar2 + 0x2e));
      lVar13 = *(longlong *)(puVar2 + 0x2e);
      uStack_2a8 = 2;
      lVar21 = (longlong)*(int *)(lVar13 + 0x620) * 0xa8;
      puVar10 = (undefined8 *)(lVar21 + 0x88 + lVar13);
      uVar3 = puVar10[1];
      *(undefined8 *)(puVar2 + 0x30) = *puVar10;
      *(undefined8 *)(puVar2 + 0x32) = uVar3;
      puVar10 = (undefined8 *)(lVar21 + 0x98 + lVar13);
      uVar3 = puVar10[1];
      *(undefined8 *)(puVar2 + 0x34) = *puVar10;
      *(undefined8 *)(puVar2 + 0x36) = uVar3;
      FUN_14064aeb0(uVar7,puVar2,lVar9,0);
      uVar24 = (uint)puVar22 + 1;
      puVar22 = (undefined8 *)(ulonglong)uVar24;
      puVar2[0x16] = _DAT_14339e5b0;
      plVar15 = plVar15 + 1;
      lVar13 = (longlong)(int)_DAT_14339e5b0;
      _DAT_14339e5b0 = _DAT_14339e5b0 + 1;
      *(uint **)(lVar13 * 8 + 0x14339e498) = puVar2;
      puVar10 = puStack_280;
    } while ((int)uVar24 < (int)plVar26[0x22]);
  }
  lVar9 = alStack_250[0];
  if (*(char *)(alStack_250[0] + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  (**(code **)(**(longlong **)(lVar9 + 0x18) + 0x10))(*(longlong **)(lVar9 + 0x18),puVar10);
  if (*(char *)(lVar9 + 0x160) == '\0') {
    func_0x000140d1a6dc();
  }
  FUN_1404bece0(*(undefined8 *)(lVar9 + 0x18));
  FUN_140d199e0(uStack_c8 ^ (ulonglong)auStack_2c8);
  return;
}

