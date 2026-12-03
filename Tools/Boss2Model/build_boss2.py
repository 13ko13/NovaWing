# 2面のボスのモデルを作るスクリプト(Blender 5.x) 第2版
# 仕様は BOSS2_SPEC.md の「5. モデル」と「8. 作ったモデル」。
# 単位: Blenderの1m = ゲームの100。正面(プレイヤーを向く側)はBlenderの -Y、上は +Z。
# 何度実行しても同じものができる(前に作ったBoss2のものは消して作り直す)。
#
# 第2版の考え方(NOTES.md「2026-11-19 2面のボスのモデル第2版」):
# - 正面のシルエット: 下へとがる盾形の胴、いからせた肩当てと角、背中のトサカ、
#   ひじで折れる腕と、その下に垂れる3枚の刃、ポッドの上のV字の角と下の爪。
# - ポッド・胴の下のハッチを「あご」にそろえる(開く=攻撃か隙)。
# - 色はこのスクリプトのマテリアルで決め、bake_boss2.py が5種類の出力
#   (OUT_COLOR / OUT_SPEC / OUT_EMIT / OUT_EMIT_VENT / OUT_NORMAL)を画像に焼き付ける。
#   色の値は「PNGに入る値(ゲームのシェーダーがそのまま計算に使う値)」で書く。

import bpy
import bmesh
import math
from mathutils import Vector, Matrix

COLL_NAME = "Boss2"
ARM_NAME = "Boss2_Armature"
FPS = 60


# ------------------------------------------------------------
# 片付け
# ------------------------------------------------------------
def cleanup():
    for name in ("Cube", "Camera", "Light"):
        ob = bpy.data.objects.get(name)
        if ob is not None:
            bpy.data.objects.remove(ob, do_unlink=True)
    coll = bpy.data.collections.get(COLL_NAME)
    if coll is not None:
        for ob in list(coll.all_objects):
            bpy.data.objects.remove(ob, do_unlink=True)
        bpy.data.collections.remove(coll)
    for ob in list(bpy.data.objects):
        if ob.name.startswith("Boss2") or ob.name.startswith("B2p_"):
            bpy.data.objects.remove(ob, do_unlink=True)
    # "Stagger" は今は作らない動き。以前の作り直しで残ったものを消すために名前だけ残す
    names = ("Idle", "NetReady", "NetFire", "VentOpen", "VentLoop", "VentClose",
             "RocketOpen", "RocketClose", "Death", "VentFlinch_L", "VentFlinch_R",
             "Stagger", "ArmatureAction", "Boss2_ArmatureAction")
    for a in list(bpy.data.actions):
        if a.name.split(".")[0] in names:
            bpy.data.actions.remove(a)
    for m in list(bpy.data.materials):
        if m.name.startswith("B2_"):
            bpy.data.materials.remove(m)
    for g in list(bpy.data.node_groups):
        if g.name.startswith("B2_"):
            bpy.data.node_groups.remove(g)
    for coll_data in (bpy.data.meshes, bpy.data.armatures, bpy.data.actions):
        for d in list(coll_data):
            if d.users == 0:
                coll_data.remove(d)


def get_collection():
    coll = bpy.data.collections.new(COLL_NAME)
    bpy.context.scene.collection.children.link(coll)
    return coll


# ------------------------------------------------------------
# ノードを組む道具
# ------------------------------------------------------------
class G:
    def __init__(self, nt):
        self.nt = nt

    def node(self, t, **props):
        n = self.nt.nodes.new(t)
        for k, v in props.items():
            setattr(n, k, v)
        return n

    def set(self, sock, v):
        if v is None:
            return
        if isinstance(v, bpy.types.NodeSocket):
            self.nt.links.new(v, sock)
        else:
            sock.default_value = v

    def math(self, op, a, b=None, c=None, clamp=False):
        n = self.node("ShaderNodeMath", operation=op, use_clamp=clamp)
        self.set(n.inputs[0], a)
        self.set(n.inputs[1], b)
        if c is not None:
            self.set(n.inputs[2], c)
        return n.outputs[0]

    def vm(self, op, a, b=None, scale=None):
        n = self.node("ShaderNodeVectorMath", operation=op)
        self.set(n.inputs[0], a)
        self.set(n.inputs[1], b)
        if scale is not None:
            self.set(n.inputs[3], scale)
        if op in ("DOT_PRODUCT", "LENGTH", "DISTANCE"):
            return n.outputs["Value"]
        return n.outputs["Vector"]

    def smooth(self, x, e0, e1, t0=0.0, t1=1.0):
        n = self.node("ShaderNodeMapRange", data_type="FLOAT", interpolation_type="SMOOTHSTEP", clamp=True)
        self.set(n.inputs["Value"], x)
        self.set(n.inputs["From Min"], e0)
        self.set(n.inputs["From Max"], e1)
        self.set(n.inputs["To Min"], t0)
        self.set(n.inputs["To Max"], t1)
        return n.outputs["Result"]

    def lerp(self, a, b, f):
        """ベクトル(色)の a + (b - a) * f"""
        d = self.vm("SUBTRACT", b, a)
        return self.vm("ADD", a, self.vm("SCALE", d, scale=f))

    def xyz(self, x, y, z):
        n = self.node("ShaderNodeCombineXYZ")
        self.set(n.inputs[0], x)
        self.set(n.inputs[1], y)
        self.set(n.inputs[2], z)
        return n.outputs[0]

    def sep(self, v):
        n = self.node("ShaderNodeSeparateXYZ")
        self.set(n.inputs[0], v)
        return n.outputs[0], n.outputs[1], n.outputs[2]

    def clamp01(self, x):
        return self.math("ADD", x, 0.0, clamp=True)


def new_group(name, inputs, outputs):
    ng = bpy.data.node_groups.new(name, "ShaderNodeTree")
    for n, t in inputs:
        ng.interface.new_socket(name=n, in_out="INPUT", socket_type=t)
    for n, t in outputs:
        ng.interface.new_socket(name=n, in_out="OUTPUT", socket_type=t)
    gi = ng.nodes.new("NodeGroupInput")
    go = ng.nodes.new("NodeGroupOutput")
    return ng, gi, go


def build_panel_group():
    """面の上の2次元の座標(U,V)から、長方形のパネルの継ぎ目・パネルごとの乱数・ボルトを作る"""
    F = "NodeSocketFloat"
    ng, gi, go = new_group("B2_Panels2D",
                           [("U", F), ("V", F), ("W", F), ("H", F), ("Mortar", F), ("Offset", F), ("Seed", F)],
                           [("Seam", F), ("Rand", "NodeSocketColor"), ("Bolt", F)])
    g = G(ng)
    U, V, W, H, M, OFF, SEED = (gi.outputs[i] for i in range(7))
    row = g.math("FLOOR", g.math("DIVIDE", V, H))
    u2 = g.math("MULTIPLY_ADD", row, g.math("MULTIPLY", OFF, W), U)
    col = g.math("FLOOR", g.math("DIVIDE", u2, W))
    fu = g.math("MULTIPLY", g.math("FRACT", g.math("DIVIDE", u2, W)), W)
    du = g.math("MINIMUM", fu, g.math("SUBTRACT", W, fu))
    fv = g.math("MULTIPLY", g.math("FRACT", g.math("DIVIDE", V, H)), H)
    dv = g.math("MINIMUM", fv, g.math("SUBTRACT", H, fv))
    d = g.math("MINIMUM", du, dv)
    half = g.math("MULTIPLY", M, 0.5)
    seam = g.smooth(d, half, g.math("ADD", half, 0.012), 1.0, 0.0)
    wn = g.node("ShaderNodeTexWhiteNoise", noise_dimensions="3D")
    g.set(wn.inputs["Vector"], g.xyz(col, row, SEED))
    # ボルト: 横の継ぎ目の両側に、内側へ少し入った所に並べる
    S = 0.34
    bx = g.math("MULTIPLY", g.math("SUBTRACT", g.math("FRACT", g.math("DIVIDE", u2, S)), 0.5), S)
    by = g.math("SUBTRACT", dv, 0.09)
    dist = g.math("SQRT", g.math("ADD", g.math("MULTIPLY", bx, bx), g.math("MULTIPLY", by, by)))
    bolt = g.smooth(dist, 0.022, 0.034, 1.0, 0.0)
    bolt = g.math("MULTIPLY", bolt, g.smooth(du, 0.06, 0.12))
    ng.links.new(seam, go.inputs["Seam"])
    ng.links.new(wn.outputs["Color"], go.inputs["Rand"])
    ng.links.new(bolt, go.inputs["Bolt"])
    return ng


