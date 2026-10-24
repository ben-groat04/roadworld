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
    box(5000,0,1.5,100,5.0,0.05,(0.025,0.025,0.03))
    c=comps["PVE_Deciduous_Tree_01"][0]; sh=comps["PVE_Deciduous_Shrub_01"][0]
    def addn(comp,x,y,z,yaw,sx,sy,sz): return comp.add_instance(unreal.Transform(unreal.Vector(x,y,z), unreal.Rotator(0,0,yaw), unreal.Vector(sx,sy,sz)), 0, True)
    VAR=os.environ.get("PVE_VAR","a")
    if VAR=="a":
        addn(c,2300,-700,0,30,1.9,1.9,1.2)
        addn(c,6500,-500,0,100,1.5,1.5,1.0)
    else:
        addi(c,2200,-650,0,30,1.0)
    for i in range(0,70):
        addn(sh,i*150-300,-390+random.uniform(-20,20),0,random.uniform(0,360),random.uniform(0.55,0.7),random.uniform(0.35,0.45),random.uniform(0.55,0.65))
        addn(sh,i*150-300,+390+random.uniform(-20,20),0,random.uniform(0,360),random.uniform(0.55,0.7),random.uniform(0.35,0.45),random.uniform(0.55,0.65))
    shots=[{"name":"A66","eye":(0,-125,160),"target":(2500,-300,650),"focal":24},
           {"name":"A67","eye":(0,-125,160),"target":(2500,-300,800),"focal":22},
           {"name":"A68","eye":(0,-125,160),"target":(2500,-300,600),"focal":28},
           {"name":"A80","eye":(900,-200,150),"target":(900,-420,170),"focal":22}]
elif JOB=="perf":
    cmd("t.MaxFPS 0"); cmd("r.VSync 0"); cmd("r.ScreenPercentage 100")
    try:
        eps=unreal.get_default_object(unreal.EditorPerformanceSettings)
        for pn in ("throttle_cpu_when_not_foreground","b_throttle_cpu_when_not_foreground","b_monitor_editor_performance"):
            try: eps.set_editor_property(pn, False); log("set "+pn)
            except Exception as e: pass
    except Exception as e: log("EPS fail %s"%e)
    c=comps["PVE_Deciduous_Tree_01"][0]
    random.seed(5)
    def cb(s):
        c.clear_instances()
        n=s["n"]
        if n==0: pass
        elif n==1: addi(c,3000,0,0,0,1.0)
        else:
            span=(25000 if n>1000 else 12000)
            for k in range(n):
                addi(c,random.uniform(1500,span),random.uniform(-span*0.35,span*0.35),0,random.uniform(0,360),random.uniform(0.8,1.3))
        log("PERF placed %d"%n)
    for n in (0,1,500,5000):
        shots.append({"name":"perf_%d"%n,"eye":(0,0,170),"target":(3000,0,600),"focal":24,"n":n})
    folder="perf"
    Runner(shots,folder,warm=300,first=300,per_shot_cb=cb).start()
    shots=None
elif JOB=="wind":
    c=comps["PVE_Deciduous_Tree_01"][0]
    addi(c,2000,0,0,0,1.0)
    def cb(s):
        cmd(s["cv1"]); cmd(s["cv2"])
    shots=[{"name":"wind_off0","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 0","cv2":"DynamicWind.OverrideAmplitude 0"},
           {"name":"wind_off","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 0","cv2":"DynamicWind.OverrideAmplitude 0"},
           {"name":"wind_on","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 8","cv2":"DynamicWind.OverrideAmplitude 1"},
           {"name":"wind_on2","eye":(0,0,200),"target":(2000,0,700),"focal":35,"cv1":"DynamicWind.OverrideSpeed 8","cv2":"DynamicWind.OverrideAmplitude 1"}]
    Runner(shots,"wind",warm=90,first=300,per_shot_cb=cb).start()
    shots=None
if shots: Runner(shots,folder,warm=60,first=500).start()
