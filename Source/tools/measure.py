#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["av>=14", "numpy>=1.26,<3", "scipy>=1.11,<2"]
# ///
"""Measure open tones from the built engine. Requires NumPy and SciPy.

Optional file arguments measure isolated attacks in a local audio file with PyAV.
The source files stay on disk. No audio is copied into the project.
"""
from pathlib import Path
import subprocess
import sys
import numpy as np
from scipy.signal import find_peaks


def engine(profile, part):
    exe = Path(__file__).resolve().parents[1] / 'build/render'
    command = [exe, '38000', str(profile), 'dry', str(profile if part == 2 else 0)]
    out = subprocess.check_output(command, input=f'0 144 {36+part*12} 101\n'.encode())
    x = np.frombuffer(out, '<f4')[::2]
    db = 10*np.log10(np.mean(x[:480*25].reshape(-1,480)**2, axis=1)+1e-14)
    slope = np.polyfit(np.arange(2,len(db))*.01,db[2:],1)[0]
    spectrum = abs(np.fft.rfft(x[:6250]*np.hanning(6250),48000))
    return spectrum.argmax(), -60/slope


def dominant(segment):
    magnitude = abs(np.fft.rfft(segment*np.hanning(len(segment)),24000))
    peaks = find_peaks(magnitude[125:2800],distance=23)[0]+125
    if len(peaks)<5:
        return []
    return sorted(peaks,key=lambda k:-magnitude[k])[:5]


def hits(y):
    # At 24 kHz use 15 ms windows advancing 4 ms at a time.
    if len(y)<800:
        return
    a = np.lib.stride_tricks.sliding_window_view(y,360)[::96]
    m = np.sqrt(np.abs(np.fft.rfft(a*np.hanning(360))))
    novelty = np.maximum(0,m[2:]-m[:-2]).sum(1)
    loc = find_peaks(novelty,distance=13,prominence=np.percentile(novelty,90)*.53)[0]+2
    threshold = np.quantile(abs(y[::96]),.99)*.14
    for i,j in zip(loc,np.r_[loc[1:],len(a)]):
        if j-i<18:
            continue
        x = y[i*96:min(i*96+7680,j*96-192)]
        if max(abs(x))<threshold:
            continue
        z = x[288:3500]
        peaks = dominant(z)
        early,late = dominant(x[:1200]),dominant(z[len(z)//2:])
        if not peaks or not early or not late or peaks[0]>1700:
            continue
        db = 10*np.log10(np.mean(x[:len(x)//192*192].reshape(-1,192)**2,axis=1)+1e-14)
        t = np.arange(2,len(db))*.008
        slope,b = np.polyfit(t,db[2:],1)
        fit = -900<slope<-55 and j-i>26 and np.std(db[2:]-t*slope-b)<4.8
        yield i*.004,peaks[0],peaks[1],-60/slope if fit else None


def reference(path):
    import av
    resampler = av.AudioResampler(format='fltp',layout='mono',rate=24000)
    with av.open(path) as src:
        mono = np.concatenate([part.to_ndarray().ravel() for frame in src.decode(audio=0)
                               for part in resampler.resample(frame)])
    import csv
    writer = csv.writer(sys.stdout)
    writer.writerow(['file','onset_s','peak_hz','second_peak_hz','extrapolated_t60_s'])
    for t,f,other,decay in hits(mono):
        writer.writerow([Path(path).name,round(t,3),f,other,round(decay,3) if decay else ''])


if __name__ == '__main__':
    if len(sys.argv)>1:
        for path in sys.argv[1:]:
            reference(path)
    else:
        print('part,profile,target_hz,render_hz,render_t60_s')
        targets = [[757,758,516,595,655,692,729,797,331,632,730,614,820,803,843,594],
                   [298,299,265,351,351,284,305,289,299,289,304,456,428,431,314,353],
                   [518,452,679,374,489,577]]
        for part, values in enumerate(targets):
            for i,f in enumerate(values):
                peak,decay = engine(i,part)
                print(f'{part},{i},{f},{peak},{decay:.3f}')
                assert abs(peak-f)<=3 and .14<decay<1.6
