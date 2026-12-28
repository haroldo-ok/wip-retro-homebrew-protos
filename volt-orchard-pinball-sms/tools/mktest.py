#!/usr/bin/env python3
"""Writes tests/*.txt (scripts for the smstest emulator) from the current build."""
import re, os
os.makedirs('tests',exist_ok=True)
sy={m[1]:int(m[2],16) for m in re.finditer(r'DEF _(\w+) 0x(\w+)',open('build/game.noi').read())}
h=dict(re.findall(r'#define O_(\w+) (\d+)',open('build/tables.h').read()))
# names used below that live inside structures: ball one, ball two (2 at the end) and the current player
BALL=dict(bx=0,by=2,vx=4,vy=6,py_=8,stuck=10,bmode=12,path_i=13,path_r=14,px_=15,lane_in=16,held_t=17)
ME=dict(score=0,ball_no=8,goal=9,goal_n=10,kick=11,extra=12,next_mode=13,luck_n=14)
ad={k:sy['b1']+v for k,v in BALL.items()}; ad.update({k+'2':sy['b2']+v for k,v in BALL.items()}); ad.update({k:sy['me']+v for k,v in ME.items()})
def fix(t): return re.sub(r'(?m)^(poke|expect|print|waituntil) (\w+)',lambda m:m[1]+' '+('0x%04X'%ad[m[2]] if m[2] in ad else m[2]),t)
def write(name,t): open('tests/%s.txt'%name,'w').write(fix(t))
best=sy['hs']+35+3             # first list entry of table 1, Normal: its top two digits
on=lambda n:'0x%04X'%(sy['obj_on']+int(h[n]))
# park the ball first (bmode 4 = no physics) so a poke never lands mid-calculation
def P(x,y,vx=0,vy=0): return 'poke bmode 4 w1\nrun 3\n'+''.join('poke %s %d %s\n'%q for q in (('vx',vx&65535,'w2'),('vy',vy&65535,'w2'),('bx',x*128,'w2'),('by',y*128,'w2'),('px_',x,'w1'),('py_',y,'w2'),('lane_in',0,'w1'),('bmode',1,'w1'),('stuck',0,'w2')))
START='symbols build/game.noi\nrun 60\nexpectvdp display 1\nexpectcolors 12\nscreenshot shots/f0.ppm\nhold 1\nrun 6\nhold none\nrun 60\nexpect state == 1 w1\nexpect bmode == 0 w1\nscreenshot shots/f1.ppm\nhold down\nrun 70\nhold none\n'
bank=''.join(P(65+16*i,250,0,-500)+'run 12\nexpect %s == 1 w1\n'%on('T%d'%i) for i in range(4))+'expect hole_lit == 1 w1\n'
barn=P(88,240,0,-500)+'waituntil bmode == 3 30 w1\n'
t=START+'waituntil launches == 1 20 w2\nwaituntil py_ < 60 200 w2\nrun 40\nscreenshot shots/f2.ppm\n'
t+='echo --- weak plunge returns to the lane\n'+P(179,380)+'waituntil bmode == 0 200 w1\nhold down\nrun 70\nhold none\nrun 30\n'
t+='echo --- left ramp, then right ramp as a combo\n'+P(39,236,0,-700)+'waituntil bmode == 2 20 w1\nexpect path_r == 0 w1\nrun 30\nscreenshot shots/f3.ppm\nwaituntil bmode == 1 200 w1\nexpect px_ < 38 w1\n'
t+=P(137,236,0,-700)+'waituntil bmode == 2 20 w1\nexpect path_r == 1 w1\nexpect combos == 1 w1\nwaituntil bmode == 1 200 w1\nexpect px_ > 138 w1\n'
t+='echo --- slow ball is not carried up the ramp\n'+P(39,232,0,-150)+'run 60\nexpect bmode != 2 w1\n'
t+='echo --- loops both ways\n'+P(14,216,0,-700)+'run 6\nexpect lane_in == 9 w1\n'+P(160,252,0,-700)+'run 4\nexpect lane_in == 4 w1\n'
t+='echo --- VOLT bank opens the barn: storm\n'+bank+barn+'waituntil storm == 1 60 w1\nrun 8\nscreenshot shots/f4.ppm\nwaituntil bmode == 1 100 w1\nrun 90\nexpect %s == 0 w1\n'%on('T0')
t+='echo --- second time: two-ball multiball, ramp jackpot\n'+bank+barn+'waituntil mb == 1 60 w1\nwaituntil bmode == 1 100 w1\nrun 33\nscreenshot shots/f5.ppm\nexpect mb == 1 w1\n'
t+=P(39,236,0,-700)+'waituntil rampn == 3 20 w2\nrun 12\nscreenshot shots/f6.ppm\nexpect mb == 1 w1\n'
t+='echo --- losing one ball keeps the other in play\n'+P(88,430,0,300)+'waituntil mb == 0 40 w1\nexpect state == 1 w1\nexpect drains == 0 w2\n'
t+='echo --- S-A-P lanes raise the multiplier\n'+''.join(P(x,46,0,200)+'run 14\n' for x in (64,88,112))+'expect mult == 2 w1\n'
t+='echo --- targets arm the kickback, kickback saves the outlane\n'+''.join(P(150,y,500,-40)+'run 14\n' for y in (286,302))+'expect kick == 1 w1\n'+P(13,320,0,100)+'waituntil kick == 0 60 w1\nwaituntil px_ > 28 120 w1\n'
t+='echo --- left targets ripen the bumpers\n'+''.join(P(26,y,-500,-40)+'run 14\n' for y in (286,302))+'expect bump_val == 10 w1\n'
t+='echo --- pause\n'+P(57,84,0,300)+'run 6\nscreenshot shots/f7.ppm\npause\nrun 10\npause\nrun 5\n'
t+='echo --- tilt\n'+P(88,280)+'tap up\nrun 4\ntap up\nrun 4\ntap up\nrun 4\ntap up\nrun 4\nexpect tilted == 1 w1\n'
t+='echo --- game over, best score kept through a power cycle\npoke save_t 0 w1\npoke extra 0 w1\npoke score 9 w1\n'+P(88,430,0,300)+'waituntil drains == 1 30 w2\nexpect storm == 0 w1\nwaituntil ball_no == 2 600 w1\npoke fruit 12 w1\npoke save_t 0 w1\n'+P(88,430,0,300)+'waituntil ball_no == 3 900 w1\npoke save_t 0 w1\n'+P(88,430,0,300)+'waituntil state == 3 900 w1\nrun 10\nexpect lag < 20 w2\nwaituntil state == 4 600 w1\nrun 5\nscreenshot shots/j0.ppm\ntap up\nrun 5\ntap 1\nrun 5\ntap 1\nrun 5\ntap 1\nrun 8\nexpect state == 5 w1\nscreenshot shots/j1.ppm\nreset\nrun 90\nexpect 0x%04X == 144 w1\nexpectvdp display 1\nexpectpace 0\nspmin\n'%best
write('playtest',t)
# ---- table 2 and the goal ladder
S2='symbols build/game.noi\nrun 60\ntap right\nrun 40\nexpect tbl == 1 w1\nscreenshot shots/h0.ppm\nhold 1\nrun 6\nhold none\nrun 60\nexpect state == 1 w1\nscreenshot shots/h1.ppm\nhold down\nrun 70\nhold none\nwaituntil py_ < 60 200 w2\nrun 40\nscreenshot shots/h2.ppm\n'
t=S2+'echo --- main railway ramp ends in the left inlane\n'+P(112,236,0,-700)+'waituntil bmode == 2 20 w1\nexpect path_r == 0 w1\nrun 24\nscreenshot shots/h3.ppm\nwaituntil bmode == 1 300 w1\nexpect px_ < 38 w1\n'
t+='echo --- summit ramp ends in the right inlane\n'+P(88,118,0,-500)+'waituntil bmode == 2 20 w1\nexpect path_r == 1 w1\nrun 20\nscreenshot shots/h4.ppm\nwaituntil bmode == 1 300 w1\nexpect px_ > 138 w1\n'
t+='echo --- upper flipper sends the ball up\n'+P(132,148,0,60)+'run 6\nhold 2\nrun 6\nexpect vy > 60000 w2\nscreenshot shots/h5.ppm\nhold none\nrun 20\n'
bank2=''.join(P(41+16*i,250,0,-500)+'run 12\nexpect %s == 1 w1\n'%on('T%d'%i) for i in range(4))+'expect hole_lit == 1 w1\n'
barn2=P(64,240,0,-500)+'waituntil bmode == 3 30 w1\n'
t+='echo --- RAIL opens the tunnel: two balls first, then the express\n'+bank2+barn2+'waituntil mb == 1 60 w1\nwaituntil bmode == 1 100 w1\nrun 33\nscreenshot shots/h6.ppm\n'+P(88,430,0,300)+'waituntil mb == 0 60 w1\nrun 90\n'
t+=bank2+barn2+'waituntil storm == 1 60 w1\nrun 20\nscreenshot shots/h7.ppm\nwaituntil bmode == 1 100 w1\nrun 5\n'
t+='echo --- fifth goal starts the finale\npoke storm_sec 1 w1\nwaituntil storm == 0 200 w1\npoke goal 4 w1\npoke goal_n 2 w1\npoke hole_lit 0 w1\n'+bank2+barn2+'waituntil finale == 1 60 w1\nexpect mb == 1 w1\nexpect storm == 1 w1\nwaituntil bmode == 1 100 w1\nrun 60\nscreenshot shots/h8.ppm\n'
t+='echo --- a lost ball is replaced while the finale runs\n'+P(88,430,0,300)+'waituntil mb == 0 60 w1\nexpect state == 1 w1\nwaituntil mb == 1 200 w1\npoke storm_sec 1 w1\nwaituntil finales == 1 200 w1\nexpect finale == 0 w1\nexpect goal == 0 w1\nrun 5\nscreenshot shots/h9.ppm\nexpectpace 0\n'
write('table2',t)
# difficulty menu
t='symbols build/game.noi\nrun 60\ntap up\nrun 10\nexpect diff == 0 w1\nscreenshot shots/i0.ppm\nhold 1\nrun 6\nhold none\nrun 60\nexpect balls == 5 w1\nexpect kick == 1 w1\nexpect grav == 7 w1\nreset\nrun 60\nexpect diff == 1 w1\ntap down\nrun 10\nexpect diff == 2 w1\nhold 1\nrun 6\nhold none\nrun 60\nexpect balls == 3 w1\nexpect grav == 9 w1\nexpectpace 0\n'
write('menu',t)
# ---- table 3
S3='symbols build/game.noi\nrun 60\ntap right\nrun 40\ntap right\nrun 40\nexpect tbl == 2 w1\nscreenshot shots/k0.ppm\nhold 1\nrun 6\nhold none\nrun 60\nscreenshot shots/k1.ppm\nhold down\nrun 70\nhold none\nwaituntil py_ < 60 200 w2\nrun 40\nscreenshot shots/k2.ppm\n'
t=S3+'echo --- ribbon ramp ends in the right inlane\n'+P(88,236,0,-700)+'waituntil bmode == 2 20 w1\nexpect path_r == 0 w1\nrun 24\nscreenshot shots/k3.ppm\nwaituntil bmode == 1 300 w1\nexpect px_ > 138 w1\n'
t+='echo --- gazebo ramp ends in the left inlane\n'+P(96,118,0,-500)+'waituntil bmode == 2 20 w1\nexpect path_r == 1 w1\nwaituntil bmode == 1 300 w1\nexpect px_ < 38 w1\n'
t+='echo --- upper flipper is on the left button\n'+P(44,148,0,60)+'run 6\nhold left\nrun 6\nexpect vy > 60000 w2\nscreenshot shots/k4.ppm\nhold none\nrun 20\n'
bank3=''.join(P(x,250,0,-500)+'run 12\nexpect %s == 1 w1\n'%on('T%d'%i) for i,x in enumerate((41,57,121,137)))+'expect hole_lit == 1 w1\n'
barn3=P(124,240,0,-500)+'waituntil bmode == 3 30 w1\n'
t+='echo --- GLOW lights the stall: rush, then twins\n'+bank3+barn3+'waituntil storm == 1 60 w1\nrun 20\nscreenshot shots/k5.ppm\nwaituntil bmode == 1 100 w1\nrun 90\n'+bank3+barn3+'waituntil mb == 1 60 w1\nwaituntil bmode == 1 100 w1\nrun 33\n'+P(88,430,0,300)+'waituntil mb == 0 60 w1\nrun 90\n'
t+='echo --- finale: 25 hits, then the stall wins it\npoke storm_sec 1 w1\nwaituntil storm == 0 200 w1\npoke goal 4 w1\npoke goal_n 1 w1\npoke hole_lit 0 w1\n'+bank3+'poke hole_lit 0 w1\n'+barn3+'waituntil finale == 1 60 w1\nexpect mb == 1 w1\nwaituntil bmode == 1 100 w1\npoke fin_n 24 w1\n'+P(88,236,0,-700)+'waituntil fin_n == 25 30 w1\nrun 20\nscreenshot shots/k6.ppm\nwaituntil bmode == 1 300 w1\n'+P(124,220,0,-300)+'waituntil fin_wins == 1 90 w1\nexpect finale == 0 w1\nrun 8\nscreenshot shots/k7.ppm\nexpectpace 0\n'
write('table3',t)
# ---- table 1's finale needs each shot once; losing one ball brings another
t=START+'waituntil launches == 1 20 w2\nrun 60\npoke goal 4 w1\npoke goal_n 1 w1\n'+bank+'poke hole_lit 0 w1\n'+barn+'waituntil finale == 1 60 w1\nexpect fin_n == 0 w1\nwaituntil bmode == 1 100 w1\n'
t+=P(39,236,0,-700)+'waituntil fin_n == 1 30 w1\n'+P(39,236,0,-700)+'run 20\nexpect fin_n == 1 w1\n'+P(137,236,0,-700)+'waituntil fin_n == 2 30 w1\n'+P(14,216,0,-700)+'waituntil fin_n == 3 30 w1\n'+P(160,252,0,-700)+'waituntil fin_n == 4 30 w1\nscreenshot shots/l0.ppm\n'
t+='echo --- time runs out this time\npoke storm_sec 1 w1\nwaituntil finales == 1 100 w1\nexpect fin_wins == 0 w1\nexpect finale == 0 w1\n'
write('finale',t)
# ---- two players take turns, keep their own score and goal, and both can enter initials
dr=lambda:'poke save_t 0 w1\n'+P(88,430,0,300)
t='symbols build/game.noi\nrun 60\nhold 2\nrun 6\nhold none\nrun 60\nexpect players == 2 w1\nexpect cur == 0 w1\npoke score 6 w1\npoke goal 3 w1\nhold down\nrun 70\nhold none\nrun 20\n'+dr()+'waituntil cur == 1 600 w1\nrun 10\nexpect ball_no == 1 w1\nexpect goal == 0 w1\nexpect score == 0 w1\nscreenshot shots/n0.ppm\npoke score 7 w1\nhold down\nrun 70\nhold none\nrun 20\n'+dr()
t+='waituntil cur == 0 600 w1\nrun 5\nexpect ball_no == 2 w1\nexpect goal == 3 w1\nexpect score == 6 w1\n'
for c in (1,0,1): t+=dr()+'waituntil cur == %d 900 w1\nrun 5\n'%c
t+='expect ball_no == 3 w1\n'+dr()+'waituntil state == 3 900 w1\nrun 20\nscreenshot shots/n1.ppm\nwaituntil state == 4 600 w1\nexpect cur == 0 w1\nrun 5\ntap up\nrun 5\nscreenshot shots/n2.ppm\ntap 1\nrun 5\ntap 1\nrun 5\ntap 1\nrun 10\nexpect state == 4 w1\nexpect cur == 1 w1\ntap 1\nrun 5\ntap 1\nrun 5\ntap 1\nrun 10\nexpect state == 5 w1\nscreenshot shots/n3.ppm\nwaituntil state == 0 500 w1\nexpectpace 0\n'
write('players',t)
# ---- special modes: a falling prize, orders, a jar to bank; tournament luck; nudges; help and tour
def begin(tb,diff=0): return 'symbols build/game.noi\nrun 60\n'+'tap right\nrun 40\n'*tb+'tap down\nrun 8\n'*diff+'hold 1\nrun 6\nhold none\nrun 60\nhold down\nrun 70\nhold none\nrun 30\npoke goal 0 w1\n'
t=begin(1)+'echo --- Frost Line: hurry\npoke next_mode 0 w1\n'+bank2+barn2+'waituntil storm == 1 60 w1\nexpect mode_k > 190 w2\nrun 140\nexpect mode_k < 195 w2\nscreenshot shots/q0.ppm\n'+P(112,236,0,-700)+'waituntil mode_n == 1 30 w1\nexpect mode_k == 250 w2\nrun 5\nscreenshot shots/q1.ppm\n'
write('mode2',t)
t=begin(2)+'echo --- Lantern Row: orders in turn\npoke next_mode 0 w1\n'+bank3+barn3+'waituntil storm == 1 60 w1\nexpect mode_i == 0 w1\nwaituntil bmode == 1 100 w1\n'+P(14,216,0,-700)+'run 8\nexpect mode_i == 0 w1\n'+P(88,236,0,-700)+'waituntil mode_i == 1 30 w1\nrun 170\nscreenshot shots/q2.ppm\n'+P(14,216,0,-700)+'waituntil mode_i == 2 30 w1\nexpect mode_n == 2 w1\n'
write('mode3',t)
bank4=''.join(P(65+16*i,250,0,-500)+'run 12\nexpect %s == 1 w1\n'%on('T%d'%i) for i in range(4))+'expect hole_lit == 1 w1\n'
dock=P(88,160,0,100)+'waituntil bmode == 3 40 w1\n'
t=begin(3)+'expect tbl == 3 w1\nscreenshot shots/u0.ppm\necho --- skyways cross to the other side\n'+P(39,236,0,-700)+'waituntil bmode == 2 20 w1\nrun 14\nscreenshot shots/u1.ppm\nwaituntil bmode == 1 300 w1\nexpect px_ > 138 w1\n'+P(137,236,0,-700)+'waituntil bmode == 2 20 w1\nwaituntil bmode == 1 300 w1\nexpect px_ < 38 w1\n'
t+='echo --- the dock is entered from above: tailwind fills and cashes\npoke goal 0 w1\npoke goal_n 0 w1\n'+bank4+dock+'waituntil storm == 1 60 w1\nrun 15\nscreenshot shots/u2.ppm\nwaituntil bmode == 1 100 w1\nexpect py_ > 235 w2\n'+P(57,80,0,300)+'run 40\nexpect mode_k > 4 w2\n'+P(39,236,0,-700)+'waituntil mode_k == 0 30 w2\nrun 20\nscreenshot shots/u3.ppm\n'
write('table4',t)
t=begin(0,2)+'expect diff == 3 w1\nexpect balls == 3 w1\nexpect luck_n == 1 w1\necho --- no extra ball in a tournament\npoke ramps 2 w1\n'+P(39,236,0,-700)+'waituntil xtra_given == 1 30 w1\nexpect extra == 0 w1\nwaituntil bmode == 1 200 w1\n'
t+='echo --- nudges: straight, left, right\n'+P(88,300)+'tap up\nrun 8\nexpect vx < 60 w2\n'+P(88,300)+'hold up+right\nrun 3\nhold none\nexpect vx > 100 w2\nexpect vx < 400 w2\nexpect fr_pos == 0 w1\n'+P(88,300)+'hold up+left\nrun 3\nhold none\nexpect vx > 60000 w2\nexpect fl_pos == 0 w1\n'
write('tourney',t)
t='symbols build/game.noi\nrun 60\npause\nrun 10\nexpect state == 6 w1\nscreenshot shots/r0.ppm\ntap 1\nrun 8\nscreenshot shots/r1.ppm\ntap 1\nrun 8\nscreenshot shots/r2.ppm\ntap 1\nrun 100\nexpect state == 7 w1\nscreenshot shots/r3.ppm\n'+'tap 1\nrun 90\n'*4+'screenshot shots/r4.ppm\nexpect page == 4 w1\ntap 1\nrun 90\nscreenshot shots/r5.ppm\npause\nrun 40\nexpect state == 0 w1\nhold 1\nrun 6\nhold none\nrun 60\nexpect state == 1 w1\nexpect bmode == 0 w1\nexpectpace 0\n'
write('help',t)
t='symbols build/game.noi\n'
for i in range(240): t+='run 1000\n'+('screenshot shots/g%02d.ppm\n'%i if i%20==3 else '')
t+=''.join('print %s\n'%v for v in 'drains w2|launches w2|stucks w2|lag w2|state w1|mbs w2|storms w2|rampn w2|barns w2|goals_done w1|finales w1|fin_wins w1|tbl w1'.split('|')+['0x%04X w2'%(sy[k]+2*q) for k in ('lost','secs') for q in range(4)])+'expect stucks < 6 w2\nexpectpace 0\n'
write('soak',t)
# multiball soak: keep the barn lit for hail so the demo player gets it often
t='symbols build/game.noi\n'
for i in range(180): t+='run 500\npoke hole_lit 1 w1\npoke next_mode 1 w1\n'+('screenshot shots/m%03d.ppm\n'%i if i%15==9 else '')
t+=''.join('print %s\n'%v for v in 'drains w2|stucks w2|lag w2|mbs w2|barns w2|rampn w2'.split('|'))+'expect mbs > 5 w2\nexpect stucks < 4 w2\nexpectpace 0\n'
write('multiball',t)
