"""Re-check the Sambucol module as it will be built: print checks on the 1 Dec reprint files,
shaft-stack and bore dimensions, and an interference check of every part and screw.
    python cad/variants/v2_v7_x2d/verify_module.py [kit]   (run with ulimit -v 3500000; default sambucol_s70)"""
import sys, math, json, importlib.util, tempfile, itertools, numpy as np, trimesh, manifold3d as m3, cadquery as cq
sys.path.insert(0,'cad'); from check_printability import overhang_area
def wall_thickness(t, n=4000):
    pts,fi=trimesh.sample.sample_surface_even(t,n,seed=0); nr=t.face_normals[fi]; o=pts-nr*1e-3; d=np.full(len(o),np.inf)
    for i in range(0,len(o),150):
        loc,ir,_=t.ray.intersects_location(o[i:i+150],-nr[i:i+150],multiple_hits=False); d[i+ir]=np.linalg.norm(loc-o[i+ir],axis=1)
    d=d[np.isfinite(d)]; return float(np.percentile(d,1)), float(d.min())
sys.path.insert(0,'cad/variants/v2_v7_vertical'); import concept as C
def load(name, path):
    sp=importlib.util.spec_from_file_location(name,path); mod=importlib.util.module_from_spec(sp); sp.loader.exec_module(mod); return mod
m=load('mb','cad/variants/v2_v7_module/build.py'); b=m.b
X=load('x','cad/variants/v2_v7_x2d/build.py')
A=load('a','cad/variants/v2_v7_module/assemble.py')
man=lambda t: m3.Manifold(m3.Mesh(np.asarray(t.vertices,np.float32),np.asarray(t.faces,np.uint32)))
def mesh(s):
    f=tempfile.mktemp(suffix='.stl'); cq.exporters.export(s,f,tolerance=0.03,angularTolerance=0.08); return trimesh.load(f)
kit=sys.argv[1] if len(sys.argv)>1 else 'sambucol_s70'; pp=b.pocket_params(kit); L=m.frames(pp)
print('=== 1. Print files (print/reprint_2026-12-01 + parts reused) ===')
R='print/reprint_2026-12-01/'
if kit=='sambucol_s70':
    CAN=R+'05_canister_sambucol_s70_screw_ears_FLIP_open_top_down.stl'; BP=R+f'03_backplate_sambucol_s70_for_{b.BEARING}.stl'
else:   # other kits: straight from their build outputs (same files the print set copies)
    CAN=f'cad/variants/v2_v7_vertical/{kit}/canister.stl'; BP=f'cad/variants/v2_v7_x2d/parts/backplate_{kit}.stl'
files=[(CAN,[180,0,0]),(BP,[0,0,0]),(f'cad/variants/v2_v7_module/{kit}/disc.stl',[0,0,0]),(f'cad/variants/v2_v7_vertical/{kit}/stub.stl',[0,0,0]),
       (R+'07_motor_mount_narrow_ears.stl',[180,0,0]),(R+'07_strap.stl',[180,0,0])]+[(R+f'motor_gear_bore_0{c}_{k}dot.stl',[0,0,0]) for k,c in enumerate(('35','45','55','65'),1)]
for f,rot in files:
    t=trimesh.load(f); w=wall_thickness(t,n=4000)
    print(f'  {f.split("/")[-1]:58s} watertight {t.is_watertight}  bodies {t.body_count}  overhang {overhang_area(t,rot):5.1f} mm2  wall p1 {w[0]:.2f}  size {t.extents.round(1).tolist()}')
print('=== 2. Dimensions ===')
need=b.spacer_needed(); print(f'  front washer needed: {need:.2f} mm (flange recess {b.BRG_RECESS:.2f} + run {b.RUN} - proud inner race {b.BRG_INNER_PROUD}) -> {"none" if need < 0.05 else "print one"}')
for k,c in enumerate(('35','45','55','65'),1):
    t=trimesh.load(R+f'motor_gear_bore_0{c}_{k}dot.stl'); s=t.section(plane_origin=[0,0,3],plane_normal=[0,0,1]); v=s.vertices[:,:2]; r=np.hypot(*v.T); v=v[r<3]; r=np.hypot(*v.T)
    s0=t.section(plane_origin=[0,0,0.1],plane_normal=[0,0,1]); v0=s0.vertices[:,:2]; r0=np.hypot(*v0.T); r0=r0[r0<3]
    print(f'  motor gear {k} dot: bore dia {2*r.max():.2f} (shaft 3.00), across flat {r.max()+v[:,0].max():.2f} (2.50), entry dia {2*r0.max():.2f}')
