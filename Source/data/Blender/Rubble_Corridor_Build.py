# ステルスのステージ1で、ボスが来たときに北の通路の西側(倉庫から東へ抜ける所)をふさぐがれきを組み立てて、
# Rubble_Corridor.blend と FBX(描画用 Rubble_Corridor.fbx・当たり判定用 Rubble_Corridor_Col.fbx)を書き出すスクリプト
# 使い方: blender -b --python data/Blender/Rubble_Corridor_Build.py
#
# 決まり
#   ・原点はマス(10.5, 1.5)の中心の床(Stage1のBlender座標で(22, -4, 0))。Stage1_Param.csvのRubbleX/RubbleYに置けばぴったり合う
#   ・+Yが北(北の壁)、-Yが南(正門のある壁)。通路の幅4m(Blenderのy -2〜-6)をいっぱいにふさぐ
#   ・東西の厚みはマス2つ分(Blenderのx 20〜24)に収める
#   ・高さは約3m(プレイヤーより高く、向こうが見えない)
#   ・当たり判定用は箱1つ(描画用の形をおおまかに包む)
import bpy
import math
import os
import random
import shutil

from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
TEXTURES = os.path.join(HERE, "Textures")
NAME = "Rubble_Corridor"
COL_NAME = "Rubble_Corridor_Col"

random.seed(5)

# 当たり判定の箱(原点からの範囲。m)。南北は壁にめり込ませて隙間を作らない
COL_MIN = (-1.7, -2.1, 0.0)
COL_MAX = (1.7, 2.1, 3.0)

# 描画用の形を収める範囲(東西はマス2つ分、南北は壁の面まで)
DRAW_LIMIT_X = 1.95
DRAW_LIMIT_Y = 2.0

# テクスチャ1枚が何mぶんか
TILE = {"M_Wall": 2.0, "M_Roof": 2.0, "M_Iron": 0.6, "M_Crate": 1.0, "M_Wood_Dark": 1.0}

TEXTURE_FILES = {
    "M_Wall": "M_Wall_col.jpg",
    "M_Roof": "M_Roof_col.jpg",
    "M_Iron": "M_Iron_col.jpg",
    "M_Crate": "M_Crate_col.jpg",
    "M_Wood_Dark": "M_Wood_Dark_col.jpg",
}
FLAT_COLORS = {
    "M_Col": (0.5, 0.5, 0.5, 1.0),
}

MATERIALS = {}


def get_material(name, fbm_dir):
    if name in MATERIALS:
        return MATERIALS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.9
    if name in TEXTURE_FILES:
        image = bpy.data.images.load(os.path.join(fbm_dir, TEXTURE_FILES[name]), check_existing=True)
        tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = image
        mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    else:
        bsdf.inputs["Base Color"].default_value = FLAT_COLORS[name]
        mat.diffuse_color = FLAT_COLORS[name]
    MATERIALS[name] = mat
    return mat


