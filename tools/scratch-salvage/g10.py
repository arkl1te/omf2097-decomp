import gdb, struct, math
gdb.execute('set pagination off'); gdb.execute('set print thread-events off')
out=open('trig.txt','w')
def regs():
    a=int(gdb.parse_and_eval('cpu.a.d'))&0xffffffff; d=int(gdb.parse_and_eval('cpu.d.d'))&0xffffffff
    return struct.unpack('<d',struct.pack('<II',a,d))[0]
class FB(gdb.FinishBreakpoint):
    def __init__(s,kind,x): super().__init__(gdb.newest_frame(),internal=True); s.kind=kind; s.x=x
    def stop(s):
        y=regs(); ref=math.sin(s.x) if s.kind=='sin' else math.cos(s.x)
        out.write(f'{s.kind} {s.x!r} {y!r} {ref!r} {"BAD" if abs(y-ref)>1e-9 else ""}\n'); return False
class B(gdb.Breakpoint):
    def __init__(s,loc,kind): super().__init__(loc,internal=True); s.kind=kind
    def stop(s): FB(s.kind,regs()); return False
B('f_06b3be','sin'); B('f_06b3e5','cos')
gdb.execute('run')
out.close()
