import sys; sys.path.insert(0, r"C:\Users\bgbg0\Documents\Programming\roadworld-scratch\pvetrees1\py")
from scene import *
JOB=os.environ.get("PVE_JOB","turn")
w,comps=load_zoo(); clear_all(comps); floor(w)
log("CVARS foliage=%s"%cvar("r.Nanite.Foliage"))
shots=[]; folder=JOB
H={"deci":(1200,600),"coni":(2300,900),"shrub":(300,150),"plant":(60,30)}
if JOB=="turn":
    k=0
    for key in ("deci","coni","shrub","plant"):
        y=k*6000; k+=1
        addi(comps[MESH[key].split("/")[-1]][0],0,y,0,0,1.0)
        figure(350,y+100)
        for tag,d,foc in (("d30",3000,28),("d10",1000,28),("d2",200,35)):
            tz=H[key][1] if tag!="d2" else {"deci":150,"coni":200,"shrub":120,"plant":25}[key]
            ez=170 if (tag!="d2" or key in("deci","coni")) else 120
            shots.append({"name":"%s_%s"%(key,tag),"eye":(-d,y,ez),"target":(0,y,tz),"focal":foc})
        if key=="deci":
            shots.append({"name":"deci_leaf2m","eye":(-150,y-250,300),"target":(100,y-50,420),"focal":35})
            shots.append({"name":"deci_leaf2m_b","eye":(-350,y+150,330),"target":(-100,y+350,450),"focal":35})
elif JOB=="caseA":
    # road along +X, eye 1.6 m in the left lane; tree left of road
    box(5000,0,-3,100,5.0,0.05,(0.10,0.10,0.11))   # tarmac: cube scaled (x=100m? scale*100cm)
    c=comps["PVE_Deciduous_Tree_01"][0]; sh=comps["PVE_Deciduous_Shrub_01"][0]
    addi(c,2400,-500,0,30,1.35)
    addi(c,9000,300,0,100,1.2)
    for i in range(0,60):
        addi(sh,i*160-300,-420+random.uniform(-30,30),0,random.uniform(0,360),random.uniform(1.0,1.4))
        addi(sh,i*160-300,+430+random.uniform(-30,30),0,random.uniform(0,360),random.uniform(1.0,1.4))
    shots=[{"name":"A66","eye":(0,-120,160),"target":(2500,-300,500),"focal":26},
           {"name":"A67","eye":(0,-120,160),"target":(2500,-200,600),"focal":24},
           {"name":"A68","eye":(0,-120,160),"target":(2500,-100,400),"focal":28},
           {"name":"A80","eye":(600,-250,150),"target":(1000,-420,250),"focal":26}]
elif JOB=="perf":
    cmd("t.MaxFPS 0"); cmd("r.VSync 0"); cmd("r.ScreenPercentage 100")
    c=comps["PVE_Deciduous_Tree_01"][0]
    random.seed(5)
    def cb(s):
        c.clear_instances()
        n=s["n"]
        if n==1: addi(c,3000,0,0,0,1.0)
        else:
            span=(25000 if n>1000 else 12000)
            for k in range(n):
                addi(c,random.uniform(1500,span),random.uniform(-span*0.35,span*0.35),0,random.uniform(0,360),random.uniform(0.8,1.3))
        log("PERF placed %d"%n)
    for n in (1,500,5000):
        shots.append({"name":"perf_%d"%n,"eye":(0,0,170),"target":(3000,0,600),"focal":24,"n":n})
    folder="perf"
    Runner(shots,folder,warm=180,first=300,per_shot_cb=cb).start()
    shots=None
elif JOB=="wind":
    c=comps["PVE_Deciduous_Tree_01"][0]
    addi(c,2000,0,0,0,1.0)
    def cb(s):
        cmd(s["cv1"]); cmd(s["cv2"])
    shots=[{"name":"wind_off","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 0","cv2":"DynamicWind.OverrideAmplitude 0"},
           {"name":"wind_on","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 8","cv2":"DynamicWind.OverrideAmplitude 1"},
           {"name":"wind_on2","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 8","cv2":"DynamicWind.OverrideAmplitude 1"}]
    Runner(shots,"wind",warm=90,first=300,per_shot_cb=cb).start()
    shots=None
if shots: Runner(shots,folder,warm=60,first=500).start()
