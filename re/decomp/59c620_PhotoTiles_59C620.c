// PhotoTiles_59C620 @ 14059c620

void PhotoTiles_59C620(void)

{
  undefined8 uVar1;
  longlong unaff_RBP;
  longlong unaff_R12;
  longlong unaff_R13;
  longlong unaff_R14;
  float unaff_XMM7_Da;
  
  if (*(float *)(unaff_RBP + -0x2d) == unaff_XMM7_Da) {
    func_0x000140806240();
  }
  else {
    Cam_SetOffCenter(*(float *)(unaff_RBP + -0x2d),unaff_RBP + -0x39);
  }
  uVar1 = *(undefined8 *)(unaff_RBP + -0x79);
  if (*(char *)(unaff_R14 + unaff_R13) == '\0') {
    func_0x000140d1a6dc();
  }
  (**(code **)(**(longlong **)(unaff_R12 + unaff_R14) + 0x10))
            (*(longlong **)(unaff_R12 + unaff_R14),uVar1);
  if (*(char *)(unaff_R14 + unaff_R13) == '\0') {
    func_0x000140d1a6dc();
  }
  FUN_1404bece0(*(undefined8 *)(unaff_R12 + unaff_R14));
  FUN_140d199e0(*(ulonglong *)(unaff_RBP + -9) ^ (ulonglong)&stack0x00000000);
  return;
}

