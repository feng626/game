"""Build stereo loops and point effects from the original Sound production reels."""
import math
import wave
from array import array
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sounds = root / 'Tools' / 'Sound'
assets = root / 'Assets' / 'Audio'
rate = 48000


def material(reel, clip, first, last, amplitude, overlap=0., attack=.005, tail=.095):
    with wave.open(str(next(sounds.glob(f'*-{reel}s-*.wav'))), 'rb') as track:
        track.setpos(round(first * rate))
        samples = array('h', track.readframes(round((last-first)*rate)))
    if overlap:
        n = 2 * round(overlap * rate)
        for k in range(0, n, 2):
            a = k / (n - 2) * math.pi / 2
            for channel in range(2):
                i = k + channel
                samples[i] = round(max(-32767, min(32767,
                    samples[i-n]*math.cos(a) + samples[i]*math.sin(a))))
        del samples[-n:]
    else:
        for n, back in ((round(attack * rate)*2, False), (round(tail * rate)*2, True)):
            for k in range(n):
                i = -k-1 if back else k
                samples[i] = round(samples[i] * (k // 2) / (n / 2))
    scale = amplitude * 32767 / max(1, max(samples), -min(samples))
    export = array('h', (round(k*scale) for k in samples))
    with wave.open(str(assets / (clip+'.wav')), 'wb') as track:
        track.setparams((2, 2, rate, 0, 'NONE', 'not compressed'))
        track.writeframes(export)


material(37.9, 'orchard', .45, 17.24, .119, overlap=1.48)
material(37.9, 'night', 18.64, 37.46, .087, overlap=1.92)
material(21.4, 'shear', .03, 1.19, .41, tail=.168)
material(21.4, 'sluice', 2.39, 5.25, .47, tail=.58)
material(21.4, 'humming', 5.66, 7.43, .19, tail=.37)
material(21.4, 'wing', 8.01, 9.87, .37, tail=.24)
material(21.4, 'lantern', 10.35, 12.32, .422, tail=.36)
material(21.4, 'fireflower', 12.96, 16.66, .51, tail=.52)
material(21.4, 'axle', 17.32, 18.97, .34, tail=.226)
material(21.4, 'fallfruit', 19.45, 21.26, .38, tail=.24)


def repair_shop():
    material(32.8, 'cabinet', .26, 9.39, .087, overlap=.974)
    material(32.8, 'deskfan', 10.63, 19.49, .104, overlap=1.12)
    material(32.8, 'drawer', 20.28, 21.99, .456, tail=.221)
    material(32.8, 'marbles', 22.49, 24.86, .422, tail=.344)
    material(32.8, 'search', 25.38, 26.94, .347, tail=.174)
    material(32.8, 'tear', 27.25, 29.5, .472, tail=.281)
    material(32.8, 'punch', 29.96, 32.6, .427, tail=.268)


repair_shop()
