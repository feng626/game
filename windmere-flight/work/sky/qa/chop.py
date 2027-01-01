import wave, array, math
inp=wave.open("qa/foley.wav")
rate=inp.getframerate()
buff=array.array('h',inp.readframes(inp.getnframes()))
out=array.array('h')
i=lambda s:round(s*rate)*2
def cut(a,b,g):
 return [x*10**(g/20) for x in buff[i(a):i(b)]]
def push(frames):
 print(len(frames)/2/rate,max(map(abs,frames),default=0))
 out.extend(max(-32760,min(32760,int(v))) for v in frames)
def pad(sec):
 out.extend([0]*i(sec))
run=cut(1.72,14.92,18)
end=cut(.92,1.72,18)
for j,x in enumerate(end):
 ang=(j//2)/(len(end)//2)*math.pi*.5
 n=len(run)-len(end)+j
 run[n]=math.cos(ang)*run[n]+math.sin(ang)*x
push(run)
pad(.8)
air=cut(16.23,19.23,7)
for n in range(i(.06)):air[n]*=n/i(.06)
push(air)
pad(.5)
push(cut(20.45,23.45,18))
pad(.5)
push(cut(25.26,27.66,33))
with wave.open('qa/trim.wav','w') as w:
 w.setparams(inp.getparams())
 w.writeframes(out.tobytes())
