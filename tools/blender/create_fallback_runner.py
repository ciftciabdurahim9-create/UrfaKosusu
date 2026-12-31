"""Original stylized Urfa runner, generated with Blender 4.3.
Usage: blender -b --python tools/blender/create_fallback_runner.py -- assets/models/runner_fallback.glb
The user's runner.glb is never overwritten. This is an original fallback with seven clips."""
import bpy, math, sys, os
from mathutils import Vector
from math import sin, cos, pi
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.fps=30
out=sys.argv[sys.argv.index('--')+1] if '--' in sys.argv else 'assets/models/runner_fallback.glb'
def mat(name,c,rough=.8,metal=0):
    m=bpy.data.materials.new(name); m.diffuse_color=(*c,1);m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF'); p.inputs['Base Color'].default_value=(*c,1)
    p.inputs['Roughness'].default_value=rough;p.inputs['Metallic'].default_value=metal
    return m
skin=mat('Warm skin',(.55,.32,.19),.64)
cream=mat('Linen shirt',(.88,.77,.58),.9)
vest=mat('Embroidered vest',(.11,.075,.055),.81)
blue=mat('Indigo shalvar',(.10,.18,.23),.92)
sash=mat('Crimson sash',(.55,.075,.045),.85)
gold=mat('Brass trim',(.66,.42,.15),.45,.65)
wrap=mat('Cream headwrap',(.83,.82,.72),.92)
stripe=mat('Headwrap weave',(.19,.22,.23),.9)
leather=mat('Leather boots',(.13,.075,.04),.73)
dark=mat('Eyes hair brows',(.035,.025,.018),.65)
white=mat('Eye ivory',(.91,.89,.79),.55)
mouth=mat('Lips',(.35,.12,.085),.7)

arm=bpy.data.armatures.new('UrfaRunnerSkeleton')
rig=bpy.data.objects.new('Urfa Runner | original fallback',arm)
scene.collection.objects.link(rig);bpy.context.view_layer.objects.active=rig;rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
bones={}
def bone(n,h,t,parent=None):
    b=arm.edit_bones.new(n);b.head=h;b.tail=t
    if parent:b.parent=bones[parent]
    bones[n]=b
bone('hips',(0,0,1.00),(0,0,1.20))
bone('spine',(0,0,1.15),(0,0,1.55),'hips')
bone('head',(0,0,1.56),(0,0,1.93),'spine')
for s,sign in [('L',-1),('R',1)]:
    bone('upperarm.'+s,(sign*.27,0,1.49),(sign*.34,0,1.13),'spine')
    bone('forearm.'+s,(sign*.34,0,1.13),(sign*.34,-.015,.84),'upperarm.'+s)
    bone('thigh.'+s,(sign*.15,0,1.02),(sign*.15,0,.57),'hips')
    bone('shin.'+s,(sign*.15,0,.57),(sign*.15,0,.16),'thigh.'+s)
    bone('foot.'+s,(sign*.15,0,.16),(sign*.15,-.23,.08),'shin.'+s)
bpy.ops.object.mode_set(mode='OBJECT')
parts=[]
def mesh(name,vs,faces,m,b):
    me=bpy.data.meshes.new(name);me.from_pydata(vs,[],faces);me.update()
    o=bpy.data.objects.new(name,me);scene.collection.objects.link(o);o.data.materials.append(m)
    for p in me.polygons:p.use_smooth=True
    g=o.vertex_groups.new(name=b);g.add(list(range(len(vs))),1,'REPLACE')
    parts.append(o);return o
def ell(name,c,scale,m,b,n=12,r=8):
    vs=[(c[0],c[1],c[2]-scale[2])]
    for j in range(1,r):
        t=-pi/2+pi*j/r
        vs.extend((c[0]+scale[0]*cos(t)*cos(2*pi*k/n),c[1]+scale[1]*cos(t)*sin(2*pi*k/n),c[2]+scale[2]*sin(t)) for k in range(n))
    vs.append((c[0],c[1],c[2]+scale[2]));top=len(vs)-1
    fs=[(0,1+(k+1)%n,1+k) for k in range(n)]
    for j in range(r-2):
        a=1+j*n;d=a+n
        fs.extend((a+k,a+(k+1)%n,d+(k+1)%n,d+k) for k in range(n))
    a=1+(r-2)*n;fs.extend((top,a+k,a+(k+1)%n) for k in range(n))
    return mesh(name,vs,fs,m,b)
