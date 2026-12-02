# 2ステージ目のボスの登場ムービー(BossAppear2)を連番PNGに書き出す。
# 実行: blender.exe -b --python build_movie.py -- [オプション]
#   --fbx <FBX>           ボスのFBX(既定: Tools/Boss2Model/export/Boss2.fbx)
#   --tex <フォルダ>      ボスの画像のフォルダ(既定: Data/Model/Boss2.fbm)。FBXと同じときに焼いた画像を使う
#   --out <フォルダ>      PNGの書き出し先(既定: リポジトリ外の一時フォルダ)
#   --frames 0,60,179     撮るフレーム番号(省略すると全180フレーム)
#   --scale 50            解像度の%(確認用。既定100 = 1920x1080)
#   --samples 16          EEVEEのサンプル数
# 出力: <out>/f0000.png(本番の画)と <out>/glow/f0000.png(光る所だけ)。
# 書き出した後は encode.ps1 で、光のにじみを重ねて Data/Movie/BossAppear2.mp4 / .ogv にする。
#
# 流れ(6秒・30fps):
#   ゲームと同じ正面の画 → 空に閉じたジッパーが左から右へ現れる
#   → 引き手のアップ。左から右へ走り、後ろから開いていく → 開ききって口が大きく開く(中は渦を巻く歪んだ空間)
#   → 闇の中でポッドと目が先に光る → 一気に飛び出して頭上を通る → 回り込む(後ろで引き手が戻って閉じる)
#   → 発射口と顔のアップ → ゲームのカメラ位置へ引く
# ジッパーそのものは zipper_lib.py。
#
# ゲームとつなぐ位置:
#   最初のコマ: カメラ x=0, y=600・水平に+Z・縦の画角90°
#              (ゲームでは自機より300前。GameCamera.cppの movie_view_* と合わせる)
#   最後のコマ: カメラ (0, 1000+300, ボス-2700)・水平に+Z・縦の画角90°
#              (StageConfigの bossStandY=1000, bossAppearCameraDist=2700, bossAppearCameraHeight=300)
# 街は、自機がWARNING中に普通の速さ(18/F)で飛んだ場合の位置に合わせる。
# 最初の部分(0〜59F)はカメラの位置、それより後はボスの位置が合うように、カットの切り替わりで街を入れ替える。
# 見た目はゲームのシェーダーの式、色変換なし(Raw)。

import math
import os
import sys
import tempfile

import bpy
import numpy as np
from mathutils import Euler, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import movie_lib as ml  # noqa: E402
import zipper_lib as zl  # noqa: E402

# ---------------------------------------------------------------- 引数
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def opt(name, default):
    return argv[argv.index(name) + 1] if name in argv else default


FBX = opt("--fbx", os.path.join(ml.REPO, "Tools", "Boss2Model", "export", "Boss2.fbx"))
TEX = opt("--tex", os.path.join(ml.MODEL_DIR, "Boss2.fbm"))
OUT = opt("--out", os.path.join(tempfile.gettempdir(), "BossAppear2_frames"))
SCALE = int(opt("--scale", "100"))
SAMPLES = int(opt("--samples", "24"))
TOTAL = 180
FPS = 30
FRAMES = [int(v) for v in opt("--frames", "").split(",") if v] or list(range(TOTAL))

BOSS_Y = 1000.0         # ボスの出現位置の高さ(Boss.csv)
BOSS_SCALE = 1.5        # GunshipBoss.cpp の boss_scale
END_DIST = 2700.0       # 最後のカメラの、ボスからの距離
END_H = 300.0           # 最後のカメラの、ボスからの高さ
END_POS = Vector((0.0, BOSS_Y + END_H, -END_DIST))
START_POS = (0.0, 600.0, 0.0)  # 最初のカメラ

# 街の位置合わせ(ステージのz = ステージを始めた位置からの距離)
# ムービーが始まるときの自機: ボス出現Z(56300) + WARNINGの約184F × 18
PLAYER_Z_AT_MOVIE = 56300.0 + 184 * 18.0
CITY_ORIGIN_FIRST = PLAYER_Z_AT_MOVIE + 300.0    # 最初のカメラ(自機の300前)がムービーのz=0
CITY_ORIGIN_REST = PLAYER_Z_AT_MOVIE + 3660.0    # ボス(自機の3660前 = Boss.csvのz - 出現Z)がムービーのz=0
FIRST_CUT_END = 60

