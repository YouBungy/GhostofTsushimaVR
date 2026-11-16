// GameTick @ 1404c49e0

/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void GameTick(void)

{
  bool bVar1;
  char cVar2;
  byte bVar3;
  longlong *plVar4;
  longlong lVar5;
  undefined1 uVar6;
  int iVar7;
  undefined1 *puVar8;
  ulonglong uVar9;
  undefined1 auStack_a8 [136];
  uint uStack_20;
  
  _DAT_1419f1a50 = _DAT_1419f1a50 + 1;
  func_0x000140577b20();
  FUN_1405768f0(0x141ebae48);
  func_0x0001406e1fb0(0x14347aae0);
  if (DAT_141485d28 == '\0') {
    plVar4 = (longlong *)func_0x000140409500();
    (**(code **)(*plVar4 + 0x30))(plVar4);
  }
  DAT_141485d28 = 0;
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x48))(plVar4,_DAT_1419f1a50);
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x28))(plVar4,6,_DAT_1419f1a50);
  plVar4 = (longlong *)func_0x000140409440();
  (**(code **)(*plVar4 + 0xa0))(plVar4);
  plVar4 = (longlong *)func_0x0001404093c0();
  DAT_141485ca8 = (**(code **)(*plVar4 + 0x58))(plVar4,_DAT_141489e18);
  plVar4 = (longlong *)func_0x0001404e8a60();
  (**(code **)(*plVar4 + 0x10))(plVar4);
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x48))(plVar4,_DAT_1419f1a50 + 1);
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x28))(plVar4,0,_DAT_1419f1a50);
  if ((_DAT_1417a0010 == 0) || (cVar2 = func_0x0001404d4f20(0x1419f2400), cVar2 != '\0')) {
    uVar6 = 0;
  }
  else {
    uVar6 = 1;
  }
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x90))(plVar4,_DAT_1419f1a50,uVar6);
  FUN_140766f70(0x14149cc08);
  FUN_1404d6ae0(0x1419f2680);
  func_0x00014059a020(0x141ebd2c0);
  FUN_140531df0(0x141ce05a0);
  _guard_check_icall(0x1434a6230);
  FUN_1406da860(&DAT_1433b4ff0,0);
  FUN_1406c5a80(&DAT_1433b4ff0);
  FUN_1406dd8c0(&DAT_1433b4ff0);
  FUN_1406dd100(&DAT_1433b4ff0);
  FUN_140510c30(0x141ebd2c0);
  FUN_1407a1190(0x1434b6fa0,0);
  FUN_14056ed80(0x141489df0);
  FUN_1405b2d80(0x1420a1dc0);
  FUN_140577920(0x14148a3f0,3);
  FUN_1405b98f0(0x1420a1dc0);
  bVar1 = 0.0 < _DAT_141489df8;
  iVar7 = 0;
  uStack_20 = 0;
  FUN_1407aba00(&DAT_1434bbf60);
  func_0x000140722bc0(0x143483088);
  func_0x0001404f3110(&DAT_141487770);
  _guard_check_icall(&DAT_1414864e8);
  FUN_14079f950(0x1434b6d50);
  FUN_1407a5c60(0x1434b73e0);
  FUN_1407a4c80(0x14149ed90);
  FUN_1407d30c0(0x1434c27b0);
  FUN_1407d1390(&DAT_14179fc50);
  FUN_14054ce50(&DAT_141deb7a8);
  lVar5 = func_0x000140409540();
  if (lVar5 != 0) {
    plVar4 = (longlong *)func_0x000140409540();
    cVar2 = (**(code **)(*plVar4 + 0x28))(plVar4);
    if (cVar2 != '\0') {
      FUN_1407d5e20(0x14179fe30);
    }
  }
  FUN_1407944f0(0x1434adaf0);
  func_0x000140796300(0x14149d950);
  FUN_1405732c0(0x141ebacd0);
  FUN_140573b30(0x14148a2e0);
  FUN_1407a80f0(0x1434bbc80);
  _guard_check_icall(0x141a0ab50);
  FUN_14053e1e0(0x141dc8e20);
  FUN_140560e50(0x141df93c0);
  _guard_check_icall(0x14149d7e0);
  FUN_14078ae20(0x1434a9640);
  FUN_140767390(0x14149cc08);
  FUN_14076fe10(0x14149ce80);
  FUN_140597490(0x141eddcc0,1);
  FUN_1404ebdf0(0x141486b60);
  FUN_14059c200(0x141ebd270);
  func_0x0001407984e0(0x1434b66a0);
  FUN_1407a66d0(0x1434bb170);
  FUN_140597490(0x141eddcc0,0);
  FUN_140746cd0(0x1434873d0);
  FUN_140706220(0x143481460);
  FUN_14065a4c0(0x141498970);
  FUN_140771070();
  func_0x000140768ba0();
  FUN_140552560(0x141df9060);
  if (_DAT_141edbc80 != 0) {
    FUN_140597e00(0x141eddcc0);
    FUN_1405eb180(0x1420a6a60);
    FUN_140687fe0(0x14149a258);
  }
  FUN_1405a4740();
  _guard_check_icall(0x14149d0d8);
  if (bVar1) {
    FUN_1405a14b0(0x141ebd2c0);
    FUN_1407b6e40(&DAT_14149f4e0);
    FUN_140606010();
    FUN_1405b2ca0(0x1420a1dc0);
    FUN_1405c0970(0x1414960a0);
    FUN_14077c9b0(0x1434a25b0);
    FUN_1407111a0(0x143482d18);
    FUN_1405760f0();
    FUN_140717ec0();
    FUN_1405a14b0(0x141ebd2c0);
    FUN_14059c900(0x141ebd2c0,bVar1);
    FUN_1405a14b0(0x141ebd2c0);
    FUN_14059e000(0x141ebd2c0,3);
    FUN_14072f940(&DAT_1434836c0);
    FUN_140635b60(0x1414975f8);
    FUN_1406daae0(&DAT_14149ab98);
  }
  else if (_DAT_141489e18 != 0.0) {
    FUN_1405a14b0(0x141ebd2c0);
    FUN_1405b2ca0(0x1420a1dc0);
    FUN_1405760f0();
    FUN_140717ec0();
    FUN_1405a14b0(0x141ebd2c0);
    FUN_14059c900(0x141ebd2c0,0);
    FUN_1407265d0(0x143483088);
    FUN_1407264b0(0x143483088);
    FUN_1405a14b0(0x141ebd2c0);
    FUN_14059e000(0x141ebd2c0,2);
  }
  FUN_1405a14b0(0x141ebd2c0);
  FUN_1407c9aa0(0x14179f910);
  FUN_140709750(0x143481460);
  FUN_14059cb40(0x141ebd2c0);
  FUN_14053dfd0(0x141488848);
  if (_DAT_141489e18 != 0.0) {
    FUN_14059c710(0x141ebd2c0);
    FUN_1405a14b0(0x141ebd2c0);
    FUN_14059e000(0x141ebd2c0,4);
    FUN_14059c3a0(0x141ebd2c0);
    FUN_14059e000(0x141ebd2c0,8);
    FUN_14059e000(0x141ebd2c0,0x10);
  }
  plVar4 = (longlong *)func_0x000140409500();
  (**(code **)(*plVar4 + 0x28))(plVar4,1,_DAT_1419f1a50);
  FUN_140722bd0(0x143483088);
  FUN_14061b110(0x143393880);
  FUN_14061b440(0x1433938a0);
  FUN_1405a0c50(0x141ebd2c0);
  FUN_1404db3a0(0x141486168);
  FUN_1407af1b0(0x1434bbfa0);
  FUN_14069d2a0();
  FUN_140618d30(0x143376280);
  FUN_14059cb80(0x141ebd2c0);
  FUN_1407733d0(0x14348a790);
  FUN_14079e420(0x1434b6cf0);
  FUN_14065a700(0x141498970);
  FUN_14065bfe0(0x141498970);
  FUN_14065e9c0(&DAT_141498f38);
  func_0x0001407b37d0(0x1434bbfa0);
  FUN_140782360(0x14149d410);
  FUN_140637490(0x141497e68);
  func_0x0001406317a0(0x14339bce0);
  FUN_1407cb7a0(0x14179fb10);
  FUN_1406197d0(0x143376280);
  if (_DAT_141489e18 != 0.0) {
    FUN_14059e000(0x141ebd2c0,0x20);
  }
  FUN_14059f6f0(0x141ebd2c0,1);
  func_0x0001406066c0(auStack_a8 + (longlong)(int)uStack_20 * 0x88);
  lVar5 = (longlong)(int)uStack_20;
  uStack_20 = uStack_20 + 1;
  FUN_140617700(0x143376280,auStack_a8 + lVar5 * 0x88);
  FUN_140632d00(0x14339bce0,_DAT_141a13dc0);
  FUN_1405a07f0(0x141ebd2c0);
  FUN_140665f90(0x1433b40b0,_DAT_141a13dc0);
  FUN_14074e4f0(0x1434873d0,_DAT_141a13dc0);
  FUN_1405a14b0(0x141ebd2c0);
  FUN_1406b4d80();
  _guard_check_icall(0x1434833a4);
  FUN_1405b3e60(0x1420a1dc0);
  FUN_140665e90(0x1433b40b0,_DAT_141a13dc0);
  FUN_14059fa60(0x141ebd2c0);
  FUN_140748a40(0x1434873d0);
  FUN_1405b9980(0x1420a1dc0);
  if (_DAT_14339bcc0 != 0) {
    FUN_1406332b0(_DAT_14339bcc0,_DAT_141a13dc0);
  }
  FUN_140643d80(&DAT_14339e380);
  FUN_1404dbca0(0x141a0ab50);
  FUN_14059f2b0(0x141ebd2c0);
  FUN_14077f340(0x1434a26f0);
  _guard_check_icall(0x1434833a4);
  FUN_1405a0d90(0x141ebd2c0);
  FUN_14074d290(0x1434873d0);
  FUN_1407b6600(0x1434bbfa0);
  FUN_1407b3dd0(0x1434bbfa0);
  FUN_140580b50(0x141ebc740);
  bVar3 = func_0x0001405a0450(0x141ebd2c0);
  if (1 < bVar3) {
    func_0x0001406577a0();
  }
  FUN_140577820(0x14148a3f0);
  FUN_14059f6f0(0x141ebd2c0,0);
  _guard_check_icall(0x141ebd2c0);
  if (0 < (int)uStack_20) {
    do {
      func_0x000140606ec0(auStack_a8 + (longlong)iVar7 * 0x88);
      iVar7 = iVar7 + 1;
    } while (iVar7 < (int)uStack_20);
  }
  uStack_20 = 0;
  FUN_140771380();
  FUN_1405d4c10(0x1420a6a60);
  func_0x0001405c3710();
  FUN_140605ad0();
  FUN_1405977c0(0x141eddcc0);
  FUN_1407c7a50(&DAT_1434c12a0);
  func_0x000140576a60(0x141ebae48);
  FUN_14059a9d0(0x141ebd2c0);
  FUN_1405922c0();
  FUN_140677fb0(0x1414990b0);
  if (0 < (int)uStack_20) {
    puVar8 = auStack_a8;
    uVar9 = (ulonglong)uStack_20;
    do {
      func_0x000140606ec0(puVar8);
      puVar8 = puVar8 + 0x88;
      uVar9 = uVar9 - 1;
    } while (uVar9 != 0);
  }
  return;
}

