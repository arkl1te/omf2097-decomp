import sys
p=sys.argv[1]+'/src/fight.c'; s=open(p).read()
a='    U8(U32(g_pilot1) + PILOT_MODEL) = (uint8_t)env_n("T_R1"'; assert s.count(a)==1
s=s.replace(a,'''    for (int k = 0; k < 4; k++) U8(g_rand_index + k) = (uint8_t)(31 * k + 7);
    for (int k = 0; k < 3; k++) U8(U32(g_pilot1) + PILOT_COLORS + k) = (uint8_t)(k + 2), U8(U32(g_pilot2) + PILOT_COLORS + k) = (uint8_t)(k + 7);
'''+a); open(p,'w').write(s)
