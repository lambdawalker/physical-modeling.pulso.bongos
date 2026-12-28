#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Synthesize the examples with the same engine as the plug-in.

Run scripts/test.sh first. No recordings or third-party libraries required.
"""
from array import array
from pathlib import Path
import math
import struct
import subprocess
import wave

src = Path(__file__).resolve().parents[1]
out = src.parent / 'Demos'
out.mkdir(exist_ok=True)
rate = 48000
tempo = 600000  # 100 BPM
ticks = 480


def render(events, seconds, profile=None):
    program = [src / 'build/render', str(round(seconds*rate))]
    if profile is not None:
        program += [str(profile), 'dry']
    data = ''.join(f'{round(sec*rate)} {status} {note} {v}\n'
                   for sec, status, note, v in sorted(events, key=lambda e:e[0]))
    return array('f', subprocess.check_output(program, input=data.encode()))


def audio(name, samples, mono=False):
    peak = max(map(abs, samples))
    assert math.isfinite(peak) and 0 < peak < 1
    print(name, 'seconds', len(samples)/rate/2, 'peak before normalization', round(peak, 4))
    with wave.open(str(out / (name+'.wav')), 'wb') as f:
        if mono:
            samples = array('f', ((x+y)*.5 for x,y in zip(samples[::2],samples[1::2])))
        f.setparams((1 if mono else 2, 2, rate, 0, 'NONE', ''))
        f.writeframes(array('h', (round(x*(28400/peak)) for x in samples)).tobytes())


def vlq(n):
    data = [n & 127]
    while n > 127:
        n >>= 7
        data.insert(0, (n & 127) | 128)
    return bytes(data)


def midi(name, notes, bars):
    track = bytearray(b'\x00\xff\x51\x03') + tempo.to_bytes(3, 'big')
    track += b'\x00\xff\x58\x04\x04\x02\x18\x08'
    prev = 0
    offs = [(t+42, status-16, key, 0) for t, status, key, _ in notes]
    for t, status, key, velocity in sorted(notes+offs):
        track += vlq(t-prev) + bytes([status, key, velocity])
        prev = t
    track += vlq(bars*4*ticks-prev) + b'\xff\x2f\x00'
    head = struct.pack('>4sIHHH4sI', b'MThd', 6, 0, 1, ticks, b'MTrk', len(track))
    (out / (name+'.mid')).write_bytes(head + track)


def play():
    notes = []

    def add(bar, pos, low, art, velocity, feel=0):
        part = 0 if low else 1  # Hembra first, Macho second
        t = (16*bar+pos)*120 + feel
        note = 27 if art == 0 else 28 if art == 15 else 24+art-12 if art >= 12 else 36+12*part+art
        notes.append((t, 144+part, note, velocity))

    # The weak hand alternates fingertips and thumb. Leave space for fills.
    for bar in range(6):
        for j, (art, v) in enumerate(zip([3,2,0,1,3,2,0,1],[110,62,102,73,101,59,112,67])):
            if (bar == 5 and j >= 4) or (bar == 3 and j == 7):
                continue
            if bar == 2 and j == 4:
                art = 12
            add(bar, j*2, int(j == 6), art, v + (bar%3)*2, [0,4,1,5,-2,5,-1,3][j])
    for bar, pos, low, art, vel in [(1,7,0,7,47),(2,3,0,7,49),(3,9,0,7,46),
                                     (3,14,0,15,97),(3,15,0,6,85),(4,3,1,2,60),
                                     (5,8,0,6,106),(5,9,0,15,85),(5,10,1,0,97),
                                     (5,11,0,2,76),(5,12,0,14,112),(5,15,1,0,107)]:
        add(bar,pos,low,art,vel,2)
    # Answer on the hembra for the final two bars.
    for bar in (6,7):
        for j,art in enumerate([0,2,3,4,0,5,3,4]):
            if (bar == 6 and j == 5) or (bar == 7 and j == 1):
                continue
            add(bar,j*2,1,art,[116,74,98,87,106,72,93,91][j],3*(j%2))
    add(7,15,0,1,70)
    midi('Dueto', notes, 8)
    audio('Dueto', render([(t*tempo/1e6/ticks,s,n,v) for t,s,n,v in notes], 19.2))
    pairs = array('f')
    for profile in (0,4,11,14):
        for key in (36,48):
            pairs.extend(render([(0,144,key,101)],1,profile))
    audio('Pairs',pairs)
    strokes = array('f')
    for part in range(2):
        for art in range(16):
            key = 36+part*12
            events = [(0,176+part,26,art*8),(0,144,key,108)]
            if art == 9:
                events = [(0,144,key,108),(.065,144,key+9,108)]
            strokes.extend(render(events,1,0))
    audio('Strokes',strokes,mono=True)


if __name__ == '__main__':
    play()