def build_surface_group(panel_ng):
    """金属の表面: パネル割り(3方向から投影)・汚れ(AO)・雨だれ・角の塗装はがれ・凹凸"""
    F = "NodeSocketFloat"
    ng, gi, go = new_group("B2_Surface",
                           [("BaseColor", "NodeSocketColor"), ("Spec", F), ("Panel", F), ("Wear", F),
                            ("Dirt", F), ("PanelScale", F)],
                           [("Color", "NodeSocketColor"), ("Spec", F), ("Normal", "NodeSocketVector")])
    g = G(ng)
    BASE, SPEC, PANEL, WEAR, DIRT, PSCALE = (gi.outputs[i] for i in range(6))
    tc = g.node("ShaderNodeTexCoord")
    obj = tc.outputs["Object"]
    x, y, z = g.sep(obj)
    geo = g.node("ShaderNodeNewGeometry")
    nx, ny, nz = g.sep(geo.outputs["Normal"])
    ws = [g.math("POWER", g.math("ABSOLUTE", c), 6.0) for c in (nx, ny, nz)]
    wsum = g.math("ADD", g.math("ADD", ws[0], ws[1]), ws[2])
    ws = [g.math("DIVIDE", w, wsum) for w in ws]

    def panels(u, v, w, h, m, off, seed):
        n = g.node("ShaderNodeGroup")
        n.node_tree = panel_ng
        for i, val in enumerate((u, v, w, h, m, off, seed)):
            g.set(n.inputs[i], val)
        return n.outputs["Seam"], n.outputs["Rand"], n.outputs["Bolt"]

    # 小さいパネル(細い継ぎ目)と大きいパネル(太い継ぎ目)。ずらしを半分にしない(レンガに見えないように)
    ws_small = g.math("MULTIPLY", PSCALE, 2.3)
    hs_small = g.math("MULTIPLY", PSCALE, 1.35)
    ws_big = g.math("MULTIPLY", PSCALE, 5.3)
    hs_big = g.math("MULTIPLY", PSCALE, 3.2)
    seam_t = None
    rand_t = None
    bolt_t = None
    for k, (u, v) in enumerate(((y, z), (x, z), (x, y))):
        s1, r1, b1 = panels(u, v, ws_small, hs_small, 0.03, 0.31, float(k))
        s2, _, _ = panels(g.math("ADD", u, 0.37), g.math("ADD", v, 0.21), ws_big, hs_big, 0.055, 0.57, float(k + 10))
        seam = g.math("MAXIMUM", g.math("MULTIPLY", s1, 0.6), s2)
        bolt = g.math("MULTIPLY", b1, g.math("SUBTRACT", 1.0, s2))
        w = ws[k]
        seam_w = g.math("MULTIPLY", seam, w)
        bolt_w = g.math("MULTIPLY", bolt, w)
        rand_w = g.vm("SCALE", r1, scale=w)
        seam_t = seam_w if seam_t is None else g.math("ADD", seam_t, seam_w)
        bolt_t = bolt_w if bolt_t is None else g.math("ADD", bolt_t, bolt_w)
        rand_t = rand_w if rand_t is None else g.vm("ADD", rand_t, rand_w)
    rr, rg, rb = g.sep(rand_t)

    # すき間の汚れ(AO)
    ao = g.node("ShaderNodeAmbientOcclusion", samples=16, only_local=False)
    ao.inputs["Distance"].default_value = 0.7
    cav = g.smooth(g.math("SUBTRACT", 1.0, ao.outputs["AO"]), 0.05, 0.6)
    # 角(Bevelの法線と面の法線の差)
    bev = g.node("ShaderNodeBevel", samples=8)
    bev.inputs["Radius"].default_value = 0.045
    edge = g.math("SUBTRACT", 1.0, g.vm("DOT_PRODUCT", bev.outputs["Normal"], geo.outputs["Normal"]))
    edge = g.smooth(edge, 0.002, 0.05)
    n_small = g.node("ShaderNodeTexNoise")
    n_small.inputs["Scale"].default_value = 7.0
    n_small.inputs["Detail"].default_value = 4.0
    g.set(n_small.inputs["Vector"], obj)
    chip = g.smooth(n_small.outputs["Fac"], 0.5, 0.62)
    wear = g.math("MULTIPLY", g.math("MULTIPLY_ADD", chip, 0.75, 0.25), edge)
    wear = g.clamp01(g.math("MULTIPLY", wear, WEAR))
    n_big = g.node("ShaderNodeTexNoise")
    n_big.inputs["Scale"].default_value = 0.35
    n_big.inputs["Detail"].default_value = 6.0
    g.set(n_big.inputs["Vector"], obj)
    # 雨だれ: 縦に引き伸ばしたノイズ
    n_st = g.node("ShaderNodeTexNoise")
    n_st.inputs["Scale"].default_value = 2.2
    n_st.inputs["Detail"].default_value = 3.0
    g.set(n_st.inputs["Vector"], g.xyz(g.math("MULTIPLY", x, 1.6), g.math("MULTIPLY", y, 1.6),
                                         g.math("MULTIPLY", z, 0.12)))
    streak = g.smooth(n_st.outputs["Fac"], 0.5, 0.78)
    dirt = g.math("MULTIPLY_ADD", cav, 0.75, g.math("MULTIPLY", streak, 0.35))
    dirt = g.math("ADD", dirt, g.math("MULTIPLY", g.math("SUBTRACT", n_big.outputs["Fac"], 0.42), 0.6))
    dirt = g.clamp01(g.math("MULTIPLY", g.clamp01(dirt), DIRT))

    # 色: パネルごとに明るさと色相を少しずらす(寒色〜暖色)
    tint = g.lerp((0.955, 0.97, 1.0), (1.035, 1.01, 0.965), rr)
    tint = g.vm("SCALE", tint, scale=g.math("MULTIPLY_ADD", rg, 0.09, 0.955))
    tint = g.lerp((1.0, 1.0, 1.0), tint, PANEL)
    c = g.vm("MULTIPLY", BASE, tint)
    c = g.vm("SCALE", c, scale=g.math("SUBTRACT", 1.0, g.math("MULTIPLY", dirt, 0.45)))
    c = g.lerp(c, g.vm("MULTIPLY", c, (0.9, 0.8, 0.66)), g.math("MULTIPLY", dirt, 0.6))
    seam_p = g.math("MULTIPLY", seam_t, PANEL)
    bolt_p = g.math("MULTIPLY", bolt_t, PANEL)
    c = g.vm("SCALE", c, scale=g.math("SUBTRACT", 1.0, g.math("MULTIPLY", seam_p, 0.5)))
    c = g.lerp(c, g.vm("ADD", g.vm("SCALE", c, scale=1.45), (0.02, 0.02, 0.02)), bolt_p)
    c = g.lerp(c, (0.5, 0.5, 0.52), wear)
    # ツヤ(ベース色のアルファに入る): 汚れと継ぎ目で下げ、角と ボルトで上げる
    s = g.math("MULTIPLY", SPEC, g.math("SUBTRACT", 1.0, g.math("MULTIPLY", dirt, 0.5)))
    s = g.math("MULTIPLY", s, g.math("SUBTRACT", 1.0, g.math("MULTIPLY", seam_p, 0.7)))
    s = g.math("MULTIPLY_ADD", wear, 0.35, s)
    s = g.clamp01(g.math("MULTIPLY_ADD", bolt_p, 0.12, s))
    # 凹凸: 継ぎ目は溝、ボルトは出っ張り、パネルごとに高さを少しずらす
    h = g.math("MULTIPLY", seam_p, -0.012)
    h = g.math("MULTIPLY_ADD", bolt_p, 0.006, h)
    h = g.math("ADD", h, g.math("MULTIPLY", g.math("SUBTRACT", rb, 0.5), g.math("MULTIPLY", PANEL, 0.004)))
    bump = g.node("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 1.0
    bump.inputs["Distance"].default_value = 1.0
    g.set(bump.inputs["Height"], h)
    g.set(bump.inputs["Normal"], bev.outputs["Normal"])
    ng.links.new(c, go.inputs["Color"])
    ng.links.new(s, go.inputs["Spec"])
    ng.links.new(bump.outputs["Normal"], go.inputs["Normal"])
    return ng


# ------------------------------------------------------------
# マテリアル(焼き付けの出力を5つ持つ)
# ------------------------------------------------------------
SURF = {}


def make_mat(name, base=None, spec=0.3, panel=1.0, wear=1.0, dirt=1.0, pscale=1.0,
             emit=None, emit_vent=None, emit_dmg=None, base_fn=None, emit_fn=None, emit_dmg_fn=None,
             surface=True, smooth=0.4):
    """base: PNGに入るベース色。spec: ツヤ(アルファ。SPEC_IN_ALPHA のときだけ使う)。emit: 通常の発光。emit_vent: 放熱中の発光(省略時は emit)
    emit_dmg: 弱点にダメージが入ったときの発光(省略時は放熱中と同じ。ダメージが入るのは放熱中だけなので、放熱中の画像が土台)
    emit_dmg_fn(g): ダメージの発光をノードで作る関数(省略時は emit_fn と同じ)
    smooth: 滑らかさ(Boss2_Metallic.png の R)。ゲームのシェーダーで ツヤ = dot^(R*34+1)。
            このシェーダーは滑らかさが低いほどツヤが広く明るく出るので、白く飛ばないよう高めにする
    base_fn(g) / emit_fn(g): ノードで色を作る関数(縞模様・レンズのグラデーション)"""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    g = G(nt)
    base_sock = base_fn(g) if base_fn is not None else None
    if surface:
        sn = g.node("ShaderNodeGroup")
        sn.node_tree = SURF["surface"]
        g.set(sn.inputs["BaseColor"], base_sock if base_sock is not None else (*base, 1.0))
        sn.inputs["Spec"].default_value = spec
        sn.inputs["Panel"].default_value = panel
        sn.inputs["Wear"].default_value = wear
        sn.inputs["Dirt"].default_value = dirt
        sn.inputs["PanelScale"].default_value = pscale
        col, spc, nrm = sn.outputs["Color"], sn.outputs["Spec"], sn.outputs["Normal"]
    else:
        col = base_sock if base_sock is not None else None
        spc, nrm = None, None

    oc = g.node("ShaderNodeEmission", name="OUT_COLOR")
    g.set(oc.inputs["Color"], col if col is not None else (*base, 1.0))
    os_ = g.node("ShaderNodeEmission", name="OUT_SPEC")
    if spc is not None:
        g.set(os_.inputs["Color"], g.xyz(spc, spc, spc))
    else:
        os_.inputs["Color"].default_value = (spec, spec, spec, 1.0)
    osm = g.node("ShaderNodeEmission", name="OUT_SMOOTH")
    osm.inputs["Color"].default_value = (smooth, smooth, smooth, 1.0)
    emit_sock = emit_fn(g) if emit_fn is not None else None
    oe = g.node("ShaderNodeEmission", name="OUT_EMIT")
    ov = g.node("ShaderNodeEmission", name="OUT_EMIT_VENT")
    od = g.node("ShaderNodeEmission", name="OUT_EMIT_DAMAGE")
    black = (0.0, 0.0, 0.0, 1.0)
    if emit_sock is not None:
        g.set(oe.inputs["Color"], emit_sock)
        g.set(ov.inputs["Color"], emit_sock)
        g.set(od.inputs["Color"], emit_dmg_fn(g) if emit_dmg_fn is not None else emit_sock)
    else:
        oe.inputs["Color"].default_value = (*emit, 1.0) if emit is not None else black
        ev = emit_vent if emit_vent is not None else emit
        ov.inputs["Color"].default_value = (*ev, 1.0) if ev is not None else black
        ed = emit_dmg if emit_dmg is not None else ev
        od.inputs["Color"].default_value = (*ed, 1.0) if ed is not None else black
    on = g.node("ShaderNodeBsdfPrincipled", name="OUT_NORMAL")
    if nrm is not None:
        g.set(on.inputs["Normal"], nrm)
    g.set(on.inputs["Base Color"], col if col is not None else (*base, 1.0))
    on.inputs["Roughness"].default_value = 0.5
    out = g.node("ShaderNodeOutputMaterial", name="MatOut")
    nt.links.new(on.outputs[0], out.inputs["Surface"])
    m.diffuse_color = (*(base if base is not None else (0.2, 0.2, 0.2)), 1.0)
    return m


def hazard_fn(g):
    """黄と黒の斜めの縞(ハッチの前の縁)"""
    tc = g.node("ShaderNodeTexCoord")
    x, y, z = g.sep(tc.outputs["Object"])
    t = g.math("FRACT", g.math("DIVIDE", g.math("ADD", x, z), 0.42))
    f = g.smooth(t, 0.47, 0.53)
    return g.lerp((0.78, 0.6, 0.1), (0.06, 0.055, 0.05), f)


def lens_fn(center, rim_col, core_col):
    """発射口のレンズ: 中心が白く、外が色。細い同心円の筋"""
    def fn(g):
        tc = g.node("ShaderNodeTexCoord")
        d = g.vm("DISTANCE", tc.outputs["Object"], center)
        f = g.smooth(d, 0.12, 0.62, 1.0, 0.0)
        rings = g.math("MULTIPLY_ADD", g.math("SINE", g.math("MULTIPLY", d, 46.0)), 0.06, 0.94)
        c = g.lerp(rim_col, core_col, f)
        return g.vm("SCALE", c, scale=rings)
    return fn


def zip_tape_fn(g):
    """ジッパーの紫の布テープ。中心線から 0.27 の所に縫い目(破線)"""
    tc = g.node("ShaderNodeTexCoord")
    x, y, z = g.sep(tc.outputs["Object"])
    d = g.math("ABSOLUTE", g.math("SUBTRACT", g.math("ABSOLUTE", g.math("SUBTRACT", z, ZIP_Z)), 0.27))
    line = g.smooth(d, 0.012, 0.024, 1.0, 0.0)
    dash = g.smooth(g.math("FRACT", g.math("DIVIDE", x, 0.13)), 0.55, 0.62, 1.0, 0.0)
    return g.lerp((0.3, 0.12, 0.46), (0.62, 0.45, 0.82), g.math("MULTIPLY", line, dash))


def zip_void_fn(g):
    """ジッパーの奥の紫の闇(発光): 渦のようなむら。中心線の近くほど明るい"""
    tc = g.node("ShaderNodeTexCoord")
    x, y, z = g.sep(tc.outputs["Object"])
    nz = g.node("ShaderNodeTexNoise")
    nz.inputs["Scale"].default_value = 2.2
    nz.inputs["Detail"].default_value = 4.0
    nz.inputs["Distortion"].default_value = 3.0
    g.set(nz.inputs["Vector"], tc.outputs["Object"])
    c = g.lerp((0.1, 0.02, 0.24), (0.5, 0.18, 0.92), g.smooth(nz.outputs["Fac"], 0.35, 0.72))
    near = g.smooth(g.math("ABSOLUTE", g.math("SUBTRACT", z, ZIP_Z)), 0.0, 0.3, 1.0, 0.55)
    return g.vm("SCALE", c, scale=near)


def build_materials():
    SURF["panels"] = build_panel_group()
    SURF["surface"] = build_surface_group(SURF["panels"])
    lens_l = Vector((-POD_X, -3.93, POD_Z))
    lens_r = Vector((POD_X, -3.93, POD_Z))
    # ポッド(弱点)の色: 黄色に統一(有効な部位・弱点=黄色)。ダメージを受けたときは赤
    # 発光は「ベース色×明るさ + 発光」の足し算なので、赤に変わったとき黄色が残らない(橙にならない)よう、
    # ベース色は暗めの黄土色にして、黄色の大部分を発光で出す
    pod_yellow = (0.62, 0.5, 0.14)
    pod_red = (0.95, 0.1, 0.05)
    return {
        # 主装甲: 青みのある暗い灰色(曇り空 168,174,183 より十分暗い)
        "hull": make_mat("B2_Hull", (0.2, 0.215, 0.235), spec=0.3, smooth=0.42),
        # 骨組み・関節・へこみ: 暖かみのある黒
        "dark": make_mat("B2_Dark", (0.1, 0.095, 0.092), spec=0.2, panel=0.6, smooth=0.35),
        # 肩当て・ポッドの装甲・眉: 1段明るい灰色
        "accent": make_mat("B2_Accent", (0.34, 0.35, 0.365), spec=0.32, smooth=0.45),
        # 縁取り: 鈍い真鍮色
        "brass": make_mat("B2_Brass", (0.42, 0.33, 0.17), spec=0.55, panel=0.0, wear=0.6, smooth=0.55),
        "hazard": make_mat("B2_Hazard", spec=0.25, panel=0.0, base_fn=hazard_fn, smooth=0.4),
        "scorch": make_mat("B2_Scorch", (0.05, 0.045, 0.042), spec=0.1, panel=0.0, wear=0.3, smooth=0.3),
        # ポッドの装甲の下(放熱口の周り)。焼けた金属の色
        "core": make_mat("B2_Core", (0.13, 0.105, 0.115), spec=0.25, panel=0.4, pscale=0.5, smooth=0.35),
        # 放熱口: 通常の発光では光らず、放熱中だけ黄色く光る。ダメージを受けたときは赤
        # 光る所は滑らかさを最大にして、ツヤが色にかぶって白くならないようにする
        "vent": make_mat("B2_Vent", (0.16, 0.13, 0.04), spec=0.1, emit=(0.0, 0.0, 0.0),
                         emit_vent=(0.82, 0.6, 0.12), emit_dmg=(1.0, 0.1, 0.04), surface=False, smooth=1.0),
        "vent_hot": make_mat("B2_VentHot", (0.2, 0.17, 0.05), spec=0.1, emit=(0.0, 0.0, 0.0),
                             emit_vent=(1.0, 0.92, 0.42), emit_dmg=(1.0, 0.38, 0.22), surface=False, smooth=1.0),
        # 放熱の装甲(開く蓋): くすんだ黄色の塗装。機体になじむよう、ほかの装甲と同じ汚れ・塗装はがれを入れ、
        # 発光はごく弱く(陰影が残る)。ダメージのときだけ強い赤を足す
        "pod_armor": make_mat("B2_PodArmor", (0.34, 0.27, 0.09), spec=0.3, panel=1.0, wear=1.0, dirt=1.0,
                              emit=(0.08, 0.06, 0.01), emit_dmg=(0.95, 0.02, 0.02), smooth=0.45),
        # ポッドの光る所(左右とも同じ黄色)。白く飛ばない強さ
        "pod_glow": make_mat("B2_PodGlow", (0.25, 0.2, 0.04), spec=0.05, emit=pod_yellow, emit_dmg=pod_red,
                             surface=False, smooth=1.0),
        "lens_l": make_mat("B2_LensL", (0.25, 0.2, 0.04), spec=0.05, surface=False, smooth=1.0,
                           emit_fn=lens_fn(lens_l, pod_yellow, (1.0, 0.95, 0.7)),
                           emit_dmg_fn=lens_fn(lens_l, pod_red, (1.0, 0.55, 0.45))),
        "lens_r": make_mat("B2_LensR", (0.25, 0.2, 0.04), spec=0.05, surface=False, smooth=1.0,
                           emit_fn=lens_fn(lens_r, pod_yellow, (1.0, 0.95, 0.7)),
                           emit_dmg_fn=lens_fn(lens_r, pod_red, (1.0, 0.55, 0.45))),
        # 目: 青白く(赤は使わない)。白く飛ばない強さ
        "eye": make_mat("B2_Eye", (0.12, 0.13, 0.15), spec=0.0, emit=(0.62, 0.76, 0.86), surface=False, smooth=1.0),
        "engine": make_mat("B2_Engine", (0.15, 0.25, 0.32), spec=0.05, emit=(0.4, 0.68, 0.9), surface=False,
                           smooth=1.0),
        # ロケットの発射口のジッパー(紫=ジッパー。黄=弱点・赤=ダメージと混ぜない。登場ムービー・扉・網と同じ色)
        "zip_tape": make_mat("B2_ZipTape", spec=0.12, panel=0.0, wear=0.25, dirt=0.5, base_fn=zip_tape_fn, smooth=0.3),
        "zip_metal": make_mat("B2_ZipMetal", (0.74, 0.73, 0.8), spec=0.6, panel=0.0, wear=0.3, dirt=0.3, smooth=0.62),
        "zip_void": make_mat("B2_ZipVoid", (0.04, 0.01, 0.08), spec=0.0, surface=False, smooth=1.0,
                             emit_fn=zip_void_fn),
        "zip_gem": make_mat("B2_ZipGem", (0.3, 0.12, 0.5), spec=0.05, emit=(0.72, 0.4, 1.0), surface=False,
                            smooth=1.0),
    }


# ------------------------------------------------------------
# 形を作る道具
# ------------------------------------------------------------
def octagon(w, h, c):
    """幅±w・高さ±h・角の面取りcの八角形"""
    return [(-w, -h + c), (-w + c, -h), (w - c, -h), (w, -h + c),
            (w, h - c), (w - c, h), (-w + c, h), (-w, h - c)]


def ring_loft(bm, rings, cap0=True, cap1=True):
    vr = [[bm.verts.new(Vector(p)) for p in r] for r in rings]
    n = len(vr[0])
    for a, b in zip(vr[:-1], vr[1:]):
        for i in range(n):
            j = (i + 1) % n
            bm.faces.new((a[i], a[j], b[j], b[i]))
    if cap0:
        bm.faces.new(list(reversed(vr[0])))
    if cap1:
        bm.faces.new(vr[-1])
    return vr


def rings_y(profile, sections):
    """sections: (y, sx, sz, cx, cz)。点 = (cx + x*sx, y, cz + z*sz)"""
    return [[(cx + x * sx, y, cz + z * sz) for (x, z) in profile] for (y, sx, sz, cx, cz) in sections]


def oct_rings_y(cx, cz, sections):
    """sections: (y, w, h, c)"""
    return [[(cx + u, y, cz + v) for (u, v) in octagon(w, h, c)] for (y, w, h, c) in sections]


def plate(bm, pts, t, origin, u, v):
    """平面の多角形 pts(u,v) を厚さ t で押し出す(origin を中心に両側へ t/2)"""
    origin, u, v = Vector(origin), Vector(u).normalized(), Vector(v).normalized()
    n = u.cross(v).normalized()
    r0 = [origin + u * a + v * b - n * (t / 2) for a, b in pts]
    r1 = [origin + u * a + v * b + n * (t / 2) for a, b in pts]
    ring_loft(bm, [r0, r1])


def frame_of(d, up_hint=(0.0, 0.0, 1.0)):
    d = Vector(d).normalized()
    up = Vector(up_hint)
    if abs(d.dot(up)) > 0.95:
        up = Vector((0.0, 1.0, 0.0))
    s = up.cross(d).normalized()
    u = d.cross(s).normalized()
    return s, u


def taper(bm, pts, up_hint=(0.0, 0.0, 1.0), chamfer=0.3):
    """pts: [(中心, 幅の半分, 高さの半分), ...] をつないだ先細りの柱(角は面取り)"""
    rings = []
    for i, (p, w, h) in enumerate(pts):
        p = Vector(p)
        if i < len(pts) - 1:
            d = Vector(pts[i + 1][0]) - p
        else:
            d = p - Vector(pts[i - 1][0])
        s, u = frame_of(d, up_hint)
        c = min(w, h) * chamfer
        rings.append([p + s * a + u * b for (a, b) in octagon(w, h, c)])
    ring_loft(bm, rings)


def cylinder(bm, center, radius, depth, axis="Y", segments=16, radius2=None):
    if radius2 is None:
        radius2 = radius
    rot = Matrix.Identity(4)
    if axis == "Y":
        rot = Matrix.Rotation(math.radians(90), 4, "X")
    elif axis == "X":
        rot = Matrix.Rotation(math.radians(90), 4, "Y")
    mat = Matrix.Translation(center) @ rot
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segments,
                          radius1=radius, radius2=radius2, depth=depth, matrix=mat)


