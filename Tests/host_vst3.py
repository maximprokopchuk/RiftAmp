from pedalboard import load_plugin
import os, numpy as np
x=load_plugin(os.path.abspath(os.getenv('RIFT_TEST_PLUGIN','build-out/linux/RIFT.vst3')))
print(x, len(x.parameters),'reported parameters',flush=True)
assert x.amp_model=='Strike' and x.channel=='Lead' and x.power and len(x.parameters)>=52
x.amp_model='RIFT'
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
assert not x.drum_play
x.drum_pattern='Djent'
x.drum_tempo=174
x.drum_volume=60
x.drum_play=True
silence=np.zeros((2,48000),dtype='float32')
drums=x(silence,48000,buffer_size=137)
assert np.isfinite(drums).all() and np.max(np.abs(drums))>.06
state=x.raw_state
x.drum_play=False
x.drum_tempo=90
x.raw_state=state
assert not x.drum_play and x.drum_tempo==174 and x.drum_pattern=='Djent'
assert x.drum_volume==60
print('Drums, tempo, volume and state restore passed')
# The calibration offset lives outside the preset and the existing input gain.
x.drum_play=False
x.input_calibration_db=6
state=x.raw_state
x.input_calibration_db=0
x.raw_state=state
assert abs(x.input_calibration_db-6)<.01
x.power=False
np.testing.assert_allclose(x(inputs,96000,buffer_size=64),inputs,atol=1.e-6)
print("Calibration persistence and transparent bypass passed")

# Recall a session in a fresh instance, including all controls added since 0.11.
x.power=True
x.channel='Lead'
x.tight=8
x.sensitivity=7.5
x.string_noise=3
y=load_plugin(os.path.abspath(os.getenv('RIFT_TEST_PLUGIN','build-out/linux/RIFT.vst3')))
np.testing.assert_allclose([y.tight, y.sensitivity, y.string_noise, y.input_calibration_db],[8.2,5.6,1.5,0],atol=.01)
y.raw_state=x.raw_state
np.testing.assert_allclose([y.tight, y.sensitivity, y.string_noise, y.input_calibration_db],
                           [8,7.5,3,6], atol=.011)
assert y.channel=='Lead' and y.power and not y.drum_play
assert y.drum_tempo==174 and y.drum_pattern=='Djent'
print("Lead controls, calibration, routing and drums restored across instances")

# These parameters must keep the same names in the VST3 wrapper on each OS.
assert x.live_quality=='Classic 2x' and x.offline_quality=='Classic 2x' and not x.low_tune
x.live_quality='Eco 1x'
x.offline_quality='High 4x'
x.low_tune=True
x.cab_b_blend=37.5
y.raw_state=x.raw_state
assert y.live_quality=='Eco 1x' and y.offline_quality=='High 4x' and y.low_tune
assert abs(y.cab_b_blend-37.5)<.06
print('Playback and bounce quality, Low Tune and cabinet blend restored')
assert abs(x.impact-4.2)<.01
x.impact=6.5
y.raw_state=x.raw_state
assert abs(y.impact-6.5)<.055
print('Impact recalled in a second VST3 instance')

# Compare the five native circuits at the same knob positions in two instances.
models=['RIFT','Crown 80','Caldera','Forge 51','Strike']
assert x.amp_model=='RIFT' and x.parameters['amp_model'].valid_values==models
rendered=[]
for name in models:
    x.amp_model=name
    y.raw_state=x.raw_state
    assert y.amp_model==name
    first=x(inputs,48000,buffer_size=64)
    again=y(inputs,48000,buffer_size=64)
    np.testing.assert_allclose(first,again,atol=2e-6)
    assert np.isfinite(first).all() and np.max(np.abs(first))>1.e-4
    for other in rendered:
        assert np.max(np.abs(first-other))>.001
    rendered.append(first.copy())
print('Five amp models, distinct renders and VST3 recall passed')

# These were added after all pre-existing parameter IDs.
x.power_tube='KT88'
x.cabinet_voice='Aurora 2x12'
x.sag=6.7
x.dynamic_distance_cm=15.3
x.pedal_expression=29.8
y.raw_state=x.raw_state
assert y.power_tube=='KT88' and y.cabinet_voice=='Aurora 2x12'
np.testing.assert_allclose([y.sag,y.dynamic_distance_cm,y.pedal_expression],[6.7,15.3,29.8],atol=.06)
np.testing.assert_allclose(x(inputs,48000,buffer_size=64),y(inputs,48000,buffer_size=64),atol=2.e-6)
print('Power stage, virtual mics and pedal expression restored')

assert not {'modern_lead','razor_strike'}.intersection(x.parameters)
programs=x.parameters['program'].valid_values
assert len(programs)==10 and programs[0]=='Tight Chugs'
for name in programs:
    x.program=name
    x.raw_state=x.raw_state
    y.raw_state=x.raw_state
    assert y.program==name and x.amp_model in models
    np.testing.assert_allclose(x(inputs,48000,buffer_size=64),y(inputs,48000,buffer_size=64),atol=2.e-6)
x.program='Tight Chugs'
x.raw_state=x.raw_state
assert x.amp_model=='Strike'
x.channel='Lead'
lead=x(inputs,48000,buffer_size=64)
x.channel='Clean'
np.testing.assert_allclose(lead,x(inputs,48000,buffer_size=64),atol=2.e-6)
print('Strike is a single-channel amp, all 10 programs recalled')

# Select wet -> dry on the same host instance. A delayed repeat from the
# new input or the previous patch would land inside this silent interval.
for i in (0, 5, 6, 7, 9):
    x.program=programs[2]
    x.raw_state=x.raw_state
    x(inputs,48000,buffer_size=64)
    x.program=programs[i]
    x.raw_state=x.raw_state
    assert not x.delay and not x.reverb and not x.chorus and not x.phaser and x.room==0
    burst=np.zeros((2,36000),dtype='float32')
    burst[:,:3200]=inputs[:,:3200]
    out=x(burst,48000,buffer_size=64,reset=False)
    assert np.max(abs(out[:,:3200]))>.001 and np.max(abs(out[:,14400:]))<1e-5, programs[i]
print('Dry rhythm and tapping presets remain free of repeats after a wet program')