BOSS_IN_RIFT = (0.0, zl.RIFT_Y - 700.0, zl.RIFT_Z - 1300.0)  # 裂け目の中で待つ位置(上の歯に重ならない高さ)

# 時間(フレーム)。ジッパー側の時間は zipper_lib.py
F_BOSS_SHOW = 60                    # 闇の中にボスを置く(カットの切り替わりと同時)
F_EYES = 66                         # ポッドと目が光る
F_BURST = 85                        # 飛び出す
F_ARRIVE = 135                      # 出現位置に着く
SHAKE_END_FRAME = 165               # 最後の0.5秒は揺らさない


# ---------------------------------------------------------------- 便利
def clamp01(a):
    return max(0.0, min(1.0, a))


def smooth(a):
    a = clamp01(a)
    return a * a * (3 - 2 * a)


def ease_out(a):
    a = clamp01(a)
    return 1 - (1 - a) ** 3


def lerp(a, b, k):
    return a + (b - a) * k


def lerp3(a, b, k):
    return tuple(lerp(a[i], b[i], k) for i in range(3))


def span(f, start, end):
    return clamp01((f - start) / (end - start))


# ---------------------------------------------------------------- ボスの動き
def boss_pos(f):
    """fフレーム目のボスの位置(ゲーム座標)。fは小数でもよい"""
    px, py, pz = BOSS_IN_RIFT
    if f < F_BURST - 6:
        bob = math.sin(f / FPS * 2.4) * 25.0
        return np.array([px, py + bob, pz + lerp(250.0, 0.0, smooth(span(f, F_BOSS_SHOW, F_EYES + 6)))])
    if f < F_BURST:  # 飛び出す直前に、一瞬だけ奥へ引く(ため)
        return np.array([px, py, pz + 260.0 * smooth(span(f, F_BURST - 6, F_BURST))])
    k = span(f, F_BURST, F_ARRIVE)
    z = lerp(pz + 260.0, 0.0, ease_out(k))
    y = lerp(py, BOSS_Y, smooth(k))
    x = -500.0 * math.sin(math.pi * k)
    return np.array([x, y, z])


def boss_attitude(f):
    """速度から機首の傾き(pitch, roll, yaw ラジアン、Blender)を決める。着いた後は水平"""
    if f < F_BURST:
        return 0.0, 0.0, 0.0
    vel = (boss_pos(f + 0.5) - boss_pos(f - 0.5)) * FPS
    speed = float(np.linalg.norm(vel))
    w = min(speed / 4000.0, 1.0) * (1.0 - smooth(span(f, F_ARRIVE - 10, F_ARRIVE)))
    yaw = math.atan2(vel[0], max(-vel[2], 1.0)) * 0.5 * w
    pitch = math.atan2(-vel[1], max(-vel[2], 1.0)) * 0.8 * w
    roll = max(-0.35, min(0.35, vel[0] * 0.00012)) * w
    return pitch, roll, yaw


def body_light(f):
    if f < F_EYES + 4:
        return 0.0
    if f < F_BURST:
        return 0.22 * smooth(span(f, F_EYES + 4, F_BURST))
    return lerp(0.22, 1.0, smooth(span(f, F_BURST, F_BURST + 7)))


def rim_light(f):
    """闇の中で形を浮かせる輪郭の光"""
    if f < F_BURST:
        return lerp(0.08, 0.38, smooth(span(f, F_EYES, F_BURST)))
    return 0.38 * (1.0 - smooth(span(f, F_BURST, F_BURST + 14)))


def emission_scale(f):
    if f < F_EYES:
        return 0.0
    flicker = {0: 1.0, 1: 0.1, 2: 0.8, 3: 0.25}
    if f - F_EYES in flicker:
        return flicker[f - F_EYES]
    if F_BURST <= f < F_BURST + 6:
        return lerp(1.7, 1.0, span(f, F_BURST, F_BURST + 6))
    return 1.0


def glow_strength(f):
    """光のにじみの強さ。最初と最後はゲームの画(にじみなし)に合わせて0にする"""
    return smooth(span(f, 3, 8)) * (1.0 - smooth(span(f, 150, 170)))