def cyl_between(bm, p0, p1, r, segments=12, r1=None):
    p0, p1 = Vector(p0), Vector(p1)
    d = p1 - p0
    q = d.normalized().to_track_quat("Z", "Y")
    mat = Matrix.Translation((p0 + p1) / 2) @ q.to_matrix().to_4x4()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segments,
                          radius1=r, radius2=(r1 if r1 is not None else r), depth=d.length, matrix=mat)


def box(bm, center, size, rot=None):
    mat = Matrix.Translation(center)
    if rot is not None:
        mat = mat @ rot
    mat = mat @ Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    bmesh.ops.create_cube(bm, size=1.0, matrix=mat)


MIRROR_X = Matrix.Scale(-1.0, 4, (1.0, 0.0, 0.0))


def finish_object(coll, name, bm, mat, bone, bevel=0.0, segs=1, transform=None):
    if transform is not None:
        bmesh.ops.transform(bm, matrix=transform, verts=bm.verts)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(name, me)
    coll.objects.link(ob)
    me.materials.append(mat)
    if bevel > 0.0:
        mod = ob.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = segs
        mod.limit_method = "ANGLE"
        mod.angle_limit = math.radians(32)
        mod.harden_normals = False
        dg = bpy.context.evaluated_depsgraph_get()
        ev = ob.evaluated_get(dg)
        new_me = bpy.data.meshes.new_from_object(ev)
        ob.modifiers.clear()
        old = ob.data
        ob.data = new_me
        bpy.data.meshes.remove(old)
        new_me.name = name
    # 5角形以上の面は三角形に分ける(FBXで接線を書き出すため。へこんだ多角形もあるので耳切り法)
    bm3 = bmesh.new()
    bm3.from_mesh(ob.data)
    ngons = [f for f in bm3.faces if len(f.verts) > 4]
    if ngons:
        bmesh.ops.triangulate(bm3, faces=ngons, quad_method="BEAUTY", ngon_method="EAR_CLIP")
    bm3.to_mesh(ob.data)
    bm3.free()
    for poly in ob.data.polygons:
        poly.use_smooth = False
    vg = ob.vertex_groups.new(name=bone)
    vg.add(list(range(len(ob.data.vertices))), 1.0, "REPLACE")
    return ob


class Parts:
    """部品を作ってためておく。right=True の部品は左右に作る(左は X を反転)"""
    def __init__(self, coll):
        self.coll = coll
        self.list = []
        self.count = 0

    def add(self, fn, mat, bone, bevel=0.0, segs=1, mirror_bone=None):
        """fn(bm) で形を作る。mirror_bone があれば、X を反転したものを mirror_bone に作る"""
        for side_bone, tr in ((bone, None), (mirror_bone, MIRROR_X)):
            if side_bone is None:
                continue
            bm = bmesh.new()
            fn(bm)
            self.count += 1
            self.list.append(finish_object(self.coll, "B2p_%03d" % self.count, bm, mat, side_bone,
                                           bevel=bevel, segs=segs, transform=tr))


# ------------------------------------------------------------
# 部品の位置(Blenderの座標、m)
# ------------------------------------------------------------
POD_X = 12.6       # ポッドの中心の左右(ゲームで ±1260)
POD_Z = 4.4        # ポッドの中心の高さ(ゲームで +440)
HINGE_Y = 2.3      # 放熱の装甲の付け根(後ろ側)
ARMOR_W = 1.92     # 放熱の装甲の外側の半径
ARMOR_T = 0.16     # 放熱の装甲の厚さ
SHOULDER = Vector((4.2, 0.5, 1.7))
ELBOW = Vector((8.4, 1.4, 2.5))
WRIST = Vector((11.4, 2.9, 4.2))
HATCH_HINGE = Vector((0.0, -1.9, -3.3))
ROCKET_X = (-1.08, -0.36, 0.36, 1.08)
ROCKET_Z = -2.75

