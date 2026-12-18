from pedalboard import load_plugin
import os, numpy as np
x=load_plugin(os.path.abspath(os.getenv('RIFT_TEST_PLUGIN','build-out/linux/RIFT.vst3')))
print(x, len(x.parameters),'reported parameters',flush=True)
assert x.channel=='Lead' and x.power and len(x.parameters)>=52
for rate in (44100,48000,96000):
    for ch in [1,2]:
        inputs=np.tile((.065*np.sin(np.arange(rate//4)*2*np.pi*132/rate)).astype('float32'),(ch,1))
        x.power=True
        x.channel='Lead'
        wet=x(inputs,rate,buffer_size=128)
        assert wet.shape==inputs.shape and np.isfinite(wet).all() and np.max(abs(wet))<.98
        x.channel='Clean'
        clean=x(inputs,rate,buffer_size=256)
        x.power=False
        dry=x(inputs,rate,buffer_size=256)
        print(rate,ch,wet.shape,np.max(abs(wet-clean)),np.max(abs(inputs-dry)),flush=True)
        assert np.max(abs(wet-clean))>.01 and np.max(abs(inputs-dry))<1e-6
x.power=True
x.gain=4.75
state=x.raw_state
x.gain=2.3
x.raw_state=state
print('Restored gain',x.gain)
assert abs(x.gain-4.75)<.011
print('VST3 host tests passed')
