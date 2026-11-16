// Cam_ResetProjRect @ 140806200

void Cam_ResetProjRect(longlong *param_1)

{
  *(undefined4 *)((longlong)param_1 + 0x694) = 0xbf800000;
  *(undefined4 *)(param_1 + 0xd3) = 0xbf800000;
  *(undefined4 *)((longlong)param_1 + 0x69c) = 0x3f800000;
  *(undefined4 *)(param_1 + 0xd4) = 0x3f800000;
  (**(code **)(*param_1 + 0x150))();
                    /* WARNING: Could not recover jumptable at 0x00014080622b. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*param_1 + 0x158))(param_1);
  return;
}