# ロケットの発射口のジッパー(12/3、ユーザー「ロケットの発射口がそもそもジッパーになっている」。ハッチの代わり)
# 台の正面(y = -5.3)に横向きのジッパー。RocketOpen で引き手が左端から右端へ走って開き、中は紫の闇。
# RocketClose で引き手が戻って閉じる。目印 Muzzle_Rocket_* はジッパーの中心線の上(闇からロケットが出る)
ZIP_XL, ZIP_XR = -2.15, 2.15   # ジッパーの左端・右端(ゲームで ±215。ボスは1.5倍なので画面では ±322)
ZIP_Z = ROCKET_Z               # 中心線の高さ
ZIP_Y = -5.3                   # 台の正面
ZIP_SEG = 12                   # 上下の唇を動かすボーンの数(片側)。間は重みで補間して、なめらかに曲げる
ZIP_HMAX = 0.5                 # 開ききったときの唇の高さ(中心線から。テープの外の縁が台の正面の上下の端に届く)
ZIP_PITCH = 0.16               # 歯の間隔

# 胴の断面(正面から見た形。下へとがる盾形)
TORSO_PROFILE = [(0.0, 2.75), (1.1, 2.55), (3.3, 2.05), (4.3, 1.1), (4.15, -0.4), (2.9, -1.9),
                 (1.2, -2.6), (0.0, -2.75), (-1.2, -2.6), (-2.9, -1.9), (-4.15, -0.4), (-4.3, 1.1),
                 (-3.3, 2.05), (-1.1, 2.55)]
HEAD_PROFILE = [(0.0, 1.55), (1.45, 1.38), (2.45, 0.72), (2.6, -0.3), (1.75, -1.45), (0.65, -2.1),
                (0.0, -2.2), (-0.65, -2.1), (-1.75, -1.45), (-2.6, -0.3), (-2.45, 0.72), (-1.45, 1.38)]


def build_body(P, M):
    B = "Body"
    # 胴
    P.add(lambda bm: ring_loft(bm, rings_y(TORSO_PROFILE, [
        (-4.6, 0.8, 0.8, 0.0, -0.1), (-3.4, 0.97, 0.95, 0.0, 0.0), (2.8, 1.0, 1.0, 0.0, 0.0),
        (5.6, 0.86, 0.86, 0.0, 0.1), (7.3, 0.62, 0.66, 0.0, 0.15)])), M["hull"], B, bevel=0.07)
    # 頭(前の面は平らな顔の板)
    P.add(lambda bm: ring_loft(bm, rings_y(HEAD_PROFILE, [
        (-6.9, 0.8, 0.78, 0.0, -0.2), (-6.3, 0.95, 0.93, 0.0, -0.08), (-4.6, 1.0, 1.0, 0.0, 0.0),
        (-3.4, 0.98, 0.98, 0.0, 0.02)])), M["dark"], B, bevel=0.06)
    # 目: 内側が下がった、にらむ2本(顔の板から少し出す)
    def eyes(bm):
        for sx in (-1, 1):
            pts = [(0.2, 0.0), (1.62, 0.26), (1.56, 0.7), (0.56, 0.44)]
            pts = [(sx * a, b) for a, b in pts]
            if sx < 0:
                pts.reverse()
            plate(bm, pts, 0.1, (0.0, -6.93, 0.0), (1, 0, 0), (0, 0, 1))
    P.add(eyes, M["eye"], B)
    # 目の周りの暗いくぼみ(光る線を引き立てる)
    def sockets(bm):
        for sx in (-1, 1):
            pts = [(0.06, -0.12), (1.76, 0.14), (1.7, 0.84), (0.46, 0.56)]
            pts = [(sx * a, b) for a, b in pts]
            if sx < 0:
                pts.reverse()
            plate(bm, pts, 0.06, (0.0, -6.9, 0.0), (1, 0, 0), (0, 0, 1))
    P.add(sockets, M["scorch"], B)
    # 眉: 中央が下がったV字の板。顔より前へ張り出して、目に影を落とす
    def brow(bm):
        pts = [(-2.2, 1.12), (-2.0, 0.95), (0.0, 0.5), (2.0, 0.95), (2.2, 1.12), (1.95, 1.4),
               (0.0, 0.92), (-1.95, 1.4)]
        plate(bm, pts, 0.55, (0.0, -7.1, 0.0), (1, 0, 0), (0, 0, 1))
    P.add(brow, M["accent"], B, bevel=0.05)
    # 鼻すじ(眉の中心から口の上まで)
    P.add(lambda bm: plate(bm, [(-0.14, 0.55), (0.14, 0.55), (0.11, -0.4), (0.0, -0.55), (-0.11, -0.4)],
                           0.18, (0.0, -6.95, 0.0), (1, 0, 0), (0, 0, 1)), M["accent"], B, bevel=0.03)
    # 口のグリル(暗い台形と縦の羽板)
    P.add(lambda bm: plate(bm, [(-1.15, -0.62), (1.15, -0.62), (0.85, -1.3), (-0.85, -1.3)],
                           0.05, (0.0, -6.91, 0.0), (1, 0, 0), (0, 0, 1)), M["scorch"], B)
    def mouth_slats(bm):
        for k in range(7):
            x = -0.75 + k * 0.25
            top = -0.66
            bot = -1.26 + abs(x) * 0.25
            box(bm, (x, -6.97, (top + bot) / 2), (0.09, 0.12, top - bot))
    P.add(mouth_slats, M["hull"], B)
    # ほおの板(顔の下の斜めの面に重ねる)
    P.add(lambda bm: plate(bm, [(1.25, -0.55), (1.92, -0.3), (1.48, -1.15), (1.0, -1.45)], 0.12,
                           (0.0, -6.93, 0.0), (1, 0, 0), (0, 0, 1)), M["accent"], B, bevel=0.03, mirror_bone=B)
    # 牙(あごの左右から前へ突き出す)
    def fangs(bm):
        for sx in (-1, 1):
            taper(bm, [((sx * 1.05, -6.2, -1.5), 0.3, 0.36), ((sx * 0.95, -7.2, -1.72), 0.2, 0.22),
                       ((sx * 0.72, -8.0, -2.05), 0.035, 0.035)], up_hint=(0, 0, 1))
    P.add(fangs, M["dark"], B, bevel=0.03)
    # 顔の横の吸気口(暗い四角と横の羽板)
    def intake_frame(bm):
        for sx in (-1, 1):
            box(bm, (sx * 3.15, -4.62, 0.15), (1.0, 0.3, 1.7))
    P.add(intake_frame, M["dark"], B, bevel=0.05)
    def intake_slats(bm):
        for sx in (-1, 1):
            for k in range(5):
                rot = Matrix.Rotation(math.radians(-28), 4, "X")
                box(bm, (sx * 3.15, -4.86, -0.5 + k * 0.32), (0.82, 0.06, 0.2), rot)
    P.add(intake_slats, M["hull"], B)
    P.add(lambda bm: [box(bm, (sx * 3.15, -4.785, 0.15), (0.84, 0.015, 1.52)) for sx in (-1, 1)],
          M["scorch"], B)

    # 背中: 盛り上がった背骨の板と、後ろへ流れるトサカ
    P.add(lambda bm: plate(bm, [(-1.0, -3.6), (1.0, -3.6), (1.5, 0.0), (1.2, 5.6), (-1.2, 5.6), (-1.5, 0.0)],
                           0.4, (0.0, 0.0, 2.72), (1, 0, 0), (0, 1, 0)), M["accent"], B, bevel=0.07)
    P.add(lambda bm: plate(bm, [(-2.2, 2.85), (5.4, 2.85), (6.6, 3.3), (5.2, 4.75), (2.9, 4.4), (0.2, 3.45)],
                           0.38, (0.0, 0.0, 0.0), (0, 1, 0), (0, 0, 1)), M["dark"], B, bevel=0.06)
    # 後ろの小さなひれ(外へ傾ける)
    def tail_fins(bm):
        plate(bm, [(3.6, -0.2), (6.6, -0.2), (7.6, 1.7), (6.0, 1.7)], 0.22, (0.0, 0.0, 0.0), (0, 1, 0), (0, 0, 1))
    for sx in (-1, 1):
        tr = Matrix.Translation((sx * 2.3, 0.0, 1.6)) @ Matrix.Rotation(math.radians(24 * sx), 4, "Y")
        P.add(lambda bm, tr=tr: (tail_fins(bm), bmesh.ops.transform(bm, matrix=tr, verts=bm.verts)),
              M["accent"], B, bevel=0.03)

    # 横の装甲(すそ)。下が外へ開く
    def skirt(bm):
        plate(bm, [(-3.8, 0.9), (5.0, 0.9), (4.2, -1.9), (-2.6, -2.4)], 0.36, (0.0, 0.0, 0.0), (0, 1, 0), (0, 0, 1))
        bmesh.ops.transform(bm, matrix=Matrix.Translation((4.5, 0.0, 0.0)) @ Matrix.Rotation(math.radians(-12), 4, "Y"),
                            verts=bm.verts)
    P.add(skirt, M["dark"], B, bevel=0.06, mirror_bone=B)
    def skirt_stripe(bm):
        plate(bm, [(-3.2, 0.5), (4.4, 0.5), (4.25, 0.1), (-3.1, 0.1)], 0.12, (0.0, 0.0, 0.0), (0, 1, 0), (0, 0, 1))
        plate(bm, [(-2.4, -1.6), (3.6, -1.35), (3.5, -1.7), (-2.3, -1.95)], 0.12, (0.0, 0.0, 0.0), (0, 1, 0), (0, 0, 1))
        bmesh.ops.transform(bm, matrix=Matrix.Translation((4.74, 0.0, 0.0)) @ Matrix.Rotation(math.radians(-12), 4, "Y"),
                            verts=bm.verts)
    P.add(skirt_stripe, M["accent"], B, bevel=0.02, mirror_bone=B)
    # 横の配管
    P.add(lambda bm: cyl_between(bm, (3.95, -3.2, 1.25), (3.7, 5.2, 1.4), 0.17, 10), M["dark"], B,
          mirror_bone=B)

    # 下の浮遊用の噴射口(4つ)
    def hover(bm):
        for y in (-0.8, 4.2):
            cylinder(bm, (2.7, y, -2.45), 0.72, 0.62, axis="Z", segments=14, radius2=0.62)
    P.add(hover, M["dark"], B, bevel=0.03, mirror_bone=B)
    P.add(lambda bm: [cylinder(bm, (2.7, y, -2.78), 0.5, 0.05, axis="Z", segments=14) for y in (-0.8, 4.2)],
          M["engine"], B, mirror_bone=B)
    P.add(lambda bm: [cylinder(bm, (2.7, y, -2.62), 0.78, 0.1, axis="Z", segments=14) for y in (-0.8, 4.2)],
          M["brass"], B, mirror_bone=B)

    # 後ろのエンジン
    def engine(bm):
        ring_loft(bm, oct_rings_y(1.9, -0.15, [(6.6, 0.95, 0.95, 0.36), (7.6, 1.08, 1.08, 0.4),
                                               (8.4, 1.25, 1.25, 0.46), (8.4, 1.05, 1.05, 0.4),
                                               (8.05, 0.98, 0.98, 0.37)]))
    P.add(engine, M["dark"], B, bevel=0.04, mirror_bone=B)
    P.add(lambda bm: cylinder(bm, (1.9, 8.08, -0.15), 0.92, 0.04, axis="Y", segments=16), M["engine"], B,
          mirror_bone=B)
    P.add(lambda bm: cyl_between(bm, (0.9, 5.4, 2.3), (1.35, 8.2, 3.7), 0.05, 6), M["dark"], B, mirror_bone=B)

    # ロケットの台(胴の下の前)。正面から見て下がすぼまる台形。正面がジッパーの発射口(build_rocket_zipper)
    # 12/3: ハッチと4本の筒をやめ、ジッパーが大きく見えるよう台を広げた(前は ±1.75、高さ 1.25)
    rack = [(-2.65, -1.85), (2.65, -1.85), (2.3, -3.65), (-2.3, -3.65)]
    P.add(lambda bm: ring_loft(bm, rings_y(rack, [(-5.3, 1.0, 1.0, 0.0, 0.0), (-2.0, 1.0, 1.0, 0.0, 0.0)])),
          M["dark"], B, bevel=0.06)
    build_rocket_zipper(P, M)


