# the leaf's fall: a thin plate in life's measure (metres, seconds, kg), quasi-steady forces after Li et al. 2022 / arXiv 2408.08864,
# made for a plate of small span; written out sixty times as large and sqrt(60) times as slow. With a second name also the leaf over the mill's pond, 1.8
# times as large and sqrt(1.8) as slow: uv run --no-project python leaf-fall.py leaf-fall.onda leaf-mill.onda
import math, sys
G=9.81; RHO=1.2; SC=60.0; TM=math.sqrt(60.0)
def add(a,b): return (a[0]+b[0],a[1]+b[1],a[2]+b[2])
def sub(a,b): return (a[0]-b[0],a[1]-b[1],a[2]-b[2])
def mul(a,k): return (a[0]*k,a[1]*k,a[2]*k)
def dot(a,b): return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def ln(a): return math.sqrt(dot(a,a))
def norm(a):
    l=ln(a); return mul(a,1/l) if l>1e-12 else a
shape=[(0,.001),(.035,.010),(.08,.030),(.15,.088),(.26,.190),(.40,.256),(.54,.268),(.68,.240),(.82,.172),(.93,.082),(1,.010)]
def half(s):
    for (a,b),(c,d) in zip(shape,shape[1:]):
        if s<=c: return b+(d-b)*(s-a)/(c-a)
    return .01