# ---------------------------------------------------------------- カメラ
def cam_shot(f):
    """フレームfのカメラ: (位置, 注視点, 縦FOV, 揺れの大きさ(度))。ゲーム座標"""
    if f < 20:  # ① ゲームと同じ正面の画。閉じたジッパーが現れる
        k = smooth(span(f, 5, 20))
        pos = lerp3(START_POS, (0.0, 720.0, 1000.0), k)
        tgt = lerp3((0.0, START_POS[1], zl.RIFT_Z), (0.0, 1900.0, zl.RIFT_Z), k)
        return pos, tgt, lerp(90.0, 74.0, k), 0.04
    if f < 44:  # ② 引き手のアップ。左から右へ走るのを追う
        s = zl.slider_x(max(zl.F_SLIDER_IN, f - 0.8))
        k = span(f, 20, 44)
        # 下から見上げて、背景が空になるようにする
        pos = (s - lerp(700.0, 500.0, k), zl.RIFT_Y - lerp(1150.0, 1000.0, k), zl.RIFT_Z - lerp(2200.0, 2750.0, k))
        tgt = (s - lerp(300.0, 620.0, k), zl.RIFT_Y - 40.0, zl.RIFT_Z)
        moving = 0.28 if 29 <= f else 0.08
        return pos, tgt, lerp(44.0, 50.0, k), moving
    if f < 60:  # ③ 引いて全体。引き手が右端に着き、口が大きく開く
        k = smooth(span(f, 44, 60))
        pos = lerp3((900.0, 850.0, 900.0), (150.0, 1000.0, 2200.0), k)
        tgt = lerp3((400.0, 2350.0, zl.RIFT_Z), (0.0, 2450.0, zl.RIFT_Z), k)
        impact = max(0.0, 1.0 - abs(f - (zl.F_GAPE_START + 3)) / 7.0)
        return pos, tgt, lerp(72.0, 66.0, k), 0.15 + 0.9 * impact
    if f < F_BURST:  # ④ 闇の中。ポッドと目が光る
        k = span(f, 60, F_BURST)
        pos = lerp3((-900.0, 1700.0, 1300.0), (-450.0, 2050.0, 2100.0), k)
        tgt = (0.0, BOSS_IN_RIFT[1] + 150.0, BOSS_IN_RIFT[2])
        return pos, tgt, lerp(43.0, 38.0, k), 0.08
    if f < 105:  # ⑤ 飛び出して頭上を通る(道路から見上げる)
        pos = lerp3((1000.0, 250.0, 3000.0), (1000.0, 300.0, 2700.0), span(f, F_BURST, 105))
        tgt = tuple(boss_pos(max(F_BURST, f - 3)))  # 追い方を少し遅らせる
        return pos, tgt, lerp(76.0, 88.0, span(f, F_BURST, 105)), lerp(1.1, 0.45, span(f, F_BURST, 104))
    bpos = tuple(boss_pos(f))
    if f < 137:  # ⑥ 下から見上げながら前へ回り込む(はじめは空を背にする)
        k = smooth(span(f, 105, 137))
        ang = math.radians(lerp(125.0, 18.0, k))
        rad = lerp(4300.0, 4600.0, k)
        pos = (bpos[0] + rad * math.sin(ang), bpos[1] + lerp(-900.0, 400.0, k), bpos[2] - rad * math.cos(ang))
        return pos, (bpos[0], bpos[1] + 200.0, bpos[2]), lerp(60.0, 55.0, k), 0.3
    if f < 148:  # ⑦a 発射口(左のポッド)のアップ
        k = span(f, 137, 148)
        pod_l = (-1271.0 * BOSS_SCALE, BOSS_Y + 440.0 * BOSS_SCALE, -430.0 * BOSS_SCALE)
        pos = lerp3((-450.0, BOSS_Y + 750.0, -3150.0), (-750.0, BOSS_Y + 780.0, -2625.0), k)
        return pos, pod_l, 40.0, 0.25
    if f < 158:  # ⑦b 顔のアップ
        k = span(f, 148, 158)
        pos = lerp3((1650.0, BOSS_Y + 150.0, -2850.0), (1200.0, BOSS_Y + 240.0, -2550.0), k)
        return pos, (0.0, BOSS_Y + 60.0, -450.0), 42.0, 0.25
    # ⑧ ゲームのカメラ位置まで引いて画角を広げる(最後は水平)
    k = smooth((f - 158) / (TOTAL - 1 - 158))
    pos = Vector((1200.0, BOSS_Y + 240.0, -2550.0)).lerp(END_POS, k)
    tgt = Vector((0.0, BOSS_Y + 60.0, -450.0)).lerp(Vector((END_POS.x, END_POS.y, 0.0)), k)
    return tuple(pos), tuple(tgt), lerp(42.0, 90.0, k), 0.2


