import numpy as np
H,W=125,168
def load(fn='st.bin'):
    b=open(fn,'rb').read(); i=0; poses={}; made=[]
    while i<len(b):
        t=int(np.frombuffer(b,np.int32,1,i)[0])
        if t==1:
            _,k,n,J=np.frombuffer(b,np.int32,4,i); i+=16; hid=int(np.frombuffer(b,np.uint32,1,i)[0]); i+=4
            js=np.frombuffer(b,np.float64,2*J,i).reshape(J,2); i+=16*J
            p=np.frombuffer(b,np.uint8,H*W,i).reshape(H,W); i+=H*W; q=np.frombuffer(b,np.uint8,H*W,i).reshape(H,W); i+=H*W
            poses[int(k),int(n)]=(p,q,js,hid)
        else:
            h=np.frombuffer(b,np.int32,6,i); i+=24; p=np.frombuffer(b,np.uint8,H*W,i).reshape(H,W); i+=H*W; o=np.frombuffer(b,np.uint8,3*H*W,i).reshape(H,W,3); i+=3*H*W
            made.append((tuple(int(x) for x in h[1:]),p,o))
    return poses,made
NAMES=['suplex','punch','kick','sweep','flip']
