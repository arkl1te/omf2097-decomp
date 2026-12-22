// ===== 0x30c08 FUN_00030c08 =====
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 FUN_00030c08(void)

{
  ushort *puVar1;
  byte *pbVar2;
  char cVar3;
  code *pcVar4;
  char cVar5;
  byte bVar6;
  short sVar7;
  int iVar8;
  undefined4 uVar9;
  undefined1 extraout_CL;
  ushort uVar10;
  undefined2 extraout_CX;
  int iVar11;
  uint uVar12;
  undefined4 extraout_ECX;
  int extraout_ECX_00;
  char extraout_DL;
  byte extraout_DL_00;
  undefined1 extraout_DL_01;
  short sVar13;
  byte extraout_DH;
  byte extraout_DH_00;
  undefined4 extraout_EDX;
  int extraout_EDX_00;
  undefined4 extraout_EDX_01;
  undefined4 extraout_EDX_02;
  undefined4 *puVar14;
  undefined4 *puVar15;
  undefined4 *puVar17;
  undefined1 *puVar18;
  undefined1 *puVar19;
  undefined4 *puVar20;
  char *pcVar21;
  char *pcVar22;
  char *pcVar23;
  undefined4 *puVar24;
  bool bVar25;
  bool bVar26;
  byte bVar27;
  undefined1 local_b4 [88];
  undefined4 local_5c;
  undefined4 local_58;
  undefined4 local_54;
  undefined1 local_28;
  undefined1 local_24;
  undefined4 *puVar16;
  
  bVar27 = 0;
  puVar20 = (undefined4 *)local_b4;
  local_5c = 0;
  local_58 = 0;
  local_54 = 0;
  local_28 = 1;
  FUN_000695cc();
  local_24 = 0;
  DAT_00084386 = 0;
  if ((DAT_0008e5d4._1_1_ == 4) && (DAT_000847e4 == '\x01')) {
    DAT_00084386 = FUN_0005e2b0();
  }
  iVar8 = DAT_0008497c;
  iVar11 = DAT_00084978;
  uVar12 = (uint)(byte)DAT_0008e5d4;
  if ((byte)DAT_0008e5d4 < 5) {
    DAT_000847b8 = (uVar12 + 1) * 0x14;
  }
  else if (uVar12 == 5) {
    DAT_000847b8 = 0x96;
  }
  else if (uVar12 == 6) {
    DAT_000847b8 = 200;
  }
  if (DAT_000847e4 == '\x01') {
    DAT_000847b8 = 0x32;
    if ((*(ushort *)(DAT_00084978 + 0x9a) & 0x3fff) >> 0xb == 1) {
      DAT_000847b8 = 100;
    }
    if ((*(ushort *)(DAT_00084978 + 0x9a) & 0x3fff) >> 0xb == 2) {
      DAT_000847b8 = 0x96;
    }
    if ((*(ushort *)(DAT_00084978 + 0x9a) & 0x3fff) >> 0xb == 3) {
      DAT_000847b8 = 200;
    }
  }
  if ((*(char *)(DAT_00084970 + 0x4e) != '\x05') && (*(char *)(DAT_00084974 + 0x4e) != '\x05')) {
    DAT_000847b8 = 100;
  }
  if (DAT_0008e5ba >> 0x10 == 5) {
    *(undefined4 *)(DAT_00084978 + 0xe0) = *(undefined4 *)(DAT_0008497c + 0xe0);
    *(undefined4 *)(iVar11 + 0xe4) = *(undefined4 *)(iVar8 + 0xe4);
  }
  DAT_000847e3 = '\0';
  DAT_00081dd0._2_2_ = 0x46;
  DAT_00081dd4._0_2_ = 5;
  DAT_00081dd4._2_2_ = 0xb4;
  _DAT_00081dd8 = 0x74;
LAB_00030dcf:
  *(byte *)(DAT_00084970 + 0x932) = *(byte *)(DAT_00084970 + 0x932) | 4;
  *(byte *)(DAT_00084974 + 0x932) = *(byte *)(DAT_00084974 + 0x932) | 4;
  DAT_00084396._2_2_ = 1;
  uRam0008439a = 0;
  *(undefined4 *)((int)puVar20 + -4) = 0x30e04;
  FUN_0002ba78();
  if (DAT_0008b953 != '\0') {
    pcVar21 = &DAT_00090638;
    pcVar22 = &DAT_00086aa8;
    *(undefined1 **)((int)puVar20 + -4) = &DAT_00086aa8;
    do {
      cVar5 = *pcVar21;
      *pcVar22 = cVar5;
      if (cVar5 == '\0') break;
      cVar5 = pcVar21[1];
      pcVar21 = pcVar21 + 2;
      pcVar22[1] = cVar5;
      pcVar22 = pcVar22 + 2;
    } while (cVar5 != '\0');
    pcVar21 = *(char **)((int)puVar20 + -4);
    pcVar22 = s_last_rec_00080874;
    *(char **)((int)puVar20 + -4) = pcVar21;
    iVar11 = -1;
    do {
      pcVar23 = pcVar21;
      if (iVar11 == 0) break;
      iVar11 = iVar11 + -1;
      pcVar23 = pcVar21 + (uint)bVar27 * -2 + 1;
      cVar5 = *pcVar21;
      pcVar21 = pcVar23;
    } while (cVar5 != '\0');
    pcVar23 = pcVar23 + -1;
    do {
      cVar5 = *pcVar22;
      *pcVar23 = cVar5;
      if (cVar5 == '\0') break;
      cVar5 = pcVar22[1];
      pcVar22 = pcVar22 + 2;
      pcVar23[1] = cVar5;
      pcVar23 = pcVar23 + 2;
    } while (cVar5 != '\0');
    *(undefined4 *)((int)puVar20 + -4) = 0x30e64;
    FUN_0002b484();
  }
  _DAT_00084388 = CONCAT22(uRam0008439a,DAT_00084396._2_2_);
  if (DAT_0008b954 != '\0') {
    bVar25 = false;
    if (DAT_0008bb50 == (char *)0x0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x30e96;
      FUN_00065354();
    }
    if (DAT_0008bb4c != (char *)0x0) {
      pcVar22 = &DAT_00086aa8;
      *(undefined1 **)((int)puVar20 + -4) = &DAT_00086aa8;
      pcVar21 = DAT_0008bb4c;
      do {
        cVar5 = *pcVar21;
        *pcVar22 = cVar5;
        if (cVar5 == '\0') break;
        cVar5 = pcVar21[1];
        pcVar21 = pcVar21 + 2;
        pcVar22[1] = cVar5;
        pcVar22 = pcVar22 + 2;
      } while (cVar5 != '\0');
      uVar12 = 0xffffffff;
      pcVar21 = *(char **)((int)puVar20 + -4);
      do {
        if (uVar12 == 0) break;
        uVar12 = uVar12 - 1;
        cVar5 = *pcVar21;
        pcVar21 = pcVar21 + (uint)bVar27 * -2 + 1;
      } while (cVar5 != '\0');
      if (*(char *)((int)&DAT_00086aa4 + ~uVar12 + 2) != '\\') {
        pcVar22 = &DAT_00080886;
        *(undefined1 **)((int)puVar20 + -4) = &DAT_00086aa8;
        iVar11 = -1;
        pcVar21 = &DAT_00086aa8;
        do {
          pcVar23 = pcVar21;
          if (iVar11 == 0) break;
          iVar11 = iVar11 + -1;
          pcVar23 = pcVar21 + (uint)bVar27 * -2 + 1;
          cVar5 = *pcVar21;
          pcVar21 = pcVar23;
        } while (cVar5 != '\0');
        pcVar23 = pcVar23 + -1;
        do {
          cVar5 = *pcVar22;
          *pcVar23 = cVar5;
          if (cVar5 == '\0') break;
          cVar5 = pcVar22[1];
          pcVar22 = pcVar22 + 2;
          pcVar23[1] = cVar5;
          pcVar23 = pcVar23 + 2;
        } while (cVar5 != '\0');
      }
      *(undefined1 **)((int)puVar20 + -4) = &DAT_00086aa8;
      iVar11 = -1;
      pcVar21 = &DAT_00086aa8;
      do {
        pcVar22 = pcVar21;
        if (iVar11 == 0) break;
        iVar11 = iVar11 + -1;
        pcVar22 = pcVar21 + (uint)bVar27 * -2 + 1;
        cVar5 = *pcVar21;
        pcVar21 = pcVar22;
      } while (cVar5 != '\0');
      pcVar22 = pcVar22 + -1;
      pcVar21 = DAT_0008bb50;
      do {
        cVar5 = *pcVar21;
        *pcVar22 = cVar5;
        if (cVar5 == '\0') break;
        cVar5 = pcVar21[1];
        pcVar21 = pcVar21 + 2;
        pcVar22[1] = cVar5;
        pcVar22 = pcVar22 + 2;
      } while (cVar5 != '\0');
      *(undefined4 *)((int)puVar20 + -4) = 0x30f36;
      iVar11 = FUN_00033d00();
      if (iVar11 != 0) {
        bVar25 = true;
        *(undefined4 *)((int)puVar20 + -4) = 0x30f4b;
        FUN_0002b370();
      }
    }
    if (!bVar25) {
      *(undefined4 *)((int)puVar20 + -4) = 0x30f5d;
      iVar11 = FUN_00033d00();
      if (iVar11 == 0) {
        *(char **)((int)puVar20 + -4) = DAT_0008bb50;
        *(undefined4 *)((int)puVar20 + -8) = 0x30fcc;
        uVar9 = FUN_000654e4();
        *(undefined4 *)((int)puVar20 + -8) = uVar9;
        *(undefined1 **)((int)puVar20 + -0xc) = &DAT_00086aa8;
        *(undefined4 *)((int)puVar20 + -0x10) = 0x30fdc;
        FUN_0006bd09();
        *(undefined4 *)((int)puVar20 + -4) = 0x30fee;
        FUN_00039524();
      }
      else {
        pcVar21 = &DAT_00090638;
        pcVar22 = &DAT_00086aa8;
        *(undefined1 **)((int)puVar20 + -4) = &DAT_00086aa8;
        do {
          cVar5 = *pcVar21;
          *pcVar22 = cVar5;
          if (cVar5 == '\0') break;
          cVar5 = pcVar21[1];
          pcVar21 = pcVar21 + 2;
          pcVar22[1] = cVar5;
          pcVar22 = pcVar22 + 2;
        } while (cVar5 != '\0');
        pcVar21 = *(char **)((int)puVar20 + -4);
        *(char **)((int)puVar20 + -4) = pcVar21;
        iVar11 = -1;
        do {
          pcVar22 = pcVar21;
          if (iVar11 == 0) break;
          iVar11 = iVar11 + -1;
          pcVar22 = pcVar21 + (uint)bVar27 * -2 + 1;
          cVar5 = *pcVar21;
          pcVar21 = pcVar22;
        } while (cVar5 != '\0');
        pcVar22 = pcVar22 + -1;
        pcVar21 = DAT_0008bb50;
        do {
          cVar5 = *pcVar21;
          *pcVar22 = cVar5;
          if (cVar5 == '\0') break;
          cVar5 = pcVar21[1];
          pcVar21 = pcVar21 + 2;
          pcVar22[1] = cVar5;
          pcVar22 = pcVar22 + 2;
        } while (cVar5 != '\0');
        *(undefined4 *)((int)puVar20 + -4) = 0x30fb9;
        FUN_0002b370();
      }
    }
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x30ff3;
  FUN_0002e5c4();
  *(undefined4 *)((int)puVar20 + -4) = 0x31001;
  FUN_0005e45c();
  *(undefined2 *)((int)puVar20 + 100) = 1;
  DAT_000847b4 = extraout_DL;
  DAT_00084980 = extraout_DL;
  DAT_00084981 = extraout_DL;
  if (DAT_000847e3 != '\0') {
    if (DAT_000847e3 == '\x01') {
      *(undefined4 *)((int)puVar20 + -4) = 0x3103d;
      pcVar21 = (char *)FUN_000654e4();
      pcVar22 = (char *)(DAT_0008497c + 4);
      *(char **)((int)puVar20 + -4) = pcVar22;
      do {
        cVar5 = *pcVar21;
        *pcVar22 = cVar5;
        if (cVar5 == '\0') break;
        cVar5 = pcVar21[1];
        pcVar21 = pcVar21 + 2;
        pcVar22[1] = cVar5;
        pcVar22 = pcVar22 + 2;
      } while (cVar5 != '\0');
      iVar11 = DAT_0008497c;
      *(undefined2 *)(DAT_0008497c + 0xca) = 0x32;
      *(undefined2 *)(iVar11 + 0xd0) = 0xfffb;
      *(undefined2 *)(iVar11 + 0xd2) = 10;
      *(undefined2 *)(iVar11 + 0xd4) = 10;
      *(undefined2 *)(iVar11 + 0xcc) = 0x14;
      *(undefined2 *)(iVar11 + 0xce) = 10;
      *(undefined2 *)(iVar11 + 0xd6) = 0xffec;
      *(byte *)(iVar11 + 0x1b) = extraout_DL_00 | 5;
      *(undefined2 *)(iVar11 + 0xd8) = 100;
      uVar10 = *(ushort *)(iVar11 + 0x20) & 0xc000;
      *(ushort *)(iVar11 + 0x20) = uVar10;
      *(undefined2 *)(iVar11 + 0xda) = 10;
      *(undefined2 *)(iVar11 + 0x24) = 0x82;
      *(byte *)(iVar11 + 0x22) = *(byte *)(iVar11 + 0x22) & 0x80 | 0x1e;
      *(undefined2 *)(iVar11 + 0x26) = 0x82;
      *(ushort *)(iVar11 + 0x20) = uVar10 | 0xc1a;
      *(undefined1 *)((*(short *)(iVar11 + 0x1a) >> 8) + 0xa6 + iVar11) = 3;
      DAT_000847b8 = DAT_000847b8 * 5;
    }
    if (DAT_000847e3 == '\x02') {
      *(undefined4 *)((int)puVar20 + -4) = 0x3112e;
      pcVar21 = (char *)FUN_000654e4();
      pcVar22 = (char *)(DAT_0008497c + 4);
      *(char **)((int)puVar20 + -4) = pcVar22;
      do {
        cVar5 = *pcVar21;
        *pcVar22 = cVar5;
        if (cVar5 == '\0') break;
        cVar5 = pcVar21[1];
        pcVar21 = pcVar21 + 2;
        pcVar22[1] = cVar5;
        pcVar22 = pcVar22 + 2;
      } while (cVar5 != '\0');
      iVar11 = DAT_0008497c;
      *(undefined1 *)(DAT_0008497c + 0x1b) = 0;
      *(undefined2 *)(iVar11 + 0xca) = 0x32;
      *(undefined2 *)(iVar11 + 0xd0) = 2;
      *(undefined2 *)(iVar11 + 0xd2) = 0x14;
      *(undefined2 *)(iVar11 + 0xd4) = 0x14;
      *(undefined2 *)(iVar11 + 0xcc) = 0x32;
      *(undefined2 *)(iVar11 + 0xce) = 0x14;
      *(undefined2 *)(iVar11 + 0xd6) = 0;
      *(undefined2 *)(iVar11 + 0xd8) = 10;
      *(undefined2 *)(iVar11 + 0xda) = 100;
      *(undefined2 *)(iVar11 + 0x24) = 0xaa;
      *(undefined2 *)(iVar11 + 0x26) = 0xaa;
      *(undefined2 *)(iVar11 + 0xf4) = 0x400;
      bVar6 = *(byte *)(iVar11 + 0x22);
      uVar10 = *(ushort *)(iVar11 + 0x20) & 0xc000;
      *(ushort *)(iVar11 + 0x20) = uVar10;
      *(byte *)(iVar11 + 0x1b) = *(byte *)(iVar11 + 0x1b) | 1;
      *(byte *)(iVar11 + 0x22) = bVar6 & 0x80;
      *(ushort *)(iVar11 + 0x20) = uVar10 | 0xf1e;
      *(byte *)(iVar11 + 0x22) = bVar6 & 0x80 | 0x21;
      *(undefined1 *)((*(short *)(iVar11 + 0x1a) >> 8) + 0xa6 + iVar11) = 3;
      DAT_000847b8 = DAT_000847b8 * 10;
    }
  }
  DAT_000847dc._2_2_ = 0;
  DAT_000847e0 = 0;
  *(undefined4 **)((int)puVar20 + -4) = &DAT_0008de84;
  puVar14 = &DAT_0008d57b;
  puVar24 = &DAT_0008de84;
  for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
    *puVar24 = *puVar14;
    puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
    puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
  }
  for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
    *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
    puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
    puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
  }
  DAT_0008b8f4 = 1;
  DAT_0008b8e8 = 0;
  if (DAT_00084970 != 0) {
    *(undefined4 *)((int)puVar20 + -4) = 0x3126e;
    FUN_0001e424();
    *(undefined4 *)((int)puVar20 + -4) = 0x31273;
    FUN_0006ba10();
  }
  if (DAT_00084974 != 0) {
    *(undefined4 *)((int)puVar20 + -4) = 0x31288;
    FUN_0001e424();
    *(undefined4 *)((int)puVar20 + -4) = 0x3128d;
    FUN_0006ba10();
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x31297;
  iVar8 = FUN_0006ba1c();
  iVar11 = 0;
  if (iVar8 != 0) {
    *(undefined4 *)((int)puVar20 + -4) = 0x312a2;
    iVar11 = FUN_0001dfe8();
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x312b1;
  DAT_00084970 = iVar11;
  iVar8 = FUN_0006ba1c();
  iVar11 = 0;
  if (iVar8 != 0) {
    *(undefined4 *)((int)puVar20 + -4) = 0x312bf;
    iVar11 = FUN_0001dfe8();
  }
  DAT_00084974 = iVar11;
  if ((DAT_00084970 == 0) || (iVar11 == 0)) {
    *(undefined4 *)((int)puVar20 + -4) = 0x312e6;
    FUN_00039518();
  }
  if (DAT_000847e3 == '\0') {
    _DAT_0008bb72 = _DAT_0008bb72 | 1;
  }
  DAT_00084960 = 0;
  *(undefined4 *)((int)puVar20 + -4) = 0x31316;
  FUN_0001b070();
  if (DAT_0008494b != '\0') {
    *(undefined1 *)(DAT_00084970 + 0x4e) = 5;
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x31334;
  FUN_000559c8();
  if (DAT_000847e3 == '\0') {
    *(undefined4 *)((int)puVar20 + -4) = 0x3134c;
    FUN_000559c8();
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x31351;
  FUN_00055dd8();
  *(undefined4 *)((int)puVar20 + -4) = 0x31356;
  FUN_00069d2c();
  *(undefined4 *)((int)puVar20 + -4) = 0x31360;
  FUN_000294a0();
  *(undefined4 **)((int)puVar20 + -4) = DAT_0008e484 + 8000;
  puVar14 = DAT_0008e484;
  puVar24 = DAT_0008e484 + 8000;
  for (iVar11 = 8000; iVar11 != 0; iVar11 = iVar11 + -1) {
    *puVar24 = *puVar14;
    puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
    puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
  }
  for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
    *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
    puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
    puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
  }
  if (DAT_000847e4 == '\x01') {
    *(undefined4 *)((int)puVar20 + -4) = 0x3139b;
    iVar8 = FUN_0006ba1c();
    iVar11 = 0;
    if (iVar8 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x313a4;
      iVar11 = FUN_0005e240();
    }
    DAT_0008e61c = iVar11;
    if (iVar11 == 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x313c1;
      FUN_00039518();
    }
    puVar18 = (undefined1 *)puVar20;
    if (*(int *)(DAT_0008497c + 0x114) != 0) {
      puVar18 = (undefined1 *)((int)puVar20 + -4);
      *(undefined4 *)((int)puVar20 + -4) = 0x46;
      DAT_0008e494 = 1;
      *(undefined4 *)((int)puVar20 + -8) = 0x313f4;
      FUN_0005d368();
    }
    puVar19 = puVar18;
    if (*(int *)(DAT_00084978 + 0x114) != 0) {
      puVar19 = puVar18 + -4;
      *(undefined4 *)(puVar18 + -4) = 0x46;
      DAT_0008e494 = 0;
      *(undefined4 *)(puVar18 + -8) = 0x31424;
      FUN_0005d368();
    }
    for (sVar7 = 0; sVar7 < 0x140; sVar7 = sVar7 + 1) {
      for (sVar13 = 0; sVar13 < 0x28; sVar13 = sVar13 + 1) {
        pcVar21 = (char *)((int)DAT_0008e484 + (int)sVar7 + sVar13 * 0x140);
        if (*pcVar21 == pcVar21[32000]) {
          *pcVar21 = '\0';
        }
      }
    }
    *(undefined4 *)(puVar19 + -4) = 0x31480;
    FUN_0006b900();
    puVar20 = (undefined4 *)(puVar19 + -4);
    *(undefined4 *)(puVar19 + -4) = 0x32;
    *(undefined4 *)(puVar19 + -8) = 0x31490;
    FUN_0005df2c();
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x3149a;
  FUN_000294a0();
  _DAT_0008bb72 = _DAT_0008bb72 & 0xfffffffe;
  *(undefined4 *)((int)puVar20 + -4) = 0x314b3;
  FUN_00056ddc();
  if (DAT_0008e5d4._1_1_ == 3) {
    DAT_000847b4 = '\x01';
    if ((((byte)DAT_0008e5d4 < 4) || ((DAT_000847e3 == '\x01' && ((byte)DAT_0008e5d4 < 6)))) ||
       ((DAT_000847e3 == '\x02' && ((byte)DAT_0008e5d4 == 6)))) {
      DAT_000847b4 = '\0';
    }
    if (DAT_000847e4 == '\x01') {
      DAT_000847b4 = '\0';
    }
    if ((*(char *)(DAT_00084974 + 0x4e) != '\x05') || (DAT_0008494b != '\0')) {
      DAT_000847b4 = '\0';
    }
  }
  if (DAT_000847e3 == '\0') {
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d87b;
    puVar14 = &DAT_0008d57b;
    puVar24 = &DAT_0008d87b;
    for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d57b;
    puVar14 = &DAT_0008de84;
    puVar24 = &DAT_0008d57b;
    for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008de84;
    puVar14 = &DAT_0008d87b;
    puVar24 = &DAT_0008de84;
    for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    if (DAT_0008b954 == '\0') {
      *(undefined4 *)((int)puVar20 + -4) = 0x315bd;
      FUN_0005f2c4();
    }
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d57b;
    puVar14 = &DAT_0008de84;
    puVar24 = &DAT_0008d57b;
    for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    if ((DAT_000847bc == '\0') || (DAT_0008e5d4._1_1_ != 3)) goto LAB_000316b2;
    DAT_000847b4 = '\0';
    *(undefined2 *)(DAT_0008e614 + 0x37a) = 0;
  }
  else {
    *(undefined4 *)((int)puVar20 + -4) = 0x3162b;
    FUN_00029428();
    if (DAT_0008e5d4._1_1_ != 3) goto LAB_000316b2;
    *(undefined4 *)((int)puVar20 + -4) = 0x3164e;
    FUN_0005aa3c();
    if (((byte)DAT_0008e5d4 < 6) || (DAT_000847e3 == '\x02')) {
      *(undefined4 *)((int)puVar20 + -4) = 0x31679;
      FUN_0005aa3c();
    }
    iVar11 = DAT_0008e614;
    cVar5 = DAT_000847e3;
    *(undefined2 *)(DAT_0008e614 + 0x37a) = 0;
    if (cVar5 != '\x02') goto LAB_000316b2;
    *(undefined2 *)(iVar11 + 0xd52) = 1;
    *(undefined1 *)(iVar11 + 0xd4e) = 0xff;
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x316b2;
  FUN_0005aa3c();
LAB_000316b2:
  *(undefined4 *)((int)puVar20 + -4) = 0x316c1;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x316d0;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x316df;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x316ee;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x316fd;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x31713;
  FUN_000573c8();
  *(undefined4 *)((int)puVar20 + -4) = 0x3171f;
  FUN_000294d0();
  *(undefined4 *)((int)puVar20 + -4) = 0x31729;
  FUN_0005e728();
  *(undefined4 **)((int)puVar20 + -4) = DAT_0008e488;
  puVar14 = DAT_0008e484;
  puVar24 = DAT_0008e488;
  for (iVar11 = 16000; iVar11 != 0; iVar11 = iVar11 + -1) {
    *puVar24 = *puVar14;
    puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
    puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
  }
  for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
    *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
    puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
    puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
  }
  DAT_0008e492 = DAT_0008e492 | 0x40;
  bVar25 = DAT_0008e492 == 0;
  puVar14 = puVar20;
  while( true ) {
    pcVar4 = (code *)swi(0x16);
    sVar7 = (*pcVar4)();
    puVar20 = puVar14 + 1;
    if ((bVar25) && ((extraout_DH & 0xf) == 1)) {
      sVar7 = 0;
    }
    bVar26 = sVar7 == 0;
    if (bVar26) break;
    pcVar4 = (code *)swi(0x16);
    (*pcVar4)();
    puVar15 = puVar14 + 2;
    puVar16 = puVar14 + 2;
    bVar25 = false;
    puVar14 = puVar14 + 2;
    if ((bVar26) && (bVar25 = false, puVar14 = puVar15, (extraout_DH_00 & 0xf) == 1)) {
      bVar25 = true;
      puVar14 = puVar16;
    }
  }
  *puVar14 = 0x31788;
  FUN_00055b60();
  *puVar14 = 0x3178d;
  FUN_0006ade9();
  puVar14[0x12] = extraout_EDX;
  if ((&DAT_00081cec)[DAT_0008e5d4._1_1_] != '\0') {
    *puVar14 = 1;
    puVar14[-1] = 0x5f;
    DAT_0008bb76 = 0x3f;
    puVar14[-2] = 1;
    puVar17 = puVar14 + -3;
    puVar14[-3] = (uint)(byte)(&DAT_00081cf4)[DAT_0008e5d4._1_1_];
    puVar14[-4] = 0x317ee;
    FUN_0005ec68();
    if (DAT_000847e3 == '\x01') {
      puVar14[-4] = 1;
      puVar14[-5] = 0x2f;
      puVar14[-6] = 1;
      puVar17 = puVar14 + -7;
      puVar14[-7] = 0x10;
      puVar14[-8] = 0x31816;
      FUN_0005ec68();
    }
    puVar20 = puVar17;
    if (DAT_000847e3 == '\x02') {
      *(undefined4 *)((int)puVar17 + -4) = 1;
      *(undefined4 *)((int)puVar17 + -8) = 0x2f;
      *(undefined4 *)((int)puVar17 + -0xc) = 1;
      puVar20 = (undefined4 *)((int)puVar17 + -0x10);
      *(undefined4 *)((int)puVar17 + -0x10) = 0x13;
      *(undefined4 *)((int)puVar17 + -0x14) = 0x31840;
      FUN_0005ec68();
    }
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d57b;
    puVar14 = &DAT_0008db7b;
    puVar24 = &DAT_0008d57b;
    for (iVar11 = 0x48; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
  }
  iVar11 = DAT_00084978;
  DAT_0008bb64 = 0;
  puVar1 = (ushort *)(DAT_00084978 + 0xa2);
  uVar10 = *(ushort *)(DAT_00084978 + 0xa4);
  *(ushort *)(DAT_00084978 + 0xa0) = *(ushort *)(DAT_00084978 + 0xa0) & 0xf000;
  *(ushort *)(iVar11 + 0xa2) = *puVar1 & 0xfe00;
  *(ushort *)(iVar11 + 0xa4) = uVar10 & 0xf000;
  iVar11 = DAT_0008497c;
  puVar1 = (ushort *)(DAT_0008497c + 0xa2);
  uVar10 = *(ushort *)(DAT_0008497c + 0xa4);
  *(ushort *)(DAT_0008497c + 0xa0) = *(ushort *)(DAT_0008497c + 0xa0) & 0xf000;
  *(ushort *)(iVar11 + 0xa2) = *puVar1 & 0xfe00;
  *(ushort *)(iVar11 + 0xa4) = uVar10 & 0xf000;
  *(undefined4 *)((int)puVar20 + -4) = 0x318f2;
  FUN_0001d6f8();
  *(undefined4 *)((int)puVar20 + -4) = 0x318fc;
  FUN_0001d6f8();
  if ((((*(char *)(DAT_00084974 + 0x4e) != '\x05') || (DAT_0008e5ba >> 0x10 == 5)) ||
      ((byte)DAT_0008e5d4 < 4)) || (((byte)DAT_0008e5d4 < 6 && (DAT_000847e3 == '\x01')))) {
    iVar11 = 0;
    do {
      iVar8 = DAT_00084970 + iVar11;
      if ((*(byte *)(iVar8 + 0xb56) & 0x40) != 0) {
        *(ushort *)(iVar8 + 0xb56) = *(ushort *)(iVar8 + 0xb56) | 2;
      }
      iVar11 = iVar11 + 0x230;
    } while (iVar11 != 0x9920);
  }
  iVar11 = 0;
  do {
    iVar8 = DAT_00084974 + iVar11;
    if ((*(byte *)(iVar8 + 0xb56) & 0x40) != 0) {
      *(ushort *)(iVar8 + 0xb56) = *(ushort *)(iVar8 + 0xb56) | 2;
    }
    iVar11 = iVar11 + 0x230;
  } while (iVar11 != 0x9920);
  DAT_000905f5 = '\0';
  DAT_000905f6 = '\0';
  DAT_00090619 = '\0';
  DAT_000905f4 = (byte)((ushort)(DAT_0008e5e4 << 0xd) >> 0xe) + 1;
  DAT_0009061a = '\0';
  DAT_00090618 = DAT_000905f4;
LAB_000319d7:
  *(undefined4 *)((int)puVar20 + -4) = 0x319e6;
  FUN_0002ebdc();
  *(undefined4 *)((int)puVar20 + -4) = 0x319f5;
  FUN_0002ebdc();
  *(undefined4 *)((int)puVar20 + -4) = 0x31a05;
  FUN_00069648();
  *(undefined4 *)((int)puVar20 + -4) = 0x31a15;
  FUN_00069648();
  do {
    *(undefined4 *)((int)puVar20 + -4) = 0x31a1f;
    FUN_00069648();
  } while (extraout_EDX_00 != 0x8efe8);
  if ((DAT_000847e4 != '\x01') && ((DAT_0008e5e4 & 6) != 0)) {
    *(undefined4 *)((int)puVar20 + -4) = 0x31a49;
    FUN_00069444();
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x31a58;
  FUN_00069444();
  iVar11 = DAT_0008e614;
  *(undefined1 *)(DAT_0008e614 + 0x17a) = 10;
  *(undefined4 *)((int)puVar20 + 0x48) = 0;
  *(undefined1 *)(iVar11 + 0x17b) = 0x10;
  cVar5 = *(char *)((int)puVar20 + 0x48) + '\x17';
  do {
    iVar11 = *(int *)((int)puVar20 + 0x48) + 1;
    *(char *)(DAT_0008e614 + 0x16f + *(int *)((int)puVar20 + 0x48)) = cVar5;
    iVar8 = DAT_00084978;
    cVar5 = cVar5 + '\x01';
    *(int *)((int)puVar20 + 0x48) = iVar11;
  } while (iVar11 < 7);
  *(undefined1 *)((int)puVar20 + 0x7c) = 0;
  *(byte *)(DAT_00084978 + 0x9b) = *(byte *)(DAT_00084978 + 0x9b) & 0xfd;
  iVar11 = DAT_0008497c;
  *(byte *)(DAT_0008497c + 0x9b) = *(byte *)(DAT_0008497c + 0x9b) & 0xfd;
  *(byte *)(iVar8 + 0x9b) = *(byte *)(iVar8 + 0x9b) & 0xfb;
  *(byte *)(iVar11 + 0x9b) = *(byte *)(iVar11 + 0x9b) & 0xfb;
  iVar11 = DAT_00084970;
  *(undefined4 *)(DAT_00084970 + 0xa0) = 0;
  *(undefined4 *)(iVar11 + 0xa4) = 0;
  iVar11 = DAT_00084974;
  *(undefined4 *)(DAT_00084974 + 0xa0) = 0;
  *(undefined4 *)(iVar11 + 0xa4) = 0;
  DAT_0008494c = '\0';
  DAT_0008e4c0 = 0;
  *(undefined4 *)((int)puVar20 + -4) = 0x31b13;
  FUN_00027348();
  iVar11 = DAT_00084974;
  *(byte *)(DAT_00084970 + 0x93d) = *(byte *)(DAT_00084970 + 0x93d) & 0xf7;
  *(byte *)(iVar11 + 0x93d) = *(byte *)(iVar11 + 0x93d) & 0xf7;
  *(byte *)(DAT_0008e614 + 0x120) = *(byte *)(DAT_0008e614 + 0x120) & 0xfd;
  DAT_0008e4bc = 0x50;
  *(undefined4 *)((int)puVar20 + 0x50) = 2;
  *(undefined2 *)((int)puVar20 + 0x4c) = 0;
  *(undefined4 *)((int)puVar20 + -4) = 0x31b6f;
  FUN_00027128();
  *(undefined4 *)((int)puVar20 + 0x68) = 0;
  *(undefined4 *)((int)puVar20 + -4) = 0x31b8b;
  FUN_00027128();
  *(undefined4 *)((int)puVar20 + -4) = 0x31ba3;
  FUN_00027128();
  *(undefined4 *)((int)puVar20 + -4) = 0x31bbb;
  FUN_00027128();
  *(undefined4 *)((int)puVar20 + -4) = 0x31bd3;
  FUN_00027128();
  *(undefined4 *)((int)puVar20 + -4) = 0x31beb;
  FUN_00027128();
  *(undefined2 *)(DAT_00084978 + 0x108) = *(undefined2 *)(DAT_00084978 + 0x10a);
  iVar11 = DAT_00084970;
  *(ushort *)(DAT_00084970 + 0x936) = *(ushort *)(DAT_00084970 + 0x936) & 0xfc00;
  *(undefined4 *)(iVar11 + 0x88) = 0;
  *(byte *)(iVar11 + 0x93c) = *(byte *)(iVar11 + 0x93c) & 0x80;
  *(undefined4 *)(DAT_00084970 + 0xa8) = 0x6e00;
  iVar11 = DAT_00084970;
  *(undefined1 *)(DAT_00084970 + 0x4c) = 0xb;
  *(undefined4 *)(iVar11 + 0xac) = 0xbe00;
  *(undefined4 *)(iVar11 + 0x98) = 0;
  *(byte *)(iVar11 + 0x940) = *(byte *)(iVar11 + 0x940) & 0xfd;
  iVar8 = DAT_00084978;
  *(int *)(iVar11 + 0x950) = *(int *)(DAT_00084978 + 0x22) >> 0x10;
  *(int *)(iVar11 + 0x954) = *(int *)(iVar8 + 0x24) >> 0x10;
  *(undefined2 *)(DAT_0008497c + 0x108) = *(undefined2 *)(DAT_0008497c + 0x10a);
  iVar11 = DAT_00084974;
  puVar1 = (ushort *)(DAT_00084974 + 0x936);
  bVar6 = *(byte *)(DAT_00084974 + 0x93c);
  *(undefined4 *)(DAT_00084974 + 0x88) = 0;
  *(ushort *)(iVar11 + 0x936) = *puVar1 & 0xfc00;
  *(byte *)(iVar11 + 0x93c) = bVar6 & 0x80;
  *(undefined4 *)(DAT_00084974 + 0xa8) = 0xd200;
  iVar8 = DAT_00084974;
  *(undefined1 *)(DAT_00084974 + 0x4c) = 0xb;
  *(undefined4 *)(iVar8 + 0xac) = 0xbe00;
  *(undefined4 *)(iVar8 + 0x98) = 0;
  iVar11 = DAT_0008497c;
  *(byte *)(iVar8 + 0x940) = *(byte *)(iVar8 + 0x940) | 2;
  *(int *)(iVar8 + 0x950) = *(int *)(iVar11 + 0x22) >> 0x10;
  *(undefined1 *)((int)puVar20 + 0x70) = 0;
  iVar11 = *(int *)(iVar11 + 0x24);
  *(undefined1 *)((int)puVar20 + 0x88) = 0;
  *(int *)(iVar8 + 0x954) = iVar11 >> 0x10;
  *(undefined4 *)((int)puVar20 + -4) = 0x31d3d;
  FUN_000271f0();
  *(undefined4 *)((int)puVar20 + -4) = 0x31d42;
  FUN_00055ee4();
  DAT_0008b8fa = '\x01';
  DAT_0008b8fb = '\x01';
  DAT_0008b8fc = '\x01';
  DAT_0008b8fd = '\x01';
  DAT_0008b8fe = '\x01';
  DAT_0008b8ff = '\x01';
  *(undefined4 *)((int)puVar20 + -4) = 0x31d6d;
  FUN_000696d0();
  *(undefined1 *)((int)puVar20 + 0x6c) = extraout_DL_01;
  DAT_00084962 = 1;
  *(undefined1 *)((int)puVar20 + 0x84) = 0;
  *(undefined1 *)((int)puVar20 + 0x74) = 0;
  *(undefined1 *)((int)puVar20 + 0x80) = 0;
  *(undefined4 *)(DAT_00084970 + 0x48) = 0;
  cVar5 = DAT_000905ee;
  *(undefined1 *)((int)puVar20 + 0x78) = 0;
  *(undefined4 *)(DAT_00084974 + 0x48) = 0;
  if (cVar5 != '\0') {
    *(undefined4 *)((int)puVar20 + -4) = 0x31dc0;
    FUN_0006b900();
    uVar9 = 0;
    DAT_000905ee = '\0';
    goto LAB_000332a1;
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x31dd9;
  FUN_0002ebdc();
  uVar9 = *(undefined4 *)((int)puVar20 + 0x60);
  *(undefined4 *)((int)puVar20 + -4) = 0x31de7;
  FUN_0002ebdc();
  if ((short)uVar9 == 0) {
    *(char *)((int)puVar20 + 0x94) = *(char *)((int)puVar20 + 100) + '@';
    *(char *)((int)puVar20 + 0x98) = *(char *)((int)puVar20 + 100) + '2';
    do {
      *(undefined4 *)((int)puVar20 + -4) = 0x31e18;
      FUN_00027348();
      iVar11 = DAT_0008e618;
      cVar5 = DAT_00084385;
      if (DAT_0008b8f6 != 0) {
        out(0x3c8,0);
        out(0x3c9,0);
        out(0x3c9,0);
        out(0x3c9,0);
        out(0x3c8,0);
        do {
          bVar6 = in(0x3da);
        } while ((bVar6 & 8) == 0);
        do {
          bVar6 = in(0x3da);
        } while ((bVar6 & 8) != 0);
        out(0x3c9,0x3f);
        out(0x3c9,0);
        out(0x3c9,0);
      }
      *(undefined4 *)(DAT_0008e618 + 4) = 0;
      if (cVar5 == '\x01') {
        *(undefined1 *)(iVar11 + 8) = 0xff;
      }
      *(undefined4 *)((int)puVar20 + -4) = 0x31e87;
      FUN_00057970();
      *(undefined4 *)((int)puVar20 + -4) = 0x31e91;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31e9b;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31ea5;
      FUN_00011b3c();
      *(undefined4 *)((int)puVar20 + -4) = 0x31eaf;
      FUN_00011b3c();
      *(undefined4 *)((int)puVar20 + -4) = 0x31eb9;
      FUN_000178c8();
      *(undefined4 *)((int)puVar20 + -4) = 0x31ec3;
      FUN_000178c8();
      *(undefined4 *)((int)puVar20 + -4) = 0x31ed3;
      FUN_0001115c();
      if (*(char *)(DAT_00084970 + 0x4e) == '\x05') {
        *(undefined4 *)((int)puVar20 + -4) = 0x31ee7;
        FUN_0001aae0();
      }
      if (*(char *)(DAT_00084974 + 0x4e) == '\x05') {
        *(undefined4 *)((int)puVar20 + -4) = 0x31efb;
        FUN_0001aae0();
      }
      *(undefined4 *)((int)puVar20 + -4) = 0x31f05;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f0f;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f1f;
      FUN_0003092c();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f29;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f33;
      FUN_000112a4();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f42;
      FUN_00058448();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f4c;
      FUN_000514f0();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f5b;
      FUN_000514f0();
      *(undefined4 *)((int)puVar20 + -4) = 0x31f6a;
      FUN_0005e45c();
      if ((CONCAT22(uRam0008439a,DAT_00084396._2_2_) / 0x3c) * 0x3c -
          CONCAT22(uRam0008439a,DAT_00084396._2_2_) == 0) {
        *(undefined4 *)((int)puVar20 + -4) = 0x31f87;
        FUN_0002df98();
        *(undefined1 *)((int)puVar20 + 0x40) = extraout_CL;
        *(undefined4 *)((int)puVar20 + -4) = 0x31f94;
        uVar9 = FUN_00055cc4();
        *(undefined4 *)((int)puVar20 + 0x3c) = uVar9;
        *(undefined4 *)((int)puVar20 + -4) = 0x31fb8;
        FUN_0002d1f4();
      }
      *(undefined4 *)((int)puVar20 + -4) = 0x31fbd;
      FUN_0002e5c4();
      iVar11 = CONCAT22(uRam0008439a,DAT_00084396._2_2_) + 1;
      DAT_00084396._2_2_ = (short)iVar11;
      uRam0008439a = (undefined2)((uint)iVar11 >> 0x10);
      *(undefined4 *)((int)puVar20 + -4) = 0x31fd4;
      FUN_00052f50();
      *(undefined4 *)((int)puVar20 + -4) = 0x31fde;
      FUN_00052f50();
      *(undefined4 *)((int)puVar20 + -4) = 0x31fe8;
      FUN_0001667c();
      *(undefined4 *)((int)puVar20 + -4) = 0x31ff2;
      FUN_0001667c();
      *(byte *)(DAT_00084970 + 0x932) = *(byte *)(DAT_00084970 + 0x932) & 0xef;
      *(byte *)(DAT_00084974 + 0x932) = *(byte *)(DAT_00084974 + 0x932) & 0xef;
      *(undefined4 *)((int)puVar20 + -4) = 0x32014;
      FUN_00058034();
      DAT_0008bb64 = DAT_0008bb64 + 1;
      sVar7 = *(short *)(DAT_0008e618 + 4);
      if (((DAT_00084884 != '\0') && (DAT_0008486d != '\0')) && (DAT_00084860 != '\0')) {
        *(undefined1 *)((int)puVar20 + 0x90) = 1;
        DAT_0008bb64 = 0;
        *(undefined4 *)((int)puVar20 + -4) = 0x3205c;
        FUN_00055b60();
        *(undefined4 *)((int)puVar20 + -4) = 0x32061;
        FUN_0006ade9();
        *(undefined4 *)((int)puVar20 + 0x44) = extraout_EDX_01;
      }
      if ((sVar7 == 0xdc) && (*(short *)((int)puVar20 + 0x58) == 0)) {
        DAT_0008e4e8 = DAT_0008e4e8 + 1;
        if (0x13 < DAT_0008e4e8) {
          DAT_0008e4e8 = 0x13;
        }
        _DAT_0008bb72 = CONCAT22((undefined2)DAT_0008e4e8,DAT_0008bb72);
        *(undefined4 *)((int)puVar20 + 0x58) = 5;
      }
      if ((sVar7 == 0xdb) && (*(short *)((int)puVar20 + 0x58) == 0)) {
        if (DAT_0008e4e8 != 0) {
          DAT_0008e4e8 = DAT_0008e4e8 - 1;
        }
        _DAT_0008bb72 = CONCAT22((undefined2)DAT_0008e4e8,DAT_0008bb72);
        *(undefined4 *)((int)puVar20 + 0x58) = 5;
      }
      if (((sVar7 == 0x3f9) && (DAT_0008e4bc == 0)) && (DAT_0008e4c0 == 0)) {
        _DAT_0008bb72 = _DAT_0008bb72 | 2;
        *(undefined4 *)((int)puVar20 + -4) = 0x3211a;
        FUN_00055d00();
        *(undefined4 *)((int)puVar20 + -4) = 0x3211f;
        FUN_00030908();
        *(undefined4 *)((int)puVar20 + -4) = 0x3212b;
        FUN_0005a138();
        *(undefined4 *)((int)puVar20 + -4) = 0x32135;
        FUN_00055bfc();
        _DAT_0008bb72 = _DAT_0008bb72 & 0xfffffffd;
      }
      if (((sVar7 == 0xd3) && (DAT_0008e4bc == 0)) && (DAT_0008e4c0 == 0)) {
        _DAT_0008bb72 = _DAT_0008bb72 | 2;
        *(undefined4 *)((int)puVar20 + -4) = 0x32176;
        FUN_00037b80();
        *(undefined4 *)((int)puVar20 + -4) = 0x3217b;
        FUN_00030908();
        *(undefined4 *)((int)puVar20 + -4) = 0x32185;
        FUN_00055bfc();
        _DAT_0008bb72 = _DAT_0008bb72 & 0xfffffffd;
      }
      uVar9 = _DAT_00084388;
      if ((sVar7 == 0xe0) && (DAT_0008494b != '\0')) {
        sVar7 = 0;
        DAT_0008494b = '\0';
        *(undefined4 *)((int)puVar20 + 0x60) = 1;
        DAT_0008494c = '\x01';
      }
      if (((sVar7 == 0xe0) && (DAT_0008e4bc == 0)) && (DAT_0008e4c0 == 0)) {
        _DAT_0008bb72 = _DAT_0008bb72 | 2;
        *(undefined4 *)((int)puVar20 + -4) = 0x321fc;
        thunk_FUN_0003396c();
        if (*(byte *)(DAT_0008e618 + 8) == _DAT_00084380) {
          DAT_000905ed = 1;
          *(undefined4 *)((int)puVar20 + -4) = 0x32225;
          FUN_00063314();
          *(undefined4 *)((int)puVar20 + -4) = 0x3222a;
          FUN_0002f128();
          if (DAT_0008494c == '\x01') {
            *(undefined4 *)((int)puVar20 + 0x60) = 1;
          }
          else if (DAT_00084385 != '\x01') {
            *(undefined4 *)((int)puVar20 + -4) = 0x32256;
            FUN_00055bfc();
          }
        }
        else {
          *(undefined4 *)((int)puVar20 + -4) = 0x3225d;
          FUN_0002f0b8();
        }
        *(undefined4 *)((int)puVar20 + -4) = 0x32262;
        FUN_0002f094();
        *(undefined4 *)((int)puVar20 + -4) = 0x32267;
        FUN_00030908();
        *(undefined4 *)((int)puVar20 + -4) = 0x3227a;
        FUN_0005a138();
        *(undefined4 *)((int)puVar20 + -4) = 0x32289;
        FUN_00057d68();
        _DAT_0008bb72 = _DAT_0008bb72 & 0xfffffffd;
      }
      _DAT_00084388 = uVar9;
      if (DAT_0008e4bc < 1) {
        _DAT_0008bb72 = _DAT_0008bb72 | 0x10;
      }
      else {
        _DAT_0008bb72 = _DAT_0008bb72 & 0xffffffef;
        *(undefined1 *)(DAT_00084970 + 0x4c) = 0xb;
        *(undefined1 *)(DAT_00084974 + 0x4c) = 0xb;
        DAT_0008e4bc = DAT_0008e4bc + -1;
        if (DAT_0008e4bc == 0) {
          *(undefined2 *)((int)puVar20 + 0x4c) = 100;
        }
        *(short *)((int)puVar20 + 0x4c) = *(short *)((int)puVar20 + 0x4c) + 4;
        if (*(int *)((int)puVar20 + 0x4a) >> 0x10 < 0x41) {
          *(undefined4 *)((int)puVar20 + -4) = 0;
          DAT_0008bb76 = *(undefined1 *)((int)puVar20 + 0x4c);
          *(undefined4 *)((int)puVar20 + -8) = 0xff;
          *(undefined4 *)((int)puVar20 + -0xc) = 0;
          *(int *)((int)puVar20 + -0x10) = 0x40 - (*(int *)((int)puVar20 + 0x4a) >> 0x10);
          *(undefined4 *)((int)puVar20 + -0x14) = 0x32325;
          FUN_0005ec68();
          puVar20 = (undefined4 *)((int)puVar20 + -0x10);
        }
        else {
          *(undefined2 *)((int)puVar20 + 0x4c) = 0x40;
        }
        *(undefined4 *)((int)puVar20 + -4) = 0x3232f;
        FUN_00017d20();
        *(undefined4 *)((int)puVar20 + -4) = 0x32339;
        FUN_00017d20();
        iVar11 = DAT_0008e614;
        if (DAT_0008e4bc == 0x14) {
          pbVar2 = (byte *)(DAT_0008e614 + 0x1730);
          *(undefined2 *)(DAT_0008e614 + 0x1724) = 0;
          *(byte *)(iVar11 + 0x1730) = *pbVar2 | 1;
        }
        iVar11 = DAT_0008e614;
        if (DAT_0008e4bc == 0x3c) {
          if (((DAT_0008e5e4 & 6) != 0) && (DAT_000847e4 == '\x02')) {
            *(byte *)(DAT_0008e614 + 0xf50) = *(byte *)(DAT_0008e614 + 0xf50) | 1;
            bVar6 = *(byte *)(iVar11 + 0x1148);
            *(undefined4 *)((int)puVar20 + 0x48) = 0;
            *(byte *)(iVar11 + 0x1148) = bVar6 | 1;
            *(undefined2 *)(iVar11 + 0xf44) = 0;
            *(undefined2 *)(iVar11 + 0x113c) = 0;
            do {
              *(undefined4 *)((int)puVar20 + -4) = 0x323e0;
              FUN_000653c4();
              iVar11 = *(int *)((int)puVar20 + 0x48);
              *(int *)((int)puVar20 + 0x48) = iVar11 + 1;
            } while (iVar11 + 1 < 8);
            cVar5 = *(char *)((int)puVar20 + 0x98);
            *(undefined4 *)((int)puVar20 + 0x48) = 0;
            do {
              uVar12 = 0xffffffff;
              pcVar21 = *(char **)(DAT_0008e614 + 0x10f0);
              do {
                if (uVar12 == 0) break;
                uVar12 = uVar12 - 1;
                cVar3 = *pcVar21;
                pcVar21 = pcVar21 + (uint)bVar27 * -2 + 1;
              } while (cVar3 != '\0');
              if (~uVar12 - 1 <= *(uint *)((int)puVar20 + 0x48)) goto LAB_0003246c;
              pcVar21 = (char *)(*(int *)(DAT_0008e614 + 0x10f0) + *(uint *)((int)puVar20 + 0x48));
              if ((*pcVar21 == 's') && (pcVar21[1] == '0')) {
                pcVar21[2] = cVar5;
                *(undefined4 *)((int)puVar20 + 0x48) = 10000;
              }
              *(int *)((int)puVar20 + 0x48) = *(int *)((int)puVar20 + 0x48) + 1;
            } while( true );
          }
          pbVar2 = (byte *)(DAT_0008e614 + 0x1928);
          *(undefined2 *)(DAT_0008e614 + 0x191c) = 0;
          *(byte *)(iVar11 + 0x1928) = *pbVar2 | 1;
        }
      }
LAB_0003246c:
      iVar11 = DAT_0008e614;
      if (DAT_0008e4c0 < 1) {
        if (((*(int *)(DAT_00084978 + 0x106) >> 0x10 < 0) ||
            (*(int *)(DAT_0008497c + 0x106) >> 0x10 < 0)) &&
           (*(char *)((int)puVar20 + 0x7c) == '\0')) {
          DAT_0008e4c0 = 0x50;
          *(undefined4 *)((int)puVar20 + -4) = 0x325c4;
          FUN_00027e9c();
          uVar9 = *(undefined4 *)((int)puVar20 + 100);
          *(undefined4 *)((int)puVar20 + -4) = 0x325d2;
          FUN_0005e500();
          DAT_0008b8f0 = CONCAT22(extraout_CX,(undefined2)DAT_0008b8f0);
          *(short *)((int)puVar20 + 100) = (short)uVar9 + 1;
          *(char *)((int)puVar20 + 0x94) = *(char *)((int)puVar20 + 0x94) + '\x01';
          iVar11 = *(int *)(DAT_00084978 + 0x106);
          *(char *)((int)puVar20 + 0x98) = *(char *)((int)puVar20 + 0x98) + '\x01';
          if (iVar11 >> 0x10 < 0) {
            DAT_00090619 = DAT_00090619 + '\x01';
            DAT_000847e0 = DAT_000847e0 + 1;
            DAT_000905f6 = DAT_000905f6 + '\x01';
          }
          if (*(int *)(DAT_0008497c + 0x106) >> 0x10 < 0) {
            if ((DAT_0008e5d4._1_1_ == 3) && (DAT_000847e3 != '\0')) {
              DAT_000847bc = '\x01';
            }
            DAT_000905f5 = DAT_000905f5 + '\x01';
            DAT_000847dc._2_2_ = DAT_000847dc._2_2_ + 1;
            DAT_0009061a = DAT_0009061a + '\x01';
          }
          *(undefined4 *)((int)puVar20 + -4) = 0x32696;
          FUN_00055ee4();
        }
      }
      else {
        if ((DAT_0008e4c0 == 0x46) && (*(char *)((int)puVar20 + 0x7c) == '\0')) {
          iVar8 = *(int *)(DAT_00084978 + 0x106);
          *(undefined1 *)((int)puVar20 + 0x7c) = 1;
          if (((iVar8 >> 0x10 < 0) ||
              ((*(char *)(DAT_00084970 + 0x4e) == '\x05' || (*(char *)(DAT_00084970 + 0x4e) == '\t')
               ))) && ((*(int *)(DAT_0008497c + 0x106) >> 0x10 < 0 ||
                       ((*(char *)(DAT_00084974 + 0x4e) == '\x05' ||
                        (*(char *)(DAT_00084974 + 0x4e) == '\t')))))) {
            pbVar2 = (byte *)(DAT_0008e614 + 0x1340);
            *(undefined2 *)(DAT_0008e614 + 0x1334) = 0;
            *(byte *)(iVar11 + 0x1340) = *pbVar2 | 1;
          }
          else {
            pbVar2 = (byte *)(DAT_0008e614 + 0x1538);
            *(undefined2 *)(DAT_0008e614 + 0x152c) = 0;
            *(byte *)(iVar11 + 0x1538) = *pbVar2 | 1;
          }
        }
        *(undefined4 *)((int)puVar20 + -4) = 0x32530;
        FUN_00055bfc();
        DAT_0008e4c0 = DAT_0008e4c0 + -1;
        if (0x19 < DAT_0008b8f0 >> 0x10) {
          DAT_0008b8f0 = CONCAT22(0x19,(undefined2)DAT_0008b8f0);
        }
        if (DAT_0008b8f0._2_2_ != 0) {
          DAT_0008b8f0 = CONCAT22(DAT_0008b8f0._2_2_ + -1,(undefined2)DAT_0008b8f0);
        }
      }
      if (DAT_0008e4c0 == 1) {
        *(undefined4 *)((int)puVar20 + 0x60) = 1;
      }
      if ((DAT_00084981 != '\0') && (DAT_000847b4 != '\0')) {
        *(byte *)(DAT_0008e614 + 0x1b20) = *(byte *)(DAT_0008e614 + 0x1b20) | 1;
      }
      *(undefined4 *)((int)puVar20 + -4) = 0x326ca;
      thunk_FUN_0003396c();
      if (((int)_DAT_0008bb72 >> 0x10 < 10) && (DAT_00084385 == '\0')) {
        *(undefined4 *)((int)puVar20 + -4) = 0x326ea;
        FUN_00058448();
        *(undefined4 *)((int)puVar20 + -4) = 0x326f6;
        FUN_000514f0();
        *(undefined4 *)((int)puVar20 + -4) = 0x32702;
        FUN_000514f0();
      }
      if ((int)_DAT_0008bb72 >> 0x10 < 10) {
        *(undefined4 *)((int)puVar20 + -4) = 0x32724;
        FUN_00055bfc();
      }
      if (DAT_0008b8e8 != 0) {
        if (DAT_0008b8e8 < 0) {
          DAT_0008b8e8 = -DAT_0008b8e8;
        }
        else {
          if (DAT_0008b8e8 == 100) {
            DAT_0008b8e8 = 0;
            *(undefined4 *)((int)puVar20 + -4) = 0x32756;
            FUN_00055bfc();
          }
          if (DAT_0008e4c0 == 0) {
            DAT_0008b8e8 = DAT_0008b8e8 + -4;
          }
          else {
            DAT_0008b8e8 = DAT_0008b8e8 + -2;
          }
          if (DAT_0008b8e8 < 2) {
            DAT_0008b8e8 = 0;
          }
        }
      }
      puVar18 = (undefined1 *)puVar20;
      if (DAT_0008b8fe != '\0') {
        puVar18 = (undefined1 *)((int)puVar20 + -4);
        *(undefined4 *)((int)puVar20 + -4) = 0x11;
        *(undefined4 *)((int)puVar20 + -8) = 0x327a4;
        FUN_0005efbc();
        DAT_0008b8fe = '\0';
      }
      puVar19 = puVar18;
      if (DAT_0008b8ff != '\0') {
        puVar19 = puVar18 + -4;
        *(undefined4 *)(puVar18 + -4) = 0x11;
        *(undefined4 *)(puVar18 + -8) = 0x327d0;
        FUN_0005efbc();
        DAT_0008b8ff = '\0';
      }
      puVar18 = puVar19;
      if (DAT_0008b8fc != '\0') {
        puVar18 = puVar19 + -4;
        *(undefined4 *)(puVar19 + -4) = 0xc;
        *(undefined4 *)(puVar19 + -8) = 0x327f9;
        FUN_0005efbc();
        DAT_0008b8fc = '\0';
      }
      puVar19 = puVar18;
      if (DAT_0008b8fd != '\0') {
        puVar19 = puVar18 + -4;
        *(undefined4 *)(puVar18 + -4) = 0xc;
        *(undefined4 *)(puVar18 + -8) = 0x32825;
        FUN_0005efbc();
        DAT_0008b8fd = '\0';
      }
      puVar18 = puVar19;
      if (DAT_0008b8fa != '\0') {
        puVar18 = puVar19 + -4;
        *(undefined4 *)(puVar19 + -4) = 0x28;
        *(undefined4 *)(puVar19 + -8) = 0x32851;
        FUN_0005efbc();
        DAT_0008b8fa = '\0';
      }
      puVar19 = puVar18;
      if (DAT_0008b8fb != '\0') {
        puVar19 = puVar18 + -4;
        *(undefined4 *)(puVar18 + -4) = 0x28;
        *(undefined4 *)(puVar18 + -8) = 0x3287d;
        FUN_0005efbc();
        DAT_0008b8fb = '\0';
      }
      if (DAT_0008b8f4 == 0) {
        *(undefined4 *)(puVar19 + -4) = 0x32899;
        FUN_0005cea8();
      }
      else {
        *(undefined4 *)(puVar19 + -4) = 0x328a5;
        FUN_0005f274();
      }
      *(undefined4 *)(puVar19 + -4) = 0x328af;
      FUN_0005cd48();
      if (((int)_DAT_0008bb72 >> 0x10 < 8) && (DAT_00084385 == '\0')) {
        *(undefined4 *)(puVar19 + -4) = 0x328cf;
        FUN_00058448();
        *(undefined4 *)(puVar19 + -4) = 0x328db;
        FUN_000514f0();
        *(undefined4 *)(puVar19 + -4) = 0x328e7;
        FUN_000514f0();
      }
      puVar20 = (undefined4 *)puVar19;
      if (puVar19[0x90] != '\0') {
        *(undefined4 **)(puVar19 + -4) = &DAT_000835b0;
        puVar20 = &DAT_000835b4;
        puVar14 = &DAT_000835b0;
        for (iVar11 = 0x1d; iVar11 != 0; iVar11 = iVar11 + -1) {
          *puVar14 = *puVar20;
          puVar20 = puVar20 + (uint)bVar27 * -2 + 1;
          puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
        }
        for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
          *(undefined1 *)puVar14 = *(undefined1 *)puVar20;
          puVar20 = (undefined4 *)((int)puVar20 + (uint)bVar27 * -2 + 1);
          puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
        }
        *(undefined4 *)(puVar19 + -4) = 0x32919;
        _DAT_00083624 = FUN_00055b60();
        if (10 < DAT_0008bb64) {
          *(undefined4 *)(puVar19 + -4) = 0x32932;
          FUN_00055b60();
          *(undefined4 *)(puVar19 + -4) = 0x3293d;
          FUN_0006ade9();
          *(undefined4 *)(puVar19 + -4) = 0x32942;
          FUN_0006ae1c();
          *(undefined4 *)(puVar19 + -4) = 0x32957;
          FUN_0006ade9();
          *(undefined4 *)(puVar19 + -4) = 0x3295c;
          FUN_0006afd9();
          *(undefined4 *)(puVar19 + -4) = 0x32965;
          FUN_0006c3c2();
          *(undefined4 *)(puVar19 + -4) = 0x3296a;
          uVar9 = FUN_0006b4d6();
          *(undefined4 *)(puVar19 + -4) = uVar9;
          *(undefined4 *)(puVar19 + -8) = 0x32970;
          FUN_00055b60();
          *(undefined4 *)(puVar19 + -8) = 0x3297b;
          FUN_0006ade9();
          *(undefined4 *)(puVar19 + -8) = 0x3298b;
          FUN_0006c3c2();
          *(undefined4 *)(puVar19 + -8) = 0x32990;
          uVar9 = FUN_0006b4d6();
          *(undefined4 *)(puVar19 + -8) = uVar9;
          *(int *)(puVar19 + -0xc) = (int)DAT_00084396._2_2_;
          *(char **)(puVar19 + -0x10) = s_C__i_SHORT_TERM_FPS__i_LONG_TERM_000808a6;
          *(undefined1 **)(puVar19 + -0x14) = &DAT_00086aa8;
          *(undefined4 *)(puVar19 + -0x18) = 0x329a9;
          FUN_0006bd09();
        }
        *(undefined4 *)(puVar19 + -4) = 0xff;
        *(undefined4 *)(puVar19 + -8) = 0xe7;
        *(undefined4 *)(puVar19 + -0xc) = 0x329cc;
        FUN_0003474c();
        puVar20 = (undefined4 *)(puVar19 + -0xc);
        *(undefined4 *)(puVar19 + -0xc) = 199;
        iVar11 = -1;
        pcVar21 = &DAT_00086aa8;
        do {
          if (iVar11 == 0) break;
          iVar11 = iVar11 + -1;
          cVar5 = *pcVar21;
          pcVar21 = pcVar21 + (uint)bVar27 * -2 + 1;
        } while (cVar5 != '\0');
        *(undefined4 *)(puVar19 + -0x10) = 0x329f4;
        FUN_0005efbc();
      }
      DAT_0008b8f4 = 0;
      if ((*(int *)(DAT_00084978 + 0x106) >> 0x10 < 0) ||
         (*(int *)(DAT_0008497c + 0x106) >> 0x10 < 0)) {
        if ((*(short *)((int)puVar20 + 0x68) == 0) &&
           ((*(short *)((int)puVar20 + 0x50) == 0 && (*(char *)(DAT_00084974 + 0x4e) == '\x05')))) {
          *(undefined4 *)((int)puVar20 + -4) = 0x32a4d;
          FUN_00030608();
          *(undefined4 *)((int)puVar20 + 0x68) = extraout_EDX_02;
        }
        *(int *)((int)puVar20 + 0x50) = *(int *)((int)puVar20 + 0x50) + -1;
      }
      if (((((*(char *)(DAT_00084970 + 0x4e) != '\x05') &&
            (*(char *)(DAT_00084974 + 0x4e) == '\x05')) && (DAT_0008e4c0 < 0x1f)) &&
          ((DAT_0008e4c0 != 0 && (DAT_0008494b == '\0')))) &&
         (((*(char *)((int)puVar20 + 0x80) == '\0' ||
           ((*(char *)((int)puVar20 + 0x70) == '\0' || (*(char *)((int)puVar20 + 0x74) != '\0'))))
          || (*(char *)((int)puVar20 + 0x6c) != '\0')))) {
        if (*(int *)(DAT_00084978 + 0x106) >> 0x10 < 0) {
          *(undefined1 *)((int)puVar20 + 0x70) = 1;
          *(undefined1 *)((int)puVar20 + 0x84) = 1;
          *(undefined1 *)((int)puVar20 + 0x80) = 1;
        }
        else {
          DAT_0008e4c0 = 0x1d;
          if (*(short *)(DAT_00084978 + 0x10a) == *(short *)(DAT_00084978 + 0x108)) {
            if ((*(char *)((int)puVar20 + 0x88) == '\0') && (*(char *)((int)puVar20 + 0x70) == '\0')
               ) {
              *(undefined1 *)((int)puVar20 + 0x88) = 0x34;
              *(undefined1 *)((int)puVar20 + 0x6c) = 0x14;
            }
          }
          else {
            *(undefined1 *)((int)puVar20 + 0x70) = 1;
          }
          if (*(int *)(DAT_00084978 + 0x106) >> 0x10 == 0) {
            *(undefined1 *)((int)puVar20 + 0x80) = 1;
          }
          else if ((*(char *)((int)puVar20 + 0x78) == '\0') &&
                  (*(char *)((int)puVar20 + 0x80) == '\0')) {
            *(undefined1 *)((int)puVar20 + 0x78) = 0x34;
          }
          if (*(char *)((int)puVar20 + 0x88) == '3') {
            *(undefined4 *)((int)puVar20 + -4) = 0x32b93;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32ba4;
            FUN_0001a594();
          }
          if (*(char *)((int)puVar20 + 0x78) == '3') {
            *(undefined4 *)((int)puVar20 + -4) = 0x32c13;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32c22;
            FUN_0001a594();
          }
          if (*(char *)((int)puVar20 + 0x74) == 'e') {
            *(undefined4 *)((int)puVar20 + -4) = 0x32c64;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32c73;
            FUN_0001a594();
          }
          if ((*(char *)((int)puVar20 + 0x88) == '\x01') && (*(char *)((int)puVar20 + 0x70) == '\0')
             ) {
            *(undefined4 *)((int)puVar20 + -4) = 0x32cab;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32cba;
            FUN_0001a594();
            *(undefined1 *)((int)puVar20 + 0x88) = 0;
            *(undefined1 *)((int)puVar20 + 0x70) = 1;
            *(undefined1 *)((int)puVar20 + 0x6c) = 0x32;
          }
          if ((*(char *)((int)puVar20 + 0x78) == '\x01') && (*(char *)((int)puVar20 + 0x80) == '\0')
             ) {
            *(undefined4 *)((int)puVar20 + -4) = 0x32d53;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32d62;
            FUN_0001a594();
            *(undefined1 *)((int)puVar20 + 0x78) = 0;
            *(undefined1 *)((int)puVar20 + 0x80) = 1;
            *(undefined1 *)((int)puVar20 + 0x6c) = 0x1e;
          }
          if (*(char *)((int)puVar20 + 0x74) == '3') {
            *(undefined4 *)((int)puVar20 + -4) = 0x32dbc;
            FUN_000654e4();
            *(undefined4 *)((int)puVar20 + -4) = 0x32dcb;
            FUN_0001a594();
            *(undefined1 *)((int)puVar20 + 0x74) = 0x32;
          }
        }
        if (*(char *)((int)puVar20 + 0x6c) == '\0') {
          if (*(char *)((int)puVar20 + 0x88) == '\0') {
            if (*(char *)((int)puVar20 + 0x78) == '\0') {
              if (*(char *)((int)puVar20 + 0x74) != '\0') {
                *(char *)((int)puVar20 + 0x74) = *(char *)((int)puVar20 + 0x74) + -1;
              }
            }
            else {
              *(char *)((int)puVar20 + 0x78) = *(char *)((int)puVar20 + 0x78) + -1;
            }
          }
          else {
            *(char *)((int)puVar20 + 0x88) = *(char *)((int)puVar20 + 0x88) + -1;
          }
        }
        else {
          *(char *)((int)puVar20 + 0x6c) = *(char *)((int)puVar20 + 0x6c) + -1;
        }
      }
      if ((DAT_0008b8ec != '\0') && (DAT_0008e4c0 < 0x1e)) {
        DAT_0008e4c0 = 0x1e;
      }
      if (((((*(char *)((int)puVar20 + 0x88) == '\0') && (*(char *)((int)puVar20 + 0x78) == '\0'))
           && (*(char *)((int)puVar20 + 0x80) != '\0')) &&
          (((*(char *)((int)puVar20 + 0x70) != '\0' && (*(char *)((int)puVar20 + 0x74) == '\0')) &&
           ((*(char *)((int)puVar20 + 0x84) == '\0' && (DAT_0008b8ec == '\0')))))) &&
         (((*(byte *)(DAT_0008497c + 0x9b) & 2) != 0 || ((*(byte *)(DAT_0008497c + 0x9b) & 4) != 0))
         )) {
        *(undefined1 *)((int)puVar20 + 0x8c) = 1;
        if ((*(byte *)(DAT_0008497c + 0x9b) & 4) != 0) {
          *(undefined1 *)((int)puVar20 + 0x8c) = 2;
        }
        *(undefined1 *)((int)puVar20 + 0x74) = 0x66;
        DAT_0008e4c0 = 0x1e;
        *(undefined1 *)((int)puVar20 + 0x84) = 1;
      }
      DAT_0008b8ec = '\0';
      if ((((DAT_000847e4 == '\x01') ||
           (uVar12 = (uint)((DAT_0008e5e4 & 7) >> 1), (int)uVar12 < (int)DAT_000847dc._2_2_)) ||
          ((int)uVar12 < (int)DAT_000847e0)) && ((DAT_0008e4c0 != 0 && (DAT_0008e4c0 < 0x20)))) {
        *(undefined4 *)((int)puVar20 + -4) = 0x32f35;
        FUN_00029374();
      }
    } while (*(short *)((int)puVar20 + 0x60) == 0);
  }
  *(undefined4 *)((int)puVar20 + -4) = 0x32f4b;
  FUN_000293f8();
  if ((DAT_00084980 != '\0') && (DAT_000847e4 == '\x02')) {
    DAT_00084980 = '\0';
    if (DAT_000847e3 == '\x01') {
      DAT_000847e3 = '\x02';
      *(undefined4 *)((int)puVar20 + -4) = 0x32f88;
      FUN_0005f2c4();
      *(undefined4 *)((int)puVar20 + 0x60) = extraout_ECX;
      goto LAB_00030dcf;
    }
    if (DAT_000847e3 == '\0') goto code_r0x00032f95;
  }
  if ((((DAT_0008494c != '\0') ||
       (uVar12 = (uint)((DAT_0008e5e4 & 7) >> 1), (int)uVar12 < (int)DAT_000847dc._2_2_)) ||
      ((int)uVar12 < (int)DAT_000847e0)) || (DAT_000847e4 != '\x02')) {
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d57b;
    puVar14 = &DAT_0008db7b;
    puVar24 = &DAT_0008d57b;
    for (iVar11 = 0xc0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    DAT_00084962 = 0;
    *(short *)(DAT_00084978 + 0x10c) = (short)((uint)*(undefined4 *)(DAT_00084970 + 0xa8) >> 8);
    *(short *)(DAT_00084978 + 0x10e) = (short)((uint)*(undefined4 *)(DAT_00084970 + 0xac) >> 8);
    *(short *)(DAT_0008497c + 0x10c) = (short)((uint)*(undefined4 *)(DAT_00084974 + 0xa8) >> 8);
    *(short *)(DAT_0008497c + 0x10e) = (short)((uint)*(undefined4 *)(DAT_00084974 + 0xac) >> 8);
    *(byte *)(DAT_0008e614 + 0x120) = *(byte *)(DAT_0008e614 + 0x120) | 2;
    *(undefined4 *)((int)puVar20 + -4) = 0x33150;
    FUN_0002ba78();
    *(byte *)(DAT_0008e614 + 0x120) = *(byte *)(DAT_0008e614 + 0x120) & 0xfd;
    *(undefined4 *)((int)puVar20 + -4) = 0x33166;
    FUN_000480c0();
    *(undefined4 *)(DAT_0008497c + 0x110) = 0;
    *(undefined4 *)((int)puVar20 + -4) = 0x3317a;
    FUN_000480c0();
    if (DAT_00084970 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x3318f;
      FUN_0001e424();
      *(undefined4 *)((int)puVar20 + -4) = 0x33194;
      FUN_0006ba10();
    }
    DAT_00084970 = 0;
    if (DAT_00084974 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x331ae;
      FUN_0001e424();
      *(undefined4 *)((int)puVar20 + -4) = 0x331b3;
      FUN_0006ba10();
    }
    DAT_00084974 = 0;
    if (DAT_0008e614 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x331ce;
      FUN_00028138();
      *(undefined4 *)((int)puVar20 + -4) = 0x331d3;
      FUN_0006ba10();
      DAT_0008e614 = 0;
    }
    if (DAT_0008e61c != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x331f0;
      FUN_0005e264();
      *(undefined4 *)((int)puVar20 + -4) = 0x331f5;
      FUN_0006ba10();
      DAT_0008e61c = 0;
    }
    *(undefined4 *)((int)puVar20 + -4) = 0x33202;
    FUN_000695cc();
    *(undefined4 *)((int)puVar20 + -4) = 0x33207;
    FUN_00068eb0();
    *(undefined4 *)((int)puVar20 + -4) = 0x33211;
    iVar8 = FUN_0006ba1c();
    iVar11 = 0;
    if (iVar8 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x3321c;
      iVar11 = FUN_0001dfe8();
    }
    *(undefined4 *)((int)puVar20 + -4) = 0x3322b;
    DAT_00084970 = iVar11;
    iVar8 = FUN_0006ba1c();
    iVar11 = 0;
    if (iVar8 != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x33239;
      iVar11 = FUN_0001dfe8();
    }
    DAT_00084974 = iVar11;
    if ((DAT_00084970 == 0) || (iVar11 == 0)) {
      *(undefined4 *)((int)puVar20 + -4) = 0x33260;
      FUN_00039518();
    }
    if (DAT_0008e61c != 0) {
      *(undefined4 *)((int)puVar20 + -4) = 0x33272;
      FUN_0005e264();
      *(undefined4 *)((int)puVar20 + -4) = 0x33277;
      FUN_0006ba10();
      DAT_0008e61c = 0;
    }
    DAT_0008e4c0 = 0;
    DAT_0008e4bc = 0;
    *(undefined4 *)((int)puVar20 + -4) = 0x33297;
    FUN_000696d0();
    uVar9 = *(undefined4 *)((int)puVar20 + 0x5c);
    DAT_00084396._2_2_ = 1;
    uRam0008439a = 0;
LAB_000332a1:
    return CONCAT44(*(undefined4 *)((int)puVar20 + 0xa8),uVar9);
  }
  DAT_0008e4c0 = 0;
  *(undefined4 *)((int)puVar20 + 0x48) = 0x40;
  do {
    *(undefined4 *)((int)puVar20 + -4) = 0x3302e;
    FUN_0005e630();
    *(int *)((int)puVar20 + 0x48) = extraout_ECX_00;
  } while (0 < extraout_ECX_00);
  *(undefined4 *)((int)puVar20 + 0x60) = 0;
  if (DAT_0008e5d4._1_1_ == 4) {
    *(int *)((int)puVar20 + 0x48) = (int)DAT_000847dc._2_2_;
    if (*(int *)((int)puVar20 + 0x48) < (int)DAT_000847e0) {
      *(int *)((int)puVar20 + 0x48) = (int)DAT_000847e0;
    }
    *(undefined4 **)((int)puVar20 + -4) = &DAT_0008d69b;
    puVar14 = (undefined4 *)(&DAT_00083898 + *(int *)((int)puVar20 + 0x48) * 0x300);
    puVar24 = &DAT_0008d69b;
    for (iVar11 = 0x30; iVar11 != 0; iVar11 = iVar11 + -1) {
      *puVar24 = *puVar14;
      puVar14 = puVar14 + (uint)bVar27 * -2 + 1;
      puVar24 = puVar24 + (uint)bVar27 * -2 + 1;
    }
    for (iVar11 = 0; iVar11 != 0; iVar11 = iVar11 + -1) {
      *(undefined1 *)puVar24 = *(undefined1 *)puVar14;
      puVar14 = (undefined4 *)((int)puVar14 + (uint)bVar27 * -2 + 1);
      puVar24 = (undefined4 *)((int)puVar24 + (uint)bVar27 * -2 + 1);
    }
    *(undefined4 *)((int)puVar20 + -4) = 0x330a3;
    FUN_00056ddc();
  }
  goto LAB_000319d7;
code_r0x00032f95:
  DAT_000847e3 = '\x01';
  *(undefined4 *)((int)puVar20 + -4) = 0x32fa9;
  FUN_0005f2c4();
  *(undefined4 *)((int)puVar20 + 0x60) = 0;
  goto LAB_00030dcf;
}

