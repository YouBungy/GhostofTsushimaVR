// NxGamepad_SetAxis @ 140497a90

bool NxGamepad_SetAxis(longlong param_1,int param_2,short param_3,short param_4)

{
  int iVar1;
  float *pfVar2;
  uint uVar3;
  int iVar4;
  int iVar5;
  float fVar6;
  float fVar7;
  float afStackX_10 [6];
  float afStack_28 [8];
  
  iVar5 = (int)param_4;
  if (param_2 != 0) {
    if (param_2 != 1) {
      if (param_2 == 2) {
        fVar7 = 0.0;
        iVar4 = (int)param_3;
        fVar6 = 0.0;
        if (*(char *)(param_1 + 0xda) == '\0') {
LAB_140497d14:
          fVar7 = (float)iVar4 * 3.051851e-05;
          fVar6 = (float)iVar5 * 3.051851e-05;
        }
        else {
          iVar1 = *(int *)(param_1 + 0xe4);
          uVar3 = iVar5 * iVar5 + iVar4 * iVar4;
          if (iVar1 * iVar1 < (int)uVar3) {
            if (*(char *)(param_1 + 0xde) == '\0') goto LAB_140497d14;
            afStack_28[0] = -1.0;
            fVar6 = 1.0 / SQRT((float)uVar3);
            pfVar2 = afStackX_10;
            if (((float)iVar4 - fVar6 * (float)iVar4 * (float)iVar1) * 4.0131632e-05 <= -1.0) {
              pfVar2 = afStack_28;
            }
            fVar7 = *pfVar2;
            afStack_28[0] = -1.0;
            if (1.0 <= fVar7) {
              fVar7 = 1.0;
            }
            pfVar2 = afStackX_10;
            if (((float)iVar5 - fVar6 * (float)iVar5 * (float)iVar1) * 4.0131632e-05 <= -1.0) {
              pfVar2 = afStack_28;
            }
            fVar6 = *pfVar2;
            if (1.0 <= fVar6) {
              fVar6 = 1.0;
            }
          }
        }
        *(float *)(param_1 + 0xc0) = fVar7;
        *(float *)(param_1 + 0xc4) = fVar6;
        goto LAB_140497d42;
      }
      if (param_2 != 3) {
        return false;
      }
      fVar7 = 0.0;
      iVar4 = (int)param_3;
      fVar6 = 0.0;
      if (*(char *)(param_1 + 0xdb) == '\0') {
LAB_140497bd3:
        fVar7 = (float)iVar4 * 3.051851e-05;
        fVar6 = (float)iVar5 * 3.051851e-05;
      }
      else {
        iVar1 = *(int *)(param_1 + 0xe8);
        uVar3 = iVar5 * iVar5 + iVar4 * iVar4;
        if (iVar1 * iVar1 < (int)uVar3) {
          if (*(char *)(param_1 + 0xdf) == '\0') goto LAB_140497bd3;
          afStack_28[0] = -1.0;
          fVar6 = 1.0 / SQRT((float)uVar3);
          pfVar2 = afStackX_10;
          if (((float)iVar4 - fVar6 * (float)iVar4 * (float)iVar1) * 4.153169e-05 <= -1.0) {
            pfVar2 = afStack_28;
          }
          fVar7 = *pfVar2;
          afStack_28[0] = -1.0;
          if (1.0 <= fVar7) {
            fVar7 = 1.0;
          }
          pfVar2 = afStackX_10;
          if (((float)iVar5 - fVar6 * (float)iVar5 * (float)iVar1) * 4.153169e-05 <= -1.0) {
            pfVar2 = afStack_28;
          }
          fVar6 = *pfVar2;
          if (1.0 <= fVar6) {
            fVar6 = 1.0;
          }
        }
      }
      *(float *)(param_1 + 200) = fVar7;
      *(float *)(param_1 + 0xcc) = fVar6;
LAB_140497d42:
      if ((ABS(fVar7) <= 1e-05) && (ABS(fVar6) <= 1e-05)) {
        return false;
      }
      return true;
    }
    fVar7 = 0.0;
    iVar5 = (int)param_3;
    if (*(char *)(param_1 + 0xd9) == '\0') {
LAB_140497df1:
      fVar7 = (float)iVar5 * 0.007874016;
    }
    else if (*(int *)(param_1 + 0xe0) < iVar5) {
      if (*(char *)(param_1 + 0xdd) == '\0') goto LAB_140497df1;
      afStack_28[0] = 0.0;
      pfVar2 = afStackX_10;
      if (((float)iVar5 - (float)*(int *)(param_1 + 0xe0)) * 0.010309278 <= 0.0) {
        pfVar2 = afStack_28;
      }
      fVar7 = *pfVar2;
      if (1.0 <= fVar7) {
        fVar7 = 1.0;
      }
    }
    *(float *)(param_1 + 0xbc) = fVar7;
    goto LAB_140497e04;
  }
  fVar7 = 0.0;
  iVar5 = (int)param_3;
  if (*(char *)(param_1 + 0xd8) == '\0') {
LAB_140497e9e:
    fVar7 = (float)iVar5 * 0.007874016;
  }
  else if (*(int *)(param_1 + 0xe0) < iVar5) {
    if (*(char *)(param_1 + 0xdc) != '\0') {
      afStack_28[0] = 0.0;
      pfVar2 = afStackX_10;
      if (((float)iVar5 - (float)*(int *)(param_1 + 0xe0)) * 0.010309278 <= 0.0) {
        pfVar2 = afStack_28;
      }
      fVar7 = *pfVar2;
      if (1.0 <= fVar7) {
        fVar7 = 1.0;
      }
      *(float *)(param_1 + 0xb8) = fVar7;
      goto LAB_140497e04;
    }
    goto LAB_140497e9e;
  }
  *(float *)(param_1 + 0xb8) = fVar7;
LAB_140497e04:
  return 1e-05 < ABS(fVar7);
}