class Builder:
    """形を集めて1つのメッシュにする(Throw_Forklift_Build.pyと同じ作りに、回した箱と円柱を足したもの)"""

    def __init__(self):
        self.verts = []
        self.faces = []

    def quad(self, a, b, c, d, mat):
        base = len(self.verts)
        self.verts += [tuple(a), tuple(b), tuple(c), tuple(d)]
        self.faces.append(((base, base + 1, base + 2, base + 3), mat))

    @staticmethod
    def rotation(rot_deg):
        return (Matrix.Rotation(math.radians(rot_deg[2]), 3, "Z")
                @ Matrix.Rotation(math.radians(rot_deg[1]), 3, "Y")
                @ Matrix.Rotation(math.radians(rot_deg[0]), 3, "X"))

    def obox(self, center, size, rot_deg, mat):
        """回した箱。center:中心 size:(幅x,奥行きy,高さz) rot_deg:(x,y,z)軸の回転(度。x→y→zの順に回す)"""
        hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
        rot = self.rotation(rot_deg)
        c = Vector(center)

        def p(x, y, z):
            return c + rot @ Vector((x, y, z))

        x0, x1, y0, y1, z0, z1 = -hx, hx, -hy, hy, -hz, hz
        self.quad(p(x0, y0, z1), p(x1, y0, z1), p(x1, y1, z1), p(x0, y1, z1), mat)  # 上
        self.quad(p(x0, y1, z0), p(x1, y1, z0), p(x1, y0, z0), p(x0, y0, z0), mat)  # 下
        self.quad(p(x0, y0, z0), p(x1, y0, z0), p(x1, y0, z1), p(x0, y0, z1), mat)  # -y
        self.quad(p(x1, y1, z0), p(x0, y1, z0), p(x0, y1, z1), p(x1, y1, z1), mat)  # +y
        self.quad(p(x0, y1, z0), p(x0, y0, z0), p(x0, y0, z1), p(x0, y1, z1), mat)  # -x
        self.quad(p(x1, y0, z0), p(x1, y1, z0), p(x1, y1, z1), p(x1, y0, z1), mat)  # +x

    def beam(self, start, end, width, mat):
        """2点を結ぶ角材(鉄骨)"""
        s, e = Vector(start), Vector(end)
        d = e - s
        yaw = math.degrees(math.atan2(d.y, d.x))
        pitch = -math.degrees(math.atan2(d.z, math.hypot(d.x, d.y)))
        self.obox((s + e) / 2, (d.length, width, width), (0, pitch, yaw), mat)

    def pipe(self, start, end, radius, mat, sides=10):
        """2点を結ぶ配管(円柱。両端はふたをする)"""
        s, e = Vector(start), Vector(end)
        axis = (e - s).normalized()
        # 軸に直交する2本のベクトル
        ref = Vector((0, 0, 1)) if abs(axis.z) < 0.9 else Vector((1, 0, 0))
        u = axis.cross(ref).normalized()
        v = axis.cross(u).normalized()
        ring = [u * (radius * math.cos(2 * math.pi * i / sides)) + v * (radius * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
        for i in range(sides):
            a, b = ring[i], ring[(i + 1) % sides]
            self.quad(s + a, s + b, e + b, e + a, mat)
        for center, order in ((s, list(reversed(range(sides)))), (e, list(range(sides)))):
            base = len(self.verts)
            self.verts += [tuple(center + ring[i]) for i in order]
            self.faces.append((tuple(range(base, base + sides)), mat))

    def build(self, name, collection, fbm_dir):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.verts, [], [f for f, _ in self.faces])
        mesh.update()
        obj = bpy.data.objects.new(name, mesh)
        collection.objects.link(obj)

        names = []
        for _, m in self.faces:
            if m not in names:
                names.append(m)
        for m in names:
            obj.data.materials.append(get_material(m, fbm_dir))
        for poly, (_, m) in zip(mesh.polygons, self.faces):
            poly.material_index = names.index(m)

        uv = mesh.uv_layers.new(name="UVMap")
        for poly, (_, m) in zip(mesh.polygons, self.faces):
            n = poly.normal
            tile = TILE.get(m, 1.0)
            for li in poly.loop_indices:
                co = mesh.vertices[mesh.loops[li].vertex_index].co
                if abs(n.z) >= abs(n.x) and abs(n.z) >= abs(n.y):
                    u, v = co.x, co.y
                elif abs(n.x) >= abs(n.y):
                    u, v = co.y, co.z
                else:
                    u, v = co.x, co.z
                uv.data[li].uv = (u / tile, v / tile)
        return obj


def build_rubble(b):
    # 土台:床に積もったコンクリートの塊(通路の幅いっぱい)
    for x in (-1.3, -0.65, 0.0, 0.65, 1.3):
        for y in [-1.75 + 0.58 * i for i in range(7)]:
            sx = random.uniform(0.55, 0.85)
            sy = random.uniform(0.5, 0.8)
            sz = random.uniform(0.35, 0.8)
            b.obox((x + random.uniform(-0.08, 0.08), y + random.uniform(-0.08, 0.08), sz * 0.35),
                   (sx, sy, sz), (random.uniform(-12, 12), random.uniform(-12, 12), random.uniform(0, 90)), "M_Wall")

    # 落ちてきた天井の大きな板(北の壁から南へ斜めに落ちかかる)
    b.obox((0.1, 0.2, 1.45), (3.0, 3.6, 0.35), (-22, 6, 4), "M_Roof")
    b.obox((-0.6, -0.9, 0.95), (2.0, 2.0, 0.3), (16, -18, -12), "M_Roof")
    # 割れた壁の板
    b.obox((0.9, -0.3, 1.6), (0.35, 2.6, 2.6), (0, 14, 8), "M_Wall")

    # 天井から落ちた鉄骨(壁から壁へ斜めに引っかかる)
    b.beam((-1.2, 1.95, 3.0), (1.3, -1.9, 0.35), 0.28, "M_Iron")
    b.beam((1.3, 1.95, 2.9), (-1.2, -1.8, 0.3), 0.28, "M_Iron")

    # 北の壁沿いから外れて落ちた配管
    b.pipe((-1.6, 1.8, 2.6), (1.5, -1.5, 0.45), 0.18, "M_Iron")
    b.pipe((1.6, 1.7, 1.9), (-1.4, 0.2, 0.3), 0.14, "M_Iron")

    # 巻き込まれた木箱と、割れた板
    b.obox((-1.25, -1.45, 0.45), (0.9, 0.9, 0.9), (0, 10, 25), "M_Crate")
    b.obox((1.3, 1.4, 0.4), (0.8, 0.8, 0.8), (14, 0, -20), "M_Crate")
    b.obox((-0.9, 1.3, 0.7), (1.6, 0.08, 0.3), (30, 20, 50), "M_Wood_Dark")
    b.obox((0.6, -1.6, 0.6), (1.4, 0.08, 0.3), (-25, 10, -35), "M_Wood_Dark")

    # 上に乗った小さな破片
    for _ in range(18):
        x = random.uniform(-1.5, 1.5)
        y = random.uniform(-1.6, 1.6)
        s = random.uniform(0.25, 0.6)
        z = random.uniform(0.6, 2.2)
        b.obox((x, y, z), (s, s * random.uniform(0.6, 1.2), s * random.uniform(0.4, 0.9)),
               (random.uniform(0, 60), random.uniform(0, 60), random.uniform(0, 180)), "M_Wall")


def clamp_to_limits(b):
    """床より下は持ち上げ、決めた範囲からはみ出した頂点の数を数える"""
    out = 0
    for (x, y, z) in b.verts:
        if abs(x) > DRAW_LIMIT_X or abs(y) > DRAW_LIMIT_Y + 0.15 or z > COL_MAX[2] + 0.4:
            out += 1
    b.verts = [(x, y, max(z, 0.0)) for (x, y, z) in b.verts]
    return out


def build_col(b):
    x0, y0, z0 = COL_MIN
    x1, y1, z1 = COL_MAX
    b.obox(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), (x1 - x0, y1 - y0, z1 - z0), (0, 0, 0), "M_Col")