LEN=.088
START=[(-.36,.17,.84),.30]
def run(H=0., thread=.085, cl1=3.4, cl2=.95, cd0=.10, cd1=3.4, cdn=1.35, cr=1.0, gm=.075, stalk=2.2e-5, wind=(.0,0,.0), dt=1/9000., out=30, end=2.0, curl=.05, twist=0.0, water=262.02, flies=None):
    # elements: 11 along, 4 across -> own points for water and rolling drag
    els=[]
    n=11
    for i in range(n):
        s=(i+.5)/n; h=half(s)
        for x in (-.75,-.25,.25,.75):
            els.append(((s-.5)*LEN, x*h*LEN, (LEN/n)*(h*LEN/2)*1.0))
    A=sum(e[2] for e in els); m=gm*A+stalk
    cs=sum(e[0]*e[2] for e in els)/A          # middle of the blade
    st=(LEN*.5+.30*LEN*.5)                      # the stalk's middle
    cm=(gm*A*cs+stalk*st)/m
    I1=sum(gm*e[2]*e[1]**2 for e in els)+1e-10
    I2=sum(gm*e[2]*(e[0]-cm)**2 for e in els)+stalk*((st-cm)**2+(.3*LEN)**2/12)
    I3=I1+I2
    cb=2*sum(half((i+.5)/n) for i in range(n))/n*LEN   # mean width
    ma=RHO*math.pi/4*cb*A*.72
    J1=I1+ma*cb*cb/12*.9; J2=I2+ma*LEN*LEN/12*.8; J3=I3
    # start: as it hangs in the film
    e1=norm(START[0]); f=(.62,.72,.26); e3=norm(sub(f,mul(e1,dot(f,e1)))); e2=cross(e1,e3)
    tip=(0,(265+H+START[1])/SC,2.4/SC); org=(0,0,0)
    c=add(tip,mul(e1,LEN*.5+cm)); foot=add(tip,mul(e1,LEN*1.30))     # where the stalk's end is held
    v=(0,0,0); w=(0,0,0)      # w in the world
    t=0; rows=[]; free_at=None; touch=None; wy=water/SC; nxt=0
    held=flies is None
    if flies:                                   # it does not hang: (middle, way, face, speed) in the film's measure; wind is then a function of second and place
        c=mul(flies[0],1/SC); e1=norm(flies[1]); e3=norm(sub(flies[2],mul(e1,dot(flies[2],e1)))); e2=cross(e1,e3); v=mul(flies[3],1/TM); free_at=0
    first=(e1,e3)
    fa=.5; bend=0.; bendv=0.
    while t<end:
        F=(0,-m*G,0); T=(0,0,0)
        rel=sub(v,wind(t*TM,mul(c,SC)) if flies else wind)
        rb=mul(e1,cs-cm)
        vb=add(rel,cross(w,rb))
        v1,v2,v3=dot(vb,e1),dot(vb,e2),dot(vb,e3); vp=math.hypot(v1,v2); sp=math.sqrt(vp*vp+v3*v3)
        wet=0
        if sp>1e-6:
            al=math.atan2(abs(v3),vp)
            ff=.5*(1-math.tanh((al-math.radians(14))/math.radians(6)))
            CL=ff*cl1*math.sin(al)+(1-ff)*cl2*math.sin(2*al); CD=ff*(cd0+cd1*math.sin(al)**2)+(1-ff)*(cd0*.6+cdn*math.sin(al)**2)
            q=.5*RHO*A*sp
            d=norm((v1,v2,0)) if vp>1e-9 else (0,0,0); sg=1 if v3>0 else -1
            # in the frame: along the flow in the plate (u) and across it (n)
            fu=-q*CD*vp+q*CL*abs(v3); fn=-sg*(q*CD*abs(v3)+q*CL*vp)
            ch=1/math.sqrt((d[0]/LEN)**2+(d[1]/(cb*1.15))**2) if vp>1e-9 else 0
            cp=(ff*(.30-3.5*al*al)+(1-ff)*.20*(1-al/(math.pi/2)))*ch
            fw=add(add(mul(e1,fu*d[0]),mul(e2,fu*d[1])),mul(e3,fn)); F=add(F,fw)
            r=add(rb,add(mul(e1,cp*d[0]),mul(e2,cp*d[1]))); T=add(T,cross(r,fw))
            # lift by turning
            w1,w2=dot(w,e1),dot(w,e2)
            wx=add(mul(e1,w1),mul(e2,w2)); lr=mul(cross(wx,vb),-RHO*A*cb*cr*.5*-1); F=add(F,lr); 
        # turning drags, element by element; and its bent form steadies it
        for (a,b,da) in els:
            r=add(mul(e1,a-cm),mul(e2,b)); vt=dot(cross(w,r),e3); vv=vt*(abs(vt)+.35*sp)
            T=add(T,cross(r,mul(e3,-.5*RHO*cdn*1.35*da*vv)))
        # curl: a hollow blade falls more steadily with its hollow side up... the drag's place lies above the middle
        T=add(T,cross(mul(e3,curl*cb),mul(norm(vb),-.5*RHO*A*sp*sp*cdn)))
        T=add(T,mul(e1,twist*.5*RHO*A*sp*sp*cb))
        if held:
            r=mul(e1,LEN*.80-cm); p=add(c,r); vh=add(v,cross(w,r))
            fh=add(mul(sub(foot,p),60*m*G/.002),mul(vh,-2*math.sqrt(60*m*G/.002*m)*.6)); F=add(F,fh); T=add(T,cross(r,fh))
            # fibres that still hold: a bending spring that gives way
            g_=clamp_at(t)
            err=add(cross(e1,first[0]),mul(cross(e3,first[1]),.6))
            T=add(T,add(mul(err,g_),mul(w,-2*math.sqrt(max(g_,0)*J2)*.18-1.0e-8)))
            if t>=thread: held=False; free_at=t
        # its blade gives way to the air: one mode, 9 a second in life
        L_=dot(F,e3)/(m*G)+e3[1] if not held else 0.
        om=2*math.pi*9; bendv+=dt*(om*om*(L_-bend)-2*.28*om*bendv); bend+=dt*bendv
        # water
        vc=0
        for (a,b,da) in els:
            r=add(mul(e1,a-cm),add(mul(e2,b),mul(e3,.10*abs(b)+.10*LEN*0)))
            y=c[1]+r[1]-wy
            if y<0.0012:
                wet+=1; vp_=add(v,cross(w,r)); dep=min(.0006-y,.004)
                fy=1000*G*da*dep*.6-1000*da*.0065*vp_[1]*8
                fh=mul((vp_[0],0,vp_[2]),-1000*da*.0065*2.2)
                q_=(fh[0],fy,fh[2]); F=add(F,q_); T=add(T,cross(r,q_))
        if wet and touch is None: touch=t
        # added mass only across the plate
        a3=dot(F,e3); acc=add(mul(F,1/m),mul(e3,a3*(1/(m+ma*(1 if not wet else 6))-1/m)))
        v=add(v,mul(acc,dt)); c=add(c,mul(v,dt))
        T1,T2,T3=dot(T,e1),dot(T,e2),dot(T,e3); w1,w2,w3=dot(w,e1),dot(w,e2),dot(w,e3)
        k=1 if not wet else 1+wet/8.
        w1+=dt*(T1-(J3-J2)*w2*w3)/(J1*k); w2+=dt*(T2-(J1-J3)*w3*w1)/(J2*k); w3+=dt*(T3-(J2-J1)*w1*w2)/J3
        w3*=1-dt*2.5
        w=add(add(mul(e1,w1),mul(e2,w2)),mul(e3,w3))
        e1=norm(add(e1,mul(cross(w,e1),dt))); e3=add(e3,mul(cross(w,e3),dt)); e3=norm(sub(e3,mul(e1,dot(e1,e3)))); e2=cross(e1,e3)
        if t>=nxt:
            mid=add(c,mul(e1,-cm)); load=dot(acc,e3)
            rows.append((t*TM,mul(mid,SC),e1,e3,mul(v,TM),ln(w)/TM/math.radians(1), bend,wet))
            # out pictures a film second
            nxt=len(rows)/out/TM
        t+=dt
    return rows,free_at*TM,touch*TM if touch else None
def clamp_at(t):
    # Nm a radian: firm, cracks, holds a little, gives
    T=t*TM
    return CL_(T)
CL_=lambda T: STIFF[0] if T<STIFF[1] else STIFF[2] if T<STIFF[3] else STIFF[4]
STIFF=[2.6e-4,.55,.7e-4,9,0]

