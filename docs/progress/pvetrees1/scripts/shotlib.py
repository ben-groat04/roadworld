import unreal, math, os, time, traceback
OUT = "C:/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1/shots"
def log(m): unreal.log("PVE: " + str(m))
def sub(n): return unreal.get_editor_subsystem(getattr(unreal, n))
def look_at(e, t):
    dx,dy,dz = t[0]-e[0], t[1]-e[1], t[2]-e[2]
    return unreal.Rotator(roll=0.0, pitch=math.degrees(math.atan2(dz, math.hypot(dx,dy))), yaw=math.degrees(math.atan2(dy,dx)))
def hfov(mm): return math.degrees(2*math.atan(36.0/(2*mm)))
def cmd(c): unreal.SystemLibrary.execute_console_command(None, c)
class Runner:
    def __init__(self, shots, folder, warm=40, first=200, done_cb=None, per_shot_cb=None):
        self.shots=shots; self.folder=folder; self.i=0; self.f=0; self.phase="place"; self.wait=first; self.warm=warm
        self.cam=None; self.piloted=False; self.done_cb=done_cb; self.per_shot_cb=per_shot_cb; self.times=[]
        os.makedirs(os.path.join(OUT,folder), exist_ok=True)
    def start(self):
        unreal.EditorPythonScripting.set_keep_python_script_alive(True)
        self.h = unreal.register_slate_post_tick_callback(self.tick)
    def tick(self, dt):
        self.f+=1
        try: self.step(dt)
        except Exception as e:
            log("FAIL " + traceback.format_exc()); unreal.unregister_slate_post_tick_callback(self.h); cmd("QUIT_EDITOR")
    def step(self, dt):
        if self.phase=="place":
            if self.i>=len(self.shots):
                unreal.unregister_slate_post_tick_callback(self.h)
                if self.done_cb: self.done_cb()
                log("CP_PVE_DONE"); cmd("QUIT_EDITOR"); return
            s=self.shots[self.i]
            if self.per_shot_cb: self.per_shot_cb(s)
            if self.cam is None:
                self.cam = sub("EditorActorSubsystem").spawn_actor_from_class(unreal.CameraActor, unreal.Vector(0,0,0), unreal.Rotator(0,0,0))
                c=self.cam.get_editor_property("camera_component"); c.set_editor_property("constrain_aspect_ratio", False)
            e,t=s["eye"],s["target"]
            self.cam.set_actor_location_and_rotation(unreal.Vector(*e), look_at(e,t), False, False)
            self.cam.get_editor_property("camera_component").set_editor_property("field_of_view", hfov(s.get("focal",24)))
            if not self.piloted:
                sub("LevelEditorSubsystem").pilot_level_actor(self.cam); self.piloted=True
            self.phase="warm"; self.wait=self.wait if self.i==0 else self.warm; self.times=[]
        elif self.phase=="warm":
            self.times.append(dt); self.wait-=1
            if self.wait<=0:
                s=self.shots[self.i]
                self.path=os.path.join(OUT,self.folder,s["name"]+".png")
                if os.path.exists(self.path): os.remove(self.path)
                unreal.AutomationLibrary.take_high_res_screenshot(s.get("w",1920), s.get("h",1080), self.path)
                self.phase="wait_file"; self.t0=time.time()
                last=self.times[-120:]; s["ms"]=1000*sum(last)/max(1,len(last))
        elif self.phase=="wait_file":
            if os.path.exists(self.path) and os.path.getsize(self.path)>1000:
                log("SHOT %s ms=%.1f" % (self.shots[self.i]["name"], self.shots[self.i].get("ms",0)))
                self.i+=1; self.phase="place"
            elif time.time()-self.t0>120: raise Exception("shot timeout")