# ------------------------------------------------------------
# ロケットの発射口のジッパー
# 上下のテープと歯は、唇のボーン(Zip_T00〜/Zip_B00〜、左端から右端へ等間隔)に、x の位置で2本へ重みを分けて付ける。
# ボーンは上下に動くだけなので、間はまっすぐ補間され、唇がなめらかに曲がる。
# 奥の闇は、上の縁を上の唇、下の縁を下の唇、真ん中を胴に付ける(開いた分だけ広がり、閉じるとテープの後ろに隠れる)
# ------------------------------------------------------------
def zip_bone_x(i):
    return ZIP_XL + (ZIP_XR - ZIP_XL) * i / (ZIP_SEG - 1)


def zip_weights(x, row):
    """x の位置の、唇のボーン2本への重み(row = "T" 上 / "B" 下)"""
    f = (x - ZIP_XL) / (ZIP_XR - ZIP_XL) * (ZIP_SEG - 1)
    f = max(0.0, min(ZIP_SEG - 1.0, f))
    i = min(int(f), ZIP_SEG - 2)
    w = f - i
    return [("Zip_%s%02d" % (row, i), 1.0 - w), ("Zip_%s%02d" % (row, i + 1), w)]


def finish_weighted(P, fn, mat, weight_fn, bevel=0.0):
    """finish_object で作ってから、頂点ごとの重みに付け替える。weight_fn(co) -> [(ボーン, 重み), ...]"""
    bm = bmesh.new()
    fn(bm)
    P.count += 1
    ob = finish_object(P.coll, "B2p_%03d" % P.count, bm, mat, "Body", bevel=bevel)
    ob.vertex_groups.remove(ob.vertex_groups["Body"])
    for v in ob.data.vertices:
        for name, w in weight_fn(v.co):
            if w <= 0.0:
                continue
            vg = ob.vertex_groups.get(name) or ob.vertex_groups.new(name=name)
            vg.add([v.index], w, "REPLACE")
    P.list.append(ob)
    return ob


def strip(bm, x0, x1, z0, z1, y0, y1, nx):
    """x 方向に nx 個に分けた箱(曲げるため)"""
    rings = []
    for i in range(nx + 1):
        x = x0 + (x1 - x0) * i / nx
        rings.append([(x, y0, z0), (x, y0, z1), (x, y1, z1), (x, y1, z0)])
    ring_loft(bm, rings)


def build_rocket_zipper(P, M):
    B, S = "Body", "Zip_Slider"
    z0, yf = ZIP_Z, ZIP_Y
    nx = 43  # テープと闇を曲げるための分割(0.1ごと)

    def by_row(co):
        return zip_weights(co.x, "T" if co.z > z0 else "B")

    def void_weights(co):
        if abs(co.z - z0) < 0.15:
            return [("Body", 1.0)]
        return by_row(co)

    # 奥の闇(テープより奥、台の正面より手前)。上下の半分ずつ、薄い箱
    def void(bm):
        strip(bm, ZIP_XL + 0.04, ZIP_XR - 0.04, z0, z0 + 0.3, yf - 0.035, yf - 0.015, nx)
        strip(bm, ZIP_XL + 0.04, ZIP_XR - 0.04, z0 - 0.3, z0, yf - 0.035, yf - 0.015, nx)
    finish_weighted(P, void, M["zip_void"], void_weights)
    # 布テープ(上下)。中心線から 0.04〜0.40
    finish_weighted(P, lambda bm: (strip(bm, ZIP_XL, ZIP_XR, z0 + 0.04, z0 + 0.40, yf - 0.09, yf - 0.03, nx),
                                   strip(bm, ZIP_XL, ZIP_XR, z0 - 0.40, z0 - 0.04, yf - 0.09, yf - 0.03, nx)),
                    M["zip_tape"], by_row)
    # 金属の歯: 上は中心線より少し下まで、下は少し上まで出て、閉じると噛み合う(上下で半ピッチずらす)
    # 歯の先は中心線を越えるので、高さではなく上下の部品ごとに唇のボーンを決める
    n = int((ZIP_XR - ZIP_XL) / ZIP_PITCH)
    def teeth(bm, sign):
        for k in range(n if sign > 0 else n - 1):
            x = ZIP_XL + ZIP_PITCH * (k + 0.5) + (0.0 if sign > 0 else ZIP_PITCH / 2)
            box(bm, (x, yf - 0.08, z0 + sign * 0.035), (0.11, 0.1, 0.17))
    finish_weighted(P, lambda bm: teeth(bm, 1), M["zip_metal"], lambda co: zip_weights(co.x, "T"), bevel=0.02)
    finish_weighted(P, lambda bm: teeth(bm, -1), M["zip_metal"], lambda co: zip_weights(co.x, "B"), bevel=0.02)
    # 両端の止め金具(胴に固定)
    P.add(lambda bm: [box(bm, (x, yf - 0.07, z0), (0.14, 0.14, 0.9)) for x in (ZIP_XL - 0.12, ZIP_XR + 0.12)],
          M["zip_metal"], B, bevel=0.03)
    # 引き手(Zip_Slider。休みの位置は左端)。本体は正面から見て台形で、広い側(開いた所の側)が左
    sx = ZIP_XL
    P.add(lambda bm: plate(bm, [(-0.3, -0.25), (0.26, -0.15), (0.26, 0.15), (-0.3, 0.25)], 0.2,
                           (sx, yf - 0.2, z0), (1, 0, 0), (0, 0, 1)), M["zip_metal"], S, bevel=0.04)
    # 光る石と、下へ垂れる持ち手(紫の溝が光る)
    P.add(lambda bm: cylinder(bm, (sx - 0.05, yf - 0.31, z0), 0.075, 0.04, axis="Y", segments=12), M["zip_gem"], S)
    P.add(lambda bm: plate(bm, [(-0.07, -0.1), (0.07, -0.1), (0.09, -0.62), (-0.09, -0.62)], 0.05,
                           (sx + 0.08, yf - 0.33, z0), (1, 0, 0), (0, 0, 1)), M["zip_metal"], S, bevel=0.015)
    P.add(lambda bm: plate(bm, [(-0.025, -0.2), (0.025, -0.2), (0.03, -0.55), (-0.03, -0.55)], 0.02,
                           (sx + 0.08, yf - 0.365, z0), (1, 0, 0), (0, 0, 1)), M["zip_gem"], S)


def build_arm(P, M):
    """右の腕を作り、X を反転して左も作る(Arm_R / Arm_L)"""
    R, L = "Arm_R", "Arm_L"

    def arm_frame(d):
        # s: 腕の向きに垂直で後ろ(+Y)寄り、u: 上寄り
        dn = Vector(d).normalized()
        y = Vector((0.0, 1.0, 0.0))
        s = (y - dn * dn.dot(y)).normalized()
        u = dn.cross(s).normalized()
        if u.z < 0:
            u = -u
        return s, u

    def arm_ring(c, d, w, h):
        s, u = arm_frame(d)
        prof = [(-w, 0.15 * h), (-0.72 * w, h), (0.55 * w, h), (w, 0.35 * h), (w, -0.5 * h), (0.45 * w, -h),
                (-0.6 * w, -h), (-w, -0.45 * h)]
        return [c + s * a + u * b for a, b in prof]

    def arm_loft(p0, p1, sizes):
        def fn(bm):
            d = p1 - p0
            rings = []
            for t, w, h in sizes:
                rings.append(arm_ring(p0 + d * t, d, w, h))
            ring_loft(bm, rings)
        return fn

    sh = SHOULDER + Vector((0.15, 0.0, 0.1))
    P.add(arm_loft(sh, ELBOW, [(0.0, 1.25, 0.95), (0.55, 1.1, 0.86), (1.0, 0.95, 0.78)]), M["hull"], R,
          bevel=0.06, mirror_bone=L)
    P.add(arm_loft(ELBOW, WRIST, [(0.0, 0.88, 0.72), (0.5, 0.8, 0.66), (1.0, 0.75, 0.62)]), M["hull"], R,
          bevel=0.05, mirror_bone=L)

    # 腕の上の装甲板
    def arm_plate(p0, p1, w, h, t0, t1):
        def fn(bm):
            d = (p1 - p0)
            ln = d.length
            dn = d.normalized()
            s, u = arm_frame(d)
            org = p0 + u * (h + 0.06)
            pts = [(ln * t0, -0.95 * w), (ln * t1 - 0.3, -0.85 * w), (ln * t1, -0.3 * w), (ln * t1, 0.7 * w),
                   (ln * t0 + 0.4, 0.75 * w)]
            plate(bm, pts, 0.16, org, dn, s)
        return fn
    P.add(arm_plate(sh, ELBOW, 1.1, 0.86, 0.12, 0.88), M["accent"], R, bevel=0.04, mirror_bone=L)
    P.add(arm_plate(ELBOW, WRIST, 0.8, 0.66, 0.15, 0.85), M["accent"], R, bevel=0.04, mirror_bone=L)

    # 肩とひじの関節
    P.add(lambda bm: cylinder(bm, SHOULDER, 1.15, 2.8, axis="Y", segments=16), M["dark"], R, bevel=0.05,
          mirror_bone=L)
    P.add(lambda bm: cylinder(bm, ELBOW, 0.74, 2.1, axis="Y", segments=16), M["dark"], R, bevel=0.05,
          mirror_bone=L)
    # ひじの蓋: 細い真鍮の輪と、その内側の暗い蓋(正面から黄色い丸に見えないように)
    P.add(lambda bm: [cylinder(bm, ELBOW + Vector((0.0, dy, 0.0)), 0.5, 0.08, axis="Y", segments=16)
                      for dy in (-1.07, 1.07)], M["brass"], R, mirror_bone=L)
    P.add(lambda bm: [cylinder(bm, ELBOW + Vector((0.0, dy, 0.0)), 0.4, 0.12, axis="Y", segments=8)
                      for dy in (-1.1, 1.1)], M["dark"], R, bevel=0.03, mirror_bone=L)
    P.add(lambda bm: cylinder(bm, SHOULDER + Vector((0.0, -1.45, 0.0)), 0.72, 0.12, axis="Y", segments=16),
          M["brass"], R, mirror_bone=L)
    # 腕の下の油圧の筒(肩→ひじ)
    def piston(bm):
        a = SHOULDER + Vector((0.6, -0.2, -0.95))
        b = ELBOW + Vector((-0.6, -0.2, -0.75))
        m = a.lerp(b, 0.55)
        cyl_between(bm, a, m, 0.2, 10)
        cyl_between(bm, m - (b - a).normalized() * 0.2, b, 0.12, 10)
    P.add(piston, M["brass"], R, mirror_bone=L)
    # 手首の台(ポッドの後ろをつかむ)
    P.add(lambda bm: box(bm, WRIST + Vector((0.55, 0.0, -0.55)), (1.3, 1.3, 0.7)), M["dark"], R, bevel=0.05,
          mirror_bone=L)

    # 腕の下に垂れる3枚の刃(正面から見ると、爪が並ぶ)
    def blade(root, ln, yaw, tilt):
        def fn(bm):
            pts = [(-0.42, 0.25), (0.42, 0.25), (0.66, -0.55 * ln), (0.4, -1.0 * ln), (-0.12, -0.5 * ln)]
            rot = Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(tilt), 3, "Y")
            u = rot @ Vector((1.0, 0.0, 0.0))
            v = rot @ Vector((0.0, 0.0, 1.0))
            plate(bm, pts, 0.2, root, u, v)
        return fn

    def arm_bottom(x):
        if x <= ELBOW.x:
            t = (x - SHOULDER.x) / (ELBOW.x - SHOULDER.x)
            c = SHOULDER.lerp(ELBOW, t)
            return Vector((x, c.y, c.z - 0.75))
        t = (x - ELBOW.x) / (WRIST.x - ELBOW.x)
        c = ELBOW.lerp(WRIST, t)
        return Vector((x, c.y, c.z - 0.55))
    for x, ln, yaw, tilt in ((5.8, 1.5, 18, -14), (7.4, 2.3, 22, -24), (9.4, 2.0, 26, -32)):
        P.add(blade(arm_bottom(x), ln, yaw, tilt), M["dark"], R, bevel=0.04, mirror_bone=L)

    # 肩当て(いからせた肩)と角
    # 正面から見て、外へ斜めに上がる板(腕の向きにそろえる)。前はすぼめて、後ろは上がる
    pauldron = [(3.0, 1.55), (4.3, 1.2), (6.8, 2.45), (6.95, 3.1), (6.2, 3.45), (3.3, 2.8)]
    cx = sum(p[0] for p in pauldron) / len(pauldron)
    cz = sum(p[1] for p in pauldron) / len(pauldron)
    prof = [(x - cx, z - cz) for x, z in pauldron]
    P.add(lambda bm: ring_loft(bm, rings_y(prof, [
        (-3.0, 0.62, 0.6, cx - 0.2, cz - 0.3), (-1.9, 1.0, 1.0, cx, cz), (1.6, 1.0, 1.0, cx, cz),
        (3.3, 0.72, 0.7, cx, cz + 0.45)])), M["accent"], R, bevel=0.07, mirror_bone=L)
    # 上に重ねたもう1枚の装甲
    top = [(3.6, 2.75), (6.1, 3.35), (6.55, 3.3), (6.7, 3.0), (4.4, 2.35)]
    tcx = sum(p[0] for p in top) / len(top)
    tcz = sum(p[1] for p in top) / len(top)
    tprof = [(x - tcx, z - tcz) for x, z in top]
    P.add(lambda bm: ring_loft(bm, rings_y(tprof, [
        (-2.5, 0.8, 0.8, tcx, tcz + 0.08), (1.4, 1.0, 1.0, tcx, tcz + 0.22),
        (2.9, 0.7, 0.7, tcx, tcz + 0.55)])), M["hull"], R, bevel=0.05, mirror_bone=L)
    # 角(肩の後ろから上へ反る)
    P.add(lambda bm: taper(bm, [((5.6, 0.6, 3.3), 0.46, 0.52), ((5.95, 1.9, 4.5), 0.28, 0.3),
                                ((6.35, 3.3, 5.6), 0.03, 0.03)], up_hint=(1, 0, 0)), M["dark"], R,
          bevel=0.03, mirror_bone=L)