def export(obj, path):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_anim=False,
        add_leaf_bones=False,
        path_mode="RELATIVE",
    )


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)

    # FBXとMV1の隣にテクスチャを置く(MV1も自分の隣のフォルダから読む)
    fbm_dirs = [os.path.join(DATA, "FBX", NAME + ".fbm"), os.path.join(DATA, "MV1", NAME + ".fbm")]
    for folder in fbm_dirs:
        os.makedirs(folder, exist_ok=True)
        for file in TEXTURE_FILES.values():
            shutil.copy2(os.path.join(TEXTURES, file), os.path.join(folder, file))

    draw_coll = bpy.data.collections.new(NAME)
    col_coll = bpy.data.collections.new(COL_NAME)
    bpy.context.scene.collection.children.link(draw_coll)
    bpy.context.scene.collection.children.link(col_coll)

    b = Builder()
    build_rubble(b)
    out = clamp_to_limits(b)
    draw_obj = b.build(NAME, draw_coll, fbm_dirs[0])

    c = Builder()
    build_col(c)
    col_obj = c.build(COL_NAME, col_coll, fbm_dirs[0])

    xs = [v.co.x for v in draw_obj.data.vertices]
    ys = [v.co.y for v in draw_obj.data.vertices]
    zs = [v.co.z for v in draw_obj.data.vertices]
    print("SIZE x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f verts %d outside %d" % (
        min(xs), max(xs), min(ys), max(ys), min(zs), max(zs), len(xs), out))

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, NAME + ".blend"))
    export(draw_obj, os.path.join(DATA, "FBX", NAME + ".fbx"))
    export(col_obj, os.path.join(DATA, "FBX", COL_NAME + ".fbx"))


main()
