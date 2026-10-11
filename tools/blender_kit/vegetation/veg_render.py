"""Preview rendering helpers (Cycles, low samples) for the vegetation kit. Blender headless."""
import bpy, math, os, random
import numpy as np
from mathutils import Vector
from veg_common import get_material, Z


def setup(w=640, h=640, samples=16, sun_elev=38, sun_az=40, sun_strength=1.5, sky_strength=0.12, overcast=False):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.render.film_transparent = False
    cy = sc.cycles
    cy.samples = samples
    cy.use_denoising = True
    try:
        cy.denoiser = 'OPENIMAGEDENOISE'
    except Exception:
        pass
    try:
        prefs = bpy.context.preferences.addons['cycles'].preferences
        prefs.compute_device_type = os.environ.get("KIT_GPU", "CUDA")
        prefs.get_devices()
        for d in prefs.devices:
            d.use = d.type != 'CPU'
        cy.device = 'GPU'
    except Exception as e:
        print("gpu setup failed", e)
    cy.max_bounces = 4
    # Neutral daylight preview (round 2): Standard view transform (display-referred, comparable with photos), sky texture
    # desaturated so shadows are not blue, sun slightly warm (5800 K-ish) so lit and shaded whites average neutral.
    # Calibrated with calib_light.py: an 18 percent grey horizontal card reads about sRGB 118-125 with R=G=B within 4 percent.
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.look = 'None'
    sc.view_settings.exposure = 0.0
    sc.view_settings.gamma = 1.0
    wd = bpy.data.worlds.new("w")
    sc.world = wd
    wd.use_nodes = True
    nt = wd.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputWorld")
    bg = nt.nodes.new("ShaderNodeBackground")
    sky = nt.nodes.new("ShaderNodeTexSky")
    try:
        sky.sky_type = 'MULTIPLE_SCATTERING'
        sky.sun_elevation = math.radians(sun_elev)
        sky.sun_rotation = math.radians(sun_az)
        sky.sun_disc = False
    except Exception as e:
        print("sky", e)
    hs = nt.nodes.new("ShaderNodeHueSaturation")
    hs.inputs["Saturation"].default_value = 0.18
    nt.links.new(sky.outputs[0], hs.inputs["Color"])
    nt.links.new(hs.outputs[0], bg.inputs[0])
    bg.inputs[1].default_value = sky_strength
    # camera rays see a photo-like pale-blue sky gradient (the physical sky above lights the scene but would burn out to white)
    tc = nt.nodes.new("ShaderNodeTexCoord")
    sx = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(tc.outputs["Generated"], sx.inputs[0])
    mr = nt.nodes.new("ShaderNodeMapRange")
    mr.inputs[1].default_value = 0.0
    mr.inputs[2].default_value = 0.65
    nt.links.new(sx.outputs[2], mr.inputs[0])
    cr = nt.nodes.new("ShaderNodeValToRGB")
    cr.color_ramp.elements[0].position = 0.0
    cr.color_ramp.elements[0].color = (0.62, 0.70, 0.80, 1)
    cr.color_ramp.elements[1].position = 1.0
    cr.color_ramp.elements[1].color = (0.20, 0.36, 0.70, 1)
    nt.links.new(mr.outputs[0], cr.inputs[0])
    bg2 = nt.nodes.new("ShaderNodeBackground")
    nt.links.new(cr.outputs[0], bg2.inputs[0])
    lp = nt.nodes.new("ShaderNodeLightPath")
    mxs = nt.nodes.new("ShaderNodeMixShader")
    nt.links.new(lp.outputs["Is Camera Ray"], mxs.inputs[0])
    nt.links.new(bg.outputs[0], mxs.inputs[1])
    nt.links.new(bg2.outputs[0], mxs.inputs[2])
    nt.links.new(mxs.outputs[0], out.inputs[0])
    sun = bpy.data.lights.new("sun", 'SUN')
    sun.energy = sun_strength if not overcast else 1.0
    sun.color = (1.0, 0.955, 0.89)
    sun.angle = math.radians(1.5 if not overcast else 12)
    so = bpy.data.objects.new("sun", sun)
    bpy.context.scene.collection.objects.link(so)
    el, az = math.radians(sun_elev), math.radians(sun_az)
    d = Vector((math.cos(el) * math.sin(az), -math.cos(el) * math.cos(az), math.sin(el)))
    so.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
    cam = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cam)
    bpy.context.scene.collection.objects.link(co)
    sc.camera = co
    return co


def look_at(cam, loc, target, lens=40):
    cam.location = loc
    cam.data.lens = lens
    cam.data.clip_end = 3000
    cam.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()


def flat_material(name, rgb, rough=0.9):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value = (*rgb, 1)
    b.inputs['Roughness'].default_value = rough
    try:
        b.inputs['Specular IOR Level'].default_value = 0.1
    except KeyError:
        pass
    return m


def plane(name, x0, x1, y0, y1, z, mat):
    me = bpy.data.meshes.new(name)
    me.from_pydata([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], [], [(0, 1, 2, 3)])
    me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def figure(x, y, height=1.8):
    """Simple 1.8 m scale figure (capsule-ish body + head), grey."""
    m = flat_material("figure", (0.55, 0.12, 0.1), 0.7)
    objs = []
    bpy.ops.mesh.primitive_cylinder_add(radius=0.2, depth=height - 0.45, location=(x, y, (height - 0.45) / 2 + 0.0))
    b = bpy.context.active_object
    b.data.materials.append(m)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.12, location=(x, y, height - 0.15))
    h = bpy.context.active_object
    h.data.materials.append(m)
    b.scale.y = 0.7
    return [b, h]


def import_fbx(path, tint=(1, 1, 1)):
    for _s in ("veg_leaf", "veg_grass", "veg_bark", "veg_core", "veg_canopy_far", "veg_timber"):
        get_material(_s)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path, global_scale=1.0, use_custom_normals=True, axis_forward='-Z', axis_up='Y')
    new = [o for o in bpy.data.objects if o not in before and o.type == 'MESH']
    ob = new[0]
    for o in bpy.data.objects:
        if o not in before and o.type != 'MESH':
            bpy.data.objects.remove(o)
    ob["tint"] = tuple(tint)
    ob.rotation_euler = (0, 0, 0)
    ob.scale = (1, 1, 1)
    # materials by slot name
    for i, s in enumerate(ob.material_slots):
        base = s.material.name.split(".")[0] if s.material else None
        nm = base if base and base.startswith("veg_") else None
        if nm:
            s.material = get_material(nm)
    return ob


def instance(ob, loc, rot_z=0.0, scale=1.0, tint=None, parent_coll=None):
    o = bpy.data.objects.new(ob.name + "_i", ob.data)
    o.location = loc
    o.rotation_euler = (0, 0, rot_z)
    if isinstance(scale, (int, float)):
        o.scale = (scale, scale, scale)
    else:
        o.scale = scale
    o["tint"] = tuple(tint) if tint else tuple(ob.get("tint", (1, 1, 1)))
    (parent_coll or bpy.context.scene.collection).objects.link(o)
    return o


def render(path):
    bpy.context.scene.render.filepath = path
    bpy.context.scene.render.image_settings.file_format = 'PNG'
    bpy.ops.render.render(write_still=True)