def armor_band(w, t, c):
    """装甲の半分の断面(U字): 外側の折れ線 + 内側の折れ線(逆順)"""
    outer = [(-w, 0.0), (-w, w - c), (-w + c, w), (w - c, w), (w, w - c), (w, 0.0)]
    wi, ci = w - t, c - t * 0.4
    inner = [(-wi, 0.0), (-wi, wi - ci), (-wi + ci, wi), (wi - ci, wi), (wi, wi - ci), (wi, 0.0)]
    return outer + list(reversed(inner))


def build_pod(P, M, side):
    """網の発射口のポッド(弱点)。side: -1=左上, +1=右上。光る所・蓋・放熱口は左右とも黄色"""
    tag = "L" if side < 0 else "R"
    cx, cz = side * POD_X, POD_Z
    glow = M["pod_glow"]
    lens = M["lens_l"] if side < 0 else M["lens_r"]
    pod = "Pod_" + tag

    # 本体: 前のレンズのくぼみ → 前の覆い → 首 → 前のふち → 放熱口のへこみ → 後ろのふち → 後ろ → 噴射口
    P.add(lambda bm: ring_loft(bm, oct_rings_y(cx, cz, [
        (-3.9, 0.95, 0.95, 0.36), (-4.2, 1.02, 1.02, 0.38), (-4.2, 1.42, 1.42, 0.52),
        (-3.75, 1.58, 1.58, 0.58), (-3.15, 1.52, 1.52, 0.56), (-3.05, 1.38, 1.38, 0.5),
        (-1.75, 1.46, 1.46, 0.54), (-1.35, 1.78, 1.78, 0.6), (-1.3, 1.2, 1.2, 0.45),
        (2.0, 1.2, 1.2, 0.45), (2.05, 1.78, 1.78, 0.6), (2.45, 1.62, 1.62, 0.58),
        (3.45, 1.5, 1.5, 0.55), (3.6, 1.2, 1.2, 0.45), (4.3, 0.95, 0.95, 0.38)])), M["hull"], pod, bevel=0.05)
    P.add(lambda bm: cylinder(bm, (cx, -3.93, cz), 0.86, 0.05, axis="Y", segments=20), lens, pod)
    # 前の3本の爪(左上・右上・下)と光る先。内へ寄せすぎない(レンズに重ならないように)
    def prongs(bm, tip):
        for ang in (30, 150, 270):
            a = math.radians(ang)
            dvec = Vector((math.cos(a), 0.0, math.sin(a)))
            c0 = Vector((cx, -4.1, cz)) + dvec * 1.24
            c1 = Vector((cx, -4.7, cz)) + dvec * 1.2
            c2 = Vector((cx, -5.05, cz)) + dvec * 1.14
            up = dvec.cross(Vector((0.0, 1.0, 0.0)))
            if tip:
                taper(bm, [(c1 + (c2 - c1) * 0.15, 0.12, 0.1), (c2, 0.02, 0.02)], up_hint=up)
            else:
                taper(bm, [(c0, 0.22, 0.17), (c1, 0.14, 0.11), (c1 + (c2 - c1) * 0.2, 0.12, 0.095)], up_hint=up)
    P.add(lambda bm: prongs(bm, False), M["dark"], pod, bevel=0.02)
    P.add(lambda bm: prongs(bm, True), glow, pod)
    # 前の面の光る差し込み(爪の間)
    def inserts(bm):
        for ang in (90, 210, 330):
            a = math.radians(ang)
            dvec = Vector((math.cos(a), 0.0, math.sin(a)))
            c = Vector((cx, -4.22, cz)) + dvec * 1.22
            s = Vector((-dvec.z, 0.0, dvec.x))
            plate(bm, [(-0.22, -0.07), (0.22, -0.07), (0.16, 0.07), (-0.16, 0.07)], 0.05, c, s, dvec)
    P.add(inserts, glow, pod)
    # 首の光る輪(斜めから見えるポッドの色)
    P.add(lambda bm: ring_loft(bm, oct_rings_y(cx, cz, [(-2.75, 1.45, 1.45, 0.53), (-2.45, 1.45, 1.45, 0.53)])),
          glow, pod)
    # 後ろの真鍮の輪と噴射口の光
    P.add(lambda bm: ring_loft(bm, oct_rings_y(cx, cz, [(3.0, 1.59, 1.59, 0.58), (3.2, 1.59, 1.59, 0.58)])),
          M["brass"], pod)
    P.add(lambda bm: cylinder(bm, (cx, 4.32, cz), 0.75, 0.05, axis="Y", segments=16), glow, pod)
    # 放熱口の中: へこみの表面(焼けた色)と、放熱中に光る羽板(装甲の内側 1.76 には届かない)
    P.add(lambda bm: ring_loft(bm, oct_rings_y(cx, cz, [(-1.31, 1.22, 1.22, 0.46), (2.01, 1.22, 1.22, 0.46)])),
          M["core"], pod)
    def slats(bm):
        for k in range(7):
            y = -1.12 + k * 0.47
            ring_loft(bm, oct_rings_y(cx, cz, [(y, 1.6, 1.6, 0.62), (y + 0.17, 1.6, 1.6, 0.62)]))
    P.add(slats, M["vent"], pod)
    def slat_hot(bm):
        for k in range(7):
            y = -1.12 + k * 0.47 + 0.235
            ring_loft(bm, oct_rings_y(cx, cz, [(y - 0.04, 1.3, 1.3, 0.5), (y + 0.04, 1.3, 1.3, 0.5)]))
    P.add(slat_hot, M["vent_hot"], pod)

    # 放熱の装甲(上下2枚)。付け根(後ろ HINGE_Y)を軸に、前が上下へ開く(あご)
    for half, suf in ((1, "Top"), (-1, "Bottom")):
        bone = "PodArmor_%s_%s" % (tag, suf)
        band = armor_band(ARMOR_W, ARMOR_T, 0.72)

        def shell(bm, band=band, half=half):
            rings = []
            for y in (-1.6, HINGE_Y):
                rings.append([(cx + u, y, cz + half * v) for (u, v) in band])
            ring_loft(bm, rings)
        P.add(shell, M["pod_armor"], bone, bevel=0.035)
        # 前の縁の光る線(閉じていると、レンズの周りに色の輪が見える)
        glow_band = armor_band(ARMOR_W - 0.03, 0.09, 0.7)

        def front_glow(bm, gb=glow_band, half=half):
            rings = [[(cx + u, y, cz + half * v) for (u, v) in gb] for y in (-1.64, -1.58)]
            ring_loft(bm, rings)
        P.add(front_glow, glow, bone)
        # 装甲の上の盛り上がった板
        def ridge(bm, half=half):
            pts = [(-1.35, -0.3), (-1.1, -0.52), (2.0, -0.52), (2.0, 0.52), (-1.1, 0.52), (-1.35, 0.3)]
            plate(bm, pts, 0.12, (cx, 0.0, cz + half * (ARMOR_W + 0.05)), (0, 1, 0), (1, 0, 0))
        P.add(ridge, M["pod_armor"], bone, bevel=0.03)
        # 付け根の蝶番
        P.add(lambda bm, half=half: cylinder(bm, (cx, HINGE_Y, cz + half * (ARMOR_W - 0.05)), 0.2, 1.4,
                                             axis="X", segments=10), M["dark"], bone)
        if half > 0:
            # 上の装甲: 外へ開くV字の角(後ろへ流れる)
            def horns(bm):
                for sx in (-1, 1):
                    pts = [(-1.0, -0.1), (1.9, -0.1), (2.75, 1.35), (1.6, 1.2), (0.2, 0.45)]
                    rot = Matrix.Rotation(math.radians(24 * sx), 3, "Y")
                    u = rot @ Vector((0.0, 1.0, 0.0))
                    v = rot @ Vector((0.0, 0.0, 1.0))
                    plate(bm, pts, 0.16, (cx + sx * 0.72, 0.0, cz + ARMOR_W - 0.02), u, v)
            P.add(horns, M["dark"], bone, bevel=0.03)
        else:
            # 下の装甲: 前へ突き出る爪
            def talon(bm):
                pts = [(2.0, 0.1), (-0.8, 0.1), (-2.25, -1.35), (-0.6, -0.78), (0.9, -0.62)]
                plate(bm, pts, 0.24, (cx, 0.0, cz - ARMOR_W + 0.02), (0, 1, 0), (0, 0, 1))
            P.add(talon, M["dark"], bone, bevel=0.03)


# ------------------------------------------------------------
# まとめる
# ------------------------------------------------------------
def join(parts, name):
    target = parts[0]
    with bpy.context.temp_override(active_object=target, object=target,
                                   selected_objects=parts, selected_editable_objects=parts):
        bpy.ops.object.join()
    target.name = name
    target.data.name = name
    return target


def view3d_override():
    for win in bpy.context.window_manager.windows:
        for area in win.screen.areas:
            if area.type == "VIEW_3D":
                for region in area.regions:
                    if region.type == "WINDOW":
                        return dict(window=win, area=area, region=region)
    return {}


