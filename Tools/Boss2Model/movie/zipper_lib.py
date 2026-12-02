# 2ステージ目のボス登場ムービーの「空のジッパー」(Blender 5.x)
#
# 空に張られたジッパーを、引き手が左から右へ開いていく。開いた中は渦を巻く歪んだ空間。
# 座標はゲーム座標(movie_lib.g2b で Blender座標にする)。ジッパーは z = RIFT_Z の縦の面にある。
#
# 部品: かみ合う金属の歯 / 両側の布テープと縫い目 / 引き手(スライダーと持ち手) / 中の空間
#       縁の光と放電 / 火の粉 / 衝撃波 / 周りの空の陰り
# 光のにじみ(ブルーム)は、光る所だけを別に撮って(set_glow_pass)、encode.ps1 で重ねる。

import math

import bmesh
import bpy
import numpy as np
from mathutils import Vector

import movie_lib as ml

# ---------------------------------------------------------------- 大きさと位置
RIFT_Z = 7000.0
RIFT_Y = 2700.0
HALF_W = 4600.0
HALF_H = 2000.0
X_LEFT, X_RIGHT = -HALF_W, HALF_W

PITCH = 230.0           # 歯の間隔
TOOTH_Y = 50.0          # 歯の中心を、開口の縁からどれだけ外に置くか(閉じるとかみ合う量)
TAPE_IN, TAPE_OUT = 90.0, 400.0  # 布テープの内側と外側(縁からの距離)

# ---------------------------------------------------------------- 時間(30fps)
F_LINE_START, F_LINE_END = 4, 17    # 閉じたジッパーが左から右へ現れる
F_SLIDER_IN = 17                    # 引き手が現れる
F_GAPE_START, F_GAPE_END = 48, 57   # 開ききった後、口を大きく開ける
F_CLOSE_START = 100                 # 口が閉じ始める
F_ZIP_BACK_START, F_ZIP_BACK_END = 104, 116  # 引き手が戻って閉じる
F_GONE = 122                        # ジッパーが消える

# 引き手が進んだ割合(開くとき)。最初は引っかかって、あとは一気に
ZIP_KEYS_FRAME = [21, 26, 29, 33, 39, 44, 48]
ZIP_KEYS_RATE = [0.0, 0.07, 0.075, 0.20, 0.55, 0.87, 1.0]


def clamp01(a):
    return max(0.0, min(1.0, a))


def smooth(a):
    a = clamp01(a)
    return a * a * (3 - 2 * a)


def ease_out(a):
    a = clamp01(a)
    return 1 - (1 - a) ** 3


def ease_out_back(a):
    a = clamp01(a)
    c = 1.6
    return 1 + (c + 1) * (a - 1) ** 3 + c * (a - 1) ** 2


def span(f, start, end):
    return clamp01((f - start) / (end - start))


# ---------------------------------------------------------------- ジッパーの状態
def slider_x(f):
    """引き手のx。出ていないときはNone"""
    if f < F_SLIDER_IN or f >= F_GONE:
        return None
    if f <= ZIP_KEYS_FRAME[-1]:
        rate = float(np.interp(f, ZIP_KEYS_FRAME, ZIP_KEYS_RATE))
    elif f < F_ZIP_BACK_START:
        rate = 1.0
    elif f <= F_ZIP_BACK_END:
        rate = 1.0 - smooth(span(f, F_ZIP_BACK_START, F_ZIP_BACK_END))
    else:  # 閉じた後は、ジッパーを消しながら右へ抜けていく(track_rangeの左端と同じ位置)
        rate = smooth(span(f, F_ZIP_BACK_END, F_GONE))
    return X_LEFT + (X_RIGHT - X_LEFT) * rate


def track_range(f):
    """ジッパーが見えているxの範囲。出ていないときはNone"""
    if f < F_LINE_START or f >= F_GONE:
        return None
    start = X_LEFT + (X_RIGHT - X_LEFT) * smooth(span(f, F_ZIP_BACK_END, F_GONE))
    end = X_LEFT + (X_RIGHT - X_LEFT) * ease_out(span(f, F_LINE_START, F_LINE_END))
    if end - start < 10.0:
        return None
    return start, end


def gape(f):
    """口の開き具合(0=ジッパーを引いた形、1=大きく開いた形)"""
    if f < F_GAPE_START:
        return 0.0
    if f < F_CLOSE_START:
        return ease_out_back(span(f, F_GAPE_START, F_GAPE_END))
    return 1.0 - smooth(span(f, F_CLOSE_START, F_CLOSE_START + 7))


def gap(x, f):
    """xの位置で、上下の縁が中心からどれだけ離れているか"""
    s = slider_x(f)
    if s is None:
        return 0.0
    opened = gape(f)
    zipped = 0.0
    length = s - X_LEFT
    if length > 1.0 and x < s:
        u = max(x - X_LEFT, 0.0) / length
        # 左の端はふくらみ、引き手に向かってV字にすぼまる
        shape = min(1.0, (u / 0.28) ** 0.6) * min(1.0, max(1.0 - u, 0.0) / 0.6)
        zipped = HALF_H * 0.74 * (length / (2 * HALF_W)) ** 0.55 * shape
    lens = HALF_H * max(0.0, 1.0 - (x / HALF_W) ** 2) ** 0.62
    lens *= 1.0 + 0.022 * math.sin(f * 0.23)
    return zipped + (lens - zipped) * opened


