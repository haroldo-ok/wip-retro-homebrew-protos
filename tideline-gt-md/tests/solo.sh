#!/bin/sh
# loudness of every part of a tune on its own: tests/solo.sh <tune 0..5>
export PATH=/opt/bin:$PATH GDK=${GDK:-/opt/sgdk}
for p in lead echo harm bass chord psg drums ""; do SOLO=$p python3 tools/snd.py >/dev/null; make EXTRA_FLAGS="-DMUSICTEST=$1" 2>&1 | grep rror; touch src/screens.c
WAV=gen/solo.wav sh tests/run.sh m 5400 "" >/dev/null; printf "%-6s " "${p:-ALL}"; python3 - <<'P'
import wave,numpy as np
w=wave.open('gen/solo.wav');x=np.frombuffer(w.readframes(w.getnframes()),np.int16).reshape(-1,2)/32768.;m=x.mean(1)[44100*3:];n=4410;e=np.array([np.sqrt((m[i:i+n]**2).mean()) for i in range(0,len(m)-n,n)]);a=e[e>.002]
print('rms while sounding %.1f dB  loudest %.1f dB  peak %.2f'%(20*np.log10(np.sqrt((a**2).mean())+1e-9) if len(a) else -99,20*np.log10(e.max()+1e-9),np.abs(x).max()))
P
done