BONES = [
    # (名前, 頭の位置, 親)。どのボーンも +Y 向き・ロール0(ローカル軸=ワールド軸)
    ("Body", (0.0, 0.0, 0.0), None),
    ("Arm_L", (-SHOULDER.x, SHOULDER.y, SHOULDER.z), "Body"),
    ("Arm_R", (SHOULDER.x, SHOULDER.y, SHOULDER.z), "Body"),
    ("Pod_L", (-POD_X, 0.0, POD_Z), "Arm_L"),
    ("Pod_R", (POD_X, 0.0, POD_Z), "Arm_R"),
    ("PodArmor_L_Top", (-POD_X, HINGE_Y, POD_Z + ARMOR_W - 0.05), "Pod_L"),
    ("PodArmor_L_Bottom", (-POD_X, HINGE_Y, POD_Z - ARMOR_W + 0.05), "Pod_L"),
    ("PodArmor_R_Top", (POD_X, HINGE_Y, POD_Z + ARMOR_W - 0.05), "Pod_R"),
    ("PodArmor_R_Bottom", (POD_X, HINGE_Y, POD_Z - ARMOR_W + 0.05), "Pod_R"),
    ("RocketHatch", tuple(HATCH_HINGE), "Body"),
    # 目印(形なし)
    ("Muzzle_Net_L", (-POD_X, -4.25, POD_Z), "Pod_L"),
    ("Muzzle_Net_R", (POD_X, -4.25, POD_Z), "Pod_R"),
    ("Muzzle_Rocket_0", (ROCKET_X[0], -5.5, ROCKET_Z), "Body"),
    ("Muzzle_Rocket_1", (ROCKET_X[1], -5.5, ROCKET_Z), "Body"),
    ("Muzzle_Rocket_2", (ROCKET_X[2], -5.5, ROCKET_Z), "Body"),
    ("Muzzle_Rocket_3", (ROCKET_X[3], -5.5, ROCKET_Z), "Body"),
    ("Weak_L", (-POD_X, 0.3, POD_Z), "Pod_L"),
    ("Weak_R", (POD_X, 0.3, POD_Z), "Pod_R"),
]
# ロケットの発射口のジッパー: 上下の唇(左端から右端へ等間隔。上下に動くだけ)と引き手(左端→右端へ動く)
BONES += [("Zip_%s%02d" % (row, i), (zip_bone_x(i), ZIP_Y - 0.06, ZIP_Z), "Body")
          for row in ("T", "B") for i in range(ZIP_SEG)]
BONES += [("Zip_Slider", (ZIP_XL, ZIP_Y - 0.2, ZIP_Z), "Body")]


def build_armature(coll):
    arm = bpy.data.armatures.new(ARM_NAME)
    ob = bpy.data.objects.new(ARM_NAME, arm)
    coll.objects.link(ob)
    arm.display_type = "STICK"
    ob.show_in_front = True
    bpy.context.view_layer.objects.active = ob
    ov = view3d_override()
    with bpy.context.temp_override(**ov, active_object=ob, object=ob):
        bpy.ops.object.mode_set(mode="EDIT")
        for name, head, parent in BONES:
            eb = arm.edit_bones.new(name)
            eb.head = Vector(head)
            ln = 1.0 if not name.startswith(("Muzzle", "Weak")) else 0.5
            eb.tail = Vector(head) + Vector((0.0, ln, 0.0))
            eb.roll = 0.0
            if parent:
                eb.parent = arm.edit_bones[parent]
            if name.startswith(("Muzzle", "Weak")):
                eb.use_deform = False
        bpy.ops.object.mode_set(mode="OBJECT")
    return ob


def make_uvs(objs):
    """2つのメッシュをまとめて、重ならないUVを1組作る(テクスチャ1枚に焼き付けるため)"""
    ov = view3d_override()
    for ob in bpy.context.view_layer.objects:
        ob.select_set(False)
    for ob in objs:
        ob.hide_set(False)
        ob.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    with bpy.context.temp_override(**ov, active_object=objs[0], object=objs[0],
                                   selected_objects=objs, selected_editable_objects=objs):
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        # 面取りの細い島がたくさんできるので、余白は「固定の幅を足す」(ADD)にする。
        # 既定の SCALED だと島が小さく詰められ、画像の3割しか使わなかった(第2版で6割に)
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.0,
                                 area_weight=0.0, correct_aspect=True, scale_to_bounds=False)
        # 余白を詰めすぎると(0.0015=3画素)、隣の島の発光が遠くで縮小されたときににじむので 0.003(6画素)
        bpy.ops.uv.pack_islands(margin=0.003, margin_method="ADD", rotate=True, shape_method="CONCAVE")
        bpy.ops.object.mode_set(mode="OBJECT")
    for ob in objs:
        ob.select_set(False)


def bind(mesh_ob, arm_ob):
    mesh_ob.parent = arm_ob
    mod = mesh_ob.modifiers.new("Armature", "ARMATURE")
    mod.object = arm_ob


# ------------------------------------------------------------
# 待機アニメーション(Idle): 120Fでループ
# ------------------------------------------------------------
def build_idle(arm_ob):
    scn = bpy.context.scene
    scn.render.fps = FPS
    scn.frame_start = 0
    scn.frame_end = 120
    if arm_ob.animation_data is None:
        arm_ob.animation_data_create()
    act = bpy.data.actions.new("Idle")
    arm_ob.animation_data.action = act
    pb = arm_ob.pose.bones
    for b in pb:
        b.rotation_mode = "XYZ"
    r = math.radians
    for f in range(0, 121, 5):
        t = f / 120.0 * 2.0 * math.pi
        # 本体: 上下に揺れる(±20)、少し傾く(2つの軸をずらす)
        # (遠くで小さく見えるので、第3版で大きめに: 上下±35、傾き1.5〜2.5度)
        pb["Body"].location = (0.0, 0.0, 0.35 * math.sin(t))
        pb["Body"].rotation_euler = (r(1.5) * math.sin(t + 1.2), r(2.5) * math.sin(t + 0.5), 0.0)
        # 腕: 本体より少し遅れて、左右対称にしなる
        a = r(4.5) * math.sin(t - 0.9)
        pb["Arm_L"].rotation_euler = (0.0, a, 0.0)
        pb["Arm_R"].rotation_euler = (0.0, -a, 0.0)
        # ポッド: さらに遅れて、2つの軸で少しずらして揺れる
        p1 = r(5.0) * math.sin(t - 1.6)
        p2 = r(3.0) * math.sin(2.0 * t - 0.7)
        pb["Pod_L"].rotation_euler = (p1, 0.0, p2)
        pb["Pod_R"].rotation_euler = (p1, 0.0, -p2)
        for name in ("Body", "Arm_L", "Arm_R", "Pod_L", "Pod_R"):
            pb[name].keyframe_insert("rotation_euler", frame=f, group=name)
        pb["Body"].keyframe_insert("location", frame=f, group="Body")
    return act


# ------------------------------------------------------------
# 攻撃などのアニメーション(仕様書 5-5)
# keys: [(フレーム, {ボーン: {"rot": (x,y,z)度, "loc": (x,y,z)m}}), ...]
# 書いていないボーン・値は 0(休みのポーズ)
# ------------------------------------------------------------
def build_action(arm_ob, name, length, keys):
    act = bpy.data.actions.new(name)
    act.use_fake_user = True
    arm_ob.animation_data.action = act
    pb = arm_ob.pose.bones
    bones = sorted({b for _, d in keys for b in d})
    for f, d in keys:
        for b in bones:
            v = d.get(b, {})
            rot = v.get("rot", (0.0, 0.0, 0.0))
            loc = v.get("loc", (0.0, 0.0, 0.0))
            pb[b].rotation_euler = tuple(math.radians(a) for a in rot)
            pb[b].location = loc
            pb[b].keyframe_insert("rotation_euler", frame=f, group=b)
            pb[b].keyframe_insert("location", frame=f, group=b)
    for b in bones:
        pb[b].rotation_euler = (0.0, 0.0, 0.0)
        pb[b].location = (0.0, 0.0, 0.0)
    act.frame_range = (0, length)
    return act


VENT = 60.0  # 放熱で装甲が開く角度(遠くでも開いたとわかるよう大きく)


def vent(a):
    return {"PodArmor_L_Top": {"rot": (-a, 0, 0)}, "PodArmor_L_Bottom": {"rot": (a, 0, 0)},
            "PodArmor_R_Top": {"rot": (-a, 0, 0)}, "PodArmor_R_Bottom": {"rot": (a, 0, 0)}}


def ready_pose(k):
    """網の構え(k=1で最大)。腕を上げてポッドを前に向け、本体は少しのけぞる"""
    return {"Body": {"rot": (12 * k, 0, 0), "loc": (0, -0.5 * k, 0.3 * k)},
            "Arm_L": {"rot": (0, 28 * k, 0)}, "Arm_R": {"rot": (0, -28 * k, 0)},
            "Pod_L": {"rot": (-22 * k, 0, 0)}, "Pod_R": {"rot": (-22 * k, 0, 0)}}


def merge(*ds):
    out = {}
    for d in ds:
        for b, v in d.items():
            out.setdefault(b, {}).update(v)
    return out


# ロケットの発射口のジッパー: 引き手が進んだ割合 p(0=閉、1=開ききる)のキー。間はなめらかにつなぐ
ZIP_OPEN_KEYS = [(0, 0.0), (2, 0.05), (4, 0.07), (7, 0.5), (10, 0.95), (12, 1.0)]
ZIP_CLOSE_KEYS = [(0, 1.0), (2, 0.92), (8, 0.12), (11, 0.0), (12, 0.0)]


def interp_keys(keys, f):
    for (f0, v0), (f1, v1) in zip(keys[:-1], keys[1:]):
        if f0 <= f <= f1:
            return v0 + (v1 - v0) * smooth01((f - f0) / (f1 - f0))
    return keys[-1][1]


def zip_lip(x, p):
    """x の位置の唇の高さ。引き手の後ろ(左端〜引き手)だけ開き、真ん中ほど大きい。開き始めは口が小さい"""
    if p <= 0.0:
        return 0.0
    xs = ZIP_XL + (ZIP_XR - ZIP_XL) * p
    if x <= ZIP_XL or x >= xs:
        return 0.0
    t = (x - ZIP_XL) / (xs - ZIP_XL)
    return ZIP_HMAX * smooth01(p / 0.45) * math.sin(math.pi * t) ** 0.75


def zip_pose(p):
    d = {"Zip_Slider": {"loc": ((ZIP_XR - ZIP_XL) * p, 0.0, 0.0)}}
    for i in range(ZIP_SEG):
        h = zip_lip(zip_bone_x(i), p)
        d["Zip_T%02d" % i] = {"loc": (0.0, 0.0, h)}
        d["Zip_B%02d" % i] = {"loc": (0.0, 0.0, -h)}
    return d


