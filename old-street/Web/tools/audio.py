"""Transcode this game's own 48 kHz original tracks and effects for browser playback."""
from pathlib import Path
import re, subprocess,struct,wave
root=Path(__file__).resolve().parents[2]
output=root/"Web/dist/audio"
scratch=root/".work/weblab/audio"
for p in (output,scratch):p.mkdir(exist_ok=True,parents=True)
m=(root/'Game/Mixer.hpp').read_text().split('for(const char *name:')[1].split('tracks[i++]')[0]
names=re.findall(r'"(\w+)"',m)
assert len(names)==52
groups=[[0,1,2,3,4,5,6,7,8,9,15,18,21,23,25,26,27,28,29,40,43],[42,50,51],[45],[44,46,48,49],[47]]
groups.insert(2,[i for i in range(42) if all(i not in g for g in groups)])
assert sorted(i for g in groups for i in g)==list(range(52))
for k,group in enumerate(groups):
    dst=output/f"{k}.bin"
    with dst.open('wb') as fh:
        for i in group:
            src=root/"Assets/Audio"/(names[i]+'.wav')
            with wave.open(str(src)) as track:
                frames=track.getnframes()
                assert track.getframerate()==48000 and track.getnchannels()==2
            mp3=scratch/(names[i]+'.mp3')
            if not mp3.exists() or mp3.stat().st_mtime<src.stat().st_mtime:
                subprocess.run(['ffmpeg','-y','-hide_banner','-loglevel','error','-i',str(src),'-map_metadata','-1','-c:a','libmp3lame','-b:a','160k' if i in (45,47) else '128k','-threads','1',str(mp3)],check=True)
            data=mp3.read_bytes()
            fh.write(struct.pack('<III',i,frames,len(data)));fh.write(data)
    print(k,dst.stat().st_size,flush=True)
