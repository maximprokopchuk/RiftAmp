"""Generate original minimum-phase speaker/mic kernels from designed magnitude curves."""
import numpy as np
from pathlib import Path
from scipy.interpolate import PchipInterpolator
hz=[0,25,42,60,78,95,115,155,190,255,325,380,480,570,685,830,960,1100,1320,1510,1720,1950,2180,2320,2490,2750,3010,3170,3380,3610,3890,4180,4450,4680,4910,5230,5700,6200,6800,7300,8100,9000,11000,13500,16000,20000,24000]
models=[
[-48,-32,-18,-9,-3,3,5,0,-1,2,-1,-3,0,1,-1,1,-3,-1,1,3,1,-2,2,4,0,1,4,2,-1,1,-3,0,-4,-1,-4,-8,-12,-15,-21,-19,-25,-33,-42,-53,-62,-79,-90],
[-48,-35,-22,-9,-2,5,4,2,1,-1,0,2,1,-1,1,2,1,3,2,-1,2,4,2,-1,1,3,1,-1,-5,-2,0,-2,-6,-5,-10,-14,-13,-22,-24,-26,-30,-38,-48,-60,-70,-80,-90],
[-48,-39,-25,-16,-7,-3,1,3,0,3,-2,1,2,0,3,0,2,-2,0,-1,1,-1,-2,1,2,0,-2,2,2,-2,1,3,-1,-6,-2,-6,-9,-10,-15,-14,-24,-31,-42,-54,-64,-80,-90]]
n=8192
f=np.fft.rfftfreq(n,1/48000)
kernels=[]
for m,curve in enumerate(models):
    for ribbon in [False,True]:
        shape=PchipInterpolator(hz,curve)(f)
        if ribbon:
            shape+=PchipInterpolator([0,105,250,650,1500,2300,3000,3500,4100,4700,5500,7000,24000],[0,2,2.4,1.3,-1,-2,-5,-3,-6,-4,-7,-10,-16])(f)
        c=np.fft.irfft(shape*(np.log(10)/20))
        c[1:n//2]*=2
        c[n//2+1:]=0
        ir=np.fft.irfft(np.exp(np.fft.rfft(c)))[:384].copy()
        ir[-120:]*=np.cos(np.linspace(0,np.pi/2,120))**2
        ir-=np.hanning(384)*ir.sum()/np.hanning(384).sum()
        kernels.append('{'+','.join(f'{x:.8e}f' for x in ir)+'}')
Path('Source/CabinetData.h').write_text('#pragma once\nnamespace rift { inline constexpr float impulses[6][384]={\n'+',\n'.join(kernels)+'\n}; }\n')