def tube(name,a,b,rings,m,bone,n=12):
    a,b=Vector(a),Vector(b);axis=(b-a).normalized()
    u=axis.cross(Vector((0,1,0))).normalized()
    if u.length<.1:u=axis.cross(Vector((1,0,0))).normalized()
    v=axis.cross(u).normalized()
    vs=[]
    for t,rx,ry in rings:
        c=a+(b-a)*t
        vs.extend(tuple(c+rx*cos(2*pi*k/n)*u+ry*sin(2*pi*k/n)*v) for k in range(n))
    fs=[]
    for j in range(len(rings)-1):
        for k in range(n):fs.append((j*n+k,j*n+(k+1)%n,(j+1)*n+(k+1)%n,(j+1)*n+k))
    fs.extend([tuple(range(n-1,-1,-1)),tuple((len(rings)-1)*n+k for k in range(n))])
    return mesh(name,vs,fs,m,bone)
# Torso follows original local costume palette, without reproducing another game.
ell('Pelvis - folded shalvar',(0,0,1.00),(.29,.19,.20),blue,'hips',16,8)
tube('Tailored linen tunic',(0,0,1.09),(0,0,1.53),[(0,.26,.17),(.18,.27,.17),(.63,.29,.185),(.89,.32,.17),(1,.20,.135)],cream,'spine',20)
tube('Short embroidered waistcoat',(0,0,1.16),(0,0,1.51),[(0,.275,.18),(.16,.285,.188),(.76,.305,.19),(1,.245,.135)],vest,'spine',20)
# Linen opening and rich trim along the front, with individually modeled buttons.
tube('Linen center placket',(0,-.183,1.19),(0,-.182,1.52),[(0,.045,.012),(1,.065,.010)],cream,'spine',8)
for sign in [-1,1]:
    tube('Vest front piping',(sign*.066,-.196,1.17),(sign*.088,-.185,1.51),[(0,.011,.011),(1,.011,.011)],gold,'spine',8)
    for j in range(3):ell('Embroidered knot',(sign*.16,-.18,1.25+j*.075),(.025,.011,.021),gold,'spine',8,5)
    tube('Back embroidery',(sign*.14,.185,1.19),(sign*.18,.18,1.48),[(0,.012,.012),(1,.012,.012)],gold,'spine',8)
for j in range(4):ell('Brass vest button',(0,-.205,1.24+j*.053),(.016,.013,.016),gold,'spine',8,5)
tube('Woven broad sash',(0,0,1.015),(0,0,1.17),[(0,.29,.20),(.17,.30,.20),(.84,.30,.20),(1,.28,.19)],sash,'hips',24)
for z in [1.045,1.115]:
    tube('Gold sash band',(0,0,z-.008),(0,0,z+.008),[(0,.304,.205),(1,.304,.205)],gold,'hips',24)
ell('Side sash knot',(.28,.04,1.08),(.10,.08,.095),sash,'hips')
tube('Sash tail',(.295,.06,1.05),(.35,.11,.77),[(0,.07,.035),(.55,.055,.025),(1,.045,.021)],sash,'hips',8)
# Face and the layered cotton head wrap; character faces -Y (glTF +Z).
ell('Neck',(0,0,1.58),(.10,.10,.14),skin,'head')
ell('Face',(0,-.025,1.77),(.185,.16,.22),skin,'head',20,12)
ell('Jaw',(0,-.06,1.68),(.135,.13,.105),skin,'head',16,8)
ell('Nose',(0,-.178,1.775),(.045,.052,.068),skin,'head',12,7)
for sign in [-1,1]:
    ell('Ear',(sign*.181,-.013,1.76),(.042,.026,.066),skin,'head',10,6)
    ell('Eye white',(sign*.068,-.166,1.82),(.045,.022,.026),white,'head',12,6)
    ell('Pupil',(sign*.068,-.187,1.82),(.019,.008,.021),dark,'head',10,6)
    ell('Brow',(sign*.068,-.172,1.858),(.052,.013,.013),dark,'head',10,5)
