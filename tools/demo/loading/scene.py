# Python 3 + Blender sebagai modul (pip install bpy), tools/demo/loading/scene.py, Linux.
# Dua gambar malam untuk demo loading screen, dibina dari kotak biasa (reka bentuk sendiri, tiada fail game). 2 teras CPU: ~2 minit setiap satu.
#   python3 scene.py road <out.png> <lebar> <sampel>    lebuh raya masuk ke bandar, papan LED kosong di atas jalan
#   python3 scene.py map  <out.png> <lebar> <sampel>    bandar dari atas + laluan (P=0.64 = peratus siap); mencetak "AT p0 x y" = titik laluan
import bpy, math, random, sys, os, time
import numpy as np
from mathutils import Vector
kind, out, W, SP = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
bpy.ops.wm.read_factory_settings(use_empty=True)
S = bpy.context.scene
R = random.Random(7)
RED = (1.0, .028, .075)


def mat(n, c, r=.5, m=0., e=0., ec=None):
    x = bpy.data.materials.new(n); x.use_nodes = True; b = x.node_tree.nodes['Principled BSDF'].inputs
    b['Base Color'].default_value = (*c, 1); b['Roughness'].default_value = r; b['Metallic'].default_value = m
    if e:
        b['Emission Color'].default_value = (*(ec or c), 1); b['Emission Strength'].default_value = e
    return x


def link(o):
    S.collection.objects.link(o); return o


class Boxes:
    """many boxes in one mesh; uv in metres so one window texture fits every wall"""
    def __init__(s): s.v = []; s.f = []; s.uv = []; s.col = []

    def add(s, x, y, z, sx, sy, sz, tint=(0, 0), rot=0.):
        n = len(s.v); c, d = math.cos(rot), math.sin(rot)
        for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            px, py = a*sx/2, b*sy/2
            for h in (z, z+sz): s.v.append((x+px*c-py*d, y+px*d+py*c, h))
        u0, v0 = tint
        for i in range(4):
            j = (i+1) % 4; L = sx if i % 2 == 0 else sy
            s.f.append((n+2*i, n+2*j, n+2*j+1, n+2*i+1)); s.uv += [(u0, v0), (u0+L, v0), (u0+L, v0+sz), (u0, v0+sz)]
        s.f.append((n+1, n+3, n+5, n+7)); s.uv += [(-9, -9)]*4

    def obj(s, name, *mats):
        me = bpy.data.meshes.new(name); me.from_pydata(s.v, [], s.f)
        l = me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv', np.array(s.uv, np.float32).ravel())
        for m in mats: me.materials.append(m)
        if len(mats) > 1: me.polygons.foreach_set('material_index', np.array([1 if i % 5 == 4 else 0 for i in range(len(s.f))], np.int32))
        return link(bpy.data.objects.new(name, me))


