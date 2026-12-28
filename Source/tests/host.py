#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Optional end-to-end test of an installed stereo Dueto.vst3."""
import sys
import mido
import numpy as np
from pedalboard import VST3Plugin

plugin = VST3Plugin(sys.argv[1])


def run(events, duration=.55):
    audio = plugin(events, duration, 48000, num_channels=2, buffer_size=256)
    assert np.isfinite(audio).all() and np.max(abs(audio)) < 1.0001
    return audio[0]


def hit(note=36, velocity=101):
    return mido.Message('note_on', note=note, velocity=velocity)


def cc(part, value):
    return mido.Message('control_change', channel=part, control=26, value=value)


pitches = [[757,758,516,595,655,692,729,797,331,632,730,614,820,803,843,594,851],
           [298,299,265,351,351,284,305,289,299,289,304,456,428,431,314,353,758]]
for part, name in enumerate(['Hembra','Macho']):
    key = 36 + 12*part
    for index,target in enumerate(pitches[1-part]):
        plugin._get_parameter(name+' Profile').raw_value = index/(len(pitches[part])-1)
        y = run([hit(key)])
        fft = abs(np.fft.rfft(y[:6250]*np.hanning(6250),48000))
        local = target-7+np.argmax(fft[target-7:target+8])
        print(name, index, 'Hz', local, 'relative energy', round(fft[local]/fft.max(),3))
        assert abs(local-target)<=6 and fft[local]/fft.max()>.40
    plugin._get_parameter(name+' Profile').raw_value = 0
    hits = []
    for i in range(16):
        x = run([cc(part,8*i),hit(key)])
        if i != 9:
            assert np.max(abs(x)) > .002
            assert all(np.max(abs(x-other)) > .002 for other in hits)
            hits.append(x)
        else:
            assert np.max(abs(x)) < .00001
    print(name, len(hits), 'different strikes and silent choke')
for trigger in range(30,35):
    phrase = run([hit(trigger)], 5)
    assert np.max(abs(phrase[160000:204000])) > .002
for retired in (35, 60):
    assert not np.any(run([hit(retired)]))
print('VST3 profile, articulation and two-bar renders passed')
