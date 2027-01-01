import wave, array, sys, math
w=wave.open(sys.argv[1])
print(w.getparams())
for i in range(math.ceil(w.getnframes()/w.getframerate())):
 def rms():
   a=array.array('h', w.readframes(w.getframerate()//4))
   return int((sum(s*s for s in a)/max(len(a),1))**.5)
 print(i,*[rms() for j in range(4)])