ell('Mouth',(0,-.169,1.711),(.052,.008,.012),mouth,'head',12,5)
ell('Head wrap crown',(0,0,1.91),(.215,.195,.13),wrap,'head',20,10)
for j in range(3):
    z=1.845+j*.043
    tube('Woven wrap band',(0,0,z-.013),(0,0,z+.013),[(0,.216-j*.005,.195-j*.004),(1,.218-j*.005,.197-j*.004)],stripe if j==1 else wrap,'head',28)
ell('Back knot',(0,.18,1.85),(.09,.075,.065),wrap,'head')
tube('Draped headwrap tail',(.025,.18,1.86),(.04,.19,1.49),[(0,.10,.026),(.5,.105,.024),(1,.07,.020)],wrap,'head',12)
# Limbs have independently weighted mesh and rounded clothing seams.
for s,sign in [('L',-1),('R',1)]:
    u,f='upperarm.'+s,'forearm.'+s
    a=(sign*.27,0,1.49);b=(sign*.34,0,1.13);c=(sign*.34,-.015,.84)
    ell('Shoulder',a,(.13,.13,.135),cream,u)
    tube('Folded sleeve',a,b,[(0,.125,.12),(.25,.125,.117),(.8,.09,.085),(1,.092,.09)],cream,u,14)
    ell('Elbow',b,(.086,.085,.085),skin,f)
    tube('Forearm',b,c,[(0,.085,.078),(.3,.083,.078),(.82,.053,.055),(1,.051,.052)],skin,f,12)
    tube('Sleeve cuff',b,(sign*.34,-.002,1.085),[(0,.092,.088),(1,.087,.084)],cream,f,12)
    ell('Hand',(sign*.34,-.027,.805),(.065,.05,.092),skin,f,12,8)
    ell('Thumb',(sign*.296,-.055,.815),(.031,.028,.052),skin,f,9,6)
    h,k,f0=(sign*.15,0,1.02),(sign*.15,0,.57),(sign*.15,0,.16)
    th,sh,ft='thigh.'+s,'shin.'+s,'foot.'+s
    tube('Loose shalvar thigh',h,k,[(0,.158,.16),(.24,.18,.159),(.56,.17,.16),(.91,.13,.13),(1,.125,.125)],blue,th,16)
    ell('Bent knee',k,(.125,.12,.13),blue,sh,12,8)
    tube('Tapered trouser cuff',k,f0,[(0,.12,.12),(.25,.135,.125),(.65,.10,.102),(.93,.076,.082),(1,.077,.081)],blue,sh,14)
    ell('Ankle boot',(sign*.15,-.015,.16),(.103,.115,.145),leather,ft,14,8)
    ell('Boot toe',(sign*.15,-.118,.085),(.107,.23,.078),leather,ft,16,8)
    ell('Layered outsole',(sign*.15,-.121,.031),(.111,.233,.028),dark,ft,16,6)
# Join all skin-weighted parts into a single rig-bound character.
bpy.ops.object.select_all(action='DESELECT')
for o in parts:o.select_set(True)
bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join()
body=bpy.context.object;body.name='Urfa runner | hand-built garment mesh'
body.parent=rig
mod=body.modifiers.new('Skeleton','ARMATURE');mod.object=rig
for p in rig.pose.bones:p.rotation_mode='XYZ'
rig.animation_data_create()
def pose(name,frame,pitch,hip_z=0,hip_y=0,lean=0):
    for p in rig.pose.bones:
        p.location=(0,0,0);p.rotation_euler=(0,0,0)
    hips=rig.pose.bones['hips'];hips.location=(0,hip_z,hip_y);hips.rotation_euler.x=lean
    for b,x in pitch.items():rig.pose.bones[b].rotation_euler.x=math.radians(x)
    for p in rig.pose.bones:
        p.keyframe_insert('rotation_euler',frame=frame,group=p.name)
        if p.name=='hips':p.keyframe_insert('location',frame=frame,group=p.name)