zf=L['z_front']; inner_front=zf-b.BRG_RECESS+b.BRG_INNER_PROUD; disc_back=zf+b.RUN
wt=0.0 if need < 0.05 else 0.6
print(f'  shaft stack, front: inner race face at {inner_front-zf:+.2f} from plate face; washer {wt:.2f} -> disc-to-plate gap {inner_front+wt-zf:.2f} mm (design run {b.RUN}); disc face {inner_front+wt-zf+pp["depth"]:.2f} mm above the plate')
rear_inner=L['tube_rear']-b.BRG_FL_T-b.BRG_INNER_PROUD
print(f'  shaft stack, rear: gear sits on the inner race {L["tube_rear"]-b.BRG_FL_T-rear_inner:.2f} mm behind the flange face; designed gear plane {L["tube_rear"]-L["gear_front"]:.2f} behind the tube end, actual {L["tube_rear"]-rear_inner:.2f} -> mesh overlap {m.GEAR_W-abs((L["tube_rear"]-L["gear_front"])-(L["tube_rear"]-rear_inner)):.2f} of {m.GEAR_W} mm')
print(f'=== 3. Assembly interference (module frame, {kit}, current parts) ===')
B={n:(s,bought) for n,c,s,bought in A.module_bodies(kit)}
B['backplate']=(X.backplate_with_pilots(kit,module_frame=True),False)
B.pop('hopper',None); B.pop('cover',None); B.pop('base',None); B.pop('cheek_left',None); B.pop('cheek_right',None)
B['stub']=(C.m.to_module(C.stub(pp)),False)
ref=max((X.b.pocket_params(p) for p in X.m.KITS), key=lambda q:q['depth']); B['stand']=(X.make_stand(ref),False)
M={n:man(mesh(s)) for n,(s,_) in B.items()}
M['canister']=man(trimesh.load(CAN))
# screws
def screws():
    out={}
    z0=-pp['depth']-b.RUN; ztop=z0+C.stub_l(pp)+C.EAR_H; s=None
    for a in C.EAR_ANGLES:
        t=math.radians(a); x,y=C.EAR_BOLT_R*math.cos(t),C.EAR_BOLT_R*math.sin(t)
        q=cq.Workplane("XY").workplane(offset=ztop-10).center(x,y).circle(1.4).extrude(10).union(cq.Workplane("XY").workplane(offset=ztop).center(x,y).circle(2.75).extrude(3))
        s=q if s is None else s.union(q)
    out['canister M3x10 into stub inserts (2)']=C.m.to_module(s)
    gw,gh=b.GEARBOX; xh,yh=gw/2+b.RUN,gh/2+b.RUN; ex=xh+m.SLEEVE_WALL+m.EAR/2; s=None
    for sx in (-1,1):
        q=(cq.Workplane("XY").workplane(offset=-7).center(sx*m.POST_XY[0],0).circle(2.75).extrude(3).union(cq.Workplane("XY").workplane(offset=-4).center(sx*m.POST_XY[0],0).circle(1.4).extrude(12)))
        s=q if s is None else s.union(q)
    out['mount->post M3x12 (2)']=s.translate((0,-m.CD,L['mount_front']))
    s=None
    for sx in (-1,1):
        q=(cq.Workplane("XZ").workplane(offset=yh+6).center(sx*ex,m.STRAP_Z).circle(2.75).extrude(-3).union(cq.Workplane("XZ").workplane(offset=yh+3).center(sx*ex,m.STRAP_Z).circle(1.4).extrude(-16)))
        s=q if s is None else s.union(q)
    out['strap M3x16 (2)']=s.translate((0,-m.CD,L['mount_front']))
    s=None
    for sx in (-1,1):
        q=(cq.Workplane("XY").workplane(offset=-m.FACE_POCKET_D).center(sx*m.FACE_SCREW_X,0).circle(1.5).extrude(1.2).union(cq.Workplane("XY").workplane(offset=-m.FACE_POCKET_D-3.0).center(sx*m.FACE_SCREW_X,0).circle(0.7).extrude(3.0)))
        s=q if s is None else s.union(q)
    out['motor face M1.6x3 (2)']=s.translate((0,-m.CD,L['mount_front']))
    s=None; xo=m.CHEEK_X+m.CHEEK_T
    for (x,y,zz) in m.tab_holes_local(pp):
        sg=np.sign(x); q=cq.Workplane("YZ").workplane(offset=min(sg*xo,sg*(xo-12))).center(y,zz).circle(1.4).extrude(12)
        s=q if s is None else s.union(q)
    out['stand M3x12 (4)']=m.to_module(s)
    return out
SC={n:man(mesh(s)) for n,s in screws().items()}
expected={frozenset(p) for p in [('disc','shaft_quarter_inch'),('shaft_gear','shaft_quarter_inch'),('spacer','shaft_quarter_inch'),('stub','canister'),
          ('bearing_front_R4ZZ','backplate'),('bearing_rear_R4ZZ','backplate'),('bearing_front_R4ZZ','shaft_quarter_inch'),('bearing_rear_R4ZZ','shaft_quarter_inch'),
          ('gearmotor','motor_gear'),('gearmotor','strap'),('stand','backplate'),('bearing_front_R4ZZ','disc'),('bearing_rear_R4ZZ','shaft_gear'),('gearmotor','motor_mount')]}
names=list(M)
bad=[]
for a_,c_ in itertools.combinations(names,2):
    v=(M[a_]^M[c_]).volume()
    if v>0.05: (print(f'  expected contact/fit: {a_} / {c_}: {v:.2f} mm3') if frozenset((a_,c_)) in expected else bad.append((a_,c_,v)))
for a_,c_,v in bad: print(f'  ** UNEXPECTED: {a_} / {c_}: {v:.2f} mm3')
if not bad: print('  no unexpected part-to-part overlap')
for sn,S in SC.items():
    hits={n:round((S^Mn).volume(),2) for n,Mn in M.items() if (S^Mn).volume()>0.05}
    print(f'  {sn:24s} overlaps: {hits or "none"}')