def windows(name, seed, lit, tone, base, strength, fw=3.2, fh=3.6, n=64):
    """wall with lit windows: n x n cells, own texture"""
    g = np.random.default_rng(seed); c = 16; im = np.zeros((n*c, n*c, 4), np.float32); im[..., 3] = 1
    on = g.random((n, n)) < lit
    row = g.random(n) < .10; on[row] |= g.random((row.sum(), n)) < .6
    br = (.25+.75*g.random((n, n))**1.6)*on; pick = g.random((n, n))
    for y in range(n):
        for x in range(n):
            if not on[y, x]: continue
            t = tone[0] if pick[y, x] < .70 else tone[1] if pick[y, x] < .90 else tone[2]
            im[y*c+4:y*c+13, x*c+3:x*c+13, :3] = np.array(t)*br[y, x]
    img = bpy.data.images.new(name, n*c, n*c, float_buffer=True); img.pixels.foreach_set(im.ravel()); img.update()
    m = mat(name, base, .35, .2); N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']
    uv = N.new('ShaderNodeUVMap'); mp = N.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (1/(fw*n), 1/(fh*n), 1)
    tx = N.new('ShaderNodeTexImage'); tx.image = img; tx.interpolation = 'Linear'
    L.new(uv.outputs[0], mp.inputs[0]); L.new(mp.outputs[0], tx.inputs[0]); L.new(tx.outputs[0], b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value = strength
    m.cycles.emission_sampling = 'NONE'
    return m


def haze(m, start, end, col, k=1.):
    """distance haze towards the glow of the city"""
    N, L = m.node_tree.nodes, m.node_tree.links; o = N['Material Output']; s = o.inputs['Surface'].links[0].from_socket
    cd = N.new('ShaderNodeCameraData'); r = N.new('ShaderNodeMapRange'); r.inputs[1].default_value = start; r.inputs[2].default_value = end; r.inputs[4].default_value = k
    e = N.new('ShaderNodeEmission'); e.inputs[0].default_value = (*col, 1); mx = N.new('ShaderNodeMixShader')
    L.new(cd.outputs['View Distance'], r.inputs[0]); L.new(r.outputs[0], mx.inputs[0]); L.new(s, mx.inputs[1]); L.new(e.outputs[0], mx.inputs[2]); L.new(mx.outputs[0], o.inputs['Surface'])
    m.cycles.emission_sampling = 'NONE'
    return m


def tube(pts, r, m, name='t'):
    c = bpy.data.curves.new(name, 'CURVE'); c.dimensions = '3D'; c.bevel_depth = r; c.bevel_resolution = 2; c.use_fill_caps = True
    p = c.splines.new('POLY'); p.points.add(len(pts)-1)
    for q, v in zip(p.points, pts): q.co = (*v, 1)
    c.materials.append(m); return link(bpy.data.objects.new(name, c))


def camera(p, t, fov, shift=0.):
    c = bpy.data.cameras.new('c'); o = link(bpy.data.objects.new('c', c)); o.location = p
    o.rotation_euler = (Vector(t)-Vector(p)).to_track_quat('-Z', 'Y').to_euler(); c.lens_unit = 'FOV'; c.angle = math.radians(fov); c.shift_y = shift; c.clip_end = 9000; S.camera = o; return o


def render(w, h, exposure):
    S.render.engine = 'CYCLES'; c = S.cycles; c.samples = SP; c.use_denoising = True; c.max_bounces = 4; c.diffuse_bounces = 2; c.glossy_bounces = 3
    c.transparent_max_bounces = 4; c.sample_clamp_indirect = 3; c.caustics_reflective = False; c.caustics_refractive = False; c.adaptive_threshold = .03
    S.render.resolution_x = w; S.render.resolution_y = h; S.view_settings.view_transform = 'AgX'; S.view_settings.look = 'AgX - Medium High Contrast'; S.view_settings.exposure = exposure
    S.render.image_settings.file_format = 'PNG'; S.render.image_settings.compression = 15; S.render.filepath = os.path.abspath(out)
    t = time.time(); bpy.ops.render.render(write_still=True); print('R', out, round(time.time()-t, 1), flush=True)


WHITE, PINK, REDW = (1., .90, .90), (1., .55, .60), (1., .06, .12)
TONE = (WHITE, PINK, REDW)

if kind == 'road':
    # ---- sky: black above, red glow behind the city
    w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; N, L = w.node_tree.nodes, w.node_tree.links; bg = N['Background']
    tc = N.new('ShaderNodeTexCoord'); sx = N.new('ShaderNodeSeparateXYZ'); rp = N.new('ShaderNodeValToRGB'); L.new(tc.outputs['Generated'], sx.inputs[0]); L.new(sx.outputs[2], rp.inputs[0]); L.new(rp.outputs[0], bg.inputs[0])
    e = rp.color_ramp; e.elements[0].position = .0; e.elements[0].color = (.30, .012, .030, 1); e.elements[1].position = .60; e.elements[1].color = (.0012, .0010, .0018, 1)
    for p, c in ((.06, (.16, .008, .022, 1)), (.16, (.045, .004, .012, 1)), (.32, (.009, .002, .006, 1))): e.elements.new(p).color = c
    GLOW = (.16, .008, .020)
    # ---- road: 2 x 3 lanes, gentle curve to the left far away
    asp = mat('asphalt', (.018, .018, .020), .28); N, L = asp.node_tree.nodes, asp.node_tree.links; g = N.new('ShaderNodeNewGeometry'); t = N.new('ShaderNodeTexNoise'); t.inputs['Scale'].default_value = .55; t.inputs['Detail'].default_value = 8
    r = N.new('ShaderNodeMapRange'); r.inputs[1].default_value = .35; r.inputs[2].default_value = .65; r.inputs[3].default_value = .10; r.inputs[4].default_value = .42
    L.new(g.outputs['Position'], t.inputs['Vector']); L.new(t.outputs[0], r.inputs[0]); L.new(r.outputs[0], N['Principled BSDF'].inputs['Roughness'])
    bend = lambda y: -max(0., y-90)**2*.00022
    def strip(x0, x1, z, m, y0=-12, y1=1500, dash=None, name='s'):
        v = []; f = []; y = y0; st = 6 if not dash else dash[0]
        while y < y1:
            y2 = y+st; k = len(v); v += [(bend(y)+x0, y, z), (bend(y)+x1, y, z), (bend(y2)+x1, y2, z), (bend(y2)+x0, y2, z)]; f.append((k, k+1, k+2, k+3)); y = y2 if not dash else y+sum(dash)
        me = bpy.data.meshes.new(name); me.from_pydata(v, [], f); me.materials.append(m); return link(bpy.data.objects.new(name, me))
    wl = mat('line', (.80, .80, .82), .5, 0, .35); con = mat('concrete', (.055, .054, .058), .7); stl = mat('steel', (.10, .10, .11), .35, .8); led = mat('ledred', RED, .5, 0, 9.)
    haze(asp, 120, 900, GLOW, .85); haze(con, 120, 900, GLOW, .85); haze(wl, 160, 700, GLOW, .9)
    strip(-13.2, 13.2, 0, asp)
    for x in (-12.2, -1.35, 1.35, 12.2): strip(x-.09, x+.09, .012, wl)
    for x in (-8.55, -4.95, 4.95, 8.55): strip(x-.08, x+.08, .012, wl, dash=(4, 7))
    def wall(x, h, w_, m):
        v = []; f = []; y = -12
        while y < 1500:
            k = len(v)
            for yy in (y, y+6): v += [(bend(yy)+x-w_/2, yy, 0), (bend(yy)+x+w_/2, yy, 0), (bend(yy)+x+w_/4, yy, h), (bend(yy)+x-w_/4, yy, h)]
            f += [(k, k+4, k+7, k+3), (k+1, k+2, k+6, k+5), (k+3, k+7, k+6, k+2)]; y += 6
        me = bpy.data.meshes.new('wall'); me.from_pydata(v, [], f); me.materials.append(m); link(bpy.data.objects.new('wall', me))
    wall(0, 1.0, .7, con); wall(-13.6, 1.15, .6, con); wall(13.6, 1.15, .6, con)
    for x in (-13.6, 13.6): tube([(bend(y)+x, y, 1.24) for y in range(-12, 1300, 8)], .035, led)
    # ---- lamp posts in the middle
    pole = Boxes(); hd = Boxes(); lw = mat('lamp', (1, .93, .92), .5, 0, 26.);
    for i in range(26):
        y = 47+i*30; bx = bend(y); pole.add(bx, y, 1, .20, .20, 10.4)
        for s in (-1, 1): pole.add(bx+s*1.5, y, 11.3, 3.0, .12, .12); hd.add(bx+s*2.9, y, 11.18, 1.1, .32, .10)
        if i < 5:
            for s in (-1, 1):
                l = bpy.data.lights.new('l', 'SPOT'); l.energy = 2600; l.spot_size = math.radians(118); l.spot_blend = 1; l.shadow_soft_size = .3; l.color = (1, .90, .90); o = link(bpy.data.objects.new('l', l)); o.location = (bx+s*2.9, y, 11.0)
    pole.obj('poles', haze(stl, 150, 900, GLOW, .85)); hd.obj('heads', lw)
    # ---- light trails: red = going into the city (left side, Malaysia drives on the left), white = coming out
    tr = mat('tred', (1, .02, .05), .5, 0, 16.); tw = mat('twhite', (1, .90, .90), .5, 0, 5.);
    for x, h, m, y0, y1 in ((-6.0, .62, tr, 46, 1300), (-7.5, .62, tr, 46, 1300), (-2.3, .74, tr, 5, 1300), (-3.8, .74, tr, 5, 1300), (-9.8, .70, tr, 13, 1300), (-11.3, .70, tr, 13, 1300),
                             (6.0, .60, tw, 4, 1300), (7.4, .60, tw, 4, 1300), (2.5, .66, tw, 40, 1300), (3.9, .66, tw, 40, 1300), (9.8, .74, tw, 24, 1300), (11.3, .74, tw, 24, 1300)):
        for dz in (0, .13): tube([(bend(y)+x, y, h+dz) for y in list(range(y0, 400, 5))+list(range(400, y1, 20))], .030 if dz == 0 else .015, m)
    # ---- gantry with the LED board (empty: the words are drawn by the interface)
    G = 19.; gb = Boxes(); X0, X1, Z0, Z1 = -15.3, .3, 6.4, 12.0; BC = -7.35
    for x in (X0, X1): gb.add(x, G, 0, .42, .42, Z1+.7)
    for z in (Z0+.5, Z1-.4): gb.add((X0+X1)/2, G, z, X1-X0, .24, .24)
    for i in range(12): gb.add(X0+i*(X1-X0)/11, G, Z0+.5, .10, .10, Z1-Z0-1)
    gb.obj('gantry', stl)
    bd = Boxes(); bd.add(BC, G-.45, Z0, 14.0, .5, Z1-Z0); bd.obj('board', mat('boardm', (.003, .003, .0035), 1.))
    fr = Boxes()
    for z in (Z0, Z1-.07): fr.add(BC, G-.73, z, 14.0, .06, .07)
    for x in (BC-6.97, BC+6.97): fr.add(x, G-.73, Z0, .07, .06, Z1-Z0)
    fr.obj('frame', led)
    # ---- the city
    MATS = [haze(windows('wa', 1, .30, TONE, (.016, .013, .018), 3.2), 350, 2300, GLOW, .92), haze(windows('wb', 2, .20, TONE, (.012, .011, .016), 3.6, 2.6, 3.4), 350, 2300, GLOW, .92), haze(windows('wc', 3, .42, TONE, (.020, .014, .018), 2.6, 4.2, 4.0), 350, 2300, GLOW, .92)]
    B = [Boxes() for _ in MATS]; edge = Boxes(); bea = Boxes()
    def tower(x, y, w_, d, h, k, crown=True):
        q = B[k]; uv = (R.randrange(60)*3.2, R.randrange(60)*3.6); q.add(x, y, 0, w_, d, h*.80, uv); q.add(x, y, h*.80, w_*.78, d*.78, h*.14, uv); q.add(x, y, h*.94, w_*.46, d*.46, h*.06, uv)
        if crown and h > 190:
            edge.add(x, y-d/2-.6, h*.80, w_*1.01, .8, 1.5); edge.add(x, y-d*.39-.6, h*.94, w_*.79, .8, 1.5); q.add(x, y, h, 1.6, 1.6, h*.16, (-9, -9)); bea.add(x, y, h*1.16, 2.6, 2.6, 2.6)
    for i in range(170):
        y = 620+R.random()**.8*1500; x = R.uniform(-1.05, 1.05)*y*1.05; c = math.exp(-((x+40)/420)**2)
        if abs(x-bend(y)) < 34: continue
        h = (45+R.random()*85)*(1+1.3*c)*(.75+.35*y/1500); tower(x, y, R.uniform(26, 58), R.uniform(26, 50), h, R.randrange(3))
    # own shapes: tall ones left and right of the board, and a telecom tower
    for x, y, w_, d, h, k in ((-352, 900, 46, 42, 345, 0), (-276, 960, 42, 40, 300, 2), (-455, 860, 50, 44, 235, 1), (-560, 980, 52, 46, 285, 2), (-205, 1050, 50, 44, 330, 1), (215, 900, 48, 44, 300, 2), (285, 1010, 52, 42, 350, 0), (440, 860, 48, 44, 262, 1), (520, 1000, 56, 46, 320, 2), (600, 880, 46, 40, 215, 0), (20, 1000, 60, 50, 250, 1), (90, 1100, 50, 44, 290, 0)): tower(x, y, w_, d, h, k)
    c0 = (372, 960)
    for a, b_, r1, r2 in ((0, 250, 13, 8), (250, 262, 24, 30), (262, 278, 30, 26), (278, 288, 26, 9), (288, 330, 5, 3), (330, 395, 2, .8)):
        bpy.ops.mesh.primitive_cone_add(vertices=40, radius1=r1, radius2=r2, depth=b_-a, location=(*c0, (a+b_)/2)); o = bpy.context.object; o.data.materials.append(MATS[2] if a in (262,) else haze(mat('tt', (.05, .045, .05), .5), 350, 2300, GLOW, .9))
    for z, rr in ((262, 30.4), (277, 26.4), (250, 24)):
        bpy.ops.mesh.primitive_torus_add(major_radius=rr, minor_radius=.7, location=(*c0, z), major_segments=60, minor_segments=6); bpy.context.object.data.materials.append(led)
    bea.add(*c0, 395, 3, 3, 3)
    for q, m in zip(B, MATS): q.obj('b', m)
    edge.obj('edge', mat('edgeled', RED, .5, 0, 7.)); bea.obj('beacon', mat('bea', RED, .5, 0, 40.))
    bpy.ops.mesh.primitive_plane_add(size=9000, location=(0, 0, -7)); bpy.context.object.data.materials.append(haze(mat('ground', (.010, .008, .010), .6), 200, 1500, GLOW, .9))
    # low roofs beside the road
    lo = Boxes()
    for i in range(420):
        y = R.uniform(230, 900); s = R.choice((-1, 1)); x = bend(y)+s*R.uniform(40, 520); lo.add(x, y, -7, R.uniform(12, 26), R.uniform(12, 26), R.uniform(8, 26), (R.randrange(60)*3.2, R.randrange(60)*3.6))
    lo.obj('low', haze(windows('wd', 5, .15, TONE, (.012, .010, .014), 1.7, 2.0, 3.0), 160, 1500, GLOW, .92))
    camera((-7.35, -9.0, 2.9), (-7.35, 60, 2.9+69*.128), 66)
    render(W, round(W*1170/2532), .55)

if kind == 'map':
    from bpy_extras.object_utils import world_to_camera_view as w2c
    w = bpy.data.worlds.new('w'); S.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.026, .024, .032, 1)
    HZ = (.0030, .0016, .0032); D0, D1 = 1020, 1750
    H = round(W*1170/2532); S.render.resolution_x = W; S.render.resolution_y = H
    az, el, dist = math.radians(-33), math.radians(47), 900; T = Vector((0, 0, 0))
    c = camera(T+Vector((math.sin(az)*math.cos(el), -math.cos(az)*math.cos(el), math.sin(el)))*dist, T, 40); bpy.context.view_layer.update()
    def ground(u, v):      # screen (0..1, y down) -> street level
        f = c.data.view_frame(scene=S); tl, tr_, bl = f[3], f[0], f[2]; q = c.matrix_world@(tl+(tr_-tl)*u+(bl-tl)*v); o = c.matrix_world.translation; d = q-o; k = -o.z/d.z; return o+d*k
    xs = [-1150]; ys = [-900]
    while xs[-1] < 1500: xs.append(xs[-1]+R.choice((44, 52, 60, 72)))
    while ys[-1] < 1500: ys.append(ys[-1]+R.choice((44, 50, 58, 68)))
    road = 13.; pick = lambda L_, v: min(L_, key=lambda q: abs(q-v))
    A, Z = ground(.115, .70), ground(.800, .345); ax, ay, zx, zy = pick(xs, A.x), pick(ys, A.y), pick(xs, Z.x), pick(ys, Z.y); dx, dy = zx-ax, zy-ay
    RT = [(ax, ay)]
    for u, v in ((.30, 0), (.30, .55), (.62, .55), (.62, -.10), (1, -.10), (1, 1)): RT.append((pick(xs, ax+dx*u), pick(ys, ay+dy*v)))
    print('ROUTE', RT, flush=True); goal = RT[-1]
    river = lambda x: ground(.5, 1.12).y+150+44*math.sin(x/170.)-.20*x
    kerb = Boxes(); park = Boxes(); tree = Boxes(); B = Boxes()
    def near(cx, cy, r):
        for a_, b_ in zip(RT, RT[1:]):
            t = max(0, min(1, ((cx-a_[0])*(b_[0]-a_[0])+(cy-a_[1])*(b_[1]-a_[1]))/max(1, math.dist(a_, b_)**2)))
            if math.dist((cx, cy), (a_[0]+(b_[0]-a_[0])*t, a_[1]+(b_[1]-a_[1])*t)) < r: return True
    for i in range(len(xs)-1):
        for j in range(len(ys)-1):
            x0, x1, y0, y1 = xs[i]+road/2, xs[i+1]-road/2, ys[j]+road/2, ys[j+1]-road/2; cx, cy = (x0+x1)/2, (y0+y1)/2
            q = w2c(S, c, Vector((cx, cy, 0)))
            if q.z < 0 or not (-.12 < q.x < 1.12 and -.30 < q.y < 1.25): continue
            kerb.add(cx, cy, 0, x1-x0, y1-y0, .9)
            if abs(cy-river(cx)) < 34+(y1-y0)/2-8: continue
            dg = math.hypot(cx-goal[0], cy-goal[1]); core = math.exp(-(dg/230)**2)
            if R.random() < .08 and dg > 80:
                park.add(cx, cy, .9, x1-x0-3, y1-y0-3, .3)
                for _ in range(18): s_ = R.uniform(2.6, 5); tree.add(R.uniform(x0+4, x1-4), R.uniform(y0+4, y1-4), 1, s_, s_, R.uniform(4, 8), rot=R.random())
                continue
            nx, ny = (1 if x1-x0 < 38 else 2), (1 if y1-y0 < 38 else 2); low = near(cx, cy, 52)
            for a in range(nx):
                for b in range(ny):
                    ww, dd = (x1-x0-3)/nx, (y1-y0-3)/ny; h = (8+R.random()**2.2*40)*(1+2.6*core*R.random())
                    if low: h = min(h, 9+R.random()*13)
                    k_ = (cx-goal[0])*-.545+(cy-goal[1])*-.839; off = abs((cx-goal[0])*.839-(cy-goal[1])*.545)
                    if (0 < k_ < 170 and off < 60) or dg < 66: h = min(h, 10+R.random()*8)
                    px, py = x0+1.5+ww*(a+.5), y0+1.5+dd*(b+.5); s_ = R.uniform(.80, .95); B.add(px, py, .9, ww*s_, dd*s_, h)
                    if h > 34: B.add(px, py, .9+h, ww*s_*.62, dd*s_*.62, h*.22)
                    elif R.random() < .5: B.add(px+ww*.12, py-dd*.1, .9+h, ww*.22, dd*.22, 2.4)
    hz = lambda m: haze(m, D0, D1, HZ, .96)
    B.obj('b', hz(mat('wall', (.085, .078, .092), .6)), hz(mat('roof', (.17, .16, .18), .7)))
    kerb.obj('kerb', hz(mat('kerb', (.070, .066, .076), .8))); park.obj('park', hz(mat('park', (.030, .044, .036), .9))); tree.obj('tree', hz(mat('tree', (.030, .052, .042), .9)))
    bpy.ops.mesh.primitive_plane_add(size=6000, location=(0, 0, 0)); bpy.context.object.data.materials.append(hz(mat('street', (.022, .021, .026), .45)))
    ln = Boxes()
    for x in xs: ln.add(x, 300, .05, .5, 2600, .05)
    for y in ys: ln.add(200, y, .05, 2900, .5, .05)
    ln.obj('lines', hz(mat('ln', (.13, .13, .14), .6)))
    v = []; f = []
    for i in range(201):
        x = -1500+i*15; v += [(x, river(x)-30, 1.05), (x, river(x)+30, 1.05)]
        if i: f.append((2*i-2, 2*i, 2*i+1, 2*i-1))
    me = bpy.data.meshes.new('river'); me.from_pydata(v, [], f); me.materials.append(hz(mat('water', (.022, .036, .062), .42))); link(bpy.data.objects.new('river', me))
    br = Boxes()
    for x in xs[1::2]: br.add(x, river(x), .3, road*.9, 76, 1.2)
    br.obj('bridge', hz(mat('bridge', (.075, .070, .080), .7)))
    seg = [math.dist(a, b) for a, b in zip(RT, RT[1:])]; tot = sum(seg); cut = tot*float(os.environ.get('P', '.64')); acc = 0; done = [RT[0]]; todo = []
    for a, b, d in zip(RT, RT[1:], seg):
        if acc+d <= cut: done.append(b)
        elif acc < cut: q = (cut-acc)/d; m_ = (a[0]+(b[0]-a[0])*q, a[1]+(b[1]-a[1])*q); done.append(m_); todo = [m_, b]
        else: todo.append(b)
        acc += d
    def ribbon(pts, wd, z, m):
        q = Boxes()
        for a, b in zip(pts, pts[1:]): d = math.dist(a, b); q.add((a[0]+b[0])/2, (a[1]+b[1])/2, z, d+wd, wd, .5, rot=math.atan2(b[1]-a[1], b[0]-a[0]))
        return q.obj('route', m)
    ribbon(RT, road*.98, .85, hz(mat('way', (.030, .029, .034), .5))); ribbon(done, 6.4, 1.7, mat('lit', (1., .012, .045), .5, 0, 2.6)); ribbon(done, 1.5, 2.3, mat('core', (1, .62, .66), .5, 0, 3.2)); ribbon(todo, 4.6, 1.6, mat('dim', (.60, .58, .64), .5, 0, .42))
    for a, b in zip(done, done[1:]):
        n_ = max(1, int(math.dist(a, b)/26))
        for i in range(n_):
            t_ = (i+.5)/n_; l = bpy.data.lights.new('g', 'POINT'); l.energy = 5200; l.color = (1, .02, .06); l.shadow_soft_size = 2.5; o = link(bpy.data.objects.new('g', l)); o.location = (a[0]+(b[0]-a[0])*t_, a[1]+(b[1]-a[1])*t_, 6); o.visible_camera = False
    for p, t, e, sx_, sy_, col in (((-700, 700, 900), (0, 60, 0), 2.6e6, 420, 420, (.86, .90, 1)), ((800, -300, 600), (0, 60, 0), 7.0e5, 400, 400, (1, .72, .78))):
        l = bpy.data.lights.new('a', 'AREA'); l.shape = 'RECTANGLE'; l.size = sx_; l.size_y = sy_; l.energy = e; l.color = col; o = link(bpy.data.objects.new('a', l)); o.location = p; o.rotation_euler = (Vector(t)-Vector(p)).to_track_quat('-Z', 'Y').to_euler()
    for nm, p in [(f'p{i}', q) for i, q in enumerate(RT)]+[('now', done[-1])]:
        q = w2c(S, c, Vector((*p, 2))); print('AT', nm, round(q.x, 4), round(1-q.y, 4), flush=True)
    render(W, H, 1.25)