def noise(t, seed):
    """滑らかなノイズ(-1〜1)"""
    r = np.random.default_rng(seed)
    ph = r.uniform(0, 6.28, 4)
    fr = np.array([0.9, 1.7, 2.9, 4.3])
    am = np.array([1.0, 0.6, 0.35, 0.2])
    return float(np.sum(am * np.sin(fr * 6.283 * t + ph)) / am.sum())


# ---------------------------------------------------------------- 閃光(画面全体)
def flash_alpha(f):
    table = {zl.F_SLIDER_IN: 0.14,
             zl.F_GAPE_START + 2: 0.30, zl.F_GAPE_START + 3: 0.14, zl.F_GAPE_START + 4: 0.05,
             F_BURST: 0.85, F_BURST + 1: 0.55, F_BURST + 2: 0.30, F_BURST + 3: 0.12}
    return table.get(f, 0.0)


def build_flash(f, flash, cam):
    flash.clear()
    a = flash_alpha(f)
    if a > 0:
        color = (0.84, 0.78, 1.0, a)
        rot = cam.rotation_euler.to_matrix()
        forward = rot @ Vector((0.0, 0.0, -1.0))
        right = rot @ Vector((1.0, 0.0, 0.0))
        up = rot @ Vector((0.0, 1.0, 0.0))
        center = cam.location + forward * 0.8
        flash.raw_quad([center + right * sx * 4.0 + up * sy * 2.5 for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))],
                       [color] * 4)
    flash.apply()


# ---------------------------------------------------------------- シーン
def setup_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scn = bpy.context.scene
    for eng in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE"):
        try:
            scn.render.engine = eng
            break
        except TypeError:
            pass
    scn.render.resolution_x = 1920
    scn.render.resolution_y = 1080
    scn.render.resolution_percentage = SCALE
    scn.render.fps = FPS
    scn.render.image_settings.file_format = "PNG"
    scn.render.image_settings.color_mode = "RGB"
    scn.render.film_transparent = False
    scn.render.filter_size = 1.2
    try:
        scn.eevee.taa_render_samples = SAMPLES
    except Exception:
        pass
    scn.view_settings.view_transform = "Raw"
    scn.view_settings.look = "None"
    scn.view_settings.exposure = 0.0
    scn.view_settings.gamma = 1.0
    scn.display_settings.display_device = "sRGB"
    cd = bpy.data.cameras.new("Cam")
    cd.sensor_fit = "VERTICAL"
    cd.clip_start = 0.5
    cd.clip_end = 2000
    cam = bpy.data.objects.new("Cam", cd)
    scn.collection.objects.link(cam)
    scn.camera = cam
    return scn, cam


def setup_boss():
    bpy.ops.import_scene.fbx(filepath=FBX)
    mat = ml.game_material(
        "G_Boss2",
        os.path.join(TEX, "Boss2_Base.png"),
        os.path.join(TEX, "Boss2_Normal.png"),
        os.path.join(TEX, "Boss2_Emission.png"),
        os.path.join(TEX, "Boss2_Metallic.png"),
    )
    arm = bpy.data.objects["Boss2_Armature"]
    meshes = [o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith("Boss2")]
    for o in meshes:
        o.data.materials.clear()
        o.data.materials.append(mat)
    root = bpy.data.objects.new("BossRoot", None)
    bpy.context.scene.collection.objects.link(root)
    arm.parent = root
    root.scale = (BOSS_SCALE, BOSS_SCALE, BOSS_SCALE)
    act = next(a for a in bpy.data.actions if a.name.endswith("|Idle"))
    arm.animation_data_create()
    arm.animation_data.action = act
    return root, arm, meshes, mat