def openness(f):
    """全体でどれぐらい開いているか(0〜1)"""
    if track_range(f) is None:
        return 0.0
    widest = max(gap(x, f) for x in np.linspace(X_LEFT, X_RIGHT, 41))
    return clamp01(widest / HALF_H)


# ---------------------------------------------------------------- 材質
def _new_material(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    return m, nt


def _helpers(nt):
    N, L = nt.nodes.new, nt.links.new

    def vmath(op, a, b=None, vb=None):
        n = N("ShaderNodeVectorMath")
        n.operation = op
        L(a, n.inputs[0])
        if b is not None:
            L(b, n.inputs[1])
        elif vb is not None:
            n.inputs[1].default_value = vb
        return n

    def math_(op, a=None, b=None, va=None, vb=None, clamp=False):
        n = N("ShaderNodeMath")
        n.operation = op
        n.use_clamp = clamp
        if a is not None:
            L(a, n.inputs[0])
        elif va is not None:
            n.inputs[0].default_value = va
        if b is not None:
            L(b, n.inputs[1])
        elif vb is not None:
            n.inputs[1].default_value = vb
        return n

    def scale(color_socket=None, factor_socket=None, color=None, factor=None):
        n = N("ShaderNodeVectorMath")
        n.operation = "SCALE"
        if color_socket is not None:
            L(color_socket, n.inputs[0])
        else:
            n.inputs[0].default_value = color
        if factor_socket is not None:
            L(factor_socket, n.inputs["Scale"])
        else:
            n.inputs["Scale"].default_value = factor
        return n

    def output(color_socket):
        em = N("ShaderNodeEmission")
        L(color_socket, em.inputs["Color"])
        out = N("ShaderNodeOutputMaterial")
        L(em.outputs[0], out.inputs["Surface"])

    return N, L, vmath, math_, scale, output


def metal_material(name, base, spec_strength=0.9, rim_strength=0.8):
    """金属。ゲームと同じ向きの光 + 空と地面の映り込み + 鋭いツヤ + 中の空間からの紫の照り返し"""
    m, nt = _new_material(name)
    N, L, vmath, math_, scale, output = _helpers(nt)
    geo = N("ShaderNodeNewGeometry")
    normal = vmath("NORMALIZE", geo.outputs["Normal"]).outputs[0]
    incoming = geo.outputs["Incoming"]
    to_light = tuple(-c for c in ml.LIGHT)

    diffuse = vmath("DOT_PRODUCT", normal, vb=to_light)
    diffuse = math_("MAXIMUM", diffuse.outputs["Value"], vb=0.0)
    light = math_("MULTIPLY_ADD", diffuse.outputs[0], vb=0.75)
    light.inputs[2].default_value = 0.30
    color = scale(factor_socket=light.outputs[0], color=base).outputs[0]

    # 映り込み: 上を向く面は曇り空、下を向く面は暗い地面
    reflect = N("ShaderNodeVectorMath")
    reflect.operation = "REFLECT"
    L(scale(color_socket=incoming, factor=-1.0).outputs[0], reflect.inputs[0])
    L(normal, reflect.inputs[1])
    up = N("ShaderNodeSeparateXYZ")
    L(reflect.outputs[0], up.inputs[0])
    sky = math_("MULTIPLY_ADD", up.outputs["Z"], vb=1.4, clamp=True)
    sky.inputs[2].default_value = 0.35
    sky = math_("POWER", sky.outputs[0], vb=2.0)
    color = vmath("ADD", color, scale(factor_socket=sky.outputs[0], color=(0.30, 0.32, 0.40)).outputs[0]).outputs[0]

    # ツヤ
    half = N("ShaderNodeVectorMath")
    half.operation = "ADD"
    L(incoming, half.inputs[0])
    half.inputs[1].default_value = to_light
    half_n = vmath("NORMALIZE", half.outputs[0]).outputs[0]
    spec = vmath("DOT_PRODUCT", normal, half_n)
    spec = math_("MAXIMUM", spec.outputs["Value"], vb=0.0)
    spec = math_("POWER", spec.outputs[0], vb=36.0)
    spec = math_("MULTIPLY", spec.outputs[0], vb=spec_strength)
    color = vmath("ADD", color, scale(factor_socket=spec.outputs[0], color=(0.95, 0.93, 1.0)).outputs[0]).outputs[0]

    # 輪郭に紫の照り返し
    facing = vmath("DOT_PRODUCT", normal, incoming)
    edge = math_("SUBTRACT", None, math_("ABSOLUTE", facing.outputs["Value"]).outputs[0], va=1.0, clamp=True)
    edge = math_("POWER", edge.outputs[0], vb=2.2)
    edge = math_("MULTIPLY", edge.outputs[0], vb=rim_strength)
    color = vmath("ADD", color, scale(factor_socket=edge.outputs[0], color=(0.52, 0.30, 1.0)).outputs[0]).outputs[0]
    output(color)
    return m


def glow_material(name, color):
    """光そのもの。強さは "Level" のノードで変える"""
    m, nt = _new_material(name)
    N, L, vmath, math_, scale, output = _helpers(nt)
    level = N("ShaderNodeValue")
    level.name = "Level"
    level.outputs[0].default_value = 1.0
    output(scale(factor_socket=level.outputs[0], color=color).outputs[0])
    return m


def black_material():
    m, nt = _new_material("ZipBlack")
    N, L, vmath, math_, scale, output = _helpers(nt)
    output(scale(color=(0.0, 0.0, 0.0), factor=1.0).outputs[0])
    return m


def tape_material():
    """布テープ。頂点色に細かい織り目をかける"""
    m, nt = _new_material("ZipTape")
    N, L, vmath, math_, scale, output = _helpers(nt)
    attr = N("ShaderNodeAttribute")
    attr.attribute_name = "Col"
    geo = N("ShaderNodeNewGeometry")
    weave = N("ShaderNodeTexNoise")
    L(geo.outputs["Position"], weave.inputs["Vector"])
    weave.inputs["Scale"].default_value = 3.4
    weave.inputs["Detail"].default_value = 3.0
    shade = math_("MULTIPLY_ADD", weave.outputs["Fac"], vb=1.9)
    shade.inputs[2].default_value = 0.05
    output(scale(color_socket=attr.outputs["Color"], factor_socket=shade.outputs[0]).outputs[0])
    return m


def void_material():
    """中の空間。中心を軸に渦を巻く雲と星。見る向きで少しずれて、奥行きがあるように見せる"""
    m, nt = _new_material("ZipVoid")
    N, L, vmath, math_, scale, output = _helpers(nt)

    def value(label, default):
        n = N("ShaderNodeValue")
        n.name = label
        n.outputs[0].default_value = default
        return n.outputs[0]

    time = value("Time", 0.0)
    level = value("Level", 1.0)
    geo = N("ShaderNodeNewGeometry")
    pos = N("ShaderNodeSeparateXYZ")
    L(geo.outputs["Position"], pos.inputs[0])
    inc = N("ShaderNodeSeparateXYZ")
    L(geo.outputs["Incoming"], inc.inputs[0])

    def uv_layer(depth):
        """奥行きdepthにあるように見える座標(u, v)"""
        u = math_("MULTIPLY", pos.outputs["X"], vb=100.0 / HALF_W)
        v = math_("MULTIPLY_ADD", pos.outputs["Z"], vb=100.0 / HALF_H)
        v.inputs[2].default_value = -RIFT_Y / HALF_H
        du = math_("MULTIPLY", inc.outputs["X"], vb=depth)
        dv = math_("MULTIPLY", inc.outputs["Z"], vb=depth)
        return (math_("ADD", u.outputs[0], du.outputs[0]).outputs[0],
                math_("ADD", v.outputs[0], dv.outputs[0]).outputs[0])

    def swirl(depth, twist, speed, z_offset):
        u, v = uv_layer(depth)
        radius = math_("SQRT", math_("ADD", math_("MULTIPLY", u, u).outputs[0],
                                     math_("MULTIPLY", v, v).outputs[0]).outputs[0]).outputs[0]
        angle = math_("ARCTAN2", v, u).outputs[0]
        angle = math_("ADD", angle, math_("MULTIPLY", radius, vb=twist).outputs[0]).outputs[0]
        angle = math_("ADD", angle, math_("MULTIPLY", time, vb=speed).outputs[0]).outputs[0]
        vec = N("ShaderNodeCombineXYZ")
        L(math_("MULTIPLY", math_("COSINE", angle).outputs[0], radius).outputs[0], vec.inputs[0])
        L(math_("MULTIPLY", math_("SINE", angle).outputs[0], radius).outputs[0], vec.inputs[1])
        L(math_("MULTIPLY_ADD", time, vb=0.12).outputs[0], vec.inputs[2])
        shifted = vmath("ADD", vec.outputs[0], vb=(z_offset, z_offset, 0.0))
        return shifted.outputs[0], radius

    def noise(vector, noise_scale, distortion):
        n = N("ShaderNodeTexNoise")
        L(vector, n.inputs["Vector"])
        n.inputs["Scale"].default_value = noise_scale
        n.inputs["Detail"].default_value = 7.0
        n.inputs["Roughness"].default_value = 0.62
        n.inputs["Distortion"].default_value = distortion
        return n.outputs["Fac"]

    def ramp(socket, low, high):
        t = math_("SUBTRACT", socket, vb=low)
        t = math_("DIVIDE", t.outputs[0], vb=high - low, clamp=True)
        return t.outputs[0]

    far_vec, radius = swirl(0.9, 3.1, -0.9, 0.0)
    near_vec, _ = swirl(0.35, 2.0, -1.5, 4.2)

    clouds = ramp(noise(far_vec, 1.9, 0.9), 0.40, 0.72)
    color = scale(factor_socket=clouds, color=(0.085, 0.030, 0.230)).outputs[0]
    streak = ramp(noise(near_vec, 2.6, 1.6), 0.56, 0.74)
    streak = math_("POWER", streak, vb=2.0).outputs[0]
    color = vmath("ADD", color, scale(factor_socket=streak, color=(0.46, 0.24, 0.92)).outputs[0]).outputs[0]
    hot = math_("POWER", ramp(noise(near_vec, 4.4, 1.2), 0.64, 0.80), vb=3.0).outputs[0]
    color = vmath("ADD", color, scale(factor_socket=hot, color=(0.85, 0.80, 1.0)).outputs[0]).outputs[0]

    # 星
    u, v = uv_layer(1.6)
    star_vec = N("ShaderNodeCombineXYZ")
    L(u, star_vec.inputs[0])
    L(v, star_vec.inputs[1])
    voronoi = N("ShaderNodeTexVoronoi")
    L(star_vec.outputs[0], voronoi.inputs["Vector"])
    voronoi.inputs["Scale"].default_value = 15.0
    star = math_("SUBTRACT", None, ramp(voronoi.outputs["Distance"], 0.015, 0.07), va=1.0, clamp=True).outputs[0]
    color = vmath("ADD", color, scale(factor_socket=star, color=(0.62, 0.62, 0.85)).outputs[0]).outputs[0]

    # ボスの後ろの薄い光(黒い機体の形が浮くように)
    bu, bv = uv_layer(0.0)
    bx = math_("MULTIPLY", bu, vb=1.5).outputs[0]
    by = math_("MULTIPLY_ADD", bv, vb=1.6)
    by.inputs[2].default_value = 0.5
    d2 = math_("ADD", math_("MULTIPLY", bx, bx).outputs[0], math_("MULTIPLY", by.outputs[0], by.outputs[0]).outputs[0])
    back = math_("DIVIDE", None, math_("POWER", None, d2.outputs[0], va=2.718).outputs[0], va=1.0, clamp=True).outputs[0]
    color = vmath("ADD", color, scale(factor_socket=back, color=(0.19, 0.095, 0.42)).outputs[0]).outputs[0]

    # 縁に近いほど暗く(奥へ落ち込むように)
    attr = N("ShaderNodeAttribute")
    attr.attribute_name = "Col"
    shade = math_("MULTIPLY_ADD", attr.outputs["Fac"], vb=0.92)
    shade.inputs[2].default_value = 0.08
    color = scale(color_socket=color, factor_socket=shade.outputs[0]).outputs[0]
    color = scale(color_socket=color, factor_socket=level).outputs[0]
    output(color)
    return m


def vertex_color_material(name, blended):
    """頂点色をそのまま出す。blended=Trueならアルファで透ける"""
    m, nt = _new_material(name)
    at = nt.nodes.new("ShaderNodeAttribute")
    at.attribute_name = "Col"
    em = nt.nodes.new("ShaderNodeEmission")
    nt.links.new(at.outputs["Color"], em.inputs["Color"])
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    if blended:
        tr = nt.nodes.new("ShaderNodeBsdfTransparent")
        mix = nt.nodes.new("ShaderNodeMixShader")
        nt.links.new(at.outputs["Alpha"], mix.inputs["Fac"])
        nt.links.new(tr.outputs[0], mix.inputs[1])
        nt.links.new(em.outputs[0], mix.inputs[2])
        nt.links.new(mix.outputs[0], out.inputs["Surface"])
        try:
            m.surface_render_method = "BLENDED"
        except Exception:
            m.blend_method = "BLEND"
    else:
        nt.links.new(em.outputs[0], out.inputs["Surface"])
    m.use_backface_culling = False
    return m


# ---------------------------------------------------------------- 形
def _link(ob):
    bpy.context.scene.collection.objects.link(ob)
    return ob


def prism_mesh(name, outline, z_front, z_back, bevel):
    """x-y(ゲーム)の輪郭を、z_front〜z_back の厚みで押し出して角を丸めたメッシュ"""
    bm = bmesh.new()
    front = [bm.verts.new(ml.g2b((x, y, z_front))) for x, y in outline]
    back = [bm.verts.new(ml.g2b((x, y, z_back))) for x, y in outline]
    n = len(outline)
    bm.faces.new(front)
    bm.faces.new(list(reversed(back)))
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new((front[j], front[i], back[i], back[j]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel / ml.U, segments=3, profile=0.6, affect="EDGES")
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    return me


def mesh_object(name, me, mat, parent=None):
    ob = _link(bpy.data.objects.new(name, me))
    if not me.materials:
        me.materials.append(mat)
    if parent is not None:
        ob.parent = parent
    return ob


def tube_object(name, radius, mat):
    """折れ線を太さのある管にするオブジェクト"""
    cu = bpy.data.curves.new(name, "CURVE")
    cu.dimensions = "3D"
    cu.bevel_depth = radius / ml.U
    cu.bevel_resolution = 3
    cu.use_fill_caps = True
    cu.materials.append(mat)
    return _link(bpy.data.objects.new(name, cu))


def set_tube(ob, lines, taper=False):
    """lines: [[(x, y, z), ...], ...] taper=Trueなら両端を細くする"""
    cu = ob.data
    cu.splines.clear()
    for line in lines:
        if len(line) < 2:
            continue
        sp = cu.splines.new("POLY")
        sp.points.add(len(line) - 1)
        for i, p in enumerate(line):
            v = ml.g2b(p)
            sp.points[i].co = (v.x, v.y, v.z, 1.0)
            if taper:
                sp.points[i].radius = max(0.12, math.sin(math.pi * i / (len(line) - 1)) ** 0.5)


def ring_points(cx, cy, z, rx, ry, count=40):
    return [(cx + rx * math.cos(2 * math.pi * i / count), cy + ry * math.sin(2 * math.pi * i / count), z)
            for i in range(count + 1)]


class ColorMesh:
    """頂点ごとの色(RGBA)を持つ面を集めて、1つのオブジェクトにする"""

    def __init__(self, name, mat):
        me = bpy.data.meshes.new(name)
        me.materials.append(mat)
        self.ob = _link(bpy.data.objects.new(name, me))
        self.clear()

    def clear(self):
        self.verts, self.faces, self.colors = [], [], []

    def quad(self, points, colors):
        self.raw_quad([ml.g2b(p) for p in points], colors)

    def raw_quad(self, points_blender, colors):
        n = len(self.verts)
        self.verts.extend(points_blender)
        self.colors.extend(colors)
        self.faces.append((n, n + 1, n + 2, n + 3))

    def apply(self):
        me = self.ob.data
        me.clear_geometry()
        if self.verts:
            me.from_pydata([tuple(v) for v in self.verts], [], self.faces)
            ca = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
            ca.data.foreach_set("color", np.array(self.colors, dtype=np.float32).ravel())
            me.update()


# ---------------------------------------------------------------- ジッパー
class Zipper:
    def __init__(self):
        self.mat_black = black_material()
        self.mat_tooth = metal_material("ZipTooth", (0.34, 0.34, 0.42), spec_strength=1.0, rim_strength=0.75)
        self.mat_slider = metal_material("ZipSlider", (0.40, 0.39, 0.46), spec_strength=1.1, rim_strength=0.6)
        self.mat_plate = metal_material("ZipPlate", (0.11, 0.10, 0.15), spec_strength=0.8, rim_strength=0.5)
        self.mat_cord = metal_material("ZipCord", (0.10, 0.09, 0.15), spec_strength=0.35, rim_strength=0.9)
        self.mat_stitch = glow_material("ZipStitch", (0.36, 0.24, 0.66))
        self.mat_core = glow_material("ZipCore", (0.97, 0.93, 1.0))
        self.mat_arc = glow_material("ZipArc", (0.74, 0.56, 1.0))
        self.mat_inlay = glow_material("ZipInlay", (0.72, 0.50, 1.0))
        self.mat_void = void_material()

        self._build_teeth()
        self._build_slider()
        self.tape = ColorMesh("ZipTapeMesh", tape_material())
        me = bpy.data.meshes.new("ZipVoidMesh")
        me.materials.append(self.mat_void)
        self.void = _link(bpy.data.objects.new("ZipVoidMesh", me))
        self.cord = tube_object("ZipCordTube", 30.0, self.mat_cord)
        self.hem = tube_object("ZipHem", 20.0, self.mat_cord)
        self.stitch = tube_object("ZipStitchTube", 8.0, self.mat_stitch)
        self.core = tube_object("ZipCoreTube", 17.0, self.mat_core)
        self.arcs = tube_object("ZipArcs", 7.0, self.mat_arc)
        self.shade = ColorMesh("ZipSkyShade", vertex_color_material("ZipShadeMat", True))
        self.sparks = ColorMesh("ZipSparks", vertex_color_material("ZipSparkMat", True))

    # ---- 部品の組み立て
    def _build_teeth(self):
        # 首があって、先がふくらんだ歯(下向き)
        outline = [(-48, 92), (48, 92), (48, 8), (72, -22), (72, -90), (46, -122),
                   (-46, -122), (-72, -90), (-72, -22), (-48, 8)]
        body = prism_mesh("ZipToothMesh", outline, -75.0, 45.0, 17.0)
        ridge = prism_mesh("ZipToothRidge", [(-38, -36), (38, -36), (38, -86), (-38, -86)], -100.0, -70.0, 12.0)
        body.materials.append(self.mat_tooth)
        ridge.materials.append(self.mat_tooth)
        count = int((X_RIGHT - X_LEFT) / PITCH)
        self.teeth = []  # (x, 上下の向き(+1=上), 歯, 突起)
        for sign, shift in ((1, 0.25), (-1, 0.75)):
            for i in range(count):
                x = X_LEFT + PITCH * (i + shift)
                tooth = mesh_object("ZipT", body, self.mat_tooth)
                bump = mesh_object("ZipTR", ridge, self.mat_tooth, parent=tooth)
                self.teeth.append((x, sign, tooth, bump))

    def _build_slider(self):
        self.slider = _link(bpy.data.objects.new("ZipSliderRoot", None))
        self.slider_parts = []

        def part(name, outline, z0, z1, bevel, mat, parent):
            me = prism_mesh(name, outline, z0, z1, bevel)
            ob = mesh_object(name, me, mat, parent=parent)
            self.slider_parts.append(ob)
            return ob

        # 本体(開いている左側が広い)
        part("SliderBody", [(-430, -255), (-430, 255), (-330, 320), (290, 185), (370, 120),
                            (370, -120), (290, -185), (-330, -320)], -150.0, 140.0, 48.0, self.mat_slider, self.slider)
        part("SliderFace", [(-360, -185), (-360, 185), (-290, 225), (240, 118), (292, 72),
                            (292, -72), (240, -118), (-290, -225)], -205.0, -140.0, 26.0, self.mat_plate, self.slider)
        part("SliderInlayTop", [(-320, 150), (-286, 188), (238, 90), (232, 62)], -214.0, -200.0, 6.0,
             self.mat_inlay, self.slider)
        part("SliderInlayBottom", [(-320, -150), (232, -62), (238, -90), (-286, -188)], -214.0, -200.0, 6.0,
             self.mat_inlay, self.slider)
        for sy in (-1, 1):
            rivet = [(-270 + 46 * math.cos(a), sy * 92 + 46 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 13)[:-1]]
            part("SliderRivet", rivet, -240.0, -200.0, 16.0, self.mat_slider, self.slider)
        part("SliderBridge", [(-40, -64), (-40, 64), (190, 50), (190, -50)], -265.0, -195.0, 26.0,
             self.mat_slider, self.slider)

        # 左右の端の止め金具
        self.stoppers = []
        for x_end, direction in ((X_LEFT, -1.0), (X_RIGHT, 1.0)):
            outline = [(0, -190), (0, 190), (150 * direction, 190), (250 * direction, 90),
                       (250 * direction, -90), (150 * direction, -190)]
            body = prism_mesh("ZipStopper", outline, -140.0, 60.0, 34.0)
            ob = mesh_object("ZipStopper", body, self.mat_slider)
            ob.location = ml.g2b((x_end - 20.0 * direction, RIFT_Y, RIFT_Z - 20.0))
            self.stoppers.append((x_end, ob))

        # 持ち手(軸を中心に揺れる)
        self.tab = _link(bpy.data.objects.new("ZipTabPivot", None))
        self.tab.parent = self.slider
        self.tab.location = ml.g2b((70.0, 0.0, -300.0))
        ring = tube_object("TabRing", 30.0, self.mat_slider)
        set_tube(ring, [ring_points(0.0, -40.0, 0.0, 82.0, 108.0)])
        ring.parent = self.tab
        self.slider_parts.append(ring)
        part("TabPlate", [(-76, -110), (76, -110), (112, -260), (178, -760), (122, -935), (0, -990),
                          (-122, -935), (-178, -760), (-112, -260)], -38.0, 30.0, 24.0, self.mat_slider, self.tab)
        part("TabSlot", [(-42, -250), (42, -250), (76, -700), (0, -770), (-76, -700)], -56.0, -30.0, 12.0,
             self.mat_plate, self.tab)
        part("TabGem", [(0, -790), (62, -855), (0, -920), (-62, -855)], -62.0, -30.0, 10.0, self.mat_inlay, self.tab)
        part("TabLine", [(-12, -300), (12, -300), (12, -660), (-12, -660)], -66.0, -48.0, 4.0, self.mat_inlay, self.tab)

    # ---- 毎フレーム
    def update(self, f, camera):
        visible = track_range(f)
        self._update_teeth(f, visible)
        for x_end, stopper in self.stoppers:
            stopper.hide_render = visible is None or not (visible[0] - 1.0 <= x_end <= visible[1] + 1.0)
        self._update_tape(f, visible)
        self._update_void(f, visible)
        self._update_edges(f, visible)
        self._update_slider(f)
        self._update_shade(f)
        self._update_sparks(f, camera)

    def _slope(self, x, f):
        return math.atan2(gap(x + 40.0, f) - gap(x - 40.0, f), 80.0)

    def _update_teeth(self, f, visible):
        for x, sign, tooth, bump in self.teeth:
            shown = visible is not None and visible[0] <= x <= visible[1]
            tooth.hide_render = not shown
            bump.hide_render = not shown
            if not shown:
                continue
            g = gap(x, f)
            angle = sign * self._slope(x, f)
            # 現れた直後は、少し大きく手前から収まる
            arrive = 1.0 - clamp01((visible[1] - x) / 900.0) if f < F_LINE_END + 2 else 0.0
            tooth.location = ml.g2b((x, RIFT_Y + sign * (g + TOOTH_Y + 70.0 * arrive), RIFT_Z - 20.0 - 220.0 * arrive))
            # ゲームのx-y面の回転は、Blenderでは -Y軸まわり
            tooth.rotation_euler = (0.0, -(angle if sign > 0 else angle + math.pi), 0.0)

    def _edge_xs(self, visible, count):
        return [float(x) for x in np.linspace(visible[0], visible[1], count)]

    def _update_tape(self, f, visible):
        self.tape.clear()
        cords, hems, stitches = [], [], []
        if visible is not None:
            xs = self._edge_xs(visible, 150)
            bands = [(TAPE_IN - 20.0, (0.030, 0.022, 0.055, 1.0)), (150.0, (0.095, 0.072, 0.150, 1.0)),
                     (300.0, (0.062, 0.048, 0.102, 1.0)), (TAPE_OUT, (0.026, 0.020, 0.046, 1.0))]
            for sign in (1, -1):
                for (d0, c0), (d1, c1) in zip(bands[:-1], bands[1:]):
                    for x0, x1 in zip(xs[:-1], xs[1:]):
                        g0, g1 = gap(x0, f), gap(x1, f)
                        self.tape.quad([(x0, RIFT_Y + sign * (g0 + d0), RIFT_Z + 8.0),
                                        (x1, RIFT_Y + sign * (g1 + d0), RIFT_Z + 8.0),
                                        (x1, RIFT_Y + sign * (g1 + d1), RIFT_Z + 8.0),
                                        (x0, RIFT_Y + sign * (g0 + d1), RIFT_Z + 8.0)], [c0, c0, c1, c1])
                cords.append([(x, RIFT_Y + sign * (gap(x, f) + 150.0), RIFT_Z - 15.0) for x in xs])
                hems.append([(x, RIFT_Y + sign * (gap(x, f) + TAPE_OUT), RIFT_Z - 5.0) for x in xs])
                x = visible[0]
                while x < visible[1] - 90.0:
                    for distance in (255.0, 330.0):
                        stitches.append([(x, RIFT_Y + sign * (gap(x, f) + distance), RIFT_Z - 10.0),
                                         (x + 95.0, RIFT_Y + sign * (gap(x + 95.0, f) + distance), RIFT_Z - 10.0)])
                    x += 160.0
        self.tape.apply()
        set_tube(self.cord, cords)
        set_tube(self.hem, hems)
        set_tube(self.stitch, stitches)

    def _update_void(self, f, visible):
        me = self.void.data
        me.clear_geometry()
        if visible is None:
            return
        columns, rows = 170, 10
        xs = self._edge_xs(visible, columns + 1)
        gaps = [gap(x, f) for x in xs]
        if max(gaps) < 3.0:
            return
        verts, shade = [], []
        for x, g in zip(xs, gaps):
            for j in range(rows + 1):
                t = j / rows
                verts.append(tuple(ml.g2b((x, RIFT_Y - g + 2 * g * t, RIFT_Z + 18.0))))
                depth = smooth(min(t, 1.0 - t) * 3.2) * smooth(g / 520.0)
                shade.append((depth, depth, depth, 1.0))
        faces = []
        for i in range(columns):
            if gaps[i] < 1.0 and gaps[i + 1] < 1.0:
                continue
            for j in range(rows):
                a = i * (rows + 1) + j
                b = (i + 1) * (rows + 1) + j
                faces.append((a, b, b + 1, a + 1))
        me.from_pydata(verts, [], faces)
        ca = me.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
        ca.data.foreach_set("color", np.array(shade, dtype=np.float32).ravel())
        me.update()

    def _update_edges(self, f, visible):
        cores, arcs = [], []
        if visible is not None:
            xs = self._edge_xs(visible, 190)
            opened = [x for x in xs if gap(x, f) > 12.0]
            if len(opened) > 2:
                for sign in (1, -1):
                    cores.append([(x, RIFT_Y + sign * (gap(x, f) - 4.0), RIFT_Z - 2.0) for x in opened])
                # 放電: 縁のところどころから走る細い光(2コマごとに形を変える)
                rng = np.random.default_rng(500 + f // 2)
                for _ in range(int(3 + 7 * openness(f))):
                    sign = 1 if rng.random() < 0.5 else -1
                    start = rng.uniform(opened[0], opened[-1])
                    length = rng.uniform(300.0, 1100.0)
                    line, wander = [], 0.0
                    for i in range(11):
                        x = min(max(start + length * i / 10, opened[0]), opened[-1])
                        wander = wander * 0.6 + rng.uniform(-85.0, 85.0)
                        lift = math.sin(math.pi * i / 10)
                        line.append((x, RIFT_Y + sign * (gap(x, f) - 60.0 - 170.0 * lift) + wander * lift,
                                     RIFT_Z - 130.0))
                    arcs.append(line)
            elif f < F_LINE_END + 5:
                # 閉じている間は、現れる先端だけが光る
                tip = visible[1]
                cores.append([(tip - 700.0, RIFT_Y, RIFT_Z - 110.0), (tip, RIFT_Y, RIFT_Z - 110.0)])
        set_tube(self.core, cores)
        set_tube(self.arcs, arcs, taper=True)

    def _update_slider(self, f):
        s = slider_x(f)
        hidden = s is None
        for ob in self.slider_parts:
            ob.hide_render = hidden
        if hidden:
            return
        previous = slider_x(f - 1)
        speed = 0.0 if previous is None else s - previous
        pop = 1.0 + 0.55 * max(0.0, 1.0 - (f - F_SLIDER_IN) / 4.0)
        jitter = math.sin(f * 2.6) * 14.0 if abs(speed) > 30.0 else 0.0
        self.slider.location = ml.g2b((s, RIFT_Y + jitter, RIFT_Z - 90.0))
        self.slider.scale = (pop, pop, pop)
        # 持ち手は進む向きと逆に流れ、止まると揺れて収まる
        swing = max(-1.0, min(1.0, speed / 480.0))
        if 49 <= f < F_ZIP_BACK_START:
            swing += 0.75 * math.exp(-(f - 49) / 8.0) * math.sin((f - 49) * 0.75)
        if F_SLIDER_IN <= f < 24:
            swing += 0.5 * math.exp(-(f - F_SLIDER_IN) / 3.0) * math.sin((f - F_SLIDER_IN) * 1.3)
        # ゲームのx-y面で、下の端が左(進む向きの逆)へ振れる = Blenderでは正の回転
        self.tab.rotation_euler = (0.0, swing, 0.0)

    def _update_shade(self, f):
        """ジッパーの周りの空を暗くする"""
        self.shade.clear()
        amount = openness(f)
        if amount > 0.02:
            rings = [(0.72, 0.0), (1.02, 0.62), (1.35, 0.30), (1.9, 0.0)]
            count = 64
            for (r0, a0), (r1, a1) in zip(rings[:-1], rings[1:]):
                for i in range(count):
                    angles = (2 * math.pi * i / count, 2 * math.pi * (i + 1) / count)

                    def point(r, a):
                        return (HALF_W * r * math.cos(a), RIFT_Y + HALF_H * r * math.sin(a), RIFT_Z + 60.0)

                    c0 = (0.02, 0.005, 0.07, a0 * amount)
                    c1 = (0.02, 0.005, 0.07, a1 * amount)
                    self.shade.quad([point(r0, angles[0]), point(r0, angles[1]),
                                     point(r1, angles[1]), point(r1, angles[0])], [c0, c0, c1, c1])
        self.shade.apply()

    def _update_sparks(self, f, camera):
        """火花(引き手)・火の粉(縁)・衝撃波"""
        self.sparks.clear()
        rot = camera.rotation_euler.to_matrix()
        right = rot @ Vector((1.0, 0.0, 0.0))
        up = rot @ Vector((0.0, 1.0, 0.0))

        def streak(p, velocity, length, width, color):
            center = ml.g2b(p)
            axis = ml.g2b(velocity)
            if axis.length < 1e-6:
                axis = up.copy()
            axis.normalize()
            side = axis.cross(rot @ Vector((0.0, 0.0, 1.0))).normalized()
            a = axis * (length / ml.U * 0.5)
            b = side * (width / ml.U * 0.5)
            clear = (color[0], color[1], color[2], 0.0)
            self.sparks.raw_quad([center - a, center + b, center + a, center - b], [clear, color, color, color])

        # 引き手が走っている間の火花
        for born in range(F_SLIDER_IN, F_ZIP_BACK_END):
            age = f - born
            if age < 0 or age > 9:
                continue
            s, previous = slider_x(born), slider_x(born - 1)
            if s is None or previous is None or abs(s - previous) < 25.0:
                continue
            direction = 1.0 if s > previous else -1.0
            rng = np.random.default_rng(9000 + born)
            for _ in range(11):
                vx = -direction * rng.uniform(40.0, 190.0)
                vy = rng.uniform(-150.0, 150.0)
                vz = rng.uniform(-120.0, -10.0)
                p = (s + vx * age, RIFT_Y + vy * age - 5.0 * age * age, RIFT_Z - 220.0 + vz * age)
                fade = 1.0 - age / 10.0
                streak(p, (vx, vy - 10.0 * age, vz), 150.0 * fade + 30.0, 10.0,
                       (1.0, 0.86 * fade + 0.1, 1.0, fade))

        # 開いた縁からこぼれて漂う火の粉
        amount = openness(f)
        if amount > 0.05:
            rng = np.random.default_rng(321)
            for i in range(170):
                x = rng.uniform(X_LEFT * 0.95, X_RIGHT * 0.95)
                sign = 1 if rng.random() < 0.5 else -1
                life = rng.uniform(18.0, 40.0)
                phase = (f + rng.uniform(0.0, life)) % life
                g = gap(x, f)
                if g < 80.0:
                    continue
                out = phase * rng.uniform(6.0, 24.0)
                p = (x + rng.uniform(-3.0, 3.0) * phase, RIFT_Y + sign * (g - 80.0 + out),
                     RIFT_Z - 150.0 - rng.uniform(0.0, 500.0) * phase / life)
                fade = math.sin(math.pi * phase / life) * min(1.0, amount * 1.6)
                size = rng.uniform(14.0, 34.0)
                streak(p, (0.0, float(sign), 0.0), size * 2.2, size, (0.80, 0.62, 1.0, fade))

        # 衝撃波(口が開ききったとき)
        age = f - (F_GAPE_START + 3)
        if 0 <= age < 11:
            k = ease_out(age / 11.0)
            alpha = (1.0 - age / 11.0) ** 1.5
            count = 80
            for r0, r1, a0, a1 in ((-260.0, 90.0, 0.0, alpha * 0.55), (90.0, 520.0, alpha * 0.55, 0.0)):
                for i in range(count):
                    angles = (2 * math.pi * i / count, 2 * math.pi * (i + 1) / count)

                    def point(offset, a):
                        return ((HALF_W * (0.7 + 1.1 * k) + offset) * math.cos(a),
                                RIFT_Y + (HALF_H * (0.7 + 1.5 * k) + offset) * math.sin(a), RIFT_Z - 60.0)

                    c0 = (0.82, 0.70, 1.0, a0)
                    c1 = (0.82, 0.70, 1.0, a1)
                    self.sparks.quad([point(r0, angles[0]), point(r0, angles[1]),
                                      point(r1, angles[1]), point(r1, angles[0])], [c0, c0, c1, c1])
        self.sparks.apply()

    # ---- 描き分け
    def set_time(self, f):
        self.mat_void.node_tree.nodes["Time"].outputs[0].default_value = f / 30.0

    def set_glow_pass(self, is_glow, strength):
        """is_glow=True: 光る所だけを撮る(ほかは黒く塗って、手前の物が光を隠すようにする)"""
        def level(mat, value):
            mat.node_tree.nodes["Level"].outputs[0].default_value = value

        level(self.mat_void, 0.16 * strength if is_glow else 1.0)
        level(self.mat_core, strength if is_glow else 1.0)
        level(self.mat_arc, strength if is_glow else 1.0)
        level(self.mat_inlay, 0.85 * strength if is_glow else 1.0)
        level(self.mat_stitch, 0.45 * strength if is_glow else 1.0)

        dark = self.mat_black if is_glow else None
        tooth_mesh = self.teeth[0][2].data
        ridge_mesh = self.teeth[0][3].data
        tooth_mesh.materials[0] = dark or self.mat_tooth
        ridge_mesh.materials[0] = dark or self.mat_tooth
        for ob in self.slider_parts:
            if ob.type == "CURVE":
                ob.data.materials[0] = dark or self.mat_slider
                continue
            original = ob.get("original_material")
            if original is None:
                ob["original_material"] = ob.data.materials[0].name
                original = ob.data.materials[0].name
            if original != self.mat_inlay.name:
                ob.data.materials[0] = dark or bpy.data.materials[original]
        self.cord.data.materials[0] = dark or self.mat_cord
        self.hem.data.materials[0] = dark or self.mat_cord
        for _, stopper in self.stoppers:
            stopper.data.materials[0] = dark or self.mat_slider
        self.tape.ob.hide_render = False
        self.tape.ob.data.materials[0] = dark or bpy.data.materials["ZipTape"]
        self.shade.ob.hide_render = is_glow
