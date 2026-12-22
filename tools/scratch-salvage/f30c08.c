void f_030c08(void) {
  FN_ENTER(0x30c08u);
  /* 030c08 push ebx */ { uint32_t v = EBX; PUSH32(v); }
  /* 030c09 push ecx */ { uint32_t v = ECX; PUSH32(v); }
  /* 030c0a push edx */ { uint32_t v = EDX; PUSH32(v); }
  /* 030c0b push esi */ { uint32_t v = ESI; PUSH32(v); }
  /* 030c0c push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030c0d push ebp */ { uint32_t v = EBP; PUSH32(v); }
  /* 030c0e sub esp, 0x9c */ { uint32_t a = ESP, b = ((uint32_t)0x9cu); uint32_t r = (uint32_t)(a - b); ESP = (uint32_t)(r); }
  /* 030c14 mov word ptr [esp + 0x54], ax */ { uint32_t ea = (uint32_t)(ESP + 0x54u); WR16(ea, (uint16_t)(AX)); }
  /* 030c19 xor edx, edx */ EDX = (uint32_t)(0);
  /* 030c1b mov ah, 1 */ AH = (uint8_t)(((uint8_t)0x1u));
  /* 030c1d mov dword ptr [esp + 0x58], edx */ { uint32_t ea = (uint32_t)(ESP + 0x58u); WR32(ea, (uint32_t)(EDX)); }
  /* 030c21 mov dword ptr [esp + 0x5c], edx */ { uint32_t ea = (uint32_t)(ESP + 0x5cu); WR32(ea, (uint32_t)(EDX)); }
  /* 030c25 mov dword ptr [esp + 0x60], edx */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(EDX)); }
  /* 030c29 mov byte ptr [esp + 0x8c], ah */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); WR8(ea, (uint8_t)(AH)); }
  /* 030c30 call 0x695cc */ CALL(f_0695cc, 0x30c35u);
  /* 030c35 xor eax, eax */ EAX = (uint32_t)(0);
  /* 030c37 xor dl, dl */ DL = (uint8_t)(0);
  /* 030c39 mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 030c3e mov byte ptr [esp + 0x90], dl */ { uint32_t ea = (uint32_t)(ESP + 0x90u); WR8(ea, (uint8_t)(DL)); }
  /* 030c45 mov byte ptr [0x84386], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84386u); WR8(ea, (uint8_t)(DL)); }
  /* 030c4b cmp eax, 4 */ { uint32_t a = EAX, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030c4e jne 0x30c6b */ if (!cpu.zf) { goto L_030c6b; }
  /* 030c50 xor eax, eax */ EAX = (uint32_t)(0);
  /* 030c52 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 030c57 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030c5a jne 0x30c6b */ if (!cpu.zf) { goto L_030c6b; }
  /* 030c5c mov eax, 4 */ EAX = (uint32_t)(((uint32_t)0x4u));
  /* 030c61 call 0x5e2b0 */ CALL(f_05e2b0, 0x30c66u);
  /* 030c66 mov byte ptr [0x84386], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84386u); WR8(ea, (uint8_t)(AL)); }
L_030c6b:
  /* 030c6b xor eax, eax */ EAX = (uint32_t)(0);
  /* 030c6d mov al, byte ptr [0x8e5d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d4u); AL = (uint8_t)(RD8(ea)); }
  /* 030c72 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 030c75 jge 0x30c8d */ if ((cpu.sf == cpu.of)) { goto L_030c8d; }
  /* 030c77 lea edx, [eax + 1] */ EDX = (uint32_t)((uint32_t)(EAX + 0x1u));
  /* 030c7a lea eax, [edx*4] */ EAX = (uint32_t)((uint32_t)(EDX*4));
  /* 030c81 add eax, edx */ { uint32_t a = EAX, b = EDX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 030c83 shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 030c86 mov dword ptr [0x847b8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(EAX)); }
  /* 030c8b jmp 0x30caa */ { goto L_030caa; }
L_030c8d:
  /* 030c8d jne 0x30c9b */ if (!cpu.zf) { goto L_030c9b; }
  /* 030c8f mov dword ptr [0x847b8], 0x96 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0x96u))); }
  /* 030c99 jmp 0x30caa */ { goto L_030caa; }
L_030c9b:
  /* 030c9b cmp eax, 6 */ { uint32_t a = EAX, b = ((uint32_t)0x6u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030c9e jne 0x30caa */ if (!cpu.zf) { goto L_030caa; }
  /* 030ca0 mov dword ptr [0x847b8], 0xc8 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0xc8u))); }
L_030caa:
  /* 030caa xor eax, eax */ EAX = (uint32_t)(0);
  /* 030cac mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 030cb1 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030cb4 jne 0x30d3a */ if (!cpu.zf) { goto L_030d3a; }
  /* 030cba mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 030cbf mov ax, word ptr [eax + 0x9a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9au); AX = (uint16_t)(RD16(ea)); }
  /* 030cc6 mov ecx, 0x32 */ ECX = (uint32_t)(((uint32_t)0x32u));
  /* 030ccb shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 030cce mov dword ptr [0x847b8], ecx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(ECX)); }
  /* 030cd4 shr ax, 0xd */ { unsigned k = (13); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 030cd8 and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 030cdd cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030ce0 jne 0x30cec */ if (!cpu.zf) { goto L_030cec; }
  /* 030ce2 mov dword ptr [0x847b8], 0x64 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0x64u))); }
L_030cec:
  /* 030cec mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 030cf1 mov ax, word ptr [eax + 0x9a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9au); AX = (uint16_t)(RD16(ea)); }
  /* 030cf8 shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 030cfb shr ax, 0xd */ { unsigned k = (13); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 030cff and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 030d04 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030d07 jne 0x30d13 */ if (!cpu.zf) { goto L_030d13; }
  /* 030d09 mov dword ptr [0x847b8], 0x96 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0x96u))); }
L_030d13:
  /* 030d13 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 030d18 mov ax, word ptr [eax + 0x9a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9au); AX = (uint16_t)(RD16(ea)); }
  /* 030d1f shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 030d22 shr ax, 0xd */ { unsigned k = (13); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 030d26 and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 030d2b cmp eax, 3 */ { uint32_t a = EAX, b = ((uint32_t)0x3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030d2e jne 0x30d3a */ if (!cpu.zf) { goto L_030d3a; }
  /* 030d30 mov dword ptr [0x847b8], 0xc8 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0xc8u))); }
L_030d3a:
  /* 030d3a mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 030d3f mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 030d42 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 030d47 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030d4a je 0x30d68 */ if (cpu.zf) { goto L_030d68; }
  /* 030d4c mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 030d51 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 030d54 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 030d59 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030d5c je 0x30d68 */ if (cpu.zf) { goto L_030d68; }
  /* 030d5e mov dword ptr [0x847b8], 0x64 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(((uint32_t)0x64u))); }
L_030d68:
  /* 030d68 mov eax, dword ptr [0x8e5ba] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5bau); EAX = (uint32_t)(RD32(ea)); }
  /* 030d6d sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 030d70 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 030d73 jne 0x30d98 */ if (!cpu.zf) { goto L_030d98; }
  /* 030d75 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 030d7a mov edx, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EDX = (uint32_t)(RD32(ea)); }
  /* 030d80 mov ebx, dword ptr [eax + 0xe0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xe0u); EBX = (uint32_t)(RD32(ea)); }
  /* 030d86 mov dword ptr [edx + 0xe0], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xe0u); WR32(ea, (uint32_t)(EBX)); }
  /* 030d8c mov eax, dword ptr [eax + 0xe4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xe4u); EAX = (uint32_t)(RD32(ea)); }
  /* 030d92 mov dword ptr [edx + 0xe4], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xe4u); WR32(ea, (uint32_t)(EAX)); }
L_030d98:
  /* 030d98 mov esi, 0x46 */ ESI = (uint32_t)(((uint32_t)0x46u));
  /* 030d9d mov edi, 5 */ EDI = (uint32_t)(((uint32_t)0x5u));
  /* 030da2 mov eax, 0xb4 */ EAX = (uint32_t)(((uint32_t)0xb4u));
  /* 030da7 xor bl, bl */ BL = (uint8_t)(0);
  /* 030da9 mov edx, 0x74 */ EDX = (uint32_t)(((uint32_t)0x74u));
  /* 030dae mov byte ptr [0x847e3], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); WR8(ea, (uint8_t)(BL)); }
  /* 030db4 mov word ptr [0x81dd2], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x81dd2u); WR16(ea, (uint16_t)(SI)); }
  /* 030dbb mov word ptr [0x81dd4], di */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x81dd4u); WR16(ea, (uint16_t)(DI)); }
  /* 030dc2 mov word ptr [0x81dd6], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x81dd6u); WR16(ea, (uint16_t)(AX)); }
  /* 030dc8 mov word ptr [0x81dd8], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x81dd8u); WR16(ea, (uint16_t)(DX)); }
L_030dcf:
  /* 030dcf mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 030dd4 or byte ptr [eax + 0x932], 4 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x932u); uint8_t a = RD8(ea), b = ((uint8_t)0x4u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
  /* 030ddb mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 030de0 mov cl, byte ptr [eax + 0x932] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x932u); CL = (uint8_t)(RD8(ea)); }
  /* 030de6 or cl, 4 */ { uint8_t a = CL, b = ((uint8_t)0x4u); uint8_t r = (uint8_t)(a | b); CL = (uint8_t)(r); }
  /* 030de9 mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 030dee mov byte ptr [eax + 0x932], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x932u); WR8(ea, (uint8_t)(CL)); }
  /* 030df4 mov eax, 0x8439c */ EAX = (uint32_t)(((uint32_t)0x8439cu));
  /* 030df9 mov dword ptr [0x84398], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); WR32(ea, (uint32_t)(EDX)); }
  /* 030dff call 0x2ba78 */ CALL(f_02ba78, 0x30e04u);
  /* 030e04 cmp byte ptr [0x8b953], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b953u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e0b je 0x30e64 */ if (cpu.zf) { goto L_030e64; }
  /* 030e0d mov esi, 0x90638 */ ESI = (uint32_t)(((uint32_t)0x90638u));
  /* 030e12 mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030e17 push edi */ { uint32_t v = EDI; PUSH32(v); }
L_030e18:
  /* 030e18 mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030e1a mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030e1c cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e1e je 0x30e30 */ if (cpu.zf) { goto L_030e30; }
  /* 030e20 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030e23 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030e26 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030e29 add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030e2c cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e2e jne 0x30e18 */ if (!cpu.zf) { IRQ_POLL_AT(0x30e2eu); goto L_030e18; }
L_030e30:
  /* 030e30 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030e31 mov esi, 0x80874 */ ESI = (uint32_t)(((uint32_t)0x80874u));
  /* 030e36 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030e37 sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 030e39 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030e3a mov al, 0 */ AL = (uint8_t)(((uint8_t)0x0u));
  /* 030e3c repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 030e3e dec edi */ { uint32_t a = EDI; uint32_t r = (uint32_t)(a - 1); EDI = (uint32_t)(r); }
L_030e3f:
  /* 030e3f mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030e41 mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030e43 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e45 je 0x30e57 */ if (cpu.zf) { goto L_030e57; }
  /* 030e47 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030e4a add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030e4d mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030e50 add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030e53 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e55 jne 0x30e3f */ if (!cpu.zf) { IRQ_POLL_AT(0x30e55u); goto L_030e3f; }
L_030e57:
  /* 030e57 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030e58 mov eax, 0x8439c */ EAX = (uint32_t)(((uint32_t)0x8439cu));
  /* 030e5d mov edx, edi */ EDX = (uint32_t)(EDI);
  /* 030e5f call 0x2b484 */ CALL(f_02b484, 0x30e64u);
L_030e64:
  /* 030e64 mov eax, dword ptr [0x84398] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); EAX = (uint32_t)(RD32(ea)); }
  /* 030e69 mov dword ptr [0x84388], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84388u); WR32(ea, (uint32_t)(EAX)); }
  /* 030e6e cmp byte ptr [0x8b954], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b954u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030e75 je 0x30fee */ if (cpu.zf) { goto L_030fee; }
  /* 030e7b mov ecx, dword ptr [0x8bb50] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb50u); ECX = (uint32_t)(RD32(ea)); }
  /* 030e81 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 030e83 test ecx, ecx */ { uint32_t a = ECX, b = ECX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 030e85 jne 0x30e96 */ if (!cpu.zf) { goto L_030e96; }
  /* 030e87 mov edx, 0x8087d */ EDX = (uint32_t)(((uint32_t)0x8087du));
  /* 030e8c mov eax, 0x8bb50 */ EAX = (uint32_t)(((uint32_t)0x8bb50u));
  /* 030e91 call 0x65354 */ CALL(f_065354, 0x30e96u);
L_030e96:
  /* 030e96 mov esi, dword ptr [0x8bb4c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb4cu); ESI = (uint32_t)(RD32(ea)); }
  /* 030e9c test esi, esi */ { uint32_t a = ESI, b = ESI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 030e9e je 0x30f4b */ if (cpu.zf) { goto L_030f4b; }
  /* 030ea4 mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030ea9 push edi */ { uint32_t v = EDI; PUSH32(v); }
L_030eaa:
  /* 030eaa mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030eac mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030eae cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030eb0 je 0x30ec2 */ if (cpu.zf) { goto L_030ec2; }
  /* 030eb2 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030eb5 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030eb8 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030ebb add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030ebe cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030ec0 jne 0x30eaa */ if (!cpu.zf) { IRQ_POLL_AT(0x30ec0u); goto L_030eaa; }
L_030ec2:
  /* 030ec2 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030ec3 sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 030ec5 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030ec6 xor eax, eax */ EAX = (uint32_t)(0);
  /* 030ec8 repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 030eca not ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(~a); ECX = (uint32_t)(r); }
  /* 030ecc dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030ecd cmp byte ptr [ecx + 0x86aa7], 0x5c */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ECX + 0x86aa7u); uint8_t a = RD8(ea), b = ((uint8_t)0x5cu); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030ed4 je 0x30f02 */ if (cpu.zf) { goto L_030f02; }
  /* 030ed6 mov esi, 0x80886 */ ESI = (uint32_t)(((uint32_t)0x80886u));
  /* 030edb mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030ee0 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030ee1 sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 030ee3 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030ee4 mov al, 0 */ AL = (uint8_t)(((uint8_t)0x0u));
  /* 030ee6 repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 030ee8 dec edi */ { uint32_t a = EDI; uint32_t r = (uint32_t)(a - 1); EDI = (uint32_t)(r); }
L_030ee9:
  /* 030ee9 mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030eeb mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030eed cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030eef je 0x30f01 */ if (cpu.zf) { goto L_030f01; }
  /* 030ef1 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030ef4 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030ef7 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030efa add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030efd cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030eff jne 0x30ee9 */ if (!cpu.zf) { IRQ_POLL_AT(0x30effu); goto L_030ee9; }
L_030f01:
  /* 030f01 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
L_030f02:
  /* 030f02 mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030f07 mov esi, dword ptr [0x8bb50] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb50u); ESI = (uint32_t)(RD32(ea)); }
  /* 030f0d push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030f0e sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 030f10 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030f11 mov al, 0 */ AL = (uint8_t)(((uint8_t)0x0u));
  /* 030f13 repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 030f15 dec edi */ { uint32_t a = EDI; uint32_t r = (uint32_t)(a - 1); EDI = (uint32_t)(r); }
L_030f16:
  /* 030f16 mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030f18 mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030f1a cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030f1c je 0x30f2e */ if (cpu.zf) { goto L_030f2e; }
  /* 030f1e mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030f21 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030f24 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030f27 add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030f2a cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030f2c jne 0x30f16 */ if (!cpu.zf) { IRQ_POLL_AT(0x30f2cu); goto L_030f16; }
L_030f2e:
  /* 030f2e pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030f2f mov eax, edi */ EAX = (uint32_t)(EDI);
  /* 030f31 call 0x33d00 */ CALL(f_033d00, 0x30f36u);
  /* 030f36 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 030f38 je 0x30f4b */ if (cpu.zf) { goto L_030f4b; }
  /* 030f3a mov eax, 0x8439c */ EAX = (uint32_t)(((uint32_t)0x8439cu));
  /* 030f3f mov edx, edi */ EDX = (uint32_t)(EDI);
  /* 030f41 mov ebx, 1 */ EBX = (uint32_t)(((uint32_t)0x1u));
  /* 030f46 call 0x2b370 */ CALL(f_02b370, 0x30f4bu);
L_030f4b:
  /* 030f4b test ebx, ebx */ { uint32_t a = EBX, b = EBX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 030f4d jne 0x30fee */ if (!cpu.zf) { goto L_030fee; }
  /* 030f53 mov eax, dword ptr [0x8bb50] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb50u); EAX = (uint32_t)(RD32(ea)); }
  /* 030f58 call 0x33d00 */ CALL(f_033d00, 0x30f5du);
  /* 030f5d test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 030f5f je 0x30fbb */ if (cpu.zf) { goto L_030fbb; }
  /* 030f61 mov esi, 0x90638 */ ESI = (uint32_t)(((uint32_t)0x90638u));
  /* 030f66 mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030f6b push edi */ { uint32_t v = EDI; PUSH32(v); }
L_030f6c:
  /* 030f6c mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030f6e mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030f70 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030f72 je 0x30f84 */ if (cpu.zf) { goto L_030f84; }
  /* 030f74 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030f77 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030f7a mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030f7d add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030f80 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030f82 jne 0x30f6c */ if (!cpu.zf) { IRQ_POLL_AT(0x30f82u); goto L_030f6c; }
L_030f84:
  /* 030f84 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030f85 mov esi, dword ptr [0x8bb50] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb50u); ESI = (uint32_t)(RD32(ea)); }
  /* 030f8b push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030f8c sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 030f8e dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 030f8f mov al, 0 */ AL = (uint8_t)(((uint8_t)0x0u));
  /* 030f91 repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 030f93 dec edi */ { uint32_t a = EDI; uint32_t r = (uint32_t)(a - 1); EDI = (uint32_t)(r); }
L_030f94:
  /* 030f94 mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 030f96 mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 030f98 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030f9a je 0x30fac */ if (cpu.zf) { goto L_030fac; }
  /* 030f9c mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 030f9f add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 030fa2 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 030fa5 add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 030fa8 cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 030faa jne 0x30f94 */ if (!cpu.zf) { IRQ_POLL_AT(0x30faau); goto L_030f94; }
L_030fac:
  /* 030fac pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 030fad mov eax, 0x8439c */ EAX = (uint32_t)(((uint32_t)0x8439cu));
  /* 030fb2 mov edx, edi */ EDX = (uint32_t)(EDI);
  /* 030fb4 call 0x2b370 */ CALL(f_02b370, 0x30fb9u);
  /* 030fb9 jmp 0x30fee */ { goto L_030fee; }
L_030fbb:
  /* 030fbb mov edi, dword ptr [0x8bb50] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb50u); EDI = (uint32_t)(RD32(ea)); }
  /* 030fc1 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 030fc2 mov eax, 0xa8 */ EAX = (uint32_t)(((uint32_t)0xa8u));
  /* 030fc7 call 0x654e4 */ CALL(f_0654e4, 0x30fccu);
  /* 030fcc push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 030fcd push 0x86aa8 */ PUSH32(0x86aa8u);
  /* 030fd2 mov ebx, 0x80888 */ EBX = (uint32_t)(((uint32_t)0x80888u));
  /* 030fd7 call 0x6bd09 */ CALL(f_06bd09, 0x30fdcu);
  /* 030fdc add esp, 0xc */ { uint32_t a = ESP, b = ((uint32_t)0xcu); uint32_t r = (uint32_t)(a + b); ESP = (uint32_t)(r); }
  /* 030fdf mov edx, 0x307 */ EDX = (uint32_t)(((uint32_t)0x307u));
  /* 030fe4 mov eax, 0x86aa8 */ EAX = (uint32_t)(((uint32_t)0x86aa8u));
  /* 030fe9 call 0x39524 */ CALL(f_039524, 0x30feeu);
L_030fee:
  /* 030fee call 0x2e5c4 */ CALL(f_02e5c4, 0x30ff3u);
  /* 030ff3 mov ebx, 1 */ EBX = (uint32_t)(((uint32_t)0x1u));
  /* 030ff8 xor eax, eax */ EAX = (uint32_t)(0);
  /* 030ffa xor dl, dl */ DL = (uint8_t)(0);
  /* 030ffc call 0x5e45c */ CALL(f_05e45c, 0x31001u);
  /* 031001 mov byte ptr [0x847b4], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(DL)); }
  /* 031007 mov byte ptr [0x84980], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84980u); WR8(ea, (uint8_t)(DL)); }
  /* 03100d mov word ptr [esp + 0x64], bx */ { uint32_t ea = (uint32_t)(ESP + 0x64u); WR16(ea, (uint16_t)(BX)); }
  /* 031012 mov bh, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); BH = (uint8_t)(RD8(ea)); }
  /* 031018 mov byte ptr [0x84981], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84981u); WR8(ea, (uint8_t)(DL)); }
  /* 03101e test bh, bh */ { uint8_t a = BH, b = BH; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031020 je 0x31217 */ if (cpu.zf) { goto L_031217; }
  /* 031026 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031028 mov al, bh */ AL = (uint8_t)(BH);
  /* 03102a cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03102d jne 0x31114 */ if (!cpu.zf) { goto L_031114; }
  /* 031033 mov eax, 0xbe */ EAX = (uint32_t)(((uint32_t)0xbeu));
  /* 031038 call 0x654e4 */ CALL(f_0654e4, 0x3103du);
  /* 03103d mov edi, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDI = (uint32_t)(RD32(ea)); }
  /* 031043 mov esi, eax */ ESI = (uint32_t)(EAX);
  /* 031045 add edi, 4 */ { uint32_t a = EDI, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 031048 push edi */ { uint32_t v = EDI; PUSH32(v); }
L_031049:
  /* 031049 mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 03104b mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 03104d cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03104f je 0x31061 */ if (cpu.zf) { goto L_031061; }
  /* 031051 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 031054 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 031057 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 03105a add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 03105d cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03105f jne 0x31049 */ if (!cpu.zf) { IRQ_POLL_AT(0x3105fu); goto L_031049; }
L_031061:
  /* 031061 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 031062 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 031067 mov word ptr [eax + 0xca], 0x32 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xcau); WR16(ea, (uint16_t)(((uint16_t)0x32u))); }
  /* 031070 mov word ptr [eax + 0xd0], 0xfffb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd0u); WR16(ea, (uint16_t)(((uint16_t)0xfffbu))); }
  /* 031079 mov word ptr [eax + 0xd2], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd2u); WR16(ea, (uint16_t)(((uint16_t)0xau))); }
  /* 031082 mov word ptr [eax + 0xd4], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd4u); WR16(ea, (uint16_t)(((uint16_t)0xau))); }
  /* 03108b mov word ptr [eax + 0xcc], 0x14 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xccu); WR16(ea, (uint16_t)(((uint16_t)0x14u))); }
  /* 031094 mov word ptr [eax + 0xce], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xceu); WR16(ea, (uint16_t)(((uint16_t)0xau))); }
  /* 03109d mov cl, dl */ CL = (uint8_t)(DL);
  /* 03109f mov word ptr [eax + 0xd6], 0xffec */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd6u); WR16(ea, (uint16_t)(((uint16_t)0xffecu))); }
  /* 0310a8 or cl, 5 */ { uint8_t a = CL, b = ((uint8_t)0x5u); uint8_t r = (uint8_t)(a | b); CL = (uint8_t)(r); }
  /* 0310ab mov byte ptr [eax + 0x1b], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1bu); WR8(ea, (uint8_t)(CL)); }
  /* 0310ae mov cx, word ptr [eax + 0x20] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); CX = (uint16_t)(RD16(ea)); }
  /* 0310b2 mov word ptr [eax + 0xd8], 0x64 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd8u); WR16(ea, (uint16_t)(((uint16_t)0x64u))); }
  /* 0310bb and ecx, 0xffffc000 */ { uint32_t a = ECX, b = ((uint32_t)0xffffc000u); uint32_t r = (uint32_t)(a & b); ECX = (uint32_t)(r); }
  /* 0310c1 mov word ptr [eax + 0x20], cx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); WR16(ea, (uint16_t)(CX)); }
  /* 0310c5 mov esi, ecx */ ESI = (uint32_t)(ECX);
  /* 0310c7 mov ch, byte ptr [eax + 0x22] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x22u); CH = (uint8_t)(RD8(ea)); }
  /* 0310ca mov word ptr [eax + 0xda], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xdau); WR16(ea, (uint16_t)(((uint16_t)0xau))); }
  /* 0310d3 and ch, 0x80 */ { uint8_t a = CH, b = ((uint8_t)0x80u); uint8_t r = (uint8_t)(a & b); CH = (uint8_t)(r); }
  /* 0310d6 mov word ptr [eax + 0x24], 0x82 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x24u); WR16(ea, (uint16_t)(((uint16_t)0x82u))); }
  /* 0310dc mov dl, ch */ DL = (uint8_t)(CH);
  /* 0310de or dl, 0x1e */ { uint8_t a = DL, b = ((uint8_t)0x1eu); uint8_t r = (uint8_t)(a | b); DL = (uint8_t)(r); }
  /* 0310e1 mov byte ptr [eax + 0x22], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x22u); WR8(ea, (uint8_t)(DL)); }
  /* 0310e4 mov dx, word ptr [eax + 0x1a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1au); DX = (uint16_t)(RD16(ea)); }
  /* 0310e8 mov word ptr [eax + 0x26], 0x82 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x26u); WR16(ea, (uint16_t)(((uint16_t)0x82u))); }
  /* 0310ee sar dx, 8 */ { unsigned k = (8); uint16_t a = DX; uint16_t r; r = (uint16_t)((int16_t)a >> (k > 15 ? 15 : k)); DX = (uint16_t)(r); }
  /* 0310f2 or esi, 0xc1a */ { uint32_t a = ESI, b = ((uint32_t)0xc1au); uint32_t r = (uint32_t)(a | b); ESI = (uint32_t)(r); }
  /* 0310f8 movsx edx, dx */ { EDX = (uint32_t)((uint32_t)(int32_t)(int16_t)DX); }
  /* 0310fb mov word ptr [eax + 0x20], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); WR16(ea, (uint16_t)(SI)); }
  /* 0310ff mov byte ptr [edx + eax + 0xa6], 3 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + EAX + 0xa6u); WR8(ea, (uint8_t)(((uint8_t)0x3u))); }
  /* 031107 mov eax, dword ptr [0x847b8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); EAX = (uint32_t)(RD32(ea)); }
  /* 03110c lea eax, [eax + eax*4] */ EAX = (uint32_t)((uint32_t)(EAX + EAX*4));
  /* 03110f mov dword ptr [0x847b8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(EAX)); }
L_031114:
  /* 031114 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031116 mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 03111b cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03111e jne 0x31217 */ if (!cpu.zf) { goto L_031217; }
  /* 031124 mov eax, 0xbf */ EAX = (uint32_t)(((uint32_t)0xbfu));
  /* 031129 call 0x654e4 */ CALL(f_0654e4, 0x3112eu);
  /* 03112e mov edi, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDI = (uint32_t)(RD32(ea)); }
  /* 031134 mov esi, eax */ ESI = (uint32_t)(EAX);
  /* 031136 add edi, 4 */ { uint32_t a = EDI, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 031139 push edi */ { uint32_t v = EDI; PUSH32(v); }
L_03113a:
  /* 03113a mov al, byte ptr [esi] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI); AL = (uint8_t)(RD8(ea)); }
  /* 03113c mov byte ptr [edi], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI); WR8(ea, (uint8_t)(AL)); }
  /* 03113e cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 031140 je 0x31152 */ if (cpu.zf) { goto L_031152; }
  /* 031142 mov al, byte ptr [esi + 1] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ESI + 0x1u); AL = (uint8_t)(RD8(ea)); }
  /* 031145 add esi, 2 */ { uint32_t a = ESI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); ESI = (uint32_t)(r); }
  /* 031148 mov byte ptr [edi + 1], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x1u); WR8(ea, (uint8_t)(AL)); }
  /* 03114b add edi, 2 */ { uint32_t a = EDI, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a + b); EDI = (uint32_t)(r); }
  /* 03114e cmp al, 0 */ { uint8_t a = AL, b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 031150 jne 0x3113a */ if (!cpu.zf) { IRQ_POLL_AT(0x31150u); goto L_03113a; }
L_031152:
  /* 031152 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 031153 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 031158 mov byte ptr [eax + 0x1b], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1bu); WR8(ea, (uint8_t)(((uint8_t)0x0u))); }
  /* 03115c mov word ptr [eax + 0xca], 0x32 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xcau); WR16(ea, (uint16_t)(((uint16_t)0x32u))); }
  /* 031165 mov word ptr [eax + 0xd0], 2 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd0u); WR16(ea, (uint16_t)(((uint16_t)0x2u))); }
  /* 03116e mov word ptr [eax + 0xd2], 0x14 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd2u); WR16(ea, (uint16_t)(((uint16_t)0x14u))); }
  /* 031177 mov word ptr [eax + 0xd4], 0x14 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd4u); WR16(ea, (uint16_t)(((uint16_t)0x14u))); }
  /* 031180 mov word ptr [eax + 0xcc], 0x32 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xccu); WR16(ea, (uint16_t)(((uint16_t)0x32u))); }
  /* 031189 mov word ptr [eax + 0xce], 0x14 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xceu); WR16(ea, (uint16_t)(((uint16_t)0x14u))); }
  /* 031192 mov word ptr [eax + 0xd6], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd6u); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 03119b mov word ptr [eax + 0xd8], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xd8u); WR16(ea, (uint16_t)(((uint16_t)0xau))); }
  /* 0311a4 mov word ptr [eax + 0xda], 0x64 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xdau); WR16(ea, (uint16_t)(((uint16_t)0x64u))); }
  /* 0311ad mov word ptr [eax + 0x24], 0xaa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x24u); WR16(ea, (uint16_t)(((uint16_t)0xaau))); }
  /* 0311b3 mov word ptr [eax + 0x26], 0xaa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x26u); WR16(ea, (uint16_t)(((uint16_t)0xaau))); }
  /* 0311b9 mov word ptr [eax + 0xf4], 0x400 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xf4u); WR16(ea, (uint16_t)(((uint16_t)0x400u))); }
  /* 0311c2 mov di, word ptr [eax + 0x20] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); DI = (uint16_t)(RD16(ea)); }
  /* 0311c6 mov bl, byte ptr [eax + 0x22] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x22u); BL = (uint8_t)(RD8(ea)); }
  /* 0311c9 mov dh, byte ptr [eax + 0x1b] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1bu); DH = (uint8_t)(RD8(ea)); }
  /* 0311cc and edi, 0xffffc000 */ { uint32_t a = EDI, b = ((uint32_t)0xffffc000u); uint32_t r = (uint32_t)(a & b); EDI = (uint32_t)(r); }
  /* 0311d2 or dh, 1 */ { uint8_t a = DH, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); DH = (uint8_t)(r); }
  /* 0311d5 mov word ptr [eax + 0x20], di */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); WR16(ea, (uint16_t)(DI)); }
  /* 0311d9 and bl, 0x80 */ { uint8_t a = BL, b = ((uint8_t)0x80u); uint8_t r = (uint8_t)(a & b); BL = (uint8_t)(r); }
  /* 0311dc mov byte ptr [eax + 0x1b], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1bu); WR8(ea, (uint8_t)(DH)); }
  /* 0311df mov edx, edi */ EDX = (uint32_t)(EDI);
  /* 0311e1 mov byte ptr [eax + 0x22], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x22u); WR8(ea, (uint8_t)(BL)); }
  /* 0311e4 or edx, 0xf1e */ { uint32_t a = EDX, b = ((uint32_t)0xf1eu); uint32_t r = (uint32_t)(a | b); EDX = (uint32_t)(r); }
  /* 0311ea mov word ptr [eax + 0x20], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x20u); WR16(ea, (uint16_t)(DX)); }
  /* 0311ee mov bh, bl */ BH = (uint8_t)(BL);
  /* 0311f0 mov dx, word ptr [eax + 0x1a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1au); DX = (uint16_t)(RD16(ea)); }
  /* 0311f4 or bh, 0x21 */ { uint8_t a = BH, b = ((uint8_t)0x21u); uint8_t r = (uint8_t)(a | b); BH = (uint8_t)(r); }
  /* 0311f7 sar dx, 8 */ { unsigned k = (8); uint16_t a = DX; uint16_t r; r = (uint16_t)((int16_t)a >> (k > 15 ? 15 : k)); DX = (uint16_t)(r); }
  /* 0311fb mov byte ptr [eax + 0x22], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x22u); WR8(ea, (uint8_t)(BH)); }
  /* 0311fe movsx edx, dx */ { EDX = (uint32_t)((uint32_t)(int32_t)(int16_t)DX); }
  /* 031201 mov ebp, dword ptr [0x847b8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); EBP = (uint32_t)(RD32(ea)); }
  /* 031207 mov byte ptr [edx + eax + 0xa6], 3 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + EAX + 0xa6u); WR8(ea, (uint8_t)(((uint8_t)0x3u))); }
  /* 03120f imul eax, ebp, 0xa */ { int64_t r = (int64_t)(int32_t)EBP * (int64_t)(int32_t)((uint32_t)0xau); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 031212 mov dword ptr [0x847b8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); WR32(ea, (uint32_t)(EAX)); }
L_031217:
  /* 031217 mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 03121c mov esi, 0x8d57b */ ESI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 031221 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031223 mov edi, 0x8de84 */ EDI = (uint32_t)(((uint32_t)0x8de84u));
  /* 031228 mov word ptr [0x847de], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); WR16(ea, (uint16_t)(BX)); }
  /* 03122f mov word ptr [0x847e0], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e0u); WR16(ea, (uint16_t)(BX)); }
  /* 031236 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 031237 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 031239 shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 03123c movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 03123e mov cl, al */ CL = (uint8_t)(AL);
  /* 031240 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 031243 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 031245 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 031246 mov esi, 1 */ ESI = (uint32_t)(((uint32_t)0x1u));
  /* 03124b mov edx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDX = (uint32_t)(RD32(ea)); }
  /* 031251 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031253 mov word ptr [0x8b8f4], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f4u); WR16(ea, (uint16_t)(SI)); }
  /* 03125a mov dword ptr [0x8b8e8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); WR32(ea, (uint32_t)(EAX)); }
  /* 03125f test edx, edx */ { uint32_t a = EDX, b = EDX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 031261 je 0x31273 */ if (cpu.zf) { goto L_031273; }
  /* 031263 mov eax, edx */ EAX = (uint32_t)(EDX);
  /* 031265 je 0x31273 */ if (cpu.zf) { goto L_031273; }
  /* 031267 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031269 call 0x1e424 */ CALL(f_01e424, 0x3126eu);
  /* 03126e call 0x6ba10 */ CALL(f_06ba10, 0x31273u);
L_031273:
  /* 031273 mov ebx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EBX = (uint32_t)(RD32(ea)); }
  /* 031279 test ebx, ebx */ { uint32_t a = EBX, b = EBX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 03127b je 0x3128d */ if (cpu.zf) { goto L_03128d; }
  /* 03127d mov eax, ebx */ EAX = (uint32_t)(EBX);
  /* 03127f je 0x3128d */ if (cpu.zf) { goto L_03128d; }
  /* 031281 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031283 call 0x1e424 */ CALL(f_01e424, 0x31288u);
  /* 031288 call 0x6ba10 */ CALL(f_06ba10, 0x3128du);
L_03128d:
  /* 03128d mov eax, 0xa294 */ EAX = (uint32_t)(((uint32_t)0xa294u));
  /* 031292 call 0x6ba1c */ CALL(f_06ba1c, 0x31297u);
  /* 031297 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 031299 je 0x312a2 */ if (cpu.zf) { goto L_0312a2; }
  /* 03129b xor edx, edx */ EDX = (uint32_t)(0);
  /* 03129d call 0x1dfe8 */ CALL(f_01dfe8, 0x312a2u);
L_0312a2:
  /* 0312a2 mov dword ptr [0x84970], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); WR32(ea, (uint32_t)(EAX)); }
  /* 0312a7 mov eax, 0xa294 */ EAX = (uint32_t)(((uint32_t)0xa294u));
  /* 0312ac call 0x6ba1c */ CALL(f_06ba1c, 0x312b1u);
  /* 0312b1 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0312b3 je 0x312bf */ if (cpu.zf) { goto L_0312bf; }
  /* 0312b5 mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 0312ba call 0x1dfe8 */ CALL(f_01dfe8, 0x312bfu);
L_0312bf:
  /* 0312bf mov ecx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ECX = (uint32_t)(RD32(ea)); }
  /* 0312c5 mov dword ptr [0x84974], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); WR32(ea, (uint32_t)(EAX)); }
  /* 0312ca test ecx, ecx */ { uint32_t a = ECX, b = ECX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0312cc je 0x312d2 */ if (cpu.zf) { goto L_0312d2; }
  /* 0312ce test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0312d0 jne 0x312e6 */ if (!cpu.zf) { goto L_0312e6; }
L_0312d2:
  /* 0312d2 mov ebx, 0x80892 */ EBX = (uint32_t)(((uint32_t)0x80892u));
  /* 0312d7 mov edx, 0x359 */ EDX = (uint32_t)(((uint32_t)0x359u));
  /* 0312dc mov eax, 0xa7 */ EAX = (uint32_t)(((uint32_t)0xa7u));
  /* 0312e1 call 0x39518 */ CALL(f_039518, 0x312e6u);
L_0312e6:
  /* 0312e6 cmp byte ptr [0x847e3], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0312ed jne 0x312f6 */ if (!cpu.zf) { goto L_0312f6; }
  /* 0312ef or byte ptr [0x8bb72], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); uint8_t a = RD8(ea), b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
L_0312f6:
  /* 0312f6 mov ebx, dword ptr [esp + 0x52] */ { uint32_t ea = (uint32_t)(ESP + 0x52u); EBX = (uint32_t)(RD32(ea)); }
  /* 0312fa mov edx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EDX = (uint32_t)(RD32(ea)); }
  /* 031300 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031305 xor edi, edi */ EDI = (uint32_t)(0);
  /* 031307 sar ebx, 0x10 */ { unsigned k = (16); uint32_t a = EBX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EBX = (uint32_t)(r); }
  /* 03130a mov word ptr [0x84960], di */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84960u); WR16(ea, (uint16_t)(DI)); }
  /* 031311 call 0x1b070 */ CALL(f_01b070, 0x31316u);
  /* 031316 cmp byte ptr [0x8494b], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494bu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03131d je 0x31328 */ if (cpu.zf) { goto L_031328; }
  /* 03131f mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031324 mov byte ptr [eax + 0x4e], 5 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); WR8(ea, (uint8_t)(((uint8_t)0x5u))); }
L_031328:
  /* 031328 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 03132d xor edx, edx */ EDX = (uint32_t)(0);
  /* 03132f call 0x559c8 */ CALL(f_0559c8, 0x31334u);
  /* 031334 cmp byte ptr [0x847e3], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03133b jne 0x3134c */ if (!cpu.zf) { goto L_03134c; }
  /* 03133d mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 031342 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 031347 call 0x559c8 */ CALL(f_0559c8, 0x3134cu);
L_03134c:
  /* 03134c call 0x55dd8 */ CALL(f_055dd8, 0x31351u);
  /* 031351 call 0x69d2c */ CALL(f_069d2c, 0x31356u);
  /* 031356 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03135b call 0x294a0 */ CALL(f_0294a0, 0x31360u);
  /* 031360 mov esi, dword ptr [0x8e484] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e484u); ESI = (uint32_t)(RD32(ea)); }
  /* 031366 mov ecx, 0x7d00 */ ECX = (uint32_t)(((uint32_t)0x7d00u));
  /* 03136b lea edi, [esi + 0x7d00] */ EDI = (uint32_t)((uint32_t)(ESI + 0x7d00u));
  /* 031371 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 031372 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 031374 shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 031377 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 031379 mov cl, al */ CL = (uint8_t)(AL);
  /* 03137b and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 03137e repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 031380 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 031381 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031383 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 031388 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03138b jne 0x31490 */ if (!cpu.zf) { goto L_031490; }
  /* 031391 mov eax, 0x10 */ EAX = (uint32_t)(((uint32_t)0x10u));
  /* 031396 call 0x6ba1c */ CALL(f_06ba1c, 0x3139bu);
  /* 03139b test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 03139d je 0x313a4 */ if (cpu.zf) { goto L_0313a4; }
  /* 03139f call 0x5e240 */ CALL(f_05e240, 0x313a4u);
L_0313a4:
  /* 0313a4 mov dword ptr [0x8e61c], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); WR32(ea, (uint32_t)(EAX)); }
  /* 0313a9 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0313ab jne 0x313c1 */ if (!cpu.zf) { goto L_0313c1; }
  /* 0313ad mov ebx, 0x8089c */ EBX = (uint32_t)(((uint32_t)0x8089cu));
  /* 0313b2 mov edx, 0x376 */ EDX = (uint32_t)(((uint32_t)0x376u));
  /* 0313b7 mov eax, 0xa7 */ EAX = (uint32_t)(((uint32_t)0xa7u));
  /* 0313bc call 0x39518 */ CALL(f_039518, 0x313c1u);
L_0313c1:
  /* 0313c1 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 0313c6 mov esi, dword ptr [eax + 0x114] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x114u); ESI = (uint32_t)(RD32(ea)); }
  /* 0313cc test esi, esi */ { uint32_t a = ESI, b = ESI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0313ce je 0x313f4 */ if (cpu.zf) { goto L_0313f4; }
  /* 0313d0 mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 0313d5 push 0x46 */ PUSH32(0x46u);
  /* 0313d7 mov ecx, 0x46 */ ECX = (uint32_t)(((uint32_t)0x46u));
  /* 0313dc mov ebx, 5 */ EBX = (uint32_t)(((uint32_t)0x5u));
  /* 0313e1 mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 0313e3 mov word ptr [0x8e494], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e494u); WR16(ea, (uint16_t)(DX)); }
  /* 0313ea mov edx, 0xd5 */ EDX = (uint32_t)(((uint32_t)0xd5u));
  /* 0313ef call 0x5d368 */ CALL(f_05d368, 0x313f4u);
L_0313f4:
  /* 0313f4 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 0313f9 mov edi, dword ptr [eax + 0x114] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x114u); EDI = (uint32_t)(RD32(ea)); }
  /* 0313ff test edi, edi */ { uint32_t a = EDI, b = EDI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 031401 je 0x31424 */ if (cpu.zf) { goto L_031424; }
  /* 031403 push 0x46 */ PUSH32(0x46u);
  /* 031405 mov ecx, 0x46 */ ECX = (uint32_t)(((uint32_t)0x46u));
  /* 03140a mov edx, 0x6b */ EDX = (uint32_t)(((uint32_t)0x6bu));
  /* 03140f xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031411 mov eax, edi */ EAX = (uint32_t)(EDI);
  /* 031413 mov word ptr [0x8e494], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e494u); WR16(ea, (uint16_t)(BX)); }
  /* 03141a mov ebx, 5 */ EBX = (uint32_t)(((uint32_t)0x5u));
  /* 03141f call 0x5d368 */ CALL(f_05d368, 0x31424u);
L_031424:
  /* 031424 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 031426 jmp 0x31429 */ { goto L_031429; }
L_031428:
  /* 031428 inc ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a + 1); ECX = (uint32_t)(r); }
L_031429:
  /* 031429 movsx eax, cx */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)CX); }
  /* 03142c cmp eax, 0x140 */ { uint32_t a = EAX, b = ((uint32_t)0x140u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 031431 jge 0x31465 */ if ((cpu.sf == cpu.of)) { goto L_031465; }
  /* 031433 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031435 jmp 0x31438 */ { goto L_031438; }
L_031437:
  /* 031437 inc edx */ { uint32_t a = EDX; uint32_t r = (uint32_t)(a + 1); EDX = (uint32_t)(r); }
L_031438:
  /* 031438 movsx eax, dx */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DX); }
  /* 03143b cmp eax, 0x28 */ { uint32_t a = EAX, b = ((uint32_t)0x28u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 03143e jge 0x31428 */ if ((cpu.sf == cpu.of)) { IRQ_POLL_AT(0x3143eu); goto L_031428; }
  /* 031440 mov ebx, eax */ EBX = (uint32_t)(EAX);
  /* 031442 shl ebx, 8 */ { unsigned k = (8); uint32_t a = EBX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EBX = (uint32_t)(r); }
  /* 031445 shl eax, 6 */ { unsigned k = (6); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 031448 add ebx, eax */ { uint32_t a = EBX, b = EAX; uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 03144a mov eax, dword ptr [0x8e484] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e484u); EAX = (uint32_t)(RD32(ea)); }
  /* 03144f add eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031451 movsx ebx, cx */ { EBX = (uint32_t)((uint32_t)(int32_t)(int16_t)CX); }
  /* 031454 add eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031456 mov bl, byte ptr [eax] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX); BL = (uint8_t)(RD8(ea)); }
  /* 031458 cmp bl, byte ptr [eax + 0x7d00] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x7d00u); uint8_t a = BL, b = RD8(ea); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03145e jne 0x31437 */ if (!cpu.zf) { IRQ_POLL_AT(0x3145eu); goto L_031437; }
  /* 031460 mov byte ptr [eax], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX); WR8(ea, (uint8_t)(((uint8_t)0x0u))); }
  /* 031463 jmp 0x31437 */ { IRQ_POLL_AT(0x31463u); goto L_031437; }
L_031465:
  /* 031465 mov ebx, 0xc800 */ EBX = (uint32_t)(((uint32_t)0xc800u));
  /* 03146a mov eax, dword ptr [0x8e484] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e484u); EAX = (uint32_t)(RD32(ea)); }
  /* 03146f xor edx, edx */ EDX = (uint32_t)(0);
  /* 031471 add eax, 0x3200 */ { uint32_t a = EAX, b = ((uint32_t)0x3200u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031476 mov ecx, 0x140 */ ECX = (uint32_t)(((uint32_t)0x140u));
  /* 03147b call 0x6b900 */ CALL(f_06b900, 0x31480u);
  /* 031480 push 0x32 */ PUSH32(0x32u);
  /* 031482 mov eax, dword ptr [0x8e61c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); EAX = (uint32_t)(RD32(ea)); }
  /* 031487 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031489 xor edx, edx */ EDX = (uint32_t)(0);
  /* 03148b call 0x5df2c */ CALL(f_05df2c, 0x31490u);
L_031490:
  /* 031490 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031495 call 0x294a0 */ CALL(f_0294a0, 0x3149au);
  /* 03149a mov cl, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); CL = (uint8_t)(RD8(ea)); }
  /* 0314a0 and cl, 0xfe */ { uint8_t a = CL, b = ((uint8_t)0xfeu); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 0314a3 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0314a8 mov byte ptr [0x8bb72], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(CL)); }
  /* 0314ae call 0x56ddc */ CALL(f_056ddc, 0x314b3u);
  /* 0314b3 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0314b5 mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 0314ba cmp eax, 3 */ { uint32_t a = EAX, b = ((uint32_t)0x3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0314bd jne 0x3153f */ if (!cpu.zf) { goto L_03153f; }
  /* 0314c3 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0314c5 mov ch, 1 */ CH = (uint8_t)(((uint8_t)0x1u));
  /* 0314c7 mov al, byte ptr [0x8e5d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d4u); AL = (uint8_t)(RD8(ea)); }
  /* 0314cc mov byte ptr [0x847b4], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(CH)); }
  /* 0314d2 cmp eax, 4 */ { uint32_t a = EAX, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 0314d5 jl 0x31501 */ if ((cpu.sf != cpu.of)) { goto L_031501; }
  /* 0314d7 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0314d9 mov dl, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); DL = (uint8_t)(RD8(ea)); }
  /* 0314df cmp edx, 1 */ { uint32_t a = EDX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0314e2 jne 0x314e9 */ if (!cpu.zf) { goto L_0314e9; }
  /* 0314e4 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 0314e7 jle 0x31501 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_031501; }
L_0314e9:
  /* 0314e9 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0314eb mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 0314f0 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0314f3 jne 0x31508 */ if (!cpu.zf) { goto L_031508; }
  /* 0314f5 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0314f7 mov al, byte ptr [0x8e5d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d4u); AL = (uint8_t)(RD8(ea)); }
  /* 0314fc cmp eax, 6 */ { uint32_t a = EAX, b = ((uint32_t)0x6u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0314ff jne 0x31508 */ if (!cpu.zf) { goto L_031508; }
L_031501:
  /* 031501 xor al, al */ AL = (uint8_t)(0);
  /* 031503 mov byte ptr [0x847b4], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(AL)); }
L_031508:
  /* 031508 xor eax, eax */ EAX = (uint32_t)(0);
  /* 03150a mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 03150f cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031512 jne 0x3151c */ if (!cpu.zf) { goto L_03151c; }
  /* 031514 xor ah, ah */ AH = (uint8_t)(0);
  /* 031516 mov byte ptr [0x847b4], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(AH)); }
L_03151c:
  /* 03151c mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031521 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 031524 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 031529 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03152c jne 0x31537 */ if (!cpu.zf) { goto L_031537; }
  /* 03152e cmp byte ptr [0x8494b], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494bu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 031535 je 0x3153f */ if (cpu.zf) { goto L_03153f; }
L_031537:
  /* 031537 xor dh, dh */ DH = (uint8_t)(0);
  /* 031539 mov byte ptr [0x847b4], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(DH)); }
L_03153f:
  /* 03153f mov bl, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); BL = (uint8_t)(RD8(ea)); }
  /* 031545 test bl, bl */ { uint8_t a = BL, b = BL; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031547 jne 0x3161d */ if (!cpu.zf) { goto L_03161d; }
  /* 03154d mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 031552 mov esi, 0x8d57b */ ESI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 031557 mov edi, 0x8d87b */ EDI = (uint32_t)(((uint32_t)0x8d87bu));
  /* 03155c push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 03155d mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 03155f shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 031562 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 031564 mov cl, al */ CL = (uint8_t)(AL);
  /* 031566 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 031569 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 03156b pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 03156c mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 031571 mov esi, 0x8de84 */ ESI = (uint32_t)(((uint32_t)0x8de84u));
  /* 031576 mov edi, 0x8d57b */ EDI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 03157b push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 03157c mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 03157e shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 031581 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 031583 mov cl, al */ CL = (uint8_t)(AL);
  /* 031585 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 031588 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 03158a pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 03158b mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 031590 mov esi, 0x8d87b */ ESI = (uint32_t)(((uint32_t)0x8d87bu));
  /* 031595 mov edi, 0x8de84 */ EDI = (uint32_t)(((uint32_t)0x8de84u));
  /* 03159a push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 03159b mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 03159d shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 0315a0 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 0315a2 mov cl, al */ CL = (uint8_t)(AL);
  /* 0315a4 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 0315a7 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 0315a9 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 0315aa cmp byte ptr [0x8b954], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b954u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0315b1 jne 0x315bd */ if (!cpu.zf) { goto L_0315bd; }
  /* 0315b3 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0315b8 call 0x5f2c4 */ CALL(f_05f2c4, 0x315bdu);
L_0315bd:
  /* 0315bd mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 0315c2 mov esi, 0x8de84 */ ESI = (uint32_t)(((uint32_t)0x8de84u));
  /* 0315c7 mov edi, 0x8d57b */ EDI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 0315cc push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 0315cd mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 0315cf shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 0315d2 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 0315d4 mov cl, al */ CL = (uint8_t)(AL);
  /* 0315d6 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 0315d9 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 0315db pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 0315dc cmp byte ptr [0x847bc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847bcu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0315e3 je 0x316b2 */ if (cpu.zf) { goto L_0316b2; }
  /* 0315e9 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0315eb mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 0315f0 cmp eax, 3 */ { uint32_t a = EAX, b = ((uint32_t)0x3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0315f3 jne 0x316b2 */ if (!cpu.zf) { goto L_0316b2; }
  /* 0315f9 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 0315fe xor ch, ch */ CH = (uint8_t)(0);
  /* 031600 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031602 add eax, 0xb80 */ { uint32_t a = EAX, b = ((uint32_t)0xb80u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031607 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031609 mov byte ptr [0x847b4], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); WR8(ea, (uint8_t)(CH)); }
  /* 03160f mov word ptr [eax - 0x806], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xfffff7fau); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 031618 jmp 0x316ad */ { goto L_0316ad; }
L_03161d:
  /* 03161d xor edx, edx */ EDX = (uint32_t)(0);
  /* 03161f mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031624 mov dl, bl */ DL = (uint8_t)(BL);
  /* 031626 call 0x29428 */ CALL(f_029428, 0x3162bu);
  /* 03162b xor eax, eax */ EAX = (uint32_t)(0);
  /* 03162d mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 031632 cmp eax, 3 */ { uint32_t a = EAX, b = ((uint32_t)0x3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031635 jne 0x316b2 */ if (!cpu.zf) { goto L_0316b2; }
  /* 03163b mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031640 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031642 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031644 add eax, 0xb70 */ { uint32_t a = EAX, b = ((uint32_t)0xb70u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031649 call 0x5aa3c */ CALL(f_05aa3c, 0x3164eu);
  /* 03164e xor eax, eax */ EAX = (uint32_t)(0);
  /* 031650 mov al, byte ptr [0x8e5d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d4u); AL = (uint8_t)(RD8(ea)); }
  /* 031655 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 031658 jle 0x31666 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_031666; }
  /* 03165a xor eax, eax */ EAX = (uint32_t)(0);
  /* 03165c mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 031661 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031664 jne 0x31679 */ if (!cpu.zf) { goto L_031679; }
L_031666:
  /* 031666 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03166b xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 03166d xor edx, edx */ EDX = (uint32_t)(0);
  /* 03166f add eax, 0xb80 */ { uint32_t a = EAX, b = ((uint32_t)0xb80u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031674 call 0x5aa3c */ CALL(f_05aa3c, 0x31679u);
L_031679:
  /* 031679 xor edx, edx */ EDX = (uint32_t)(0);
  /* 03167b mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031680 mov dl, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); DL = (uint8_t)(RD8(ea)); }
  /* 031686 mov word ptr [eax + 0x37a], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x37au); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 03168f cmp edx, 2 */ { uint32_t a = EDX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031692 jne 0x316b2 */ if (!cpu.zf) { goto L_0316b2; }
  /* 031694 add eax, 0xb90 */ { uint32_t a = EAX, b = ((uint32_t)0xb90u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031699 mov word ptr [eax + 0x1c2], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1c2u); WR16(ea, (uint16_t)(((uint16_t)0x1u))); }
  /* 0316a2 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 0316a4 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0316a6 mov byte ptr [eax + 0x1be], 0xff */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1beu); WR8(ea, (uint8_t)(((uint8_t)0xffu))); }
L_0316ad:
  /* 0316ad call 0x5aa3c */ CALL(f_05aa3c, 0x316b2u);
L_0316b2:
  /* 0316b2 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0316b7 add eax, 0x23b0 */ { uint32_t a = EAX, b = ((uint32_t)0x23b0u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 0316bc call 0x573c8 */ CALL(f_0573c8, 0x316c1u);
  /* 0316c1 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0316c6 add eax, 0x25e0 */ { uint32_t a = EAX, b = ((uint32_t)0x25e0u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 0316cb call 0x573c8 */ CALL(f_0573c8, 0x316d0u);
  /* 0316d0 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0316d5 add eax, 0x2810 */ { uint32_t a = EAX, b = ((uint32_t)0x2810u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 0316da call 0x573c8 */ CALL(f_0573c8, 0x316dfu);
  /* 0316df mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0316e4 add eax, 0x23b0 */ { uint32_t a = EAX, b = ((uint32_t)0x23b0u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 0316e9 call 0x573c8 */ CALL(f_0573c8, 0x316eeu);
  /* 0316ee mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0316f3 add eax, 0x25e0 */ { uint32_t a = EAX, b = ((uint32_t)0x25e0u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 0316f8 call 0x573c8 */ CALL(f_0573c8, 0x316fdu);
  /* 0316fd mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031702 mov ecx, 0xff */ ECX = (uint32_t)(((uint32_t)0xffu));
  /* 031707 add eax, 0x2810 */ { uint32_t a = EAX, b = ((uint32_t)0x2810u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 03170c xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 03170e call 0x573c8 */ CALL(f_0573c8, 0x31713u);
  /* 031713 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031718 xor edx, edx */ EDX = (uint32_t)(0);
  /* 03171a call 0x294d0 */ CALL(f_0294d0, 0x3171fu);
  /* 03171f mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 031724 call 0x5e728 */ CALL(f_05e728, 0x31729u);
  /* 031729 mov ecx, 0xfa00 */ ECX = (uint32_t)(((uint32_t)0xfa00u));
  /* 03172e mov esi, dword ptr [0x8e484] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e484u); ESI = (uint32_t)(RD32(ea)); }
  /* 031734 mov edi, dword ptr [0x8e488] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e488u); EDI = (uint32_t)(RD32(ea)); }
  /* 03173a push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 03173b mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 03173d shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 031740 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 031742 mov cl, al */ CL = (uint8_t)(AL);
  /* 031744 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 031747 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 031749 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 03174a mov al, byte ptr [0x8e492] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e492u); AL = (uint8_t)(RD8(ea)); }
  /* 03174f xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031751 or al, 0x40 */ { uint8_t a = AL, b = ((uint8_t)0x40u); uint8_t r = (uint8_t)(a | b); AL = (uint8_t)(r); }
  /* 031753 mov cl, 1 */ CL = (uint8_t)(((uint8_t)0x1u));
  /* 031755 mov byte ptr [0x8e492], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e492u); WR8(ea, (uint8_t)(AL)); }
L_03175a:
  /* 03175a mov ah, cl */ AH = (uint8_t)(CL);
  /* 03175c mov dh, ah */ DH = (uint8_t)(AH);
  /* 03175e int 0x16 */ cpu_int(0x16, 0x31760u);
  /* 031760 jne 0x3176b */ if (!cpu.zf) { goto L_03176b; }
  /* 031762 and dh, 0xf */ { uint8_t a = DH, b = ((uint8_t)0xfu); uint8_t r = (uint8_t)(a & b); DH = (uint8_t)(r); }
  /* 031765 dec dh */ { uint8_t a = DH; uint8_t r = (uint8_t)(a - 1); cpu.zf = (r == 0); DH = (uint8_t)(r); }
  /* 031767 jne 0x3176b */ if (!cpu.zf) { goto L_03176b; }
  /* 031769 sub eax, eax */ EAX = (uint32_t)(0);
L_03176b:
  /* 03176b test ax, ax */ { uint16_t a = AX, b = AX; uint16_t r = (uint16_t)(a & b); cpu.zf = (r == 0);  }
  /* 03176e je 0x31783 */ if (cpu.zf) { goto L_031783; }
  /* 031770 mov ah, bl */ AH = (uint8_t)(BL);
  /* 031772 mov dh, ah */ DH = (uint8_t)(AH);
  /* 031774 int 0x16 */ cpu_int(0x16, 0x31776u);
  /* 031776 jne 0x31781 */ if (!cpu.zf) { goto L_031781; }
  /* 031778 and dh, 0xf */ { uint8_t a = DH, b = ((uint8_t)0xfu); uint8_t r = (uint8_t)(a & b); DH = (uint8_t)(r); }
  /* 03177b dec dh */ { uint8_t a = DH; uint8_t r = (uint8_t)(a - 1); cpu.zf = (r == 0); DH = (uint8_t)(r); }
  /* 03177d jne 0x31781 */ if (!cpu.zf) { goto L_031781; }
  /* 03177f sub eax, eax */ EAX = (uint32_t)(0);
L_031781:
  /* 031781 jmp 0x3175a */ { IRQ_POLL_AT(0x31781u); goto L_03175a; }
L_031783:
  /* 031783 call 0x55b60 */ CALL(f_055b60, 0x31788u);
  /* 031788 call 0x6ade9 */ CALL(f_06ade9, 0x3178du);
  /* 03178d mov ebp, eax */ EBP = (uint32_t)(EAX);
  /* 03178f xor eax, eax */ EAX = (uint32_t)(0);
  /* 031791 mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 031796 mov dword ptr [esp + 0x44], edx */ { uint32_t ea = (uint32_t)(ESP + 0x44u); WR32(ea, (uint32_t)(EDX)); }
  /* 03179a cmp byte ptr [eax + 0x81cec], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x81cecu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0317a1 je 0x3185f */ if (cpu.zf) { goto L_03185f; }
  /* 0317a7 push 1 */ PUSH32(0x1u);
  /* 0317a9 mov dh, 0x3f */ DH = (uint8_t)(((uint8_t)0x3fu));
  /* 0317ab push 0x5f */ PUSH32(0x5fu);
  /* 0317ad mov byte ptr [0x8bb76], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb76u); WR8(ea, (uint8_t)(DH)); }
  /* 0317b3 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0317b5 push 1 */ PUSH32(0x1u);
  /* 0317b7 mov dl, byte ptr [eax + 0x81cf4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x81cf4u); DL = (uint8_t)(RD8(ea)); }
  /* 0317bd push edx */ { uint32_t v = EDX; PUSH32(v); }
  /* 0317be mov al, byte ptr [eax + 0x81cec] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x81cecu); AL = (uint8_t)(RD8(ea)); }
  /* 0317c4 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 0317c9 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 0317cb lea eax, [eax + eax*2] */ EAX = (uint32_t)((uint32_t)(EAX + EAX*2));
  /* 0317ce xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 0317d0 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0317d2 mov cl, byte ptr [eax + 0x8d57d] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x8d57du); CL = (uint8_t)(RD8(ea)); }
  /* 0317d8 mov bl, byte ptr [eax + 0x8d57c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x8d57cu); BL = (uint8_t)(RD8(ea)); }
  /* 0317de mov dl, byte ptr [eax + 0x8d57b] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x8d57bu); DL = (uint8_t)(RD8(ea)); }
  /* 0317e4 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0317e9 call 0x5ec68 */ CALL(f_05ec68, 0x317eeu);
  /* 0317ee xor eax, eax */ EAX = (uint32_t)(0);
  /* 0317f0 mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 0317f5 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0317f8 jne 0x31816 */ if (!cpu.zf) { goto L_031816; }
  /* 0317fa push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 0317fb push 0x2f */ PUSH32(0x2fu);
  /* 0317fd push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 0317fe mov ebx, 0x23 */ EBX = (uint32_t)(((uint32_t)0x23u));
  /* 031803 mov edx, 0x3f */ EDX = (uint32_t)(((uint32_t)0x3fu));
  /* 031808 push 0x10 */ PUSH32(0x10u);
  /* 03180a xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 03180c mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 031811 call 0x5ec68 */ CALL(f_05ec68, 0x31816u);
L_031816:
  /* 031816 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031818 mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 03181d cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031820 jne 0x31840 */ if (!cpu.zf) { goto L_031840; }
  /* 031822 push 1 */ PUSH32(0x1u);
  /* 031824 push 0x2f */ PUSH32(0x2fu);
  /* 031826 push 1 */ PUSH32(0x1u);
  /* 031828 mov ecx, 0x3f */ ECX = (uint32_t)(((uint32_t)0x3fu));
  /* 03182d mov ebx, 0x14 */ EBX = (uint32_t)(((uint32_t)0x14u));
  /* 031832 push 0x13 */ PUSH32(0x13u);
  /* 031834 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 031839 xor edx, edx */ EDX = (uint32_t)(0);
  /* 03183b call 0x5ec68 */ CALL(f_05ec68, 0x31840u);
L_031840:
  /* 031840 mov ecx, 0x120 */ ECX = (uint32_t)(((uint32_t)0x120u));
  /* 031845 mov esi, 0x8db7b */ ESI = (uint32_t)(((uint32_t)0x8db7bu));
  /* 03184a mov edi, 0x8d57b */ EDI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 03184f push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 031850 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 031852 shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 031855 movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 031857 mov cl, al */ CL = (uint8_t)(AL);
  /* 031859 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 03185c repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 03185e pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
L_03185f:
  /* 03185f xor eax, eax */ EAX = (uint32_t)(0);
  /* 031861 mov dword ptr [0x8bb64], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); WR32(ea, (uint32_t)(EAX)); }
  /* 031866 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 03186b mov cx, word ptr [eax + 0xa0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); CX = (uint16_t)(RD16(ea)); }
  /* 031872 mov si, word ptr [eax + 0xa2] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa2u); SI = (uint16_t)(RD16(ea)); }
  /* 031879 mov di, word ptr [eax + 0xa4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); DI = (uint16_t)(RD16(ea)); }
  /* 031880 and ecx, 0xfffff000 */ { uint32_t a = ECX, b = ((uint32_t)0xfffff000u); uint32_t r = (uint32_t)(a & b); ECX = (uint32_t)(r); }
  /* 031886 and esi, 0xfffffe00 */ { uint32_t a = ESI, b = ((uint32_t)0xfffffe00u); uint32_t r = (uint32_t)(a & b); ESI = (uint32_t)(r); }
  /* 03188c mov word ptr [eax + 0xa0], cx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); WR16(ea, (uint16_t)(CX)); }
  /* 031893 and edi, 0xfffff000 */ { uint32_t a = EDI, b = ((uint32_t)0xfffff000u); uint32_t r = (uint32_t)(a & b); EDI = (uint32_t)(r); }
  /* 031899 mov word ptr [eax + 0xa2], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa2u); WR16(ea, (uint16_t)(SI)); }
  /* 0318a0 mov word ptr [eax + 0xa4], di */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); WR16(ea, (uint16_t)(DI)); }
  /* 0318a7 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 0318ac mov dx, word ptr [eax + 0xa0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); DX = (uint16_t)(RD16(ea)); }
  /* 0318b3 mov bx, word ptr [eax + 0xa2] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa2u); BX = (uint16_t)(RD16(ea)); }
  /* 0318ba mov cx, word ptr [eax + 0xa4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); CX = (uint16_t)(RD16(ea)); }
  /* 0318c1 and edx, 0xfffff000 */ { uint32_t a = EDX, b = ((uint32_t)0xfffff000u); uint32_t r = (uint32_t)(a & b); EDX = (uint32_t)(r); }
  /* 0318c7 and ebx, 0xfffffe00 */ { uint32_t a = EBX, b = ((uint32_t)0xfffffe00u); uint32_t r = (uint32_t)(a & b); EBX = (uint32_t)(r); }
  /* 0318cd mov word ptr [eax + 0xa0], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); WR16(ea, (uint16_t)(DX)); }
  /* 0318d4 and ecx, 0xfffff000 */ { uint32_t a = ECX, b = ((uint32_t)0xfffff000u); uint32_t r = (uint32_t)(a & b); ECX = (uint32_t)(r); }
  /* 0318da mov word ptr [eax + 0xa2], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa2u); WR16(ea, (uint16_t)(BX)); }
  /* 0318e1 mov word ptr [eax + 0xa4], cx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); WR16(ea, (uint16_t)(CX)); }
  /* 0318e8 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0318ed call 0x1d6f8 */ CALL(f_01d6f8, 0x318f2u);
  /* 0318f2 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0318f7 call 0x1d6f8 */ CALL(f_01d6f8, 0x318fcu);
  /* 0318fc mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031901 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 031904 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 031909 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03190c jne 0x31938 */ if (!cpu.zf) { goto L_031938; }
  /* 03190e mov eax, dword ptr [0x8e5ba] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5bau); EAX = (uint32_t)(RD32(ea)); }
  /* 031913 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 031916 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031919 je 0x31938 */ if (cpu.zf) { goto L_031938; }
  /* 03191b xor eax, eax */ EAX = (uint32_t)(0);
  /* 03191d mov al, byte ptr [0x8e5d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d4u); AL = (uint8_t)(RD8(ea)); }
  /* 031922 cmp eax, 4 */ { uint32_t a = EAX, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 031925 jl 0x31938 */ if ((cpu.sf != cpu.of)) { goto L_031938; }
  /* 031927 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 03192a jg 0x3196c */ if ((!cpu.zf & (cpu.sf == cpu.of))) { goto L_03196c; }
  /* 03192c xor eax, eax */ EAX = (uint32_t)(0);
  /* 03192e mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 031933 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031936 jne 0x3196c */ if (!cpu.zf) { goto L_03196c; }
L_031938:
  /* 031938 xor eax, eax */ EAX = (uint32_t)(0);
  /* 03193a jmp 0x31948 */ { goto L_031948; }
L_03193c:
  /* 03193c add eax, 0x230 */ { uint32_t a = EAX, b = ((uint32_t)0x230u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031941 cmp eax, 0x9920 */ { uint32_t a = EAX, b = ((uint32_t)0x9920u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031946 je 0x3196c */ if (cpu.zf) { goto L_03196c; }
L_031948:
  /* 031948 mov edx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDX = (uint32_t)(RD32(ea)); }
  /* 03194e add edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 031950 test byte ptr [edx + 0xb56], 0x40 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); uint8_t a = RD8(ea), b = ((uint8_t)0x40u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031957 je 0x3193c */ if (cpu.zf) { IRQ_POLL_AT(0x31957u); goto L_03193c; }
  /* 031959 mov bx, word ptr [edx + 0xb56] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); BX = (uint16_t)(RD16(ea)); }
  /* 031960 or bl, 2 */ { uint8_t a = BL, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); BL = (uint8_t)(r); }
  /* 031963 mov word ptr [edx + 0xb56], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); WR16(ea, (uint16_t)(BX)); }
  /* 03196a jmp 0x3193c */ { IRQ_POLL_AT(0x3196au); goto L_03193c; }
L_03196c:
  /* 03196c xor eax, eax */ EAX = (uint32_t)(0);
  /* 03196e jmp 0x3197c */ { goto L_03197c; }
L_031970:
  /* 031970 add eax, 0x230 */ { uint32_t a = EAX, b = ((uint32_t)0x230u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 031975 cmp eax, 0x9920 */ { uint32_t a = EAX, b = ((uint32_t)0x9920u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03197a je 0x319a0 */ if (cpu.zf) { goto L_0319a0; }
L_03197c:
  /* 03197c mov edx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EDX = (uint32_t)(RD32(ea)); }
  /* 031982 add edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 031984 test byte ptr [edx + 0xb56], 0x40 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); uint8_t a = RD8(ea), b = ((uint8_t)0x40u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 03198b je 0x31970 */ if (cpu.zf) { IRQ_POLL_AT(0x3198bu); goto L_031970; }
  /* 03198d mov bx, word ptr [edx + 0xb56] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); BX = (uint16_t)(RD16(ea)); }
  /* 031994 or bl, 2 */ { uint8_t a = BL, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); BL = (uint8_t)(r); }
  /* 031997 mov word ptr [edx + 0xb56], bx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xb56u); WR16(ea, (uint16_t)(BX)); }
  /* 03199e jmp 0x31970 */ { IRQ_POLL_AT(0x3199eu); goto L_031970; }
L_0319a0:
  /* 0319a0 xor bh, bh */ BH = (uint8_t)(0);
  /* 0319a2 mov ax, word ptr [0x8e5e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5e4u); AX = (uint16_t)(RD16(ea)); }
  /* 0319a8 mov byte ptr [0x905f5], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f5u); WR8(ea, (uint8_t)(BH)); }
  /* 0319ae shl eax, 0xd */ { unsigned k = (13); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 0319b1 mov byte ptr [0x905f6], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f6u); WR8(ea, (uint8_t)(BH)); }
  /* 0319b7 shr ax, 0xe */ { unsigned k = (14); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 0319bb and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 0319c0 mov byte ptr [0x90619], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x90619u); WR8(ea, (uint8_t)(BH)); }
  /* 0319c6 inc eax */ { uint32_t a = EAX; uint32_t r = (uint32_t)(a + 1); EAX = (uint32_t)(r); }
  /* 0319c7 mov byte ptr [0x9061a], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x9061au); WR8(ea, (uint8_t)(BH)); }
  /* 0319cd mov byte ptr [0x905f4], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f4u); WR8(ea, (uint8_t)(AL)); }
  /* 0319d2 mov byte ptr [0x90618], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x90618u); WR8(ea, (uint8_t)(AL)); }
L_0319d7:
  /* 0319d7 mov eax, 0x905f0 */ EAX = (uint32_t)(((uint32_t)0x905f0u));
  /* 0319dc mov edx, 0x8eda4 */ EDX = (uint32_t)(((uint32_t)0x8eda4u));
  /* 0319e1 call 0x2ebdc */ CALL(f_02ebdc, 0x319e6u);
  /* 0319e6 mov eax, 0x90614 */ EAX = (uint32_t)(((uint32_t)0x90614u));
  /* 0319eb mov ebx, 0x8eda4 */ EBX = (uint32_t)(((uint32_t)0x8eda4u));
  /* 0319f0 call 0x2ebdc */ CALL(f_02ebdc, 0x319f5u);
  /* 0319f5 mov eax, 0x8ee6c */ EAX = (uint32_t)(((uint32_t)0x8ee6cu));
  /* 0319fa add edx, 0x1b8 */ { uint32_t a = EDX, b = ((uint32_t)0x1b8u); uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 031a00 call 0x69648 */ CALL(f_069648, 0x31a05u);
  /* 031a05 mov eax, 0x8eee4 */ EAX = (uint32_t)(((uint32_t)0x8eee4u));
  /* 031a0a add ebx, 0x244 */ { uint32_t a = EBX, b = ((uint32_t)0x244u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031a10 call 0x69648 */ CALL(f_069648, 0x31a15u);
L_031a15:
  /* 031a15 mov eax, edx */ EAX = (uint32_t)(EDX);
  /* 031a17 add edx, 0x14 */ { uint32_t a = EDX, b = ((uint32_t)0x14u); uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 031a1a call 0x69648 */ CALL(f_069648, 0x31a1fu);
  /* 031a1f cmp edx, ebx */ { uint32_t a = EDX, b = EBX; uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031a21 jne 0x31a15 */ if (!cpu.zf) { IRQ_POLL_AT(0x31a21u); goto L_031a15; }
  /* 031a23 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031a25 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 031a2a cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031a2d je 0x31a38 */ if (cpu.zf) { goto L_031a38; }
  /* 031a2f test byte ptr [0x8e5e4], 6 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5e4u); uint8_t a = RD8(ea), b = ((uint8_t)0x6u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031a36 jne 0x31a3f */ if (!cpu.zf) { goto L_031a3f; }
L_031a38:
  /* 031a38 mov eax, 0xa */ EAX = (uint32_t)(((uint32_t)0xau));
  /* 031a3d jmp 0x31a53 */ { goto L_031a53; }
L_031a3f:
  /* 031a3f mov eax, 0x10 */ EAX = (uint32_t)(((uint32_t)0x10u));
  /* 031a44 call 0x69444 */ CALL(f_069444, 0x31a49u);
  /* 031a49 mov eax, dword ptr [esp + 0x62] */ { uint32_t ea = (uint32_t)(ESP + 0x62u); EAX = (uint32_t)(RD32(ea)); }
  /* 031a4d sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 031a50 add eax, 0x16 */ { uint32_t a = EAX, b = ((uint32_t)0x16u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
L_031a53:
  /* 031a53 call 0x69444 */ CALL(f_069444, 0x31a58u);
  /* 031a58 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031a5d xor edx, edx */ EDX = (uint32_t)(0);
  /* 031a5f mov byte ptr [eax + 0x17a], 0xa */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x17au); WR8(ea, (uint8_t)(((uint8_t)0xau))); }
  /* 031a66 mov dword ptr [esp + 0x48], edx */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EDX)); }
  /* 031a6a mov byte ptr [eax + 0x17b], 0x10 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x17bu); WR8(ea, (uint8_t)(((uint8_t)0x10u))); }
  /* 031a71 mov al, byte ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); AL = (uint8_t)(RD8(ea)); }
  /* 031a75 add al, 0x17 */ { uint8_t a = AL, b = ((uint8_t)0x17u); uint8_t r = (uint8_t)(a + b); AL = (uint8_t)(r); }
L_031a77:
  /* 031a77 mov edx, dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); EDX = (uint32_t)(RD32(ea)); }
  /* 031a7b mov ecx, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); ECX = (uint32_t)(RD32(ea)); }
  /* 031a81 lea ebx, [edx + 1] */ EBX = (uint32_t)((uint32_t)(EDX + 0x1u));
  /* 031a84 mov byte ptr [ecx + edx + 0x16f], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + ECX + EDX + 0x16fu); WR8(ea, (uint8_t)(AL)); }
  /* 031a8b inc al */ { uint8_t a = AL; uint8_t r = (uint8_t)(a + 1); AL = (uint8_t)(r); }
  /* 031a8d mov dword ptr [esp + 0x48], ebx */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EBX)); }
  /* 031a91 cmp ebx, 7 */ { uint32_t a = EBX, b = ((uint32_t)0x7u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 031a94 jl 0x31a77 */ if ((cpu.sf != cpu.of)) { IRQ_POLL_AT(0x31a94u); goto L_031a77; }
  /* 031a96 xor al, al */ AL = (uint8_t)(0);
  /* 031a98 mov byte ptr [esp + 0x7c], al */ { uint32_t ea = (uint32_t)(ESP + 0x7cu); WR8(ea, (uint8_t)(AL)); }
  /* 031a9c mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 031aa1 and byte ptr [eax + 0x9b], 0xfd */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9bu); uint8_t a = RD8(ea), b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031aa8 mov edx, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDX = (uint32_t)(RD32(ea)); }
  /* 031aae and byte ptr [edx + 0x9b], 0xfd */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x9bu); uint8_t a = RD8(ea), b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031ab5 and byte ptr [eax + 0x9b], 0xfb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9bu); uint8_t a = RD8(ea), b = ((uint8_t)0xfbu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031abc and byte ptr [edx + 0x9b], 0xfb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x9bu); uint8_t a = RD8(ea), b = ((uint8_t)0xfbu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031ac3 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ac8 mov dword ptr [eax + 0xa0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 031ad2 mov dword ptr [eax + 0xa4], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 031adc mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ae1 xor edi, edi */ EDI = (uint32_t)(0);
  /* 031ae3 mov dword ptr [eax + 0xa0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa0u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 031aed mov ebx, 0xffffffff */ EBX = (uint32_t)(((uint32_t)0xffffffffu));
  /* 031af2 mov dword ptr [eax + 0xa4], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa4u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 031afc xor ah, ah */ AH = (uint8_t)(0);
  /* 031afe mov edx, ebx */ EDX = (uint32_t)(EBX);
  /* 031b00 mov byte ptr [0x8494c], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494cu); WR8(ea, (uint8_t)(AH)); }
  /* 031b06 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 031b08 mov dword ptr [0x8e4c0], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(EDI)); }
  /* 031b0e call 0x27348 */ CALL(f_027348, 0x31b13u);
  /* 031b13 mov edx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDX = (uint32_t)(RD32(ea)); }
  /* 031b19 mov bl, byte ptr [edx + 0x93d] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x93du); BL = (uint8_t)(RD8(ea)); }
  /* 031b1f and bl, 0xf7 */ { uint8_t a = BL, b = ((uint8_t)0xf7u); uint8_t r = (uint8_t)(a & b); BL = (uint8_t)(r); }
  /* 031b22 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031b27 mov byte ptr [edx + 0x93d], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x93du); WR8(ea, (uint8_t)(BL)); }
  /* 031b2d and byte ptr [eax + 0x93d], 0xf7 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x93du); uint8_t a = RD8(ea), b = ((uint8_t)0xf7u); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031b34 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031b39 mov cl, byte ptr [eax + 0x120] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x120u); CL = (uint8_t)(RD8(ea)); }
  /* 031b3f and cl, 0xfd */ { uint8_t a = CL, b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 031b42 mov ebx, 0x50 */ EBX = (uint32_t)(((uint32_t)0x50u));
  /* 031b47 mov byte ptr [eax + 0x120], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x120u); WR8(ea, (uint8_t)(CL)); }
  /* 031b4d mov dword ptr [0x8e4bc], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); WR32(ea, (uint32_t)(EBX)); }
  /* 031b53 mov dword ptr [esp + 0x50], 2 */ { uint32_t ea = (uint32_t)(ESP + 0x50u); WR32(ea, (uint32_t)(((uint32_t)0x2u))); }
  /* 031b5b lea ebx, [edx + 0x23b0] */ EBX = (uint32_t)((uint32_t)(EDX + 0x23b0u));
  /* 031b61 xor esi, esi */ ESI = (uint32_t)(0);
  /* 031b63 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031b65 mov word ptr [esp + 0x4c], si */ { uint32_t ea = (uint32_t)(ESP + 0x4cu); WR16(ea, (uint16_t)(SI)); }
  /* 031b6a call 0x27128 */ CALL(f_027128, 0x31b6fu);
  /* 031b6f mov ebx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EBX = (uint32_t)(RD32(ea)); }
  /* 031b75 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031b7a xor edx, edx */ EDX = (uint32_t)(0);
  /* 031b7c add ebx, 0x25e0 */ { uint32_t a = EBX, b = ((uint32_t)0x25e0u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031b82 mov dword ptr [esp + 0x68], esi */ { uint32_t ea = (uint32_t)(ESP + 0x68u); WR32(ea, (uint32_t)(ESI)); }
  /* 031b86 call 0x27128 */ CALL(f_027128, 0x31b8bu);
  /* 031b8b mov ebx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EBX = (uint32_t)(RD32(ea)); }
  /* 031b91 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031b96 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031b98 add ebx, 0x2810 */ { uint32_t a = EBX, b = ((uint32_t)0x2810u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031b9e call 0x27128 */ CALL(f_027128, 0x31ba3u);
  /* 031ba3 mov ebx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EBX = (uint32_t)(RD32(ea)); }
  /* 031ba9 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031bae xor edx, edx */ EDX = (uint32_t)(0);
  /* 031bb0 add ebx, 0x23b0 */ { uint32_t a = EBX, b = ((uint32_t)0x23b0u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031bb6 call 0x27128 */ CALL(f_027128, 0x31bbbu);
  /* 031bbb mov ebx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EBX = (uint32_t)(RD32(ea)); }
  /* 031bc1 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031bc6 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031bc8 add ebx, 0x25e0 */ { uint32_t a = EBX, b = ((uint32_t)0x25e0u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031bce call 0x27128 */ CALL(f_027128, 0x31bd3u);
  /* 031bd3 mov ebx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EBX = (uint32_t)(RD32(ea)); }
  /* 031bd9 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031bde xor edx, edx */ EDX = (uint32_t)(0);
  /* 031be0 add ebx, 0x2810 */ { uint32_t a = EBX, b = ((uint32_t)0x2810u); uint32_t r = (uint32_t)(a + b); EBX = (uint32_t)(r); }
  /* 031be6 call 0x27128 */ CALL(f_027128, 0x31bebu);
  /* 031beb mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 031bf0 mov dx, word ptr [eax + 0x10a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x10au); DX = (uint16_t)(RD16(ea)); }
  /* 031bf7 mov word ptr [eax + 0x108], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x108u); WR16(ea, (uint16_t)(DX)); }
  /* 031bfe mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031c03 and word ptr [eax + 0x936], 0xfc00 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x936u); uint16_t a = RD16(ea), b = ((uint16_t)0xfc00u); uint16_t r = (uint16_t)(a & b); WR16(ea, (uint16_t)(r)); }
  /* 031c0c mov ch, byte ptr [eax + 0x93c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x93cu); CH = (uint8_t)(RD8(ea)); }
  /* 031c12 mov dword ptr [eax + 0x88], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x88u); WR32(ea, (uint32_t)(EDI)); }
  /* 031c18 and ch, 0x80 */ { uint8_t a = CH, b = ((uint8_t)0x80u); uint8_t r = (uint8_t)(a & b); CH = (uint8_t)(r); }
  /* 031c1b mov byte ptr [eax + 0x93c], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x93cu); WR8(ea, (uint8_t)(CH)); }
  /* 031c21 mov eax, 0x6e */ EAX = (uint32_t)(((uint32_t)0x6eu));
  /* 031c26 shl eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 031c29 mov edx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDX = (uint32_t)(RD32(ea)); }
  /* 031c2f mov dword ptr [edx + 0xa8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xa8u); WR32(ea, (uint32_t)(EAX)); }
  /* 031c35 mov eax, 0xbe */ EAX = (uint32_t)(((uint32_t)0xbeu));
  /* 031c3a shl eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 031c3d mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 031c3f mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031c44 mov byte ptr [eax + 0x4c], 0xb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4cu); WR8(ea, (uint8_t)(((uint8_t)0xbu))); }
  /* 031c48 mov dword ptr [eax + 0xac], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xacu); WR32(ea, (uint32_t)(EDX)); }
  /* 031c4e mov dl, byte ptr [eax + 0x940] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x940u); DL = (uint8_t)(RD8(ea)); }
  /* 031c54 mov dword ptr [eax + 0x98], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x98u); WR32(ea, (uint32_t)(EDI)); }
  /* 031c5a and dl, 0xfd */ { uint8_t a = DL, b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); DL = (uint8_t)(r); }
  /* 031c5d mov byte ptr [eax + 0x940], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x940u); WR8(ea, (uint8_t)(DL)); }
  /* 031c63 mov edx, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EDX = (uint32_t)(RD32(ea)); }
  /* 031c69 mov ebx, dword ptr [edx + 0x22] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x22u); EBX = (uint32_t)(RD32(ea)); }
  /* 031c6c sar ebx, 0x10 */ { unsigned k = (16); uint32_t a = EBX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EBX = (uint32_t)(r); }
  /* 031c6f mov dword ptr [eax + 0x950], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x950u); WR32(ea, (uint32_t)(EBX)); }
  /* 031c75 mov edx, dword ptr [edx + 0x24] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x24u); EDX = (uint32_t)(RD32(ea)); }
  /* 031c78 sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 031c7b mov dword ptr [eax + 0x954], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x954u); WR32(ea, (uint32_t)(EDX)); }
  /* 031c81 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 031c86 mov dx, word ptr [eax + 0x10a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x10au); DX = (uint16_t)(RD16(ea)); }
  /* 031c8d mov word ptr [eax + 0x108], dx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x108u); WR16(ea, (uint16_t)(DX)); }
  /* 031c94 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031c99 mov si, word ptr [eax + 0x936] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x936u); SI = (uint16_t)(RD16(ea)); }
  /* 031ca0 mov dh, byte ptr [eax + 0x93c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x93cu); DH = (uint8_t)(RD8(ea)); }
  /* 031ca6 mov dword ptr [eax + 0x88], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x88u); WR32(ea, (uint32_t)(EDI)); }
  /* 031cac and esi, 0xfffffc00 */ { uint32_t a = ESI, b = ((uint32_t)0xfffffc00u); uint32_t r = (uint32_t)(a & b); ESI = (uint32_t)(r); }
  /* 031cb2 and dh, 0x80 */ { uint8_t a = DH, b = ((uint8_t)0x80u); uint8_t r = (uint8_t)(a & b); DH = (uint8_t)(r); }
  /* 031cb5 mov word ptr [eax + 0x936], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x936u); WR16(ea, (uint16_t)(SI)); }
  /* 031cbc mov byte ptr [eax + 0x93c], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x93cu); WR8(ea, (uint8_t)(DH)); }
  /* 031cc2 mov eax, 0xd2 */ EAX = (uint32_t)(((uint32_t)0xd2u));
  /* 031cc7 shl eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 031cca mov edx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EDX = (uint32_t)(RD32(ea)); }
  /* 031cd0 mov dword ptr [edx + 0xa8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0xa8u); WR32(ea, (uint32_t)(EAX)); }
  /* 031cd6 mov eax, 0xbe */ EAX = (uint32_t)(((uint32_t)0xbeu));
  /* 031cdb shl eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 031cde mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 031ce0 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ce5 mov byte ptr [eax + 0x4c], 0xb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4cu); WR8(ea, (uint8_t)(((uint8_t)0xbu))); }
  /* 031ce9 mov dword ptr [eax + 0xac], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xacu); WR32(ea, (uint32_t)(EDX)); }
  /* 031cef mov bl, byte ptr [eax + 0x940] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x940u); BL = (uint8_t)(RD8(ea)); }
  /* 031cf5 mov dword ptr [eax + 0x98], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x98u); WR32(ea, (uint32_t)(EDI)); }
  /* 031cfb or bl, 2 */ { uint8_t a = BL, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); BL = (uint8_t)(r); }
  /* 031cfe mov edx, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDX = (uint32_t)(RD32(ea)); }
  /* 031d04 mov byte ptr [eax + 0x940], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x940u); WR8(ea, (uint8_t)(BL)); }
  /* 031d0a mov ebx, dword ptr [edx + 0x22] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x22u); EBX = (uint32_t)(RD32(ea)); }
  /* 031d0d sar ebx, 0x10 */ { unsigned k = (16); uint32_t a = EBX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EBX = (uint32_t)(r); }
  /* 031d10 xor cl, cl */ CL = (uint8_t)(0);
  /* 031d12 mov dword ptr [eax + 0x950], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x950u); WR32(ea, (uint32_t)(EBX)); }
  /* 031d18 mov byte ptr [esp + 0x70], cl */ { uint32_t ea = (uint32_t)(ESP + 0x70u); WR8(ea, (uint8_t)(CL)); }
  /* 031d1c mov edx, dword ptr [edx + 0x24] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x24u); EDX = (uint32_t)(RD32(ea)); }
  /* 031d1f xor ch, ch */ CH = (uint8_t)(0);
  /* 031d21 sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 031d24 mov byte ptr [esp + 0x88], ch */ { uint32_t ea = (uint32_t)(ESP + 0x88u); WR8(ea, (uint8_t)(CH)); }
  /* 031d2b mov dword ptr [eax + 0x954], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x954u); WR32(ea, (uint32_t)(EDX)); }
  /* 031d31 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031d36 mov bh, 1 */ BH = (uint8_t)(((uint8_t)0x1u));
  /* 031d38 call 0x271f0 */ CALL(f_0271f0, 0x31d3du);
  /* 031d3d call 0x55ee4 */ CALL(f_055ee4, 0x31d42u);
  /* 031d42 xor dl, dl */ DL = (uint8_t)(0);
  /* 031d44 mov byte ptr [0x8b8fa], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fau); WR8(ea, (uint8_t)(BH)); }
  /* 031d4a mov byte ptr [0x8b8fb], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fbu); WR8(ea, (uint8_t)(BH)); }
  /* 031d50 mov byte ptr [0x8b8fc], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fcu); WR8(ea, (uint8_t)(BH)); }
  /* 031d56 mov byte ptr [0x8b8fd], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fdu); WR8(ea, (uint8_t)(BH)); }
  /* 031d5c mov byte ptr [0x8b8fe], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8feu); WR8(ea, (uint8_t)(BH)); }
  /* 031d62 mov byte ptr [0x8b8ff], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ffu); WR8(ea, (uint8_t)(BH)); }
  /* 031d68 call 0x696d0 */ CALL(f_0696d0, 0x31d6du);
  /* 031d6d mov byte ptr [esp + 0x6c], dl */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); WR8(ea, (uint8_t)(DL)); }
  /* 031d71 xor al, al */ AL = (uint8_t)(0);
  /* 031d73 mov byte ptr [0x84962], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84962u); WR8(ea, (uint8_t)(BH)); }
  /* 031d79 mov byte ptr [esp + 0x84], al */ { uint32_t ea = (uint32_t)(ESP + 0x84u); WR8(ea, (uint8_t)(AL)); }
  /* 031d80 xor ah, ah */ AH = (uint8_t)(0);
  /* 031d82 xor bl, bl */ BL = (uint8_t)(0);
  /* 031d84 mov byte ptr [esp + 0x74], ah */ { uint32_t ea = (uint32_t)(ESP + 0x74u); WR8(ea, (uint8_t)(AH)); }
  /* 031d88 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031d8d mov byte ptr [esp + 0x80], bl */ { uint32_t ea = (uint32_t)(ESP + 0x80u); WR8(ea, (uint8_t)(BL)); }
  /* 031d94 xor bh, bh */ BH = (uint8_t)(0);
  /* 031d96 mov dword ptr [eax + 0x48], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x48u); WR32(ea, (uint32_t)(EDI)); }
  /* 031d99 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031d9e mov dh, byte ptr [0x905ee] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905eeu); DH = (uint8_t)(RD8(ea)); }
  /* 031da4 mov byte ptr [esp + 0x78], bh */ { uint32_t ea = (uint32_t)(ESP + 0x78u); WR8(ea, (uint8_t)(BH)); }
  /* 031da8 mov dword ptr [eax + 0x48], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x48u); WR32(ea, (uint32_t)(EDI)); }
  /* 031dab test dh, dh */ { uint8_t a = DH, b = DH; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031dad je 0x31dcf */ if (cpu.zf) { goto L_031dcf; }
  /* 031daf mov ebx, 0xfa00 */ EBX = (uint32_t)(((uint32_t)0xfa00u));
  /* 031db4 mov eax, dword ptr [0x8e488] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e488u); EAX = (uint32_t)(RD32(ea)); }
  /* 031db9 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031dbb call 0x6b900 */ CALL(f_06b900, 0x31dc0u);
  /* 031dc0 xor bl, bl */ BL = (uint8_t)(0);
  /* 031dc2 xor eax, eax */ EAX = (uint32_t)(0);
  /* 031dc4 mov byte ptr [0x905ee], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905eeu); WR8(ea, (uint8_t)(BL)); }
  /* 031dca jmp 0x332a1 */ { goto L_0332a1; }
L_031dcf:
  /* 031dcf mov eax, 0x905f0 */ EAX = (uint32_t)(((uint32_t)0x905f0u));
  /* 031dd4 call 0x2ebdc */ CALL(f_02ebdc, 0x31dd9u);
  /* 031dd9 mov eax, 0x90614 */ EAX = (uint32_t)(((uint32_t)0x90614u));
  /* 031dde mov edi, dword ptr [esp + 0x60] */ { uint32_t ea = (uint32_t)(ESP + 0x60u); EDI = (uint32_t)(RD32(ea)); }
  /* 031de2 call 0x2ebdc */ CALL(f_02ebdc, 0x31de7u);
  /* 031de7 test di, di */ { uint16_t a = DI, b = DI; uint16_t r = (uint16_t)(a & b); cpu.zf = (r == 0);  }
  /* 031dea jne 0x32f41 */ if (!cpu.zf) { goto L_032f41; }
  /* 031df0 mov al, byte ptr [esp + 0x64] */ { uint32_t ea = (uint32_t)(ESP + 0x64u); AL = (uint8_t)(RD8(ea)); }
  /* 031df4 add al, 0x40 */ { uint8_t a = AL, b = ((uint8_t)0x40u); uint8_t r = (uint8_t)(a + b); AL = (uint8_t)(r); }
  /* 031df6 mov byte ptr [esp + 0x94], al */ { uint32_t ea = (uint32_t)(ESP + 0x94u); WR8(ea, (uint8_t)(AL)); }
  /* 031dfd mov al, byte ptr [esp + 0x64] */ { uint32_t ea = (uint32_t)(ESP + 0x64u); AL = (uint8_t)(RD8(ea)); }
  /* 031e01 add al, 0x32 */ { uint8_t a = AL, b = ((uint8_t)0x32u); uint8_t r = (uint8_t)(a + b); AL = (uint8_t)(r); }
  /* 031e03 mov byte ptr [esp + 0x98], al */ { uint32_t ea = (uint32_t)(ESP + 0x98u); WR8(ea, (uint8_t)(AL)); }
L_031e0a:
  /* 031e0a mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 031e0f xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 031e11 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031e13 call 0x27348 */ CALL(f_027348, 0x31e18u);
  /* 031e18 cmp word ptr [0x8b8f6], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f6u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 031e20 je 0x31e60 */ if (cpu.zf) { goto L_031e60; }
  /* 031e22 mov edx, 0x3c8 */ EDX = (uint32_t)(((uint32_t)0x3c8u));
  /* 031e27 xor al, al */ AL = (uint8_t)(0);
  /* 031e29 out dx, al */ io_out8(DX, AL);
  /* 031e2a mov edx, 0x3c9 */ EDX = (uint32_t)(((uint32_t)0x3c9u));
  /* 031e2f out dx, al */ io_out8(DX, AL);
  /* 031e30 out dx, al */ io_out8(DX, AL);
  /* 031e31 out dx, al */ io_out8(DX, AL);
  /* 031e32 mov edx, 0x3c8 */ EDX = (uint32_t)(((uint32_t)0x3c8u));
  /* 031e37 mov ebx, 0x3da */ EBX = (uint32_t)(((uint32_t)0x3dau));
  /* 031e3c out dx, al */ io_out8(DX, AL);
  /* 031e3d mov edx, ebx */ EDX = (uint32_t)(EBX);
L_031e3f:
  /* 031e3f sub eax, eax */ EAX = (uint32_t)(0);
  /* 031e41 in al, dx */ AL = (uint8_t)(io_in8(DX));
  /* 031e42 test al, 8 */ { uint8_t a = AL, b = ((uint8_t)0x8u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031e44 je 0x31e3f */ if (cpu.zf) { IRQ_POLL_AT(0x31e44u); goto L_031e3f; }
  /* 031e46 mov ebx, 0x3da */ EBX = (uint32_t)(((uint32_t)0x3dau));
  /* 031e4b mov edx, ebx */ EDX = (uint32_t)(EBX);
L_031e4d:
  /* 031e4d sub eax, eax */ EAX = (uint32_t)(0);
  /* 031e4f in al, dx */ AL = (uint8_t)(io_in8(DX));
  /* 031e50 test al, 8 */ { uint8_t a = AL, b = ((uint8_t)0x8u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 031e52 jne 0x31e4d */ if (!cpu.zf) { IRQ_POLL_AT(0x31e52u); goto L_031e4d; }
  /* 031e54 mov al, 0x3f */ AL = (uint8_t)(((uint8_t)0x3fu));
  /* 031e56 mov edx, 0x3c9 */ EDX = (uint32_t)(((uint32_t)0x3c9u));
  /* 031e5b out dx, al */ io_out8(DX, AL);
  /* 031e5c xor al, al */ AL = (uint8_t)(0);
  /* 031e5e out dx, al */ io_out8(DX, AL);
  /* 031e5f out dx, al */ io_out8(DX, AL);
L_031e60:
  /* 031e60 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031e62 mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 031e67 mov dl, byte ptr [0x84385] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84385u); DL = (uint8_t)(RD8(ea)); }
  /* 031e6d mov dword ptr [eax + 4], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 031e74 cmp edx, 1 */ { uint32_t a = EDX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031e77 jne 0x31e7d */ if (!cpu.zf) { goto L_031e7d; }
  /* 031e79 mov byte ptr [eax + 8], 0xff */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x8u); WR8(ea, (uint8_t)(((uint8_t)0xffu))); }
L_031e7d:
  /* 031e7d mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 031e82 call 0x57970 */ CALL(f_057970, 0x31e87u);
  /* 031e87 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031e8c call 0x112a4 */ CALL(f_0112a4, 0x31e91u);
  /* 031e91 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031e96 call 0x112a4 */ CALL(f_0112a4, 0x31e9bu);
  /* 031e9b mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ea0 call 0x11b3c */ CALL(f_011b3c, 0x31ea5u);
  /* 031ea5 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031eaa call 0x11b3c */ CALL(f_011b3c, 0x31eafu);
  /* 031eaf mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031eb4 call 0x178c8 */ CALL(f_0178c8, 0x31eb9u);
  /* 031eb9 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ebe call 0x178c8 */ CALL(f_0178c8, 0x31ec3u);
  /* 031ec3 mov edx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EDX = (uint32_t)(RD32(ea)); }
  /* 031ec9 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ece call 0x1115c */ CALL(f_01115c, 0x31ed3u);
  /* 031ed3 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ed8 xor edx, edx */ EDX = (uint32_t)(0);
  /* 031eda mov dl, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); DL = (uint8_t)(RD8(ea)); }
  /* 031edd cmp edx, 5 */ { uint32_t a = EDX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031ee0 jne 0x31ee7 */ if (!cpu.zf) { goto L_031ee7; }
  /* 031ee2 call 0x1aae0 */ CALL(f_01aae0, 0x31ee7u);
L_031ee7:
  /* 031ee7 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031eec xor edx, edx */ EDX = (uint32_t)(0);
  /* 031eee mov dl, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); DL = (uint8_t)(RD8(ea)); }
  /* 031ef1 cmp edx, 5 */ { uint32_t a = EDX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031ef4 jne 0x31efb */ if (!cpu.zf) { goto L_031efb; }
  /* 031ef6 call 0x1aae0 */ CALL(f_01aae0, 0x31efbu);
L_031efb:
  /* 031efb mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f00 call 0x112a4 */ CALL(f_0112a4, 0x31f05u);
  /* 031f05 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f0a call 0x112a4 */ CALL(f_0112a4, 0x31f0fu);
  /* 031f0f mov edx, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EDX = (uint32_t)(RD32(ea)); }
  /* 031f15 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f1a call 0x3092c */ CALL(f_03092c, 0x31f1fu);
  /* 031f1f mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f24 call 0x112a4 */ CALL(f_0112a4, 0x31f29u);
  /* 031f29 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f2e call 0x112a4 */ CALL(f_0112a4, 0x31f33u);
  /* 031f33 mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f38 mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 031f3d call 0x58448 */ CALL(f_058448, 0x31f42u);
  /* 031f42 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f47 call 0x514f0 */ CALL(f_0514f0, 0x31f4cu);
  /* 031f4c mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 031f51 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f56 call 0x514f0 */ CALL(f_0514f0, 0x31f5bu);
  /* 031f5b mov eax, dword ptr [0x84398] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f60 mov ebx, 0x3c */ EBX = (uint32_t)(((uint32_t)0x3cu));
  /* 031f65 call 0x5e45c */ CALL(f_05e45c, 0x31f6au);
  /* 031f6a xor edx, edx */ EDX = (uint32_t)(0);
  /* 031f6c mov eax, dword ptr [0x84398] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); EAX = (uint32_t)(RD32(ea)); }
  /* 031f71 div ebx */ { op_div32(EBX, 0x31f71u); }
  /* 031f73 imul eax, ebx */ { int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)EBX; cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 031f76 cmp eax, dword ptr [0x84398] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); uint32_t a = EAX, b = RD32(ea); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 031f7c jne 0x31fb8 */ if (!cpu.zf) { goto L_031fb8; }
  /* 031f7e mov eax, esp */ EAX = (uint32_t)(ESP);
  /* 031f80 mov cl, 4 */ CL = (uint8_t)(((uint8_t)0x4u));
  /* 031f82 call 0x2df98 */ CALL(f_02df98, 0x31f87u);
  /* 031f87 mov edx, ebx */ EDX = (uint32_t)(EBX);
  /* 031f89 mov eax, esp */ EAX = (uint32_t)(ESP);
  /* 031f8b mov byte ptr [esp + 0x40], cl */ { uint32_t ea = (uint32_t)(ESP + 0x40u); WR8(ea, (uint8_t)(CL)); }
  /* 031f8f call 0x55cc4 */ CALL(f_055cc4, 0x31f94u);
  /* 031f94 mov edx, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDX = (uint32_t)(RD32(ea)); }
  /* 031f9a mov dword ptr [esp + 0x3c], eax */ { uint32_t ea = (uint32_t)(ESP + 0x3cu); WR32(ea, (uint32_t)(EAX)); }
  /* 031f9e mov dl, byte ptr [edx + 0x969] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x969u); DL = (uint8_t)(RD8(ea)); }
  /* 031fa4 lea ebx, [esp + 0x3c] */ EBX = (uint32_t)((uint32_t)(ESP + 0x3cu));
  /* 031fa8 mov eax, 0x12 */ EAX = (uint32_t)(((uint32_t)0x12u));
  /* 031fad and edx, 0xff */ { uint32_t a = EDX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EDX = (uint32_t)(r); }
  /* 031fb3 call 0x2d1f4 */ CALL(f_02d1f4, 0x31fb8u);
L_031fb8:
  /* 031fb8 call 0x2e5c4 */ CALL(f_02e5c4, 0x31fbdu);
  /* 031fbd mov edx, dword ptr [0x84398] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); EDX = (uint32_t)(RD32(ea)); }
  /* 031fc3 inc edx */ { uint32_t a = EDX; uint32_t r = (uint32_t)(a + 1); EDX = (uint32_t)(r); }
  /* 031fc4 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031fc9 mov dword ptr [0x84398], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); WR32(ea, (uint32_t)(EDX)); }
  /* 031fcf call 0x52f50 */ CALL(f_052f50, 0x31fd4u);
  /* 031fd4 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031fd9 call 0x52f50 */ CALL(f_052f50, 0x31fdeu);
  /* 031fde mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031fe3 call 0x1667c */ CALL(f_01667c, 0x31fe8u);
  /* 031fe8 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 031fed call 0x1667c */ CALL(f_01667c, 0x31ff2u);
  /* 031ff2 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 031ff7 and byte ptr [eax + 0x932], 0xef */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x932u); uint8_t a = RD8(ea), b = ((uint8_t)0xefu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 031ffe mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 032003 and byte ptr [eax + 0x932], 0xef */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x932u); uint8_t a = RD8(ea), b = ((uint8_t)0xefu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 03200a mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 03200f call 0x58034 */ CALL(f_058034, 0x32014u);
  /* 032014 mov edi, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EDI = (uint32_t)(RD32(ea)); }
  /* 03201a mov ebx, dword ptr [0x8bb64] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); EBX = (uint32_t)(RD32(ea)); }
  /* 032020 mov dh, byte ptr [0x84884] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84884u); DH = (uint8_t)(RD8(ea)); }
  /* 032026 inc ebx */ { uint32_t a = EBX; uint32_t r = (uint32_t)(a + 1); EBX = (uint32_t)(r); }
  /* 032027 mov di, word ptr [edi + 4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x4u); DI = (uint16_t)(RD16(ea)); }
  /* 03202b mov dword ptr [0x8bb64], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); WR32(ea, (uint32_t)(EBX)); }
  /* 032031 test dh, dh */ { uint8_t a = DH, b = DH; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032033 je 0x32067 */ if (cpu.zf) { goto L_032067; }
  /* 032035 cmp byte ptr [0x8486d], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8486du); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03203c je 0x32067 */ if (cpu.zf) { goto L_032067; }
  /* 03203e cmp byte ptr [0x84860], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84860u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032045 je 0x32067 */ if (cpu.zf) { goto L_032067; }
  /* 032047 mov byte ptr [esp + 0x90], 1 */ { uint32_t ea = (uint32_t)(ESP + 0x90u); WR8(ea, (uint8_t)(((uint8_t)0x1u))); }
  /* 03204f xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 032051 mov dword ptr [0x8bb64], ecx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); WR32(ea, (uint32_t)(ECX)); }
  /* 032057 call 0x55b60 */ CALL(f_055b60, 0x3205cu);
  /* 03205c call 0x6ade9 */ CALL(f_06ade9, 0x32061u);
  /* 032061 mov ebp, eax */ EBP = (uint32_t)(EAX);
  /* 032063 mov dword ptr [esp + 0x44], edx */ { uint32_t ea = (uint32_t)(ESP + 0x44u); WR32(ea, (uint32_t)(EDX)); }
L_032067:
  /* 032067 movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 03206a cmp eax, 0xdc */ { uint32_t a = EAX, b = ((uint32_t)0xdcu); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03206f jne 0x320a9 */ if (!cpu.zf) { goto L_0320a9; }
  /* 032071 cmp word ptr [esp + 0x58], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x58u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 032077 jne 0x320a9 */ if (!cpu.zf) { goto L_0320a9; }
  /* 032079 mov esi, dword ptr [0x8e4e8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); ESI = (uint32_t)(RD32(ea)); }
  /* 03207f inc esi */ { uint32_t a = ESI; uint32_t r = (uint32_t)(a + 1); ESI = (uint32_t)(r); }
  /* 032080 mov dword ptr [0x8e4e8], esi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); WR32(ea, (uint32_t)(ESI)); }
  /* 032086 cmp esi, 0x14 */ { uint32_t a = ESI, b = ((uint32_t)0x14u); uint32_t r = (uint32_t)(a - b); cpu.cf = (a < b);  }
  /* 032089 jb 0x32095 */ if (cpu.cf) { goto L_032095; }
  /* 03208b mov dword ptr [0x8e4e8], 0x13 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); WR32(ea, (uint32_t)(((uint32_t)0x13u))); }
L_032095:
  /* 032095 mov ax, word ptr [0x8e4e8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); AX = (uint16_t)(RD16(ea)); }
  /* 03209b mov word ptr [0x8bb74], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb74u); WR16(ea, (uint16_t)(AX)); }
  /* 0320a1 mov dword ptr [esp + 0x58], 5 */ { uint32_t ea = (uint32_t)(ESP + 0x58u); WR32(ea, (uint32_t)(((uint32_t)0x5u))); }
L_0320a9:
  /* 0320a9 movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 0320ac cmp eax, 0xdb */ { uint32_t a = EAX, b = ((uint32_t)0xdbu); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0320b1 jne 0x320e3 */ if (!cpu.zf) { goto L_0320e3; }
  /* 0320b3 cmp word ptr [esp + 0x58], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x58u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 0320b9 jne 0x320e3 */ if (!cpu.zf) { goto L_0320e3; }
  /* 0320bb mov ebx, dword ptr [0x8e4e8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); EBX = (uint32_t)(RD32(ea)); }
  /* 0320c1 test ebx, ebx */ { uint32_t a = EBX, b = EBX; uint32_t r = (uint32_t)(a & b); cpu.cf = 0; cpu.zf = (r == 0);  }
  /* 0320c3 jbe 0x320ce */ if ((cpu.cf | cpu.zf)) { goto L_0320ce; }
  /* 0320c5 lea ecx, [ebx - 1] */ ECX = (uint32_t)((uint32_t)(EBX + 0xffffffffu));
  /* 0320c8 mov dword ptr [0x8e4e8], ecx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); WR32(ea, (uint32_t)(ECX)); }
L_0320ce:
  /* 0320ce mov ax, word ptr [0x8e4e8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4e8u); AX = (uint16_t)(RD16(ea)); }
  /* 0320d4 mov ebx, 5 */ EBX = (uint32_t)(((uint32_t)0x5u));
  /* 0320d9 mov word ptr [0x8bb74], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb74u); WR16(ea, (uint16_t)(AX)); }
  /* 0320df mov dword ptr [esp + 0x58], ebx */ { uint32_t ea = (uint32_t)(ESP + 0x58u); WR32(ea, (uint32_t)(EBX)); }
L_0320e3:
  /* 0320e3 movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 0320e6 cmp eax, 0x3f9 */ { uint32_t a = EAX, b = ((uint32_t)0x3f9u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0320eb jne 0x3213c */ if (!cpu.zf) { goto L_03213c; }
  /* 0320ed cmp dword ptr [0x8e4bc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0320f4 jne 0x3213c */ if (!cpu.zf) { goto L_03213c; }
  /* 0320f6 cmp dword ptr [0x8e4c0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0320fd jne 0x3213c */ if (!cpu.zf) { goto L_03213c; }
  /* 0320ff mov ch, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); CH = (uint8_t)(RD8(ea)); }
  /* 032105 mov ebx, 0x140 */ EBX = (uint32_t)(((uint32_t)0x140u));
  /* 03210a or ch, 2 */ { uint8_t a = CH, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); CH = (uint8_t)(r); }
  /* 03210d xor edx, edx */ EDX = (uint32_t)(0);
  /* 03210f mov byte ptr [0x8bb72], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(CH)); }
  /* 032115 call 0x55d00 */ CALL(f_055d00, 0x3211au);
  /* 03211a call 0x30908 */ CALL(f_030908, 0x3211fu);
  /* 03211f mov ecx, 0xc8 */ ECX = (uint32_t)(((uint32_t)0xc8u));
  /* 032124 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032126 call 0x5a138 */ CALL(f_05a138, 0x3212bu);
  /* 03212b mov eax, 0x1f4 */ EAX = (uint32_t)(((uint32_t)0x1f4u));
  /* 032130 call 0x55bfc */ CALL(f_055bfc, 0x32135u);
  /* 032135 and byte ptr [0x8bb72], 0xfd */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); uint8_t a = RD8(ea), b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
L_03213c:
  /* 03213c movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 03213f cmp eax, 0xd3 */ { uint32_t a = EAX, b = ((uint32_t)0xd3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032144 jne 0x3218c */ if (!cpu.zf) { goto L_03218c; }
  /* 032146 cmp dword ptr [0x8e4bc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03214d jne 0x3218c */ if (!cpu.zf) { goto L_03218c; }
  /* 03214f cmp dword ptr [0x8e4c0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032156 jne 0x3218c */ if (!cpu.zf) { goto L_03218c; }
  /* 032158 mov ah, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); AH = (uint8_t)(RD8(ea)); }
  /* 03215e or ah, 2 */ { uint8_t a = AH, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); AH = (uint8_t)(r); }
  /* 032161 mov edx, 9 */ EDX = (uint32_t)(((uint32_t)0x9u));
  /* 032166 mov byte ptr [0x8bb72], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(AH)); }
  /* 03216c mov eax, 0x1e5c8 */ EAX = (uint32_t)(((uint32_t)0x1e5c8u));
  /* 032171 call 0x37b80 */ CALL(f_037b80, 0x32176u);
  /* 032176 call 0x30908 */ CALL(f_030908, 0x3217bu);
  /* 03217b mov eax, 0x1f4 */ EAX = (uint32_t)(((uint32_t)0x1f4u));
  /* 032180 call 0x55bfc */ CALL(f_055bfc, 0x32185u);
  /* 032185 and byte ptr [0x8bb72], 0xfd */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); uint8_t a = RD8(ea), b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
L_03218c:
  /* 03218c movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 03218f cmp eax, 0xe0 */ { uint32_t a = EAX, b = ((uint32_t)0xe0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032194 jne 0x321ba */ if (!cpu.zf) { goto L_0321ba; }
  /* 032196 cmp byte ptr [0x8494b], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494bu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03219d je 0x321ba */ if (cpu.zf) { goto L_0321ba; }
  /* 03219f mov ecx, 1 */ ECX = (uint32_t)(((uint32_t)0x1u));
  /* 0321a4 xor bl, bl */ BL = (uint8_t)(0);
  /* 0321a6 xor edi, edi */ EDI = (uint32_t)(0);
  /* 0321a8 mov byte ptr [0x8494b], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494bu); WR8(ea, (uint8_t)(BL)); }
  /* 0321ae mov bh, 1 */ BH = (uint8_t)(((uint8_t)0x1u));
  /* 0321b0 mov dword ptr [esp + 0x60], ecx */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(ECX)); }
  /* 0321b4 mov byte ptr [0x8494c], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494cu); WR8(ea, (uint8_t)(BH)); }
L_0321ba:
  /* 0321ba movsx eax, di */ { EAX = (uint32_t)((uint32_t)(int32_t)(int16_t)DI); }
  /* 0321bd cmp eax, 0xe0 */ { uint32_t a = EAX, b = ((uint32_t)0xe0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0321c2 jne 0x3229b */ if (!cpu.zf) { goto L_03229b; }
  /* 0321c8 cmp dword ptr [0x8e4bc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0321cf jne 0x3229b */ if (!cpu.zf) { goto L_03229b; }
  /* 0321d5 cmp dword ptr [0x8e4c0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0321dc jne 0x3229b */ if (!cpu.zf) { goto L_03229b; }
  /* 0321e2 mov cl, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); CL = (uint8_t)(RD8(ea)); }
  /* 0321e8 or cl, 2 */ { uint8_t a = CL, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); CL = (uint8_t)(r); }
  /* 0321eb mov esi, dword ptr [0x84388] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84388u); ESI = (uint32_t)(RD32(ea)); }
  /* 0321f1 mov byte ptr [0x8bb72], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(CL)); }
  /* 0321f7 call 0x1e5c8 */ CALL(f_01e5c8, 0x321fcu);
  /* 0321fc mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 032201 mov al, byte ptr [eax + 8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x8u); AL = (uint8_t)(RD8(ea)); }
  /* 032204 mov edi, dword ptr [0x84380] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84380u); EDI = (uint32_t)(RD32(ea)); }
  /* 03220a and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 03220f cmp eax, edi */ { uint32_t a = EAX, b = EDI; uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032211 jne 0x32258 */ if (!cpu.zf) { goto L_032258; }
  /* 032213 mov ch, 1 */ CH = (uint8_t)(((uint8_t)0x1u));
  /* 032215 mov eax, 0x1e5c8 */ EAX = (uint32_t)(((uint32_t)0x1e5c8u));
  /* 03221a mov byte ptr [0x905ed], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905edu); WR8(ea, (uint8_t)(CH)); }
  /* 032220 call 0x63314 */ CALL(f_063314, 0x32225u);
  /* 032225 call 0x2f128 */ CALL(f_02f128, 0x3222au);
  /* 03222a xor eax, eax */ EAX = (uint32_t)(0);
  /* 03222c mov al, byte ptr [0x8494c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494cu); AL = (uint8_t)(RD8(ea)); }
  /* 032231 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032234 jne 0x32240 */ if (!cpu.zf) { goto L_032240; }
  /* 032236 mov dword ptr [esp + 0x60], 1 */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(((uint32_t)0x1u))); }
  /* 03223e jmp 0x3225d */ { goto L_03225d; }
L_032240:
  /* 032240 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032242 mov al, byte ptr [0x84385] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84385u); AL = (uint8_t)(RD8(ea)); }
  /* 032247 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03224a je 0x3225d */ if (cpu.zf) { goto L_03225d; }
  /* 03224c mov eax, 0x1f4 */ EAX = (uint32_t)(((uint32_t)0x1f4u));
  /* 032251 call 0x55bfc */ CALL(f_055bfc, 0x32256u);
  /* 032256 jmp 0x3225d */ { goto L_03225d; }
L_032258:
  /* 032258 call 0x2f0b8 */ CALL(f_02f0b8, 0x3225du);
L_03225d:
  /* 03225d call 0x2f094 */ CALL(f_02f094, 0x32262u);
  /* 032262 call 0x30908 */ CALL(f_030908, 0x32267u);
  /* 032267 mov ecx, 0xc8 */ ECX = (uint32_t)(((uint32_t)0xc8u));
  /* 03226c mov ebx, 0x140 */ EBX = (uint32_t)(((uint32_t)0x140u));
  /* 032271 xor edx, edx */ EDX = (uint32_t)(0);
  /* 032273 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032275 call 0x5a138 */ CALL(f_05a138, 0x3227au);
  /* 03227a mov edx, 0x64 */ EDX = (uint32_t)(((uint32_t)0x64u));
  /* 03227f mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 032284 call 0x57d68 */ CALL(f_057d68, 0x32289u);
  /* 032289 mov al, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); AL = (uint8_t)(RD8(ea)); }
  /* 03228e and al, 0xfd */ { uint8_t a = AL, b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); AL = (uint8_t)(r); }
  /* 032290 mov dword ptr [0x84388], esi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84388u); WR32(ea, (uint32_t)(ESI)); }
  /* 032296 mov byte ptr [0x8bb72], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(AL)); }
L_03229b:
  /* 03229b cmp dword ptr [0x8e4bc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 0322a2 jle 0x32465 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_032465; }
  /* 0322a8 mov dl, byte ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); DL = (uint8_t)(RD8(ea)); }
  /* 0322ae and dl, 0xef */ { uint8_t a = DL, b = ((uint8_t)0xefu); uint8_t r = (uint8_t)(a & b); DL = (uint8_t)(r); }
  /* 0322b1 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0322b6 mov byte ptr [0x8bb72], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); WR8(ea, (uint8_t)(DL)); }
  /* 0322bc mov byte ptr [eax + 0x4c], 0xb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4cu); WR8(ea, (uint8_t)(((uint8_t)0xbu))); }
  /* 0322c0 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0322c5 mov byte ptr [eax + 0x4c], 0xb */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4cu); WR8(ea, (uint8_t)(((uint8_t)0xbu))); }
  /* 0322c9 mov edx, dword ptr [0x8e4bc] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); EDX = (uint32_t)(RD32(ea)); }
  /* 0322cf dec edx */ { uint32_t a = EDX; uint32_t r = (uint32_t)(a - 1); cpu.zf = (r == 0); EDX = (uint32_t)(r); }
  /* 0322d0 mov dword ptr [0x8e4bc], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); WR32(ea, (uint32_t)(EDX)); }
  /* 0322d6 jne 0x322df */ if (!cpu.zf) { goto L_0322df; }
  /* 0322d8 mov word ptr [esp + 0x4c], 0x64 */ { uint32_t ea = (uint32_t)(ESP + 0x4cu); WR16(ea, (uint16_t)(((uint16_t)0x64u))); }
L_0322df:
  /* 0322df add word ptr [esp + 0x4c], 4 */ { uint32_t ea = (uint32_t)(ESP + 0x4cu); uint16_t a = RD16(ea), b = ((uint16_t)0x4u); uint16_t r = (uint16_t)(a + b); WR16(ea, (uint16_t)(r)); }
  /* 0322e5 mov eax, dword ptr [esp + 0x4a] */ { uint32_t ea = (uint32_t)(ESP + 0x4au); EAX = (uint32_t)(RD32(ea)); }
  /* 0322e9 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0322ec cmp eax, 0x40 */ { uint32_t a = EAX, b = ((uint32_t)0x40u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 0322ef jle 0x322fa */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_0322fa; }
  /* 0322f1 mov word ptr [esp + 0x4c], 0x40 */ { uint32_t ea = (uint32_t)(ESP + 0x4cu); WR16(ea, (uint16_t)(((uint16_t)0x40u))); }
  /* 0322f8 jmp 0x32325 */ { goto L_032325; }
L_0322fa:
  /* 0322fa push 0 */ PUSH32(0x0u);
  /* 0322fc mov dl, byte ptr [esp + 0x50] */ { uint32_t ea = (uint32_t)(ESP + 0x50u); DL = (uint8_t)(RD8(ea)); }
  /* 032300 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 032302 push 0xff */ PUSH32(0xffu);
  /* 032307 mov byte ptr [0x8bb76], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb76u); WR8(ea, (uint8_t)(DL)); }
  /* 03230d mov edx, 0x40 */ EDX = (uint32_t)(((uint32_t)0x40u));
  /* 032312 push 0 */ PUSH32(0x0u);
  /* 032314 sub edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); EDX = (uint32_t)(r); }
  /* 032316 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 032318 push edx */ { uint32_t v = EDX; PUSH32(v); }
  /* 032319 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 03231e xor edx, edx */ EDX = (uint32_t)(0);
  /* 032320 call 0x5ec68 */ CALL(f_05ec68, 0x32325u);
L_032325:
  /* 032325 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 03232a call 0x17d20 */ CALL(f_017d20, 0x3232fu);
  /* 03232f mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 032334 call 0x17d20 */ CALL(f_017d20, 0x32339u);
  /* 032339 cmp dword ptr [0x8e4bc], 0x14 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x14u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032340 jne 0x3235f */ if (!cpu.zf) { goto L_03235f; }
  /* 032342 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 032347 mov dh, byte ptr [eax + 0x1730] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1730u); DH = (uint8_t)(RD8(ea)); }
  /* 03234d mov word ptr [eax + 0x1724], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1724u); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 032356 or dh, 1 */ { uint8_t a = DH, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); DH = (uint8_t)(r); }
  /* 032359 mov byte ptr [eax + 0x1730], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1730u); WR8(ea, (uint8_t)(DH)); }
L_03235f:
  /* 03235f cmp dword ptr [0x8e4bc], 0x3c */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); uint32_t a = RD32(ea), b = ((uint32_t)0x3cu); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032366 jne 0x3246c */ if (!cpu.zf) { goto L_03246c; }
  /* 03236c test byte ptr [0x8e5e4], 6 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5e4u); uint8_t a = RD8(ea), b = ((uint8_t)0x6u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032373 je 0x32446 */ if (cpu.zf) { goto L_032446; }
  /* 032379 xor eax, eax */ EAX = (uint32_t)(0);
  /* 03237b mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032380 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032383 jne 0x32446 */ if (!cpu.zf) { goto L_032446; }
  /* 032389 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03238e or byte ptr [eax + 0xf50], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xf50u); uint8_t a = RD8(ea), b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
  /* 032395 mov ch, byte ptr [eax + 0x1148] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1148u); CH = (uint8_t)(RD8(ea)); }
  /* 03239b xor edi, edi */ EDI = (uint32_t)(0);
  /* 03239d or ch, 1 */ { uint8_t a = CH, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); CH = (uint8_t)(r); }
  /* 0323a0 mov dword ptr [esp + 0x48], edi */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EDI)); }
  /* 0323a4 mov byte ptr [eax + 0x1148], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1148u); WR8(ea, (uint8_t)(CH)); }
  /* 0323aa mov ch, byte ptr [esp + 0x94] */ { uint32_t ea = (uint32_t)(ESP + 0x94u); CH = (uint8_t)(RD8(ea)); }
  /* 0323b1 mov word ptr [eax + 0xf44], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xf44u); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 0323ba mov cl, byte ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); CL = (uint8_t)(RD8(ea)); }
  /* 0323be mov word ptr [eax + 0x113c], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x113cu); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 0323c7 add cl, 0x41 */ { uint8_t a = CL, b = ((uint8_t)0x41u); uint8_t r = (uint8_t)(a + b); CL = (uint8_t)(r); }
L_0323ca:
  /* 0323ca mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 0323cf movsx ebx, ch */ { EBX = (uint32_t)((uint32_t)(int32_t)(int8_t)CH); }
  /* 0323d2 movsx edx, cl */ { EDX = (uint32_t)((uint32_t)(int32_t)(int8_t)CL); }
  /* 0323d5 mov eax, dword ptr [eax + 0x10f0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x10f0u); EAX = (uint32_t)(RD32(ea)); }
  /* 0323db call 0x653c4 */ CALL(f_0653c4, 0x323e0u);
  /* 0323e0 mov eax, dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); EAX = (uint32_t)(RD32(ea)); }
  /* 0323e4 inc eax */ { uint32_t a = EAX; uint32_t r = (uint32_t)(a + 1); EAX = (uint32_t)(r); }
  /* 0323e5 inc cl */ { uint8_t a = CL; uint8_t r = (uint8_t)(a + 1); CL = (uint8_t)(r); }
  /* 0323e7 mov dword ptr [esp + 0x48], eax */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EAX)); }
  /* 0323eb cmp eax, 8 */ { uint32_t a = EAX, b = ((uint32_t)0x8u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 0323ee jl 0x323ca */ if ((cpu.sf != cpu.of)) { IRQ_POLL_AT(0x323eeu); goto L_0323ca; }
  /* 0323f0 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 0323f2 mov dl, byte ptr [esp + 0x98] */ { uint32_t ea = (uint32_t)(ESP + 0x98u); DL = (uint8_t)(RD8(ea)); }
  /* 0323f9 mov dword ptr [esp + 0x48], ebx */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EBX)); }
  /* 0323fd jmp 0x32403 */ { goto L_032403; }
L_0323ff:
  /* 0323ff inc dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); uint32_t a = RD32(ea); uint32_t r = (uint32_t)(a + 1); WR32(ea, (uint32_t)(r)); }
L_032403:
  /* 032403 mov edi, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EDI = (uint32_t)(RD32(ea)); }
  /* 032409 mov edi, dword ptr [edi + 0x10f0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDI + 0x10f0u); EDI = (uint32_t)(RD32(ea)); }
  /* 03240f mov esi, dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); ESI = (uint32_t)(RD32(ea)); }
  /* 032413 sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 032415 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 032416 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032418 repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 03241a not ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(~a); ECX = (uint32_t)(r); }
  /* 03241c dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 03241d cmp ecx, esi */ { uint32_t a = ECX, b = ESI; uint32_t r = (uint32_t)(a - b); cpu.cf = (a < b); cpu.zf = (r == 0);  }
  /* 03241f jbe 0x3246c */ if ((cpu.cf | cpu.zf)) { goto L_03246c; }
  /* 032421 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 032426 mov eax, dword ptr [eax + 0x10f0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x10f0u); EAX = (uint32_t)(RD32(ea)); }
  /* 03242c add eax, esi */ { uint32_t a = EAX, b = ESI; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 03242e cmp byte ptr [eax], 0x73 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX); uint8_t a = RD8(ea), b = ((uint8_t)0x73u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032431 jne 0x323ff */ if (!cpu.zf) { IRQ_POLL_AT(0x32431u); goto L_0323ff; }
  /* 032433 cmp byte ptr [eax + 1], 0x30 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1u); uint8_t a = RD8(ea), b = ((uint8_t)0x30u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032437 jne 0x323ff */ if (!cpu.zf) { IRQ_POLL_AT(0x32437u); goto L_0323ff; }
  /* 032439 mov byte ptr [eax + 2], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x2u); WR8(ea, (uint8_t)(DL)); }
  /* 03243c mov dword ptr [esp + 0x48], 0x2710 */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(((uint32_t)0x2710u))); }
  /* 032444 jmp 0x323ff */ { IRQ_POLL_AT(0x32444u); goto L_0323ff; }
L_032446:
  /* 032446 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03244b mov bh, byte ptr [eax + 0x1928] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1928u); BH = (uint8_t)(RD8(ea)); }
  /* 032451 mov word ptr [eax + 0x191c], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x191cu); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 03245a or bh, 1 */ { uint8_t a = BH, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); BH = (uint8_t)(r); }
  /* 03245d mov byte ptr [eax + 0x1928], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1928u); WR8(ea, (uint8_t)(BH)); }
  /* 032463 jmp 0x3246c */ { goto L_03246c; }
L_032465:
  /* 032465 or byte ptr [0x8bb72], 0x10 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); uint8_t a = RD8(ea), b = ((uint8_t)0x10u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
L_03246c:
  /* 03246c mov ecx, dword ptr [0x8e4c0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); ECX = (uint32_t)(RD32(ea)); }
  /* 032472 test ecx, ecx */ { uint32_t a = ECX, b = ECX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032474 jle 0x32572 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_032572; }
  /* 03247a cmp ecx, 0x46 */ { uint32_t a = ECX, b = ((uint32_t)0x46u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03247d jne 0x32522 */ if (!cpu.zf) { goto L_032522; }
  /* 032483 cmp byte ptr [esp + 0x7c], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x7cu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032488 jne 0x32522 */ if (!cpu.zf) { goto L_032522; }
  /* 03248e mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032493 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032499 mov ch, 1 */ CH = (uint8_t)(((uint8_t)0x1u));
  /* 03249b sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 03249e mov byte ptr [esp + 0x7c], ch */ { uint32_t ea = (uint32_t)(ESP + 0x7cu); WR8(ea, (uint8_t)(CH)); }
  /* 0324a2 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 0324a4 jl 0x324bd */ if ((cpu.sf != cpu.of)) { goto L_0324bd; }
  /* 0324a6 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0324ab mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 0324ae and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 0324b3 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0324b6 je 0x324bd */ if (cpu.zf) { goto L_0324bd; }
  /* 0324b8 cmp eax, 9 */ { uint32_t a = EAX, b = ((uint32_t)0x9u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0324bb jne 0x324e6 */ if (!cpu.zf) { goto L_0324e6; }
L_0324bd:
  /* 0324bd mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 0324c2 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 0324c8 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0324cb test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 0324cd jl 0x32505 */ if ((cpu.sf != cpu.of)) { goto L_032505; }
  /* 0324cf mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0324d4 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 0324d7 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 0324dc cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0324df je 0x32505 */ if (cpu.zf) { goto L_032505; }
  /* 0324e1 cmp eax, 9 */ { uint32_t a = EAX, b = ((uint32_t)0x9u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 0324e4 je 0x32505 */ if (cpu.zf) { goto L_032505; }
L_0324e6:
  /* 0324e6 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 0324eb mov dh, byte ptr [eax + 0x1538] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1538u); DH = (uint8_t)(RD8(ea)); }
  /* 0324f1 mov word ptr [eax + 0x152c], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x152cu); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 0324fa or dh, 1 */ { uint8_t a = DH, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); DH = (uint8_t)(r); }
  /* 0324fd mov byte ptr [eax + 0x1538], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1538u); WR8(ea, (uint8_t)(DH)); }
  /* 032503 jmp 0x32522 */ { goto L_032522; }
L_032505:
  /* 032505 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03250a mov dl, byte ptr [eax + 0x1340] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1340u); DL = (uint8_t)(RD8(ea)); }
  /* 032510 mov word ptr [eax + 0x1334], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1334u); WR16(ea, (uint16_t)(((uint16_t)0x0u))); }
  /* 032519 or dl, 1 */ { uint8_t a = DL, b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); DL = (uint8_t)(r); }
  /* 03251c mov byte ptr [eax + 0x1340], dl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1340u); WR8(ea, (uint8_t)(DL)); }
L_032522:
  /* 032522 imul ax, word ptr [0x8b8f2], 3 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f2u); int32_t r = (int32_t)(int16_t)RD16(ea) * (int32_t)(int16_t)((uint16_t)0x3u); cpu.cf = cpu.of = (r != (int16_t)r); cpu.zf = ((uint16_t)r == 0); cpu.sf = ((uint16_t)r >> 15) & 1; AX = (uint16_t)(r); }
  /* 03252a cwde  */ EAX = (uint32_t)(int32_t)(int16_t)AX;
  /* 03252b call 0x55bfc */ CALL(f_055bfc, 0x32530u);
  /* 032530 mov edx, dword ptr [0x8e4c0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); EDX = (uint32_t)(RD32(ea)); }
  /* 032536 mov eax, dword ptr [0x8b8f0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f0u); EAX = (uint32_t)(RD32(ea)); }
  /* 03253b dec edx */ { uint32_t a = EDX; uint32_t r = (uint32_t)(a - 1); EDX = (uint32_t)(r); }
  /* 03253c sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 03253f mov dword ptr [0x8e4c0], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(EDX)); }
  /* 032545 cmp eax, 0x19 */ { uint32_t a = EAX, b = ((uint32_t)0x19u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032548 jle 0x32553 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_032553; }
  /* 03254a mov word ptr [0x8b8f2], 0x19 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f2u); WR16(ea, (uint16_t)(((uint16_t)0x19u))); }
L_032553:
  /* 032553 mov cx, word ptr [0x8b8f2] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f2u); CX = (uint16_t)(RD16(ea)); }
  /* 03255a test cx, cx */ { uint16_t a = CX, b = CX; uint16_t r = (uint16_t)(a & b); cpu.zf = (r == 0);  }
  /* 03255d je 0x32696 */ if (cpu.zf) { goto L_032696; }
  /* 032563 mov esi, ecx */ ESI = (uint32_t)(ECX);
  /* 032565 dec esi */ { uint32_t a = ESI; uint32_t r = (uint32_t)(a - 1); ESI = (uint32_t)(r); }
  /* 032566 mov word ptr [0x8b8f2], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f2u); WR16(ea, (uint16_t)(SI)); }
  /* 03256d jmp 0x32696 */ { goto L_032696; }
L_032572:
  /* 032572 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032577 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 03257d sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032580 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 032582 jl 0x3259a */ if ((cpu.sf != cpu.of)) { goto L_03259a; }
  /* 032584 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 032589 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 03258f sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032592 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 032594 jge 0x32696 */ if ((cpu.sf == cpu.of)) { goto L_032696; }
L_03259a:
  /* 03259a cmp byte ptr [esp + 0x7c], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x7cu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03259f jne 0x32696 */ if (!cpu.zf) { goto L_032696; }
  /* 0325a5 mov esi, 0x50 */ ESI = (uint32_t)(((uint32_t)0x50u));
  /* 0325aa mov edx, 0x8d57b */ EDX = (uint32_t)(((uint32_t)0x8d57bu));
  /* 0325af mov ecx, 0x1e */ ECX = (uint32_t)(((uint32_t)0x1eu));
  /* 0325b4 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 0325b9 mov dword ptr [0x8e4c0], esi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(ESI)); }
  /* 0325bf call 0x27e9c */ CALL(f_027e9c, 0x325c4u);
  /* 0325c4 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0325c9 mov esi, dword ptr [esp + 0x64] */ { uint32_t ea = (uint32_t)(ESP + 0x64u); ESI = (uint32_t)(RD32(ea)); }
  /* 0325cd call 0x5e500 */ CALL(f_05e500, 0x325d2u);
  /* 0325d2 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 0325d7 mov word ptr [0x8b8f2], cx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f2u); WR16(ea, (uint16_t)(CX)); }
  /* 0325de mov cl, byte ptr [esp + 0x94] */ { uint32_t ea = (uint32_t)(ESP + 0x94u); CL = (uint8_t)(RD8(ea)); }
  /* 0325e5 inc esi */ { uint32_t a = ESI; uint32_t r = (uint32_t)(a + 1); ESI = (uint32_t)(r); }
  /* 0325e6 inc cl */ { uint8_t a = CL; uint8_t r = (uint8_t)(a + 1); CL = (uint8_t)(r); }
  /* 0325e8 mov word ptr [esp + 0x64], si */ { uint32_t ea = (uint32_t)(ESP + 0x64u); WR16(ea, (uint16_t)(SI)); }
  /* 0325ed mov byte ptr [esp + 0x94], cl */ { uint32_t ea = (uint32_t)(ESP + 0x94u); WR8(ea, (uint8_t)(CL)); }
  /* 0325f4 mov ch, byte ptr [esp + 0x98] */ { uint32_t ea = (uint32_t)(ESP + 0x98u); CH = (uint8_t)(RD8(ea)); }
  /* 0325fb mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032601 inc ch */ { uint8_t a = CH; uint8_t r = (uint8_t)(a + 1); CH = (uint8_t)(r); }
  /* 032603 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032606 mov byte ptr [esp + 0x98], ch */ { uint32_t ea = (uint32_t)(ESP + 0x98u); WR8(ea, (uint8_t)(CH)); }
  /* 03260d test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 03260f jge 0x3263a */ if ((cpu.sf == cpu.of)) { goto L_03263a; }
  /* 032611 mov al, byte ptr [0x90619] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x90619u); AL = (uint8_t)(RD8(ea)); }
  /* 032616 inc al */ { uint8_t a = AL; uint8_t r = (uint8_t)(a + 1); AL = (uint8_t)(r); }
  /* 032618 mov di, word ptr [0x847e0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e0u); DI = (uint16_t)(RD16(ea)); }
  /* 03261f mov byte ptr [0x90619], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x90619u); WR8(ea, (uint8_t)(AL)); }
  /* 032624 mov ah, byte ptr [0x905f6] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f6u); AH = (uint8_t)(RD8(ea)); }
  /* 03262a inc edi */ { uint32_t a = EDI; uint32_t r = (uint32_t)(a + 1); EDI = (uint32_t)(r); }
  /* 03262b inc ah */ { uint8_t a = AH; uint8_t r = (uint8_t)(a + 1); AH = (uint8_t)(r); }
  /* 03262d mov word ptr [0x847e0], di */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e0u); WR16(ea, (uint16_t)(DI)); }
  /* 032634 mov byte ptr [0x905f6], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f6u); WR8(ea, (uint8_t)(AH)); }
L_03263a:
  /* 03263a mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 03263f mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032645 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032648 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 03264a jge 0x32691 */ if ((cpu.sf == cpu.of)) { goto L_032691; }
  /* 03264c xor eax, eax */ EAX = (uint32_t)(0);
  /* 03264e mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 032653 cmp eax, 3 */ { uint32_t a = EAX, b = ((uint32_t)0x3u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032656 jne 0x32668 */ if (!cpu.zf) { goto L_032668; }
  /* 032658 cmp byte ptr [0x847e3], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 03265f je 0x32668 */ if (cpu.zf) { goto L_032668; }
  /* 032661 mov byte ptr [0x847bc], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847bcu); WR8(ea, (uint8_t)(((uint8_t)0x1u))); }
L_032668:
  /* 032668 mov bl, byte ptr [0x905f5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f5u); BL = (uint8_t)(RD8(ea)); }
  /* 03266e inc bl */ { uint8_t a = BL; uint8_t r = (uint8_t)(a + 1); BL = (uint8_t)(r); }
  /* 032670 mov ax, word ptr [0x847de] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); AX = (uint16_t)(RD16(ea)); }
  /* 032676 mov byte ptr [0x905f5], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x905f5u); WR8(ea, (uint8_t)(BL)); }
  /* 03267c mov bh, byte ptr [0x9061a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x9061au); BH = (uint8_t)(RD8(ea)); }
  /* 032682 inc eax */ { uint32_t a = EAX; uint32_t r = (uint32_t)(a + 1); EAX = (uint32_t)(r); }
  /* 032683 inc bh */ { uint8_t a = BH; uint8_t r = (uint8_t)(a + 1); BH = (uint8_t)(r); }
  /* 032685 mov word ptr [0x847de], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); WR16(ea, (uint16_t)(AX)); }
  /* 03268b mov byte ptr [0x9061a], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x9061au); WR8(ea, (uint8_t)(BH)); }
L_032691:
  /* 032691 call 0x55ee4 */ CALL(f_055ee4, 0x32696u);
L_032696:
  /* 032696 cmp dword ptr [0x8e4c0], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03269d jne 0x326a7 */ if (!cpu.zf) { goto L_0326a7; }
  /* 03269f mov dword ptr [esp + 0x60], 1 */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(((uint32_t)0x1u))); }
L_0326a7:
  /* 0326a7 cmp byte ptr [0x84981], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84981u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0326ae je 0x326c5 */ if (cpu.zf) { goto L_0326c5; }
  /* 0326b0 cmp byte ptr [0x847b4], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b4u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0326b7 je 0x326c5 */ if (cpu.zf) { goto L_0326c5; }
  /* 0326b9 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 0326be or byte ptr [eax + 0x1b20], 1 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x1b20u); uint8_t a = RD8(ea), b = ((uint8_t)0x1u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
L_0326c5:
  /* 0326c5 call 0x1e5c8 */ CALL(f_01e5c8, 0x326cau);
  /* 0326ca mov eax, dword ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); EAX = (uint32_t)(RD32(ea)); }
  /* 0326cf sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0326d2 cmp eax, 0xa */ { uint32_t a = EAX, b = ((uint32_t)0xau); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 0326d5 jge 0x32702 */ if ((cpu.sf == cpu.of)) { goto L_032702; }
  /* 0326d7 cmp byte ptr [0x84385], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84385u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0326de jne 0x32702 */ if (!cpu.zf) { goto L_032702; }
  /* 0326e0 mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 0326e5 call 0x58448 */ CALL(f_058448, 0x326eau);
  /* 0326ea xor edx, edx */ EDX = (uint32_t)(0);
  /* 0326ec mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0326f1 call 0x514f0 */ CALL(f_0514f0, 0x326f6u);
  /* 0326f6 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0326fb xor edx, edx */ EDX = (uint32_t)(0);
  /* 0326fd call 0x514f0 */ CALL(f_0514f0, 0x32702u);
L_032702:
  /* 032702 mov eax, dword ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); EAX = (uint32_t)(RD32(ea)); }
  /* 032707 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 03270a cmp eax, 0xa */ { uint32_t a = EAX, b = ((uint32_t)0xau); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 03270d jge 0x32724 */ if ((cpu.sf == cpu.of)) { goto L_032724; }
  /* 03270f mov eax, 0xa */ EAX = (uint32_t)(((uint32_t)0xau));
  /* 032714 sub ax, word ptr [0x8bb74] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb74u); uint16_t a = AX, b = RD16(ea); uint16_t r = (uint16_t)(a - b); AX = (uint16_t)(r); }
  /* 03271b imul eax, eax, 5 */ { int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)((uint32_t)0x5u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 03271e cwde  */ EAX = (uint32_t)(int32_t)(int16_t)AX;
  /* 03271f call 0x55bfc */ CALL(f_055bfc, 0x32724u);
L_032724:
  /* 032724 mov ecx, dword ptr [0x8b8e8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); ECX = (uint32_t)(RD32(ea)); }
  /* 03272a test ecx, ecx */ { uint32_t a = ECX, b = ECX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 03272c je 0x32780 */ if (cpu.zf) { goto L_032780; }
  /* 03272e jge 0x3273a */ if ((cpu.sf == cpu.of)) { goto L_03273a; }
  /* 032730 imul eax, ecx, -1 */ { int64_t r = (int64_t)(int32_t)ECX * (int64_t)(int32_t)((uint32_t)0xffffffffu); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032733 mov dword ptr [0x8b8e8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); WR32(ea, (uint32_t)(EAX)); }
  /* 032738 jmp 0x32780 */ { goto L_032780; }
L_03273a:
  /* 03273a cmp ecx, 0x64 */ { uint32_t a = ECX, b = ((uint32_t)0x64u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03273d jne 0x32756 */ if (!cpu.zf) { goto L_032756; }
  /* 03273f xor eax, eax */ EAX = (uint32_t)(0);
  /* 032741 mov bx, word ptr [0x8e5d8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d8u); BX = (uint16_t)(RD16(ea)); }
  /* 032748 mov dword ptr [0x8b8e8], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); WR32(ea, (uint32_t)(EAX)); }
  /* 03274d imul eax, ebx, 0x18 */ { int64_t r = (int64_t)(int32_t)EBX * (int64_t)(int32_t)((uint32_t)0x18u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032750 cwde  */ EAX = (uint32_t)(int32_t)(int16_t)AX;
  /* 032751 call 0x55bfc */ CALL(f_055bfc, 0x32756u);
L_032756:
  /* 032756 cmp dword ptr [0x8e4c0], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x0u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 03275d je 0x32768 */ if (cpu.zf) { goto L_032768; }
  /* 03275f sub dword ptr [0x8b8e8], 2 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); uint32_t a = RD32(ea), b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); WR32(ea, (uint32_t)(r)); }
  /* 032766 jmp 0x3276f */ { goto L_03276f; }
L_032768:
  /* 032768 sub dword ptr [0x8b8e8], 4 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); uint32_t a = RD32(ea), b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a - b); WR32(ea, (uint32_t)(r)); }
L_03276f:
  /* 03276f cmp dword ptr [0x8b8e8], 2 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); uint32_t a = RD32(ea), b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 032776 jge 0x32780 */ if ((cpu.sf == cpu.of)) { goto L_032780; }
  /* 032778 xor edi, edi */ EDI = (uint32_t)(0);
  /* 03277a mov dword ptr [0x8b8e8], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8e8u); WR32(ea, (uint32_t)(EDI)); }
L_032780:
  /* 032780 cmp byte ptr [0x8b8fe], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8feu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032787 je 0x327ac */ if (cpu.zf) { goto L_0327ac; }
  /* 032789 push 0x11 */ PUSH32(0x11u);
  /* 03278b mov ecx, 0x69 */ ECX = (uint32_t)(((uint32_t)0x69u));
  /* 032790 mov ebx, 0xd */ EBX = (uint32_t)(((uint32_t)0xdu));
  /* 032795 mov edx, 4 */ EDX = (uint32_t)(((uint32_t)0x4u));
  /* 03279a mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 03279f call 0x5efbc */ CALL(f_05efbc, 0x327a4u);
  /* 0327a4 xor ah, ah */ AH = (uint8_t)(0);
  /* 0327a6 mov byte ptr [0x8b8fe], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8feu); WR8(ea, (uint8_t)(AH)); }
L_0327ac:
  /* 0327ac cmp byte ptr [0x8b8ff], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ffu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0327b3 je 0x327d8 */ if (cpu.zf) { goto L_0327d8; }
  /* 0327b5 push 0x11 */ PUSH32(0x11u);
  /* 0327b7 mov ecx, 0x13d */ ECX = (uint32_t)(((uint32_t)0x13du));
  /* 0327bc mov ebx, 0xd */ EBX = (uint32_t)(((uint32_t)0xdu));
  /* 0327c1 mov edx, 0xd8 */ EDX = (uint32_t)(((uint32_t)0xd8u));
  /* 0327c6 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0327cb call 0x5efbc */ CALL(f_05efbc, 0x327d0u);
  /* 0327d0 xor dh, dh */ DH = (uint8_t)(0);
  /* 0327d2 mov byte ptr [0x8b8ff], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ffu); WR8(ea, (uint8_t)(DH)); }
L_0327d8:
  /* 0327d8 cmp byte ptr [0x8b8fc], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fcu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0327df je 0x32801 */ if (cpu.zf) { goto L_032801; }
  /* 0327e1 push 0xc */ PUSH32(0xcu);
  /* 0327e3 mov ecx, 0x69 */ ECX = (uint32_t)(((uint32_t)0x69u));
  /* 0327e8 mov ebx, 4 */ EBX = (uint32_t)(((uint32_t)0x4u));
  /* 0327ed mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0327f2 mov edx, ebx */ EDX = (uint32_t)(EBX);
  /* 0327f4 call 0x5efbc */ CALL(f_05efbc, 0x327f9u);
  /* 0327f9 xor bh, bh */ BH = (uint8_t)(0);
  /* 0327fb mov byte ptr [0x8b8fc], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fcu); WR8(ea, (uint8_t)(BH)); }
L_032801:
  /* 032801 cmp byte ptr [0x8b8fd], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fdu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032808 je 0x3282d */ if (cpu.zf) { goto L_03282d; }
  /* 03280a push 0xc */ PUSH32(0xcu);
  /* 03280c mov ecx, 0x13d */ ECX = (uint32_t)(((uint32_t)0x13du));
  /* 032811 mov ebx, 4 */ EBX = (uint32_t)(((uint32_t)0x4u));
  /* 032816 mov edx, 0xd8 */ EDX = (uint32_t)(((uint32_t)0xd8u));
  /* 03281b mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 032820 call 0x5efbc */ CALL(f_05efbc, 0x32825u);
  /* 032825 xor ch, ch */ CH = (uint8_t)(0);
  /* 032827 mov byte ptr [0x8b8fd], ch */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fdu); WR8(ea, (uint8_t)(CH)); }
L_03282d:
  /* 03282d cmp byte ptr [0x8b8fa], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fau); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032834 je 0x32859 */ if (cpu.zf) { goto L_032859; }
  /* 032836 push 0x28 */ PUSH32(0x28u);
  /* 032838 mov ecx, 0x4c */ ECX = (uint32_t)(((uint32_t)0x4cu));
  /* 03283d mov ebx, 0x21 */ EBX = (uint32_t)(((uint32_t)0x21u));
  /* 032842 mov edx, 4 */ EDX = (uint32_t)(((uint32_t)0x4u));
  /* 032847 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 03284c call 0x5efbc */ CALL(f_05efbc, 0x32851u);
  /* 032851 xor ah, ah */ AH = (uint8_t)(0);
  /* 032853 mov byte ptr [0x8b8fa], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fau); WR8(ea, (uint8_t)(AH)); }
L_032859:
  /* 032859 cmp byte ptr [0x8b8fb], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fbu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032860 je 0x32885 */ if (cpu.zf) { goto L_032885; }
  /* 032862 push 0x28 */ PUSH32(0x28u);
  /* 032864 mov ecx, 0x13c */ ECX = (uint32_t)(((uint32_t)0x13cu));
  /* 032869 mov ebx, 0x21 */ EBX = (uint32_t)(((uint32_t)0x21u));
  /* 03286e mov edx, 0xf4 */ EDX = (uint32_t)(((uint32_t)0xf4u));
  /* 032873 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 032878 call 0x5efbc */ CALL(f_05efbc, 0x3287du);
  /* 03287d xor dh, dh */ DH = (uint8_t)(0);
  /* 03287f mov byte ptr [0x8b8fb], dh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8fbu); WR8(ea, (uint8_t)(DH)); }
L_032885:
  /* 032885 cmp word ptr [0x8b8f4], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f4u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 03288d jne 0x3289b */ if (!cpu.zf) { goto L_03289b; }
  /* 03288f mov eax, dword ptr [0x8e4d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4d4u); EAX = (uint32_t)(RD32(ea)); }
  /* 032894 call 0x5cea8 */ CALL(f_05cea8, 0x32899u);
  /* 032899 jmp 0x328a5 */ { goto L_0328a5; }
L_03289b:
  /* 03289b mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0328a0 call 0x5f274 */ CALL(f_05f274, 0x328a5u);
L_0328a5:
  /* 0328a5 mov eax, dword ptr [0x8e4d4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4d4u); EAX = (uint32_t)(RD32(ea)); }
  /* 0328aa call 0x5cd48 */ CALL(f_05cd48, 0x328afu);
  /* 0328af mov eax, dword ptr [0x8bb72] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb72u); EAX = (uint32_t)(RD32(ea)); }
  /* 0328b4 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0328b7 cmp eax, 8 */ { uint32_t a = EAX, b = ((uint32_t)0x8u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 0328ba jge 0x328e7 */ if ((cpu.sf == cpu.of)) { goto L_0328e7; }
  /* 0328bc cmp byte ptr [0x84385], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84385u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0328c3 jne 0x328e7 */ if (!cpu.zf) { goto L_0328e7; }
  /* 0328c5 mov eax, dword ptr [0x8e618] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e618u); EAX = (uint32_t)(RD32(ea)); }
  /* 0328ca call 0x58448 */ CALL(f_058448, 0x328cfu);
  /* 0328cf xor edx, edx */ EDX = (uint32_t)(0);
  /* 0328d1 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0328d6 call 0x514f0 */ CALL(f_0514f0, 0x328dbu);
  /* 0328db mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 0328e0 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0328e2 call 0x514f0 */ CALL(f_0514f0, 0x328e7u);
L_0328e7:
  /* 0328e7 cmp byte ptr [esp + 0x90], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x90u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 0328ef je 0x329f4 */ if (cpu.zf) { goto L_0329f4; }
  /* 0328f5 mov ecx, 0x74 */ ECX = (uint32_t)(((uint32_t)0x74u));
  /* 0328fa mov esi, 0x835b4 */ ESI = (uint32_t)(((uint32_t)0x835b4u));
  /* 0328ff mov edi, 0x835b0 */ EDI = (uint32_t)(((uint32_t)0x835b0u));
  /* 032904 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 032905 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 032907 shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 03290a movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 03290c mov cl, al */ CL = (uint8_t)(AL);
  /* 03290e and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 032911 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 032913 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 032914 call 0x55b60 */ CALL(f_055b60, 0x32919u);
  /* 032919 mov ebx, dword ptr [0x8bb64] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); EBX = (uint32_t)(RD32(ea)); }
  /* 03291f mov dword ptr [0x83624], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x83624u); WR32(ea, (uint32_t)(EAX)); }
  /* 032924 cmp ebx, 0xa */ { uint32_t a = EBX, b = ((uint32_t)0xau); uint32_t r = (uint32_t)(a - b); cpu.cf = (a < b); cpu.zf = (r == 0);  }
  /* 032927 jbe 0x329ac */ if ((cpu.cf | cpu.zf)) { goto L_0329ac; }
  /* 03292d call 0x55b60 */ CALL(f_055b60, 0x32932u);
  /* 032932 mov ecx, dword ptr [esp + 0x44] */ { uint32_t ea = (uint32_t)(ESP + 0x44u); ECX = (uint32_t)(RD32(ea)); }
  /* 032936 mov ebx, ebp */ EBX = (uint32_t)(EBP);
  /* 032938 call 0x6ade9 */ CALL(f_06ade9, 0x3293du);
  /* 03293d call 0x6ae1c */ CALL(f_06ae1c, 0x32942u);
  /* 032942 mov ecx, 0x40590000 */ ECX = (uint32_t)(((uint32_t)0x40590000u));
  /* 032947 mov esi, eax */ ESI = (uint32_t)(EAX);
  /* 032949 mov edi, edx */ EDI = (uint32_t)(EDX);
  /* 03294b mov eax, dword ptr [0x8bb64] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8bb64u); EAX = (uint32_t)(RD32(ea)); }
  /* 032950 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 032952 call 0x6ade9 */ CALL(f_06ade9, 0x32957u);
  /* 032957 call 0x6afd9 */ CALL(f_06afd9, 0x3295cu);
  /* 03295c mov ebx, esi */ EBX = (uint32_t)(ESI);
  /* 03295e mov ecx, edi */ ECX = (uint32_t)(EDI);
  /* 032960 call 0x6c3c2 */ CALL(f_06c3c2, 0x32965u);
  /* 032965 call 0x6b4d6 */ CALL(f_06b4d6, 0x3296au);
  /* 03296a push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 03296b call 0x55b60 */ CALL(f_055b60, 0x32970u);
  /* 032970 sub eax, dword ptr [0x835b0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x835b0u); uint32_t a = EAX, b = RD32(ea); uint32_t r = (uint32_t)(a - b); EAX = (uint32_t)(r); }
  /* 032976 call 0x6ade9 */ CALL(f_06ade9, 0x3297bu);
  /* 03297b mov ebx, eax */ EBX = (uint32_t)(EAX);
  /* 03297d mov ecx, edx */ ECX = (uint32_t)(EDX);
  /* 03297f mov edx, 0x40a77000 */ EDX = (uint32_t)(((uint32_t)0x40a77000u));
  /* 032984 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032986 call 0x6c3c2 */ CALL(f_06c3c2, 0x3298bu);
  /* 03298b call 0x6b4d6 */ CALL(f_06b4d6, 0x32990u);
  /* 032990 push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 032991 mov eax, dword ptr [0x84396] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84396u); EAX = (uint32_t)(RD32(ea)); }
  /* 032996 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032999 push eax */ { uint32_t v = EAX; PUSH32(v); }
  /* 03299a push 0x808a6 */ PUSH32(0x808a6u);
  /* 03299f push 0x86aa8 */ PUSH32(0x86aa8u);
  /* 0329a4 call 0x6bd09 */ CALL(f_06bd09, 0x329a9u);
  /* 0329a9 add esp, 0x14 */ { uint32_t a = ESP, b = ((uint32_t)0x14u); uint32_t r = (uint32_t)(a + b); ESP = (uint32_t)(r); }
L_0329ac:
  /* 0329ac push 0xff */ PUSH32(0xffu);
  /* 0329b1 mov ecx, 0xc1 */ ECX = (uint32_t)(((uint32_t)0xc1u));
  /* 0329b6 mov edx, 0x86aa8 */ EDX = (uint32_t)(((uint32_t)0x86aa8u));
  /* 0329bb push 0xe7 */ PUSH32(0xe7u);
  /* 0329c0 mov eax, dword ptr [0x8e610] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e610u); EAX = (uint32_t)(RD32(ea)); }
  /* 0329c5 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 0329c7 call 0x3474c */ CALL(f_03474c, 0x329ccu);
  /* 0329cc push 0xc7 */ PUSH32(0xc7u);
  /* 0329d1 mov edi, 0x86aa8 */ EDI = (uint32_t)(((uint32_t)0x86aa8u));
  /* 0329d6 sub ecx, ecx */ ECX = (uint32_t)(0);
  /* 0329d8 dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 0329d9 xor eax, eax */ EAX = (uint32_t)(0);
  /* 0329db repne scasb al, byte ptr es:[edi] */ op_repne_scas8(SEGBASE_DS);
  /* 0329dd not ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(~a); ECX = (uint32_t)(r); }
  /* 0329df dec ecx */ { uint32_t a = ECX; uint32_t r = (uint32_t)(a - 1); ECX = (uint32_t)(r); }
  /* 0329e0 imul ecx, ecx, 6 */ { int64_t r = (int64_t)(int32_t)ECX * (int64_t)(int32_t)((uint32_t)0x6u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; ECX = (uint32_t)(r); }
  /* 0329e3 mov ebx, 0xc1 */ EBX = (uint32_t)(((uint32_t)0xc1u));
  /* 0329e8 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0329ea mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 0329ef call 0x5efbc */ CALL(f_05efbc, 0x329f4u);
L_0329f4:
  /* 0329f4 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 0329f9 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 0329ff xor esi, esi */ ESI = (uint32_t)(0);
  /* 032a01 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032a04 mov word ptr [0x8b8f4], si */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8f4u); WR16(ea, (uint16_t)(SI)); }
  /* 032a0b test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 032a0d jl 0x32a21 */ if ((cpu.sf != cpu.of)) { goto L_032a21; }
  /* 032a0f mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 032a14 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032a1a sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032a1d test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 032a1f jge 0x32a55 */ if ((cpu.sf == cpu.of)) { goto L_032a55; }
L_032a21:
  /* 032a21 cmp word ptr [esp + 0x68], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x68u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a27 jne 0x32a51 */ if (!cpu.zf) { goto L_032a51; }
  /* 032a29 cmp word ptr [esp + 0x50], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x50u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a2f jne 0x32a51 */ if (!cpu.zf) { goto L_032a51; }
  /* 032a31 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 032a36 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 032a39 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 032a3e cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a41 jne 0x32a51 */ if (!cpu.zf) { goto L_032a51; }
  /* 032a43 mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 032a48 call 0x30608 */ CALL(f_030608, 0x32a4du);
  /* 032a4d mov dword ptr [esp + 0x68], edx */ { uint32_t ea = (uint32_t)(ESP + 0x68u); WR32(ea, (uint32_t)(EDX)); }
L_032a51:
  /* 032a51 dec dword ptr [esp + 0x50] */ { uint32_t ea = (uint32_t)(ESP + 0x50u); uint32_t a = RD32(ea); uint32_t r = (uint32_t)(a - 1); WR32(ea, (uint32_t)(r)); }
L_032a55:
  /* 032a55 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 032a5a mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 032a5d and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 032a62 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a65 je 0x32e1c */ if (cpu.zf) { goto L_032e1c; }
  /* 032a6b mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 032a70 mov al, byte ptr [eax + 0x4e] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x4eu); AL = (uint8_t)(RD8(ea)); }
  /* 032a73 and eax, 0xff */ { uint32_t a = EAX, b = ((uint32_t)0xffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 032a78 cmp eax, 5 */ { uint32_t a = EAX, b = ((uint32_t)0x5u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a7b jne 0x32e1c */ if (!cpu.zf) { goto L_032e1c; }
  /* 032a81 mov esi, dword ptr [0x8e4c0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); ESI = (uint32_t)(RD32(ea)); }
  /* 032a87 cmp esi, 0x1e */ { uint32_t a = ESI, b = ((uint32_t)0x1eu); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032a8a jg 0x32e1c */ if ((!cpu.zf & (cpu.sf == cpu.of))) { goto L_032e1c; }
  /* 032a90 test esi, esi */ { uint32_t a = ESI, b = ESI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 032a92 je 0x32e1c */ if (cpu.zf) { goto L_032e1c; }
  /* 032a98 cmp byte ptr [0x8494b], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494bu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032a9f jne 0x32e1c */ if (!cpu.zf) { goto L_032e1c; }
  /* 032aa5 cmp byte ptr [esp + 0x80], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x80u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032aad je 0x32ac8 */ if (cpu.zf) { goto L_032ac8; }
  /* 032aaf cmp byte ptr [esp + 0x70], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x70u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032ab4 je 0x32ac8 */ if (cpu.zf) { goto L_032ac8; }
  /* 032ab6 cmp byte ptr [esp + 0x74], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x74u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032abb jne 0x32ac8 */ if (!cpu.zf) { goto L_032ac8; }
  /* 032abd cmp byte ptr [esp + 0x6c], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032ac2 je 0x32e1c */ if (cpu.zf) { goto L_032e1c; }
L_032ac8:
  /* 032ac8 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032acd mov edx, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EDX = (uint32_t)(RD32(ea)); }
  /* 032ad3 sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032ad6 test edx, edx */ { uint32_t a = EDX, b = EDX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.sf = (r >> 31) & 1;  }
  /* 032ad8 jge 0x32af3 */ if ((cpu.sf == cpu.of)) { goto L_032af3; }
  /* 032ada mov bh, 1 */ BH = (uint8_t)(((uint8_t)0x1u));
  /* 032adc mov byte ptr [esp + 0x70], bh */ { uint32_t ea = (uint32_t)(ESP + 0x70u); WR8(ea, (uint8_t)(BH)); }
  /* 032ae0 mov byte ptr [esp + 0x84], bh */ { uint32_t ea = (uint32_t)(ESP + 0x84u); WR8(ea, (uint8_t)(BH)); }
  /* 032ae7 mov byte ptr [esp + 0x80], bh */ { uint32_t ea = (uint32_t)(ESP + 0x80u); WR8(ea, (uint8_t)(BH)); }
  /* 032aee jmp 0x32dd0 */ { goto L_032dd0; }
L_032af3:
  /* 032af3 mov edx, 0x1d */ EDX = (uint32_t)(((uint32_t)0x1du));
  /* 032af8 mov cx, word ptr [eax + 0x10a] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x10au); CX = (uint16_t)(RD16(ea)); }
  /* 032aff mov dword ptr [0x8e4c0], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(EDX)); }
  /* 032b05 cmp cx, word ptr [eax + 0x108] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x108u); uint16_t a = CX, b = RD16(ea); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b0c je 0x32b15 */ if (cpu.zf) { goto L_032b15; }
  /* 032b0e mov byte ptr [esp + 0x70], 1 */ { uint32_t ea = (uint32_t)(ESP + 0x70u); WR8(ea, (uint8_t)(((uint8_t)0x1u))); }
  /* 032b13 jmp 0x32b35 */ { goto L_032b35; }
L_032b15:
  /* 032b15 cmp byte ptr [esp + 0x88], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x88u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b1d jne 0x32b35 */ if (!cpu.zf) { goto L_032b35; }
  /* 032b1f cmp byte ptr [esp + 0x70], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x70u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b24 jne 0x32b35 */ if (!cpu.zf) { goto L_032b35; }
  /* 032b26 mov bh, 0x34 */ BH = (uint8_t)(((uint8_t)0x34u));
  /* 032b28 mov cl, 0x14 */ CL = (uint8_t)(((uint8_t)0x14u));
  /* 032b2a mov byte ptr [esp + 0x88], bh */ { uint32_t ea = (uint32_t)(ESP + 0x88u); WR8(ea, (uint8_t)(BH)); }
  /* 032b31 mov byte ptr [esp + 0x6c], cl */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); WR8(ea, (uint8_t)(CL)); }
L_032b35:
  /* 032b35 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032b3a mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032b40 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032b43 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 032b45 jne 0x32b51 */ if (!cpu.zf) { goto L_032b51; }
  /* 032b47 mov byte ptr [esp + 0x80], 1 */ { uint32_t ea = (uint32_t)(ESP + 0x80u); WR8(ea, (uint8_t)(((uint8_t)0x1u))); }
  /* 032b4f jmp 0x32b67 */ { goto L_032b67; }
L_032b51:
  /* 032b51 cmp byte ptr [esp + 0x78], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x78u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b56 jne 0x32b67 */ if (!cpu.zf) { goto L_032b67; }
  /* 032b58 cmp byte ptr [esp + 0x80], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x80u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b60 jne 0x32b67 */ if (!cpu.zf) { goto L_032b67; }
  /* 032b62 mov byte ptr [esp + 0x78], 0x34 */ { uint32_t ea = (uint32_t)(ESP + 0x78u); WR8(ea, (uint8_t)(((uint8_t)0x34u))); }
L_032b67:
  /* 032b67 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032b69 mov al, byte ptr [esp + 0x88] */ { uint32_t ea = (uint32_t)(ESP + 0x88u); AL = (uint8_t)(RD8(ea)); }
  /* 032b70 cmp eax, 0x33 */ { uint32_t a = EAX, b = ((uint32_t)0x33u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032b73 jne 0x32ba4 */ if (!cpu.zf) { goto L_032ba4; }
  /* 032b75 imul ebx, dword ptr [0x847b8], 0x7d0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)RD32(ea) * (int64_t)(int32_t)((uint32_t)0x7d0u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032b7f xor eax, eax */ EAX = (uint32_t)(0);
  /* 032b81 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032b86 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032b89 mov eax, 0xcc */ EAX = (uint32_t)(((uint32_t)0xccu));
  /* 032b8e call 0x654e4 */ CALL(f_0654e4, 0x32b93u);
  /* 032b93 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 032b95 mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032b9b mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032b9d mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032b9f call 0x1a594 */ CALL(f_01a594, 0x32ba4u);
L_032ba4:
  /* 032ba4 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032ba6 mov al, byte ptr [esp + 0x78] */ { uint32_t ea = (uint32_t)(ESP + 0x78u); AL = (uint8_t)(RD8(ea)); }
  /* 032baa cmp eax, 0x33 */ { uint32_t a = EAX, b = ((uint32_t)0x33u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032bad jne 0x32c22 */ if (!cpu.zf) { goto L_032c22; }
  /* 032baf xor eax, eax */ EAX = (uint32_t)(0);
  /* 032bb1 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032bb6 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032bb9 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032bbe mov ebx, dword ptr [eax + 0x108] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x108u); EBX = (uint32_t)(RD32(ea)); }
  /* 032bc4 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032bca sar ebx, 0x10 */ { unsigned k = (16); uint32_t a = EBX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EBX = (uint32_t)(r); }
  /* 032bcd sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032bd0 mov edx, ebx */ EDX = (uint32_t)(EBX);
  /* 032bd2 sub edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); EDX = (uint32_t)(r); }
  /* 032bd4 mov eax, edx */ EAX = (uint32_t)(EDX);
  /* 032bd6 shl edx, 2 */ { unsigned k = (2); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032bd9 sub edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); EDX = (uint32_t)(r); }
  /* 032bdb shl edx, 3 */ { unsigned k = (3); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032bde add edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 032be0 lea eax, [ebx*4] */ EAX = (uint32_t)((uint32_t)(EBX*4));
  /* 032be7 sub eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a - b); EAX = (uint32_t)(r); }
  /* 032be9 shl eax, 3 */ { unsigned k = (3); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032bec add eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 032bee shl edx, 2 */ { unsigned k = (2); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032bf1 shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032bf4 sub eax, edx */ { uint32_t a = EAX, b = EDX; uint32_t r = (uint32_t)(a - b); EAX = (uint32_t)(r); }
  /* 032bf6 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032bf8 sar edx, 0x1f */ { unsigned k = (31); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032bfb idiv ebx */ { op_idiv32(EBX, 0x32bfbu); }
  /* 032bfd imul eax, dword ptr [0x847b8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)RD32(ea); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032c04 imul ebx, eax, 0x14 */ { int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)((uint32_t)0x14u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032c07 mov eax, 0xcd */ EAX = (uint32_t)(((uint32_t)0xcdu));
  /* 032c0c xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 032c0e call 0x654e4 */ CALL(f_0654e4, 0x32c13u);
  /* 032c13 mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032c19 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032c1b mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032c1d call 0x1a594 */ CALL(f_01a594, 0x32c22u);
L_032c22:
  /* 032c22 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032c24 mov al, byte ptr [esp + 0x74] */ { uint32_t ea = (uint32_t)(ESP + 0x74u); AL = (uint8_t)(RD8(ea)); }
  /* 032c28 cmp eax, 0x65 */ { uint32_t a = EAX, b = ((uint32_t)0x65u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032c2b jne 0x32c73 */ if (!cpu.zf) { goto L_032c73; }
  /* 032c2d imul eax, dword ptr [0x847b8], 0x3e8 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)RD32(ea) * (int64_t)(int32_t)((uint32_t)0x3e8u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032c37 xor edx, edx */ EDX = (uint32_t)(0);
  /* 032c39 mov dl, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); DL = (uint8_t)(RD8(ea)); }
  /* 032c3f cmp edx, 2 */ { uint32_t a = EDX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032c42 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 032c44 mov bl, byte ptr [esp + 0x8c] */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); BL = (uint8_t)(RD8(ea)); }
  /* 032c4b imul ebx, eax */ { int64_t r = (int64_t)(int32_t)EBX * (int64_t)(int32_t)EAX; cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032c4e xor eax, eax */ EAX = (uint32_t)(0);
  /* 032c50 mov al, byte ptr [esp + 0x8c] */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); AL = (uint8_t)(RD8(ea)); }
  /* 032c57 add eax, 0xcd */ { uint32_t a = EAX, b = ((uint32_t)0xcdu); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 032c5c cwde  */ EAX = (uint32_t)(int32_t)(int16_t)AX;
  /* 032c5d xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 032c5f call 0x654e4 */ CALL(f_0654e4, 0x32c64u);
  /* 032c64 mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032c6a mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032c6c mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032c6e call 0x1a594 */ CALL(f_01a594, 0x32c73u);
L_032c73:
  /* 032c73 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032c75 mov al, byte ptr [esp + 0x88] */ { uint32_t ea = (uint32_t)(ESP + 0x88u); AL = (uint8_t)(RD8(ea)); }
  /* 032c7c cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032c7f jne 0x32ccf */ if (!cpu.zf) { goto L_032ccf; }
  /* 032c81 cmp byte ptr [esp + 0x70], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x70u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032c86 jne 0x32ccf */ if (!cpu.zf) { goto L_032ccf; }
  /* 032c88 imul ebx, dword ptr [0x847b8], 0x7d0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)RD32(ea) * (int64_t)(int32_t)((uint32_t)0x7d0u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032c92 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032c94 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032c99 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032c9c mov eax, 0xcc */ EAX = (uint32_t)(((uint32_t)0xccu));
  /* 032ca1 mov ecx, 0xff */ ECX = (uint32_t)(((uint32_t)0xffu));
  /* 032ca6 call 0x654e4 */ CALL(f_0654e4, 0x32cabu);
  /* 032cab mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032cb1 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032cb3 mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032cb5 call 0x1a594 */ CALL(f_01a594, 0x32cbau);
  /* 032cba xor cl, cl */ CL = (uint8_t)(0);
  /* 032cbc mov bh, 1 */ BH = (uint8_t)(((uint8_t)0x1u));
  /* 032cbe mov byte ptr [esp + 0x88], cl */ { uint32_t ea = (uint32_t)(ESP + 0x88u); WR8(ea, (uint8_t)(CL)); }
  /* 032cc5 mov ch, 0x32 */ CH = (uint8_t)(((uint8_t)0x32u));
  /* 032cc7 mov byte ptr [esp + 0x70], bh */ { uint32_t ea = (uint32_t)(ESP + 0x70u); WR8(ea, (uint8_t)(BH)); }
  /* 032ccb mov byte ptr [esp + 0x6c], ch */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); WR8(ea, (uint8_t)(CH)); }
L_032ccf:
  /* 032ccf xor eax, eax */ EAX = (uint32_t)(0);
  /* 032cd1 mov al, byte ptr [esp + 0x78] */ { uint32_t ea = (uint32_t)(ESP + 0x78u); AL = (uint8_t)(RD8(ea)); }
  /* 032cd5 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032cd8 jne 0x32d77 */ if (!cpu.zf) { goto L_032d77; }
  /* 032cde cmp byte ptr [esp + 0x80], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x80u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032ce6 jne 0x32d77 */ if (!cpu.zf) { goto L_032d77; }
  /* 032cec xor eax, eax */ EAX = (uint32_t)(0);
  /* 032cee mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032cf3 cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032cf6 mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 032cfb mov ebx, dword ptr [eax + 0x108] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x108u); EBX = (uint32_t)(RD32(ea)); }
  /* 032d01 mov eax, dword ptr [eax + 0x106] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x106u); EAX = (uint32_t)(RD32(ea)); }
  /* 032d07 sar ebx, 0x10 */ { unsigned k = (16); uint32_t a = EBX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EBX = (uint32_t)(r); }
  /* 032d0a sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 032d0d mov edx, ebx */ EDX = (uint32_t)(EBX);
  /* 032d0f sub edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); EDX = (uint32_t)(r); }
  /* 032d11 mov eax, edx */ EAX = (uint32_t)(EDX);
  /* 032d13 shl edx, 2 */ { unsigned k = (2); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032d16 sub edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); EDX = (uint32_t)(r); }
  /* 032d18 shl edx, 3 */ { unsigned k = (3); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032d1b add edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a + b); EDX = (uint32_t)(r); }
  /* 032d1d lea eax, [ebx*4] */ EAX = (uint32_t)((uint32_t)(EBX*4));
  /* 032d24 sub eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a - b); EAX = (uint32_t)(r); }
  /* 032d26 shl eax, 3 */ { unsigned k = (3); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032d29 add eax, ebx */ { uint32_t a = EAX, b = EBX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 032d2b shl edx, 2 */ { unsigned k = (2); uint32_t a = EDX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EDX = (uint32_t)(r); }
  /* 032d2e shl eax, 2 */ { unsigned k = (2); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032d31 sub eax, edx */ { uint32_t a = EAX, b = EDX; uint32_t r = (uint32_t)(a - b); EAX = (uint32_t)(r); }
  /* 032d33 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032d35 sar edx, 0x1f */ { unsigned k = (31); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032d38 idiv ebx */ { op_idiv32(EBX, 0x32d38u); }
  /* 032d3a imul eax, dword ptr [0x847b8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)RD32(ea); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032d41 imul ebx, eax, 0x14 */ { int64_t r = (int64_t)(int32_t)EAX * (int64_t)(int32_t)((uint32_t)0x14u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032d44 mov eax, 0xcd */ EAX = (uint32_t)(((uint32_t)0xcdu));
  /* 032d49 mov ecx, 0xff */ ECX = (uint32_t)(((uint32_t)0xffu));
  /* 032d4e call 0x654e4 */ CALL(f_0654e4, 0x32d53u);
  /* 032d53 mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032d59 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032d5b mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032d5d call 0x1a594 */ CALL(f_01a594, 0x32d62u);
  /* 032d62 xor dl, dl */ DL = (uint8_t)(0);
  /* 032d64 mov ah, 1 */ AH = (uint8_t)(((uint8_t)0x1u));
  /* 032d66 mov byte ptr [esp + 0x78], dl */ { uint32_t ea = (uint32_t)(ESP + 0x78u); WR8(ea, (uint8_t)(DL)); }
  /* 032d6a mov dh, 0x1e */ DH = (uint8_t)(((uint8_t)0x1eu));
  /* 032d6c mov byte ptr [esp + 0x80], ah */ { uint32_t ea = (uint32_t)(ESP + 0x80u); WR8(ea, (uint8_t)(AH)); }
  /* 032d73 mov byte ptr [esp + 0x6c], dh */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); WR8(ea, (uint8_t)(DH)); }
L_032d77:
  /* 032d77 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032d79 mov al, byte ptr [esp + 0x74] */ { uint32_t ea = (uint32_t)(ESP + 0x74u); AL = (uint8_t)(RD8(ea)); }
  /* 032d7d cmp eax, 0x33 */ { uint32_t a = EAX, b = ((uint32_t)0x33u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032d80 jne 0x32dd0 */ if (!cpu.zf) { goto L_032dd0; }
  /* 032d82 imul eax, dword ptr [0x847b8], 0x3e8 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847b8u); int64_t r = (int64_t)(int32_t)RD32(ea) * (int64_t)(int32_t)((uint32_t)0x3e8u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 032d8c xor edx, edx */ EDX = (uint32_t)(0);
  /* 032d8e mov dl, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); DL = (uint8_t)(RD8(ea)); }
  /* 032d94 cmp edx, 2 */ { uint32_t a = EDX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b);  }
  /* 032d97 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 032d99 mov bl, byte ptr [esp + 0x8c] */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); BL = (uint8_t)(RD8(ea)); }
  /* 032da0 imul ebx, eax */ { int64_t r = (int64_t)(int32_t)EBX * (int64_t)(int32_t)EAX; cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EBX = (uint32_t)(r); }
  /* 032da3 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032da5 mov al, byte ptr [esp + 0x8c] */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); AL = (uint8_t)(RD8(ea)); }
  /* 032dac add eax, 0xcd */ { uint32_t a = EAX, b = ((uint32_t)0xcdu); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 032db1 cwde  */ EAX = (uint32_t)(int32_t)(int16_t)AX;
  /* 032db2 mov ecx, 0xff */ ECX = (uint32_t)(((uint32_t)0xffu));
  /* 032db7 call 0x654e4 */ CALL(f_0654e4, 0x32dbcu);
  /* 032dbc mov esi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); ESI = (uint32_t)(RD32(ea)); }
  /* 032dc2 mov edx, eax */ EDX = (uint32_t)(EAX);
  /* 032dc4 mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 032dc6 call 0x1a594 */ CALL(f_01a594, 0x32dcbu);
  /* 032dcb mov byte ptr [esp + 0x74], 0x32 */ { uint32_t ea = (uint32_t)(ESP + 0x74u); WR8(ea, (uint8_t)(((uint8_t)0x32u))); }
L_032dd0:
  /* 032dd0 mov al, byte ptr [esp + 0x6c] */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); AL = (uint8_t)(RD8(ea)); }
  /* 032dd4 test al, al */ { uint8_t a = AL, b = AL; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032dd6 je 0x32de2 */ if (cpu.zf) { goto L_032de2; }
  /* 032dd8 mov ch, al */ CH = (uint8_t)(AL);
  /* 032dda dec ch */ { uint8_t a = CH; uint8_t r = (uint8_t)(a - 1); CH = (uint8_t)(r); }
  /* 032ddc mov byte ptr [esp + 0x6c], ch */ { uint32_t ea = (uint32_t)(ESP + 0x6cu); WR8(ea, (uint8_t)(CH)); }
  /* 032de0 jmp 0x32e1c */ { goto L_032e1c; }
L_032de2:
  /* 032de2 mov ah, byte ptr [esp + 0x88] */ { uint32_t ea = (uint32_t)(ESP + 0x88u); AH = (uint8_t)(RD8(ea)); }
  /* 032de9 test ah, ah */ { uint8_t a = AH, b = AH; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032deb je 0x32dfa */ if (cpu.zf) { goto L_032dfa; }
  /* 032ded mov cl, ah */ CL = (uint8_t)(AH);
  /* 032def dec cl */ { uint8_t a = CL; uint8_t r = (uint8_t)(a - 1); CL = (uint8_t)(r); }
  /* 032df1 mov byte ptr [esp + 0x88], cl */ { uint32_t ea = (uint32_t)(ESP + 0x88u); WR8(ea, (uint8_t)(CL)); }
  /* 032df8 jmp 0x32e1c */ { goto L_032e1c; }
L_032dfa:
  /* 032dfa mov dl, byte ptr [esp + 0x78] */ { uint32_t ea = (uint32_t)(ESP + 0x78u); DL = (uint8_t)(RD8(ea)); }
  /* 032dfe test dl, dl */ { uint8_t a = DL, b = DL; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032e00 je 0x32e0c */ if (cpu.zf) { goto L_032e0c; }
  /* 032e02 mov bh, dl */ BH = (uint8_t)(DL);
  /* 032e04 dec bh */ { uint8_t a = BH; uint8_t r = (uint8_t)(a - 1); BH = (uint8_t)(r); }
  /* 032e06 mov byte ptr [esp + 0x78], bh */ { uint32_t ea = (uint32_t)(ESP + 0x78u); WR8(ea, (uint8_t)(BH)); }
  /* 032e0a jmp 0x32e1c */ { goto L_032e1c; }
L_032e0c:
  /* 032e0c mov dh, byte ptr [esp + 0x74] */ { uint32_t ea = (uint32_t)(ESP + 0x74u); DH = (uint8_t)(RD8(ea)); }
  /* 032e10 test dh, dh */ { uint8_t a = DH, b = DH; uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032e12 je 0x32e1c */ if (cpu.zf) { goto L_032e1c; }
  /* 032e14 mov bl, dh */ BL = (uint8_t)(DH);
  /* 032e16 dec bl */ { uint8_t a = BL; uint8_t r = (uint8_t)(a - 1); BL = (uint8_t)(r); }
  /* 032e18 mov byte ptr [esp + 0x74], bl */ { uint32_t ea = (uint32_t)(ESP + 0x74u); WR8(ea, (uint8_t)(BL)); }
L_032e1c:
  /* 032e1c cmp byte ptr [0x8b8ec], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ecu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e23 je 0x32e38 */ if (cpu.zf) { goto L_032e38; }
  /* 032e25 cmp dword ptr [0x8e4c0], 0x1e */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); uint32_t a = RD32(ea), b = ((uint32_t)0x1eu); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 032e2c jge 0x32e38 */ if ((cpu.sf == cpu.of)) { goto L_032e38; }
  /* 032e2e mov dword ptr [0x8e4c0], 0x1e */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(((uint32_t)0x1eu))); }
L_032e38:
  /* 032e38 cmp byte ptr [esp + 0x88], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x88u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e40 jne 0x32ed2 */ if (!cpu.zf) { goto L_032ed2; }
  /* 032e46 cmp byte ptr [esp + 0x78], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x78u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e4b jne 0x32ed2 */ if (!cpu.zf) { goto L_032ed2; }
  /* 032e51 cmp byte ptr [esp + 0x80], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x80u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e59 je 0x32ed2 */ if (cpu.zf) { goto L_032ed2; }
  /* 032e5f cmp byte ptr [esp + 0x70], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x70u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e64 je 0x32ed2 */ if (cpu.zf) { goto L_032ed2; }
  /* 032e6a cmp byte ptr [esp + 0x74], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x74u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e6f jne 0x32ed2 */ if (!cpu.zf) { goto L_032ed2; }
  /* 032e71 cmp byte ptr [esp + 0x84], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x84u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e79 jne 0x32ed2 */ if (!cpu.zf) { goto L_032ed2; }
  /* 032e7b cmp byte ptr [0x8b8ec], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ecu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032e82 jne 0x32ed2 */ if (!cpu.zf) { goto L_032ed2; }
  /* 032e84 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 032e89 mov dl, byte ptr [eax + 0x9b] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9bu); DL = (uint8_t)(RD8(ea)); }
  /* 032e8f test dl, 2 */ { uint8_t a = DL, b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032e92 jne 0x32e99 */ if (!cpu.zf) { goto L_032e99; }
  /* 032e94 test dl, 4 */ { uint8_t a = DL, b = ((uint8_t)0x4u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032e97 je 0x32ed2 */ if (cpu.zf) { goto L_032ed2; }
L_032e99:
  /* 032e99 mov bl, 1 */ BL = (uint8_t)(((uint8_t)0x1u));
  /* 032e9b mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 032ea0 mov byte ptr [esp + 0x8c], bl */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); WR8(ea, (uint8_t)(BL)); }
  /* 032ea7 test byte ptr [eax + 0x9b], 4 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x9bu); uint8_t a = RD8(ea), b = ((uint8_t)0x4u); uint8_t r = (uint8_t)(a & b); cpu.zf = (r == 0);  }
  /* 032eae je 0x32eb8 */ if (cpu.zf) { goto L_032eb8; }
  /* 032eb0 mov byte ptr [esp + 0x8c], 2 */ { uint32_t ea = (uint32_t)(ESP + 0x8cu); WR8(ea, (uint8_t)(((uint8_t)0x2u))); }
L_032eb8:
  /* 032eb8 mov ch, 0x66 */ CH = (uint8_t)(((uint8_t)0x66u));
  /* 032eba mov edi, 0x1e */ EDI = (uint32_t)(((uint32_t)0x1eu));
  /* 032ebf mov al, 1 */ AL = (uint8_t)(((uint8_t)0x1u));
  /* 032ec1 mov byte ptr [esp + 0x74], ch */ { uint32_t ea = (uint32_t)(ESP + 0x74u); WR8(ea, (uint8_t)(CH)); }
  /* 032ec5 mov dword ptr [0x8e4c0], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(EDI)); }
  /* 032ecb mov byte ptr [esp + 0x84], al */ { uint32_t ea = (uint32_t)(ESP + 0x84u); WR8(ea, (uint8_t)(AL)); }
L_032ed2:
  /* 032ed2 xor ah, ah */ AH = (uint8_t)(0);
  /* 032ed4 mov byte ptr [0x8b8ec], ah */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8b8ecu); WR8(ea, (uint8_t)(AH)); }
  /* 032eda xor eax, eax */ EAX = (uint32_t)(0);
  /* 032edc mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032ee1 cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032ee4 je 0x32f12 */ if (cpu.zf) { goto L_032f12; }
  /* 032ee6 mov ax, word ptr [0x8e5e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5e4u); AX = (uint16_t)(RD16(ea)); }
  /* 032eec shl eax, 0xd */ { unsigned k = (13); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032eef shr ax, 0xe */ { unsigned k = (14); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 032ef3 mov edx, dword ptr [0x847dc] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847dcu); EDX = (uint32_t)(RD32(ea)); }
  /* 032ef9 and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 032efe sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032f01 cmp edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032f03 jg 0x32f12 */ if ((!cpu.zf & (cpu.sf == cpu.of))) { goto L_032f12; }
  /* 032f05 mov edx, dword ptr [0x847de] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); EDX = (uint32_t)(RD32(ea)); }
  /* 032f0b sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032f0e cmp edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032f10 jle 0x32f35 */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_032f35; }
L_032f12:
  /* 032f12 mov eax, dword ptr [0x8e4c0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); EAX = (uint32_t)(RD32(ea)); }
  /* 032f17 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 032f19 je 0x32f35 */ if (cpu.zf) { goto L_032f35; }
  /* 032f1b cmp eax, 0x20 */ { uint32_t a = EAX, b = ((uint32_t)0x20u); uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.sf = (r >> 31) & 1;  }
  /* 032f1e jge 0x32f35 */ if ((cpu.sf == cpu.of)) { goto L_032f35; }
  /* 032f20 mov ax, word ptr [0x8e4c0] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); AX = (uint16_t)(RD16(ea)); }
  /* 032f26 add eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 032f28 movsx edx, ax */ { EDX = (uint32_t)((uint32_t)(int32_t)(int16_t)AX); }
  /* 032f2b mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 032f30 call 0x29374 */ CALL(f_029374, 0x32f35u);
L_032f35:
  /* 032f35 cmp word ptr [esp + 0x60], 0 */ { uint32_t ea = (uint32_t)(ESP + 0x60u); uint16_t a = RD16(ea), b = ((uint16_t)0x0u); uint16_t r = (uint16_t)(a - b); cpu.zf = (r == 0);  }
  /* 032f3b je 0x31e0a */ if (cpu.zf) { IRQ_POLL_AT(0x32f3bu); goto L_031e0a; }
L_032f41:
  /* 032f41 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 032f46 call 0x293f8 */ CALL(f_0293f8, 0x32f4bu);
  /* 032f4b cmp byte ptr [0x84980], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84980u); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032f52 je 0x32fb2 */ if (cpu.zf) { goto L_032fb2; }
  /* 032f54 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032f56 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032f5b cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032f5e jne 0x32fb2 */ if (!cpu.zf) { goto L_032fb2; }
  /* 032f60 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032f62 xor cl, cl */ CL = (uint8_t)(0);
  /* 032f64 mov al, byte ptr [0x847e3] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); AL = (uint8_t)(RD8(ea)); }
  /* 032f69 mov byte ptr [0x84980], cl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84980u); WR8(ea, (uint8_t)(CL)); }
  /* 032f6f cmp eax, 1 */ { uint32_t a = EAX, b = ((uint32_t)0x1u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032f72 jne 0x32f91 */ if (!cpu.zf) { goto L_032f91; }
  /* 032f74 mov bh, 2 */ BH = (uint8_t)(((uint8_t)0x2u));
  /* 032f76 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 032f7b xor ch, ch */ CH = (uint8_t)(0);
  /* 032f7d mov byte ptr [0x847e3], bh */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); WR8(ea, (uint8_t)(BH)); }
  /* 032f83 call 0x5f2c4 */ CALL(f_05f2c4, 0x32f88u);
  /* 032f88 mov dword ptr [esp + 0x60], ecx */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(ECX)); }
  /* 032f8c jmp 0x30dcf */ { IRQ_POLL_AT(0x32f8cu); goto L_030dcf; }
L_032f91:
  /* 032f91 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 032f93 jne 0x32fb2 */ if (!cpu.zf) { goto L_032fb2; }
  /* 032f95 mov bl, 1 */ BL = (uint8_t)(((uint8_t)0x1u));
  /* 032f97 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 032f9c mov byte ptr [0x847e3], bl */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e3u); WR8(ea, (uint8_t)(BL)); }
  /* 032fa2 xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 032fa4 call 0x5f2c4 */ CALL(f_05f2c4, 0x32fa9u);
  /* 032fa9 mov dword ptr [esp + 0x60], ebx */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(EBX)); }
  /* 032fad jmp 0x30dcf */ { IRQ_POLL_AT(0x32fadu); goto L_030dcf; }
L_032fb2:
  /* 032fb2 cmp byte ptr [0x8494c], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8494cu); uint8_t a = RD8(ea), b = ((uint8_t)0x0u); uint8_t r = (uint8_t)(a - b); cpu.zf = (r == 0);  }
  /* 032fb9 jne 0x330a8 */ if (!cpu.zf) { goto L_0330a8; }
  /* 032fbf mov ax, word ptr [0x8e5e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5e4u); AX = (uint16_t)(RD16(ea)); }
  /* 032fc5 shl eax, 0xd */ { unsigned k = (13); uint32_t a = EAX; uint32_t r; r = (uint32_t)((uint64_t)a << k); EAX = (uint32_t)(r); }
  /* 032fc8 shr ax, 0xe */ { unsigned k = (14); uint16_t a = AX; uint16_t r; r = (uint16_t)((uint64_t)a >> k); AX = (uint16_t)(r); }
  /* 032fcc mov edx, dword ptr [0x847dc] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847dcu); EDX = (uint32_t)(RD32(ea)); }
  /* 032fd2 and eax, 0xffff */ { uint32_t a = EAX, b = ((uint32_t)0xffffu); uint32_t r = (uint32_t)(a & b); EAX = (uint32_t)(r); }
  /* 032fd7 sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032fda cmp edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032fdc jg 0x330a8 */ if ((!cpu.zf & (cpu.sf == cpu.of))) { goto L_0330a8; }
  /* 032fe2 mov edx, dword ptr [0x847de] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); EDX = (uint32_t)(RD32(ea)); }
  /* 032fe8 sar edx, 0x10 */ { unsigned k = (16); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 032feb cmp edx, eax */ { uint32_t a = EDX, b = EAX; uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 032fed jg 0x330a8 */ if ((!cpu.zf & (cpu.sf == cpu.of))) { goto L_0330a8; }
  /* 032ff3 xor eax, eax */ EAX = (uint32_t)(0);
  /* 032ff5 mov al, byte ptr [0x847e4] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847e4u); AL = (uint8_t)(RD8(ea)); }
  /* 032ffa cmp eax, 2 */ { uint32_t a = EAX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 032ffd jne 0x330a8 */ if (!cpu.zf) { goto L_0330a8; }
  /* 033003 mov esi, 0x40 */ ESI = (uint32_t)(((uint32_t)0x40u));
  /* 033008 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 03300a mov ebx, 0x8bb5c */ EBX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 03300f mov dword ptr [0x8e4c0], ecx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(ECX)); }
  /* 033015 mov dword ptr [esp + 0x48], esi */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(ESI)); }
L_033019:
  /* 033019 mov edx, dword ptr [esp + 0x45] */ { uint32_t ea = (uint32_t)(ESP + 0x45u); EDX = (uint32_t)(RD32(ea)); }
  /* 03301d mov ecx, dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); ECX = (uint32_t)(RD32(ea)); }
  /* 033021 mov eax, ebx */ EAX = (uint32_t)(EBX);
  /* 033023 sar edx, 0x18 */ { unsigned k = (24); uint32_t a = EDX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EDX = (uint32_t)(r); }
  /* 033026 sub ecx, 2 */ { uint32_t a = ECX, b = ((uint32_t)0x2u); uint32_t r = (uint32_t)(a - b); ECX = (uint32_t)(r); }
  /* 033029 call 0x5e630 */ CALL(f_05e630, 0x3302eu);
  /* 03302e mov dword ptr [esp + 0x48], ecx */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(ECX)); }
  /* 033032 test ecx, ecx */ { uint32_t a = ECX, b = ECX; uint32_t r = (uint32_t)(a & b); cpu.of = 0; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 033034 jg 0x33019 */ if ((!cpu.zf & (cpu.sf == cpu.of))) { IRQ_POLL_AT(0x33034u); goto L_033019; }
  /* 033036 xor eax, eax */ EAX = (uint32_t)(0);
  /* 033038 xor esi, esi */ ESI = (uint32_t)(0);
  /* 03303a mov al, byte ptr [0x8e5d5] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e5d5u); AL = (uint8_t)(RD8(ea)); }
  /* 03303f mov dword ptr [esp + 0x60], esi */ { uint32_t ea = (uint32_t)(ESP + 0x60u); WR32(ea, (uint32_t)(ESI)); }
  /* 033043 cmp eax, 4 */ { uint32_t a = EAX, b = ((uint32_t)0x4u); uint32_t r = (uint32_t)(a - b); cpu.zf = (r == 0);  }
  /* 033046 jne 0x319d7 */ if (!cpu.zf) { IRQ_POLL_AT(0x33046u); goto L_0319d7; }
  /* 03304c mov eax, dword ptr [0x847dc] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847dcu); EAX = (uint32_t)(RD32(ea)); }
  /* 033051 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 033054 mov dword ptr [esp + 0x48], eax */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EAX)); }
  /* 033058 mov eax, dword ptr [0x847de] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x847deu); EAX = (uint32_t)(RD32(ea)); }
  /* 03305d mov edi, dword ptr [esp + 0x48] */ { uint32_t ea = (uint32_t)(ESP + 0x48u); EDI = (uint32_t)(RD32(ea)); }
  /* 033061 sar eax, 0x10 */ { unsigned k = (16); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 033064 cmp eax, edi */ { uint32_t a = EAX, b = EDI; uint32_t r = (uint32_t)(a - b); cpu.of = (((a ^ b) & (a ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1;  }
  /* 033066 jle 0x3306c */ if ((cpu.zf | (cpu.sf != cpu.of))) { goto L_03306c; }
  /* 033068 mov dword ptr [esp + 0x48], eax */ { uint32_t ea = (uint32_t)(ESP + 0x48u); WR32(ea, (uint32_t)(EAX)); }
L_03306c:
  /* 03306c imul eax, dword ptr [esp + 0x48], 0x300 */ { uint32_t ea = (uint32_t)(ESP + 0x48u); int64_t r = (int64_t)(int32_t)RD32(ea) * (int64_t)(int32_t)((uint32_t)0x300u); cpu.cf = cpu.of = (r != (int32_t)r); cpu.zf = ((uint32_t)r == 0); cpu.sf = ((uint32_t)r >> 31) & 1; EAX = (uint32_t)(r); }
  /* 033074 mov ecx, 0xc0 */ ECX = (uint32_t)(((uint32_t)0xc0u));
  /* 033079 add eax, 0x83778 */ { uint32_t a = EAX, b = ((uint32_t)0x83778u); uint32_t r = (uint32_t)(a + b); EAX = (uint32_t)(r); }
  /* 03307e mov edi, 0x8d69b */ EDI = (uint32_t)(((uint32_t)0x8d69bu));
  /* 033083 lea esi, [eax + 0x120] */ ESI = (uint32_t)((uint32_t)(EAX + 0x120u));
  /* 033089 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 03308a mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 03308c shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 03308f movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 033091 mov cl, al */ CL = (uint8_t)(AL);
  /* 033093 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 033096 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 033098 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 033099 mov eax, 0x8bb5c */ EAX = (uint32_t)(((uint32_t)0x8bb5cu));
  /* 03309e call 0x56ddc */ CALL(f_056ddc, 0x330a3u);
  /* 0330a3 jmp 0x319d7 */ { IRQ_POLL_AT(0x330a3u); goto L_0319d7; }
L_0330a8:
  /* 0330a8 mov ecx, 0x300 */ ECX = (uint32_t)(((uint32_t)0x300u));
  /* 0330ad mov esi, 0x8db7b */ ESI = (uint32_t)(((uint32_t)0x8db7bu));
  /* 0330b2 mov edi, 0x8d57b */ EDI = (uint32_t)(((uint32_t)0x8d57bu));
  /* 0330b7 push edi */ { uint32_t v = EDI; PUSH32(v); }
  /* 0330b8 mov eax, ecx */ EAX = (uint32_t)(ECX);
  /* 0330ba shr ecx, 2 */ { unsigned k = (2); uint32_t a = ECX; uint32_t r; r = (uint32_t)((uint64_t)a >> k); ECX = (uint32_t)(r); }
  /* 0330bd movsd dword ptr es:[edi], dword ptr [esi] */ op_rep_movs32(SEGBASE_DS);
  /* 0330bf mov cl, al */ CL = (uint8_t)(AL);
  /* 0330c1 and cl, 3 */ { uint8_t a = CL, b = ((uint8_t)0x3u); uint8_t r = (uint8_t)(a & b); CL = (uint8_t)(r); }
  /* 0330c4 repne movsb byte ptr es:[edi], byte ptr [esi] */ op_rep_movs8(SEGBASE_DS);
  /* 0330c6 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 0330c7 xor al, al */ AL = (uint8_t)(0);
  /* 0330c9 mov byte ptr [0x84962], al */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84962u); WR8(ea, (uint8_t)(AL)); }
  /* 0330ce mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0330d3 mov eax, dword ptr [eax + 0xa8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa8u); EAX = (uint32_t)(RD32(ea)); }
  /* 0330d9 sar eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0330dc mov edx, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EDX = (uint32_t)(RD32(ea)); }
  /* 0330e2 mov word ptr [edx + 0x10c], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x10cu); WR16(ea, (uint16_t)(AX)); }
  /* 0330e9 mov eax, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EAX = (uint32_t)(RD32(ea)); }
  /* 0330ee mov eax, dword ptr [eax + 0xac] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xacu); EAX = (uint32_t)(RD32(ea)); }
  /* 0330f4 sar eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 0330f7 mov edx, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EDX = (uint32_t)(RD32(ea)); }
  /* 0330fd mov word ptr [edx + 0x10e], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x10eu); WR16(ea, (uint16_t)(AX)); }
  /* 033104 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 033109 mov eax, dword ptr [eax + 0xa8] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xa8u); EAX = (uint32_t)(RD32(ea)); }
  /* 03310f sar eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 033112 mov edx, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDX = (uint32_t)(RD32(ea)); }
  /* 033118 mov word ptr [edx + 0x10c], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x10cu); WR16(ea, (uint16_t)(AX)); }
  /* 03311f mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 033124 mov eax, dword ptr [eax + 0xac] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0xacu); EAX = (uint32_t)(RD32(ea)); }
  /* 03312a sar eax, 8 */ { unsigned k = (8); uint32_t a = EAX; uint32_t r; r = (uint32_t)((int32_t)a >> (k > 31 ? 31 : k)); EAX = (uint32_t)(r); }
  /* 03312d mov edx, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EDX = (uint32_t)(RD32(ea)); }
  /* 033133 mov word ptr [edx + 0x10e], ax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EDX + 0x10eu); WR16(ea, (uint16_t)(AX)); }
  /* 03313a mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 03313f or byte ptr [eax + 0x120], 2 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x120u); uint8_t a = RD8(ea), b = ((uint8_t)0x2u); uint8_t r = (uint8_t)(a | b); WR8(ea, (uint8_t)(r)); }
  /* 033146 mov eax, 0x8439c */ EAX = (uint32_t)(((uint32_t)0x8439cu));
  /* 03314b call 0x2ba78 */ CALL(f_02ba78, 0x33150u);
  /* 033150 mov eax, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EAX = (uint32_t)(RD32(ea)); }
  /* 033155 and byte ptr [eax + 0x120], 0xfd */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x120u); uint8_t a = RD8(ea), b = ((uint8_t)0xfdu); uint8_t r = (uint8_t)(a & b); WR8(ea, (uint8_t)(r)); }
  /* 03315c mov eax, dword ptr [0x84978] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84978u); EAX = (uint32_t)(RD32(ea)); }
  /* 033161 call 0x480c0 */ CALL(f_0480c0, 0x33166u);
  /* 033166 mov eax, dword ptr [0x8497c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8497cu); EAX = (uint32_t)(RD32(ea)); }
  /* 03316b mov dword ptr [eax + 0x110], 0 */ { uint32_t ea = (uint32_t)(SEGBASE_DS + EAX + 0x110u); WR32(ea, (uint32_t)(((uint32_t)0x0u))); }
  /* 033175 call 0x480c0 */ CALL(f_0480c0, 0x3317au);
  /* 03317a mov edi, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EDI = (uint32_t)(RD32(ea)); }
  /* 033180 test edi, edi */ { uint32_t a = EDI, b = EDI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 033182 je 0x33194 */ if (cpu.zf) { goto L_033194; }
  /* 033184 mov eax, edi */ EAX = (uint32_t)(EDI);
  /* 033186 je 0x33194 */ if (cpu.zf) { goto L_033194; }
  /* 033188 xor edx, edx */ EDX = (uint32_t)(0);
  /* 03318a call 0x1e424 */ CALL(f_01e424, 0x3318fu);
  /* 03318f call 0x6ba10 */ CALL(f_06ba10, 0x33194u);
L_033194:
  /* 033194 xor ebp, ebp */ EBP = (uint32_t)(0);
  /* 033196 mov eax, dword ptr [0x84974] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); EAX = (uint32_t)(RD32(ea)); }
  /* 03319b mov dword ptr [0x84970], ebp */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); WR32(ea, (uint32_t)(EBP)); }
  /* 0331a1 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0331a3 je 0x331b3 */ if (cpu.zf) { goto L_0331b3; }
  /* 0331a5 je 0x331b3 */ if (cpu.zf) { goto L_0331b3; }
  /* 0331a7 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0331a9 call 0x1e424 */ CALL(f_01e424, 0x331aeu);
  /* 0331ae call 0x6ba10 */ CALL(f_06ba10, 0x331b3u);
L_0331b3:
  /* 0331b3 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0331b5 mov ebx, dword ptr [0x8e614] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); EBX = (uint32_t)(RD32(ea)); }
  /* 0331bb mov dword ptr [0x84974], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); WR32(ea, (uint32_t)(EDX)); }
  /* 0331c1 test ebx, ebx */ { uint32_t a = EBX, b = EBX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0331c3 je 0x331db */ if (cpu.zf) { goto L_0331db; }
  /* 0331c5 mov eax, ebx */ EAX = (uint32_t)(EBX);
  /* 0331c7 je 0x331d3 */ if (cpu.zf) { goto L_0331d3; }
  /* 0331c9 call 0x28138 */ CALL(f_028138, 0x331ceu);
  /* 0331ce call 0x6ba10 */ CALL(f_06ba10, 0x331d3u);
L_0331d3:
  /* 0331d3 xor ecx, ecx */ ECX = (uint32_t)(0);
  /* 0331d5 mov dword ptr [0x8e614], ecx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e614u); WR32(ea, (uint32_t)(ECX)); }
L_0331db:
  /* 0331db mov esi, dword ptr [0x8e61c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); ESI = (uint32_t)(RD32(ea)); }
  /* 0331e1 test esi, esi */ { uint32_t a = ESI, b = ESI; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 0331e3 je 0x331fd */ if (cpu.zf) { goto L_0331fd; }
  /* 0331e5 mov eax, esi */ EAX = (uint32_t)(ESI);
  /* 0331e7 je 0x331f5 */ if (cpu.zf) { goto L_0331f5; }
  /* 0331e9 xor edx, edx */ EDX = (uint32_t)(0);
  /* 0331eb call 0x5e264 */ CALL(f_05e264, 0x331f0u);
  /* 0331f0 call 0x6ba10 */ CALL(f_06ba10, 0x331f5u);
L_0331f5:
  /* 0331f5 xor edi, edi */ EDI = (uint32_t)(0);
  /* 0331f7 mov dword ptr [0x8e61c], edi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); WR32(ea, (uint32_t)(EDI)); }
L_0331fd:
  /* 0331fd call 0x695cc */ CALL(f_0695cc, 0x33202u);
  /* 033202 call 0x68eb0 */ CALL(f_068eb0, 0x33207u);
  /* 033207 mov eax, 0xa294 */ EAX = (uint32_t)(((uint32_t)0xa294u));
  /* 03320c call 0x6ba1c */ CALL(f_06ba1c, 0x33211u);
  /* 033211 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 033213 je 0x3321c */ if (cpu.zf) { goto L_03321c; }
  /* 033215 xor edx, edx */ EDX = (uint32_t)(0);
  /* 033217 call 0x1dfe8 */ CALL(f_01dfe8, 0x3321cu);
L_03321c:
  /* 03321c mov dword ptr [0x84970], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); WR32(ea, (uint32_t)(EAX)); }
  /* 033221 mov eax, 0xa294 */ EAX = (uint32_t)(((uint32_t)0xa294u));
  /* 033226 call 0x6ba1c */ CALL(f_06ba1c, 0x3322bu);
  /* 03322b test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 03322d je 0x33239 */ if (cpu.zf) { goto L_033239; }
  /* 03322f mov edx, 1 */ EDX = (uint32_t)(((uint32_t)0x1u));
  /* 033234 call 0x1dfe8 */ CALL(f_01dfe8, 0x33239u);
L_033239:
  /* 033239 mov ebp, dword ptr [0x84970] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84970u); EBP = (uint32_t)(RD32(ea)); }
  /* 03323f mov dword ptr [0x84974], eax */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84974u); WR32(ea, (uint32_t)(EAX)); }
  /* 033244 test ebp, ebp */ { uint32_t a = EBP, b = EBP; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 033246 je 0x3324c */ if (cpu.zf) { goto L_03324c; }
  /* 033248 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 03324a jne 0x33260 */ if (!cpu.zf) { goto L_033260; }
L_03324c:
  /* 03324c mov ebx, 0x808d1 */ EBX = (uint32_t)(((uint32_t)0x808d1u));
  /* 033251 mov edx, 0x8b2 */ EDX = (uint32_t)(((uint32_t)0x8b2u));
  /* 033256 mov eax, 0xa7 */ EAX = (uint32_t)(((uint32_t)0xa7u));
  /* 03325b call 0x39518 */ CALL(f_039518, 0x33260u);
L_033260:
  /* 033260 mov eax, dword ptr [0x8e61c] */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); EAX = (uint32_t)(RD32(ea)); }
  /* 033265 test eax, eax */ { uint32_t a = EAX, b = EAX; uint32_t r = (uint32_t)(a & b); cpu.zf = (r == 0);  }
  /* 033267 je 0x3327f */ if (cpu.zf) { goto L_03327f; }
  /* 033269 je 0x33277 */ if (cpu.zf) { goto L_033277; }
  /* 03326b xor edx, edx */ EDX = (uint32_t)(0);
  /* 03326d call 0x5e264 */ CALL(f_05e264, 0x33272u);
  /* 033272 call 0x6ba10 */ CALL(f_06ba10, 0x33277u);
L_033277:
  /* 033277 xor edx, edx */ EDX = (uint32_t)(0);
  /* 033279 mov dword ptr [0x8e61c], edx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e61cu); WR32(ea, (uint32_t)(EDX)); }
L_03327f:
  /* 03327f xor ebx, ebx */ EBX = (uint32_t)(0);
  /* 033281 mov esi, 1 */ ESI = (uint32_t)(((uint32_t)0x1u));
  /* 033286 mov dword ptr [0x8e4c0], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4c0u); WR32(ea, (uint32_t)(EBX)); }
  /* 03328c mov dword ptr [0x8e4bc], ebx */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x8e4bcu); WR32(ea, (uint32_t)(EBX)); }
  /* 033292 call 0x696d0 */ CALL(f_0696d0, 0x33297u);
  /* 033297 mov eax, dword ptr [esp + 0x5c] */ { uint32_t ea = (uint32_t)(ESP + 0x5cu); EAX = (uint32_t)(RD32(ea)); }
  /* 03329b mov dword ptr [0x84398], esi */ { uint32_t ea = (uint32_t)(SEGBASE_DS + 0x84398u); WR32(ea, (uint32_t)(ESI)); }
L_0332a1:
  /* 0332a1 add esp, 0x9c */ { uint32_t a = ESP, b = ((uint32_t)0x9cu); uint32_t r = (uint32_t)(a + b); cpu.cf = (r < a); cpu.of = (((a ^ r) & (b ^ r)) >> 31) & 1; cpu.zf = (r == 0); cpu.sf = (r >> 31) & 1; ESP = (uint32_t)(r); }
  /* 0332a7 pop ebp */ { uint32_t v = POP32(); EBP = (uint32_t)(v); }
  /* 0332a8 pop edi */ { uint32_t v = POP32(); EDI = (uint32_t)(v); }
  /* 0332a9 pop esi */ { uint32_t v = POP32(); ESI = (uint32_t)(v); }
  /* 0332aa pop edx */ { uint32_t v = POP32(); EDX = (uint32_t)(v); }
  /* 0332ab pop ecx */ { uint32_t v = POP32(); ECX = (uint32_t)(v); }
  /* 0332ac pop ebx */ { uint32_t v = POP32(); EBX = (uint32_t)(v); }
  /* 0332ad ret  */ cpu.ret = POP32(); return;
}