def main():
    scn, cam = setup_scene()
    equi = ml.make_sky_equirect(os.path.join(tempfile.gettempdir(), "BossAppear2_sky_equirect.png"))
    ml.setup_world(equi)
    background = next(n for n in scn.world.node_tree.nodes if n.type == "BACKGROUND")
    root, arm, meshes, mat = setup_boss()
    city_first, n_first = ml.build_city("CityFirst", -6000.0, 12000.0, CITY_ORIGIN_FIRST)
    city_rest, n_rest = ml.build_city("CityRest", -6000.0, 12000.0, CITY_ORIGIN_REST)
    print("city pieces:", n_first, n_rest)
    city_meshes = {o.data for coll in (city_first, city_rest) for o in coll.objects}
    city_materials = {me: me.materials[0] for me in city_meshes}
    rain_ob = ml.make_rain_object()
    rain = ml.Rain()
    zipper = zl.Zipper()
    flash = zl.ColorMesh("Flash", zl.vertex_color_material("FlashMat", True))
    glow_dir = os.path.join(OUT, "glow")
    os.makedirs(glow_dir, exist_ok=True)

    def value(name, v):
        mat.node_tree.nodes[name].outputs[0].default_value = v

    # 雨の下準備(ゲームでは雨はWARNINGの前から降っている)
    cam0 = cam_shot(0)[0]
    for _ in range(120):
        rain.step(cam0)

    for f in range(TOTAL):
        pos, tgt, fov, amp = cam_shot(f)
        # 揺れ(最後の0.5秒は0に向かって消す。最初の数コマは揺らさず、ゲームの画からつなぐ)
        t = f / FPS
        w = clamp01((SHAKE_END_FRAME - f) / 6.0) * clamp01((f - 3) / 6.0)
        a = amp * w
        pos_b = ml.g2b(pos)
        tgt_b = ml.g2b(tgt)
        d = (tgt_b - pos_b).normalized()
        cam.location = pos_b
        cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()
        if a > 0:
            e = cam.rotation_euler
            cam.rotation_euler = Euler((e.x + math.radians(a * noise(t, 1)), e.y + math.radians(a * 0.5 * noise(t, 2)),
                                        e.z + math.radians(a * noise(t, 3))), e.order)
            cam.location = pos_b + Vector((noise(t, 4), noise(t, 5), noise(t, 6))) * (a * 0.05)
        cam.data.angle = math.radians(fov)

        # 雨: ゲーム2フレーム(60fps)ぶん進める。エフェクトはカメラの位置から出る
        cam_game = (cam.location.x * ml.U, cam.location.z * ml.U, cam.location.y * ml.U)
        for _ in range(2):
            rain.step(cam_game)
        if f not in FRAMES:
            continue
        v, rgba = rain.build_mesh(tuple(cam.location), None, None)
        ml.update_rain_mesh(rain_ob, v, rgba)

        city_first.hide_render = f >= FIRST_CUT_END
        city_rest.hide_render = f < FIRST_CUT_END
        # 引き手のアップでは、手前の建物が画面をふさぐので消す(ジッパーより奥の建物は残す)
        for o in city_first.objects:
            if o.name.startswith("Building"):
                o.hide_render = f >= FIRST_CUT_END or (20 <= f < 44 and o.location.y * ml.U < zl.RIFT_Z + 1500.0)

        zipper.set_time(f)
        zipper.update(f, cam)
        build_flash(f, flash, cam)

        # ボス
        for o in meshes:
            o.hide_render = f < F_BOSS_SHOW
        pitch, roll, yaw = boss_attitude(f)
        root.location = ml.g2b(tuple(boss_pos(f)))
        root.rotation_euler = Euler((pitch, roll, yaw), "XYZ")
        # Idleは、最後のフレームでアニメーションの0フレーム目(ゲームのボスの最初のポーズ)になるようにそろえる
        af = 1.0 + ((f - (TOTAL - 1)) * 2.0) % 120.0
        scn.frame_set(int(af), subframe=af - int(af))

        # 1回目: 本番の画
        value("BodyLight", body_light(f))
        value("EmiScale", emission_scale(f))
        value("RimLight", rim_light(f))
        scn.render.filepath = os.path.join(OUT, "f%04d.png" % f)
        bpy.ops.render.render(write_still=True)

        # 2回目: 光る所だけ(ほかは黒)
        strength = glow_strength(f)
        zipper.set_glow_pass(True, strength)
        value("BodyLight", 0.0)
        value("EmiScale", emission_scale(f) * 0.75 * strength)
        value("RimLight", rim_light(f) * 0.35 * strength)
        background.inputs["Strength"].default_value = 0.0
        rain_ob.hide_render = True
        for me in city_meshes:
            me.materials[0] = zipper.mat_black
        scn.render.filepath = os.path.join(glow_dir, "f%04d.png" % f)
        bpy.ops.render.render(write_still=True)
        zipper.set_glow_pass(False, 1.0)
        background.inputs["Strength"].default_value = 1.0
        rain_ob.hide_render = False
        for me, original in city_materials.items():
            me.materials[0] = original
        print("rendered", f)


main()