def build_attack_actions(arm_ob):
    acts = []
    # 構え 20F: 1フレーム目で大きく構える(構えは瞬時に極端に)、あとは少し震えながら保つ
    acts.append(build_action(arm_ob, "NetReady", 20, [
        # 一瞬だけ逆に縮んでから(ため)、行き過ぎるほど大きく構え、小刻みに震えて力をためる
        (0, ready_pose(0.0)),
        (1, ready_pose(-0.3)),
        (3, ready_pose(1.4)),
        (6, ready_pose(0.92)),
        (8, ready_pose(1.08)),
        (10, ready_pose(0.96)),
        (12, ready_pose(1.06)),
        (14, ready_pose(0.97)),
        (16, ready_pose(1.05)),
        (18, ready_pose(0.99)),
        (20, ready_pose(1.0)),
    ]))
    # 発射 30F: 1Fで反動(ポッドがはね上がり、本体が後ろへ)、残りでゆっくり戻る
    acts.append(build_action(arm_ob, "NetFire", 30, [
        (0, ready_pose(1.0)),
        # 1Fで大きく反動(本体が200ほど後ろへ、ポッドが大きくはね上がる)、残りでゆっくり戻る
        (1, merge(ready_pose(0.2), {"Body": {"rot": (-14, 0, 0), "loc": (0, 2.0, 0.2)},
                                    "Arm_L": {"rot": (0, -10, 0)}, "Arm_R": {"rot": (0, 10, 0)},
                                    "Pod_L": {"rot": (30, 0, 0)}, "Pod_R": {"rot": (30, 0, 0)}})),
        (4, merge(ready_pose(0.1), {"Body": {"rot": (-7, 0, 0), "loc": (0, 1.4, 0.1)},
                                    "Pod_L": {"rot": (16, 0, 0)}, "Pod_R": {"rot": (16, 0, 0)}})),
        (9, merge(ready_pose(0.0), {"Body": {"rot": (-3, 0, 0), "loc": (0, 0.8, 0)},
                                    "Pod_L": {"rot": (-6, 0, 0)}, "Pod_R": {"rot": (-6, 0, 0)}})),
        (18, merge(ready_pose(0.0), {"Body": {"loc": (0, 0.25, 0)},
                                     "Pod_L": {"rot": (2, 0, 0)}, "Pod_R": {"rot": (2, 0, 0)}})),
        (30, ready_pose(0.0)),
    ]))
    # 放熱: 開く 10F(素早く)/開いたまま 60F(小さく震える、ループ)/閉じる 15F(最後に少し行き過ぎて止まる)
    acts.append(build_action(arm_ob, "VentOpen", 10, [
        (0, vent(0)), (3, vent(VENT * 0.75)), (7, vent(VENT * 1.06)), (10, vent(VENT)),
    ]))
    loop_keys = []
    for f in range(0, 61, 5):
        t = f / 60.0 * 2.0 * math.pi
        loop_keys.append((f, vent(VENT + 5.0 * math.sin(2.0 * t))))
    acts.append(build_action(arm_ob, "VentLoop", 60, loop_keys))
    acts.append(build_action(arm_ob, "VentClose", 15, [
        (0, vent(VENT)), (8, vent(VENT * 0.3)), (12, vent(-2.0)), (15, vent(0)),
    ]))
    # ロケットの発射口のジッパー: 開く 12(ゲーム24F。最初少し引っかかって、あとは一気に)/
    # 閉じる 12(引き手が戻る)。1フレームごとにキーを打つ
    acts.append(build_action(arm_ob, "RocketOpen", 12,
                             [(f, zip_pose(interp_keys(ZIP_OPEN_KEYS, f))) for f in range(13)]))
    acts.append(build_action(arm_ob, "RocketClose", 12,
                             [(f, zip_pose(interp_keys(ZIP_CLOSE_KEYS, f))) for f in range(13)]))
    # Death だけは、モデル上の長さをゲームのF数の半分にする(ゲームの死亡待機の時間と死亡音に合わせるため)
    acts.append(build_action(arm_ob, "Death", DEATH_LEN // GAME_FRAMES_PER_UNIT,
                             [(f // GAME_FRAMES_PER_UNIT, death_pose(f))
                              for f in range(0, DEATH_LEN + 1, GAME_FRAMES_PER_UNIT)]))
    # 放熱中に弱点へ当たったときののけぞり。当たった側のポッドが大きくはね上がる
    for name, side in (("VentFlinch_L", -1), ("VentFlinch_R", 1)):
        acts.append(build_action(arm_ob, name, FLINCH_LEN,
                                 [(f, flinch_pose(f, side)) for f in range(0, FLINCH_LEN + 1)]))
    return acts


# ------------------------------------------------------------
# 死亡(Death): ゲームの300F、ループしない。ゲームの死亡待機(330F)の間に1回流す
# ゲームは速さ1.0でも、1Fにアニメの時間を0.5しか進めない(ModelAnimator の anim_delta_time)ので、
# モデル上の長さは150にする。下の death_pose と DEATH_LEN はゲームのF数で書いてある
# 爆発の衝撃でのけぞる → 力が抜けて腕・ポッド・装甲・ハッチが垂れる →
# ガタガタ震えながら前に傾いて沈む。90F(1面のボスの死亡音と同じ時間)にもう一度大きくはねる。
# 遠くに小さく映るので、動きは大げさに(『やり過ぎてちょうどよい』)
# ------------------------------------------------------------
DEATH_LEN = 300
GAME_FRAMES_PER_UNIT = 2  # モデル上の時間1が、ゲームの何Fか


def smooth01(x):
    x = max(0.0, min(1.0, x))
    return x * x * (3.0 - 2.0 * x)


def shake(f, seed):
    """毎回同じになるガタガタ(-1〜1)"""
    x = math.sin(f * 12.9898 + seed * 78.233) * 43758.5453
    return (x - math.floor(x)) * 2.0 - 1.0


def jolt(f, at, rise=3.0, decay=10.0):
    """at で一気に1になり、そのあと少しずつ0へ戻る"""
    if f < at - rise:
        return 0.0
    if f < at:
        return (f - (at - rise)) / rise
    return math.exp(-(f - at) / decay)


def death_pose(f):
    hit = jolt(f, 2, rise=2.0, decay=9.0)                  # 最初の爆発の衝撃
    kick = jolt(f, 90, decay=12.0) + 0.45 * jolt(f, 165) + 0.3 * jolt(f, 232)  # あとの爆発
    droop = smooth01((f - 4) / 56.0)                        # 力が抜けて垂れる(60Fまで)
    fall = smooth01((f - 12) / 288.0)                       # 傾いて沈む(最後まで)
    # 震えの強さ: 最初に強く、90Fの後から少しずつ弱まる
    amp = min(1.0, f / 6.0) * (1.0 if f < 90 else 1.0 - 0.7 * (f - 90) / 210.0) + 0.8 * kick
    # 垂れたポッドが振り子のように揺れて止まる
    swing = 0.0 if f < 6 else 14.0 * math.sin((f - 6) * 0.22) * math.exp(-(f - 6) / 45.0)

    def s(seed, k):
        return k * amp * shake(f, seed)

    return {
        # 本体: のけぞって後ろへ → 前に傾き、右へ転がり、少し沈む
        # (ゲームの死亡時のカメラではボスが画面の下のほうに映るので、沈みすぎると画面の外に出る)
        "Body": {"rot": (-20 * hit - 12 * kick + 24 * fall + s(1, 2.0),
                         9 * fall + 4 * kick + s(2, 2.0),
                         -6 * fall + s(3, 1.5)),
                 "loc": (s(4, 0.15),
                         1.6 * hit + 0.6 * kick + 0.5 * fall,
                         0.5 * hit + 0.3 * kick - 0.7 * fall + s(5, 0.15))},
        # 腕: はね上がってから、だらんと垂れる(右を深く)
        "Arm_L": {"rot": (0, 24 * hit + 14 * kick - 40 * droop + s(6, 3.0), 0)},
        "Arm_R": {"rot": (0, -24 * hit - 14 * kick + 46 * droop + s(7, 3.0), 0)},
        # ポッド: はね上がってから、前に垂れて揺れる
        "Pod_L": {"rot": (-28 * hit - 18 * kick + 38 * droop + swing + s(8, 4.0), 0, 10 * droop)},
        "Pod_R": {"rot": (-28 * hit - 18 * kick + 44 * droop - 0.8 * swing + s(9, 4.0), 0, -14 * droop)},
        # 装甲: 衝撃で開き、そのまま半開きで震える(左右でずらす)
        "PodArmor_L_Top": {"rot": (-(70 * hit + 30 * droop) + s(10, 8.0), 0, 0)},
        "PodArmor_L_Bottom": {"rot": (60 * hit + 15 * droop + s(11, 8.0), 0, 0)},
        "PodArmor_R_Top": {"rot": (-(70 * hit + 12 * droop) + s(12, 8.0), 0, 0)},
        "PodArmor_R_Bottom": {"rot": (60 * hit + 35 * droop + s(13, 8.0), 0, 0)},
        # ロケットのハッチ(下あご): 開いて、ぶら下がる
        "RocketHatch": {"rot": (70 * hit + 45 * droop + s(14, 6.0), 0, 0)},
    }


# ------------------------------------------------------------
# のけぞり VentFlinch_L / VentFlinch_R: 放熱中に弱点へ弾が当たったとき。ループしない
# モデル上18、ゲームで36F。ゲームは当たるたびに最初から再生し直し、短いブレンドでつなぐ
# 0フレーム目がいちばん大きくのけぞったポーズ。1フレーム目まで保ち、ばねのように行き過ぎてから
# 18で放熱のループ VentLoop の0フレーム目と同じポーズに戻る
# 当たった側のポッドがはね上がってねじれ、本体はその側が後ろへ下がるようにねじれる。左右対称にしない
# 弱点 Weak_L/R は画面の上下左右にはほとんど動かさない。腕を大きく上げると弱点が600以上跳ねて
# 連射の次の弾が当たり判定の半径300から外れるため。動きはポッドの向き・装甲・本体の奥へののけぞりで見せる
# ------------------------------------------------------------
FLINCH_LEN = 18


def flinch_spring(f):
    """0〜1で1、いちばんのけぞる。そのあと行き過ぎながら0に戻る。18でちょうど0"""
    if f <= 1:
        return 1.0
    t = f - 1
    v = math.exp(-t / 4.5) * math.cos(0.5 * t)
    return v * (1.0 - smooth01((f - 13) / 5.0))


def flinch_pose(f, side):
    """side: -1=左のポッドに当たった、1=右のポッドに当たった"""
    v = flinch_spring(f)
    hit, other = ("L", "R") if side < 0 else ("R", "L")
    # 当たった側の装甲は最初の数フレームだけ衝撃でガタガタ震える
    rattle = 6.0 * shake(f, 20 + side) * math.exp(-f / 3.0)
    # 腕は L が +Y、R が -Y で上がる
    up = {"L": 1.0, "R": -1.0}
    return {
        # 本体: のけぞって後ろへ下がり、当たった側が後ろへねじれる
        "Body": {"rot": (-12 * v, 0, side * 9 * v),
                 "loc": (0, 1.2 * v, 0.1 * v)},
        # 腕: 当たった側が少しはね上がる
        "Arm_" + hit: {"rot": (0, up[hit] * 5 * v, 0)},
        "Arm_" + other: {"rot": (0, up[other] * 2 * v, 0)},
        # ポッド: 当たった側は前がはね上がってねじれる
        "Pod_" + hit: {"rot": (-38 * v, 0, side * 12 * v)},
        "Pod_" + other: {"rot": (-10 * v, 0, 0)},
        # 装甲: 開いたまま、当たった側はさらに大きく開く
        "PodArmor_%s_Top" % hit: {"rot": (-(VENT + 25 * v + rattle), 0, 0)},
        "PodArmor_%s_Bottom" % hit: {"rot": (VENT + 25 * v - rattle, 0, 0)},
        "PodArmor_%s_Top" % other: {"rot": (-(VENT + 8 * v), 0, 0)},
        "PodArmor_%s_Bottom" % other: {"rot": (VENT + 8 * v, 0, 0)},
    }


def main():
    cleanup()
    coll = get_collection()
    M = build_materials()
    P_main = Parts(coll)
    build_body(P_main, M)
    build_arm(P_main, M)
    build_pod(P_main, M, -1)
    P_podr = Parts(coll)
    P_podr.count = 500
    build_pod(P_podr, M, 1)

    main_ob = join(P_main.list, "Boss2_Main")
    pod_r_ob = join(P_podr.list, "Boss2_PodR")

    make_uvs([main_ob, pod_r_ob])

    arm_ob = build_armature(coll)
    for ob in (main_ob, pod_r_ob):
        bind(ob, arm_ob)

    idle = build_idle(arm_ob)
    idle.use_fake_user = True
    acts = build_attack_actions(arm_ob)
    arm_ob.animation_data.action = idle

    tris = 0
    for ob in (main_ob, pod_r_ob):
        ob.data.calc_loop_triangles()
        tris += len(ob.data.loop_triangles)
    return {"triangles": tris,
            "actions": [a.name for a in [idle] + acts],
            "objects": [main_ob.name, pod_r_ob.name, arm_ob.name],
            "bones": [b.name for b in arm_ob.data.bones]}


result = main()