STIFF[:]=[9e-4,.9,.5e-4,9,0]      # Nm a radian: stalk stiffness after the crack, softening at 0.9 s
r,fr,to=run(H=10,thread=1.02/TM,out=24,end=5.4/TM,wind=(-.15,0,.3),twist=.03)
r=r[:126]
o=open(sys.argv[1],'w')
o.write('''// leaf-fall.onda: how the leaf falls, worked out once by the laws of a thin plate and kept here as a table, 24 rows a second from the crack
// of its stalk (leaf_lets_go) on. The plate: 8.8 cm long, 75 g a square metre, with a stalk of 22 mg that draws its middle back; drag 1.35 across
// and .10 along, lift that breaks down at 14 degrees, its place wandering from the front edge to the middle, lift by turning (after Li and others 2022,
// for a falling plate), the air's mass, an air that goes .15 and .3 m/s. Then sixty times as large and sqrt(60) times as slow as in life.
// 0 to .90 s: it hangs by what is left of its stalk and swings; 1.02 s: that tears; %.2f s: an edge meets the water.
// Made by leaf-fall.py; to change it, change the numbers there: a hand sees only what it does to one picture.
'''%to)
n=lambda v,k: '('+', '.join(('%.*f'%(k,a)).rstrip('0').rstrip('.') if abs(a)>=.5*10**-k else '0' for a in v)+')'
def lst(name,rows,note):
    o.write('// '+note+'\nlet %s: [vec3] = [\n'%name)
    for i in range(0,len(rows),6): o.write('  '+', '.join(rows[i:i+6])+(',' if i+6<len(rows) else '')+'\n')
    o.write(']\n')
lst('fall_middle',[n((a[1][0],a[1][1]-262.02,a[1][2]),3) for a in r],'its middle: x, metres above the spring, z')
lst('fall_way',[n(a[2],3) for a in r],'from the tip to the stalk')
lst('fall_face',[n(a[3],3) for a in r],'where its face looks')
o.write('// how far the air bends it, 1: as much as its own weight would\nlet fall_bend: [float] = [\n  '+', '.join('%.2f'%a[6] for a in r)+'\n]\n')
o.close(); print(fr,to,len(r))

# ---- over the mill's pond: it leaves the end of the channel, the air lifts it over wheel and wall, then it comes down, 28 m farther on
if len(sys.argv)>2:
    SC=1.8; TM=math.sqrt(SC)
    P={'w': 6.217410335975626, 'a': 2.818517297549552, 'b': 1.8975574604084968, 'up': 3.2137403599684946, 'up2': 0.6270543696117681, 's2': 2.671406095018121, 'd': 0.5006204431158865, 'wx': -0.03396111078396835, 'fz': 0.2061941733245395, 'tw': -0.0055304789967635555, 'curl': 0.16256717843832563, 'stalk': 3.334656035704989e-05}
    def air(s,c):                                 # metres a second. It blows up the valley in slow gusts, upwards behind the wall, and slower near the water
        h=max(c[1]-44.1,.02); low=min(1,.55+.25*math.log(1+h*3)/math.log(4)); k=P['w']*(1+.2*math.sin(1.9*s+P['a']))*min(1,(s+.15)/.5)*low
        up=P['up']*math.exp(-((s-.6)/.6)**2)+P['up2']*math.exp(-((s-P['s2'])/.5)**2); side=.5*math.sin(1.3*s+P['b']); d=P['d']
        return tuple(q/TM for q in (-math.sin(d)*k+math.cos(d)*side,up,-math.cos(d)*k-math.sin(d)*side))
    r,fr,to=run(flies=((-24.75,47.70,1108.55),(P['wx'],.1,.6),(.2,1,P['fz']),(-1.5,0,.6)),wind=air,water=44.1,twist=P['tw'],curl=P['curl'],stalk=P['stalk'],dt=1/2000.,out=24,end=7.0/TM)
    r=r[:int(to*24)+2]                            # until an edge is in the water: the pond takes over (leaf_blown in mill.onda)
    o=open(sys.argv[2],'w')
    o.write('''// leaf-mill.onda: how the leaf comes down over the mill's pond: the same plate as in leaf-fall.onda in moving air, 24 rows a second from leaf_spills on.
// It is 1.8 times as large as in life and falls sqrt(1.8) times as fast. An air of %.1f m/s goes up the valley, slower near the water; behind wheel and wall
// it rises. %.2f s: an edge meets the water. Made by leaf-fall.py
'''%(P['w'],to))
    lst('blow_middle',[n((a[1][0],a[1][1]-44.1,a[1][2]),3) for a in r],'its middle: x, metres above the pond, z')
    lst('blow_way',[n(a[2],3) for a in r],'from the tip to the stalk'); lst('blow_face',[n(a[3],3) for a in r],'where its face looks')
    o.write('// how far the air bends it\nlet blow_bend: [float] = [\n  '+', '.join('%.2f'%a[6] for a in r)+'\n]\n'); o.close(); print(to,len(r),r[int(to*24)][1])
