// Cam_SetProjRect @ 1408068e0

void Cam_SetProjRect(longlong *param_1,undefined4 *param_2)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined4 uVar3;
  
  uVar1 = param_2[1];
  uVar2 = param_2[2];
  uVar3 = param_2[3];
  *(undefined4 *)((longlong)param_1 + 0x694) = *param_2;
  *(undefined4 *)(param_1 + 0xd3) = uVar1;
  *(undefined4 *)((longlong)param_1 + 0x69c) = uVar2;
  *(undefined4 *)(param_1 + 0xd4) = uVar3;
  (**(code **)(*param_1 + 0x150))();
                    /* WARNING: Could not recover jumptable at 0x000140806907. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x158))(param_1);
  return;
}