def action(name,frames):
    act=bpy.data.actions.new(name);act.use_fake_user=True;rig.animation_data.action=act
    for f,angles,z,y,lean in frames:pose(name,f,angles,z,y,lean)
    for fc in act.fcurves:
        for k in fc.keyframe_points:k.interpolation='LINEAR'
    rig.animation_data.action=None
def limbs(a,b,c,d,aa,bb,cc,dd):
    return {'thigh.L':a,'shin.L':b,'upperarm.L':c,'forearm.L':d,'thigh.R':aa,'shin.R':bb,'upperarm.R':cc,'forearm.R':dd}
action('idle',[(0,limbs(0,0,-5,-10,0,0,-5,-10),0,0,0),(30,limbs(0,0,-8,-15,0,0,-8,-15),.014,0,.02),(60,limbs(0,0,-5,-10,0,0,-5,-10),0,0,0)])
frames=[]
for f in range(0,25,4):
    ph=2*pi*f/24
    a=sin(ph);b=cos(ph)
    frames.append((f,limbs(42*a,-12-53*max(0,b),-48*a,-65,-42*a,-12-53*max(0,-b),48*a,-65),.035+.045*abs(b),0,.11))
action('run',frames)
action('jump',[(0,limbs(18,-30,-25,-35,-12,-20,15,-35),-.12,0,.08),(8,limbs(58,-80,-115,-15,25,-55,-100,-20),0,0,-.06),(16,limbs(35,-70,-78,-45,15,-45,-90,-35),0,0,.04),(22,limbs(0,-18,12,-40,0,-18,-12,-40),-.09,0,.10)])
action('slide',[(0,limbs(12,-35,5,-30,12,-35,5,-30),-.1,0,0),(5,limbs(82,-10,-35,-20,72,-28,25,-55),-.48,0,-1.15),(16,limbs(82,-10,-35,-20,72,-28,25,-55),-.48,0,-1.15),(18,limbs(50,-42,-12,-45,46,-42,12,-45),-.20,0,-.45)])
frames=[]
for f in range(0,37,6):
    a=sin(2*pi*f/36)
    frames.append((f,limbs(15*a,-14,-95+80*a,-30,-15*a,-14,-95-80*a,-30),-.43,0,-1.3))
action('swim',frames)
action('hit',[(0,limbs(0,-12,-25,-20,0,-12,25,-20),0,0,0),(6,limbs(-12,-25,-110,-30,-12,-25,-110,-30),-.10,0,-.4),(12,limbs(-20,-32,-90,-40,15,-45,-60,-40),-.18,0,-.60)])
action('fall',[(0,limbs(-12,-26,-105,-35,15,-45,-120,-35),0,0,-.25),(12,limbs(35,-60,-135,-25,-20,-20,-130,-20),-.25,0,-.50),(25,limbs(60,-60,-70,-35,50,-70,-80,-20),-.70,0,-1.4)])
for p in rig.pose.bones:p.location=(0,0,0);p.rotation_euler=(0,0,0)
scene.frame_set(0)
bpy.ops.object.select_all(action='DESELECT');rig.select_set(True);body.select_set(True);bpy.context.view_layer.objects.active=rig
os.makedirs(os.path.dirname(os.path.abspath(out)),exist_ok=True)
bpy.ops.export_scene.gltf(filepath=os.path.abspath(out),export_format='GLB',
    use_selection=True,export_animations=True,export_animation_mode='ACTIONS',
    export_skins=True,export_materials='EXPORT',export_morph=False)
print('RUNNER_EXPORTED',out, len(body.data.vertices),len(body.data.polygons),len(bpy.data.actions))
