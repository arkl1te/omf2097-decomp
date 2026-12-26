# Where do glitches in the robots' pictures come from?

`setup.sh DIR` makes a copy of the game in DIR with additions that write down what it does. Run the rest there. No window opens.

1. **Is the right picture shown?** `T_TRACE=$PWD/tr.txt T_FREE=1 T_R1=0 T_R2=0 T_ARENA=0 T_FRAMES=99999 MS=48000 EVERY=9999999 ./run.sh t f1 window` lets two computers fight and
   notes each time the window is drawn: with which picture, at which moment, and what is drawn over it. `python3 check.py tr.txt` looks for what is wrong.
2. **How is it made?** `T_STAGES=$PWD/st.bin T_R1=0 T_R2=3 T_MOVE=24 T_DX=130 T_FRAMES=2 ./run.sh t s` writes down all poses and pictures of Jaguar (`src/jaguar.c`).
   - `python3 score.py st.bin` measures each change of pose of the four attacks: how much of it happens at once (`biggest`, against an even share), how many pixels flicker (`flash`), and
     loose pixels and holes (`loose`).
   - `python3 seg.py out.png KIND 0,1,2` shows which part of the body each pixel belongs to. KIND: 0 suplex, 4 jump. The others (1 punch, 2 roundhouse, 3 sweep) aren't made
     of parts (`src/limbs.c`).
   - `python3 strip.py out.png 4 st.bin:KIND:FROM:TO` shows the pictures between two poses in a row. For the jump it is 4:0:0, which has all of them.

Change one thing at a time and measure before and after. `trace.py` and `hook.py` look for lines of the source, and stop if these have changed.
