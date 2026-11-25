# ステルスのステージ1で、北の壁の穴(Stage1_BossHole_Edit.pyで開けた穴)をふさぐ壁の板を組み立てて書き出すスクリプト
#   BossWall.fbx        : 壊れる前。まわりの壁と同じ見た目で、穴をぴったりふさぐ
#   BossWall_Broken.fbx : ボスが飛び出したあと。穴のふちのギザギザ、飛び出た鉄筋、床に散らばった破片
# 使い方: blender -b --python data/Blender/BossWall_Build.py
#
# 決まり
#   ・原点は穴の手前の真ん中の床(Stage1のBlender座標で(22, -2, 0))。マス(10.5, 0.5)に置けばぴったり合う
#   ・+Yが北(穴の奥の小部屋)、-Yが南(通路)。y=0が北の壁の通路側の面
#   ・穴の大きさは幅3.4m(x -1.7〜1.7)、高さ4.6m、奥行き2m(壁の厚み)
#   ・壁の面のテクスチャはステージの北の壁と同じ貼り方(横3mで1枚)にして、継ぎ目が見えないようにする
#   ・当たり判定は持たない(ステージの当たり判定の壁は穴が開いていない)
import bpy
import bmesh
import math
import os
import random
import shutil

from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
TEXTURES = os.path.join(HERE, "Textures")
NAME = "BossWall"
BROKEN_NAME = "BossWall_Broken"

# 穴の大きさ
HOLE_HX = 1.7
HOLE_H = 4.6
WALL_DEPTH = 2.0

# 原点のステージでの位置(壁の面のテクスチャをステージとそろえるのに使う)
ORIGIN_X = 22.0

# 北の壁のテクスチャの貼り方(Stage1_BossHole_Edit.pyと同じ)
U_PER_M = 1.0 / 3.0
V_PER_M = 1.16667 / 6.85

# 壁の面以外のテクスチャ1枚が何mぶんか
TILE = {"M_Wall": 1.5, "M_Iron": 0.6}

TEXTURE_FILES = {
    "M_Wall_Warehouse": "M_Wall_Warehouse_col.jpg",
    "M_Wall": "M_Wall_col.jpg",
    "M_Iron": "M_Iron_col.jpg",
}

MATERIALS = {}


def get_material(name, fbm_dir):
    if name in MATERIALS:
        return MATERIALS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    bsdf = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        nodes.clear()
        bsdf = nodes.new("ShaderNodeBsdfPrincipled")
        out = nodes.new("ShaderNodeOutputMaterial")
        mat.node_tree.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    bsdf.inputs["Roughness"].default_value = 0.9
    image = bpy.data.images.load(os.path.join(fbm_dir, TEXTURE_FILES[name]), check_existing=True)
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = image
    mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    MATERIALS[name] = mat
    return mat


def rotation(rot_deg):
    return (Matrix.Rotation(math.radians(rot_deg[2]), 3, "Z")
            @ Matrix.Rotation(math.radians(rot_deg[1]), 3, "Y")
            @ Matrix.Rotation(math.radians(rot_deg[0]), 3, "X"))


class Builder:
    """形を集めて1つのメッシュにする。face_mat=通路側(-y)を向いた面、side_mat=それ以外の面"""

    def __init__(self):
        self.verts = []
        self.faces = []

    def quad(self, a, b, c, d, mat):
        base = len(self.verts)
        self.verts += [tuple(a), tuple(b), tuple(c), tuple(d)]
        self.faces.append(((base, base + 1, base + 2, base + 3), mat))

    def obox(self, center, size, rot_deg, face_mat, side_mat=None):
        side_mat = side_mat or face_mat
        hx, hy, hz = size[0] / 2, size[1] / 2, size[2] / 2
        rot = rotation(rot_deg)
        c = Vector(center)

        def p(x, y, z):
            return c + rot @ Vector((x, y, z))

        x0, x1, y0, y1, z0, z1 = -hx, hx, -hy, hy, -hz, hz
        self.quad(p(x0, y0, z1), p(x1, y0, z1), p(x1, y1, z1), p(x0, y1, z1), side_mat)  # 上
        self.quad(p(x0, y1, z0), p(x1, y1, z0), p(x1, y0, z0), p(x0, y0, z0), side_mat)  # 下
        self.quad(p(x0, y0, z0), p(x1, y0, z0), p(x1, y0, z1), p(x0, y0, z1), face_mat)  # -y(通路側)
        self.quad(p(x1, y1, z0), p(x0, y1, z0), p(x0, y1, z1), p(x1, y1, z1), side_mat)  # +y
        self.quad(p(x0, y1, z0), p(x0, y0, z0), p(x0, y0, z1), p(x0, y1, z1), side_mat)  # -x
        self.quad(p(x1, y0, z0), p(x1, y1, z0), p(x1, y1, z1), p(x1, y0, z1), side_mat)  # +x

    def wedge(self, base_pts, y0, y1, face_mat, side_mat):
        """通路側の面の形(xz平面の多角形)を、yがy0からy1までの厚みに押し出した塊"""
        n = len(base_pts)
        front = [Vector((x, y0, z)) for x, z in base_pts]
        back = [Vector((x, y1, z)) for x, z in base_pts]
        # 前の面(-yを向くように、xz平面で時計回りに並べる)
        base = len(self.verts)
        self.verts += [tuple(v) for v in front]
        self.faces.append((tuple(range(base, base + n)), face_mat))
        base = len(self.verts)
        self.verts += [tuple(v) for v in reversed(back)]
        self.faces.append((tuple(range(base, base + n)), side_mat))
        for i in range(n):
            j = (i + 1) % n
            self.quad(front[j], front[i], back[i], back[j], side_mat)

    def pipe(self, start, end, radius, mat, sides=6):
        s, e = Vector(start), Vector(end)
        axis = (e - s).normalized()
        ref = Vector((0, 0, 1)) if abs(axis.z) < 0.9 else Vector((1, 0, 0))
        u = axis.cross(ref).normalized()
        v = axis.cross(u).normalized()
        ring = [u * (radius * math.cos(2 * math.pi * i / sides)) + v * (radius * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
        for i in range(sides):
            a, b = ring[i], ring[(i + 1) % sides]
            self.quad(s + a, s + b, e + b, e + a, mat)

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

        # 塊ごとに面の向きを外側へそろえ、凹んだ多角形は三角形に分ける(変換で崩れないように)
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 4])
        bm.to_mesh(mesh)
        bm.free()
        mesh.update()

        uv = mesh.uv_layers.new(name="UVMap")
        for poly in mesh.polygons:
            m = names[poly.material_index]
            n = poly.normal
            for li in poly.loop_indices:
                co = mesh.vertices[mesh.loops[li].vertex_index].co
                if m == "M_Wall_Warehouse":
                    # ステージの北の壁と同じ貼り方
                    uv.data[li].uv = ((co.x + ORIGIN_X) * U_PER_M, co.z * V_PER_M)
                    continue
                tile = TILE.get(m, 1.0)
                if abs(n.z) >= abs(n.x) and abs(n.z) >= abs(n.y):
                    u, v = co.x, co.y
                elif abs(n.x) >= abs(n.y):
                    u, v = co.y, co.z
                else:
                    u, v = co.x, co.z
                uv.data[li].uv = (u / tile, v / tile)
        return obj


def build_intact(b):
    """壊れる前:穴をぴったりふさぐ板。通路側の面はy=0(まわりの壁の面と同じ高さ)"""
    b.obox((0.0, 0.15, HOLE_H / 2), (HOLE_HX * 2, 0.3, HOLE_H), (0, 0, 0), "M_Wall_Warehouse", "M_Wall")


def jagged_edge(start, end, inward, min_in, max_in, steps):
    """穴のふちに沿ったギザギザの線。start→endの直線から、inwardの向きへランダムに出っ張らせた点の列"""
    s, e = Vector(start), Vector(end)
    pts = []
    for i in range(steps + 1):
        t = i / steps
        p = s.lerp(e, t)
        if 0 < i < steps:
            p = p + Vector((inward[0], 0.0, inward[1])) * random.uniform(min_in, max_in)
            p = p + (e - s).normalized() * random.uniform(-0.08, 0.08)
        pts.append(p)
    return pts


def build_broken(b):
    """壊れたあと:穴のふちに残った壁のギザギザ、鉄筋、散らばった破片"""
    x0, x1, top = -HOLE_HX, HOLE_HX, HOLE_H

    # 穴のふちに残った壁(左・右・上)。通路側の面はまわりの壁と同じ見た目、断面は打ちっぱなし
    # 左のふち:x0から内側(+x)へ出っ張る。奥行きはふちごとに変えて、奥へ行くほど崩れた感じにする
    for y0, y1, scale in ((0.0, 0.35, 1.0), (0.35, 1.2, 0.6), (1.2, 2.0, 0.3)):
        left = jagged_edge((x0, 0, 0.0), (x0, 0, top), (1, 0), 0.12 * scale, 0.5 * scale, 9)
        poly = [(p.x, p.z) for p in left] + [(x0 - 0.01, top), (x0 - 0.01, 0.0)]
        b.wedge(list(reversed(poly)), y0, y1, "M_Wall_Warehouse" if y0 == 0.0 else "M_Wall", "M_Wall")

        right = jagged_edge((x1, 0, top), (x1, 0, 0.0), (-1, 0), 0.12 * scale, 0.5 * scale, 9)
        poly = [(p.x, p.z) for p in right] + [(x1 + 0.01, 0.0), (x1 + 0.01, top)]
        b.wedge(list(reversed(poly)), y0, y1, "M_Wall_Warehouse" if y0 == 0.0 else "M_Wall", "M_Wall")

        upper = jagged_edge((x1, 0, top), (x0, 0, top), (0, -1), 0.1 * scale, 0.32 * scale, 8)
        poly = [(p.x, p.z) for p in upper] + [(x0, top + 0.01), (x1, top + 0.01)]
        b.wedge(poly, y0, y1, "M_Wall_Warehouse" if y0 == 0.0 else "M_Wall", "M_Wall")

    # ふちから飛び出た鉄筋(通路側へ折れ曲がる)
    for _ in range(9):
        side = random.choice(("L", "R", "T"))
        if side == "L":
            root = Vector((x0 + 0.1, random.uniform(0.1, 0.4), random.uniform(0.6, top - 0.4)))
            tip = root + Vector((random.uniform(0.3, 0.7), random.uniform(-0.6, -0.2), random.uniform(-0.3, 0.3)))
        elif side == "R":
            root = Vector((x1 - 0.1, random.uniform(0.1, 0.4), random.uniform(0.6, top - 0.4)))
            tip = root + Vector((random.uniform(-0.7, -0.3), random.uniform(-0.6, -0.2), random.uniform(-0.3, 0.3)))
        else:
            root = Vector((random.uniform(x0 + 0.3, x1 - 0.3), random.uniform(0.1, 0.4), top - 0.1))
            tip = root + Vector((random.uniform(-0.2, 0.2), random.uniform(-0.5, -0.2), random.uniform(-0.5, -0.25)))
        bend = root.lerp(tip, 0.5) + Vector((0, random.uniform(-0.15, 0.0), random.uniform(-0.1, 0.1)))
        b.pipe(root, bend, 0.022, "M_Iron")
        b.pipe(bend, tip, 0.022, "M_Iron")

    # 通路の床に飛び散った壁の板(表は壁の見た目)
    for _ in range(7):
        x = random.uniform(-1.6, 1.6)
        y = random.uniform(-1.8, -0.3)
        sx = random.uniform(0.35, 0.8)
        sz = random.uniform(0.3, 0.7)
        b.obox((x, y, 0.06), (sx, sz, 0.12), (random.uniform(-90, -75), 0, random.uniform(-40, 40)), "M_Wall_Warehouse", "M_Wall")

    # 穴の中と手前に転がる塊
    for _ in range(16):
        x = random.uniform(-1.5, 1.5)
        y = random.uniform(-1.6, 1.9)
        s = random.uniform(0.18, 0.45)
        b.obox((x, y, s * 0.35), (s, s * random.uniform(0.6, 1.2), s * random.uniform(0.5, 0.9)),
               (random.uniform(0, 40), random.uniform(0, 40), random.uniform(0, 180)), "M_Wall")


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
    random.seed(11)

    objs = []
    for name, build in ((NAME, build_intact), (BROKEN_NAME, build_broken)):
        # FBXとMV1の隣にテクスチャを置く(MV1も自分の隣のフォルダから読む)
        fbm_dirs = [os.path.join(DATA, "FBX", name + ".fbm"), os.path.join(DATA, "MV1", name + ".fbm")]
        for folder in fbm_dirs:
            os.makedirs(folder, exist_ok=True)
            for file in TEXTURE_FILES.values():
                shutil.copy2(os.path.join(TEXTURES, file), os.path.join(folder, file))

        MATERIALS.clear()
        coll = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(coll)
        b = Builder()
        build(b)
        # 床より下にはみ出した頂点は床の高さに持ち上げる
        b.verts = [(x, y, max(z, 0.0)) for (x, y, z) in b.verts]
        obj = b.build(name, coll, fbm_dirs[0])
        objs.append((obj, name))

        xs = [v.co.x for v in obj.data.vertices]
        ys = [v.co.y for v in obj.data.vertices]
        zs = [v.co.z for v in obj.data.vertices]
        print("SIZE %s x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f faces %d" % (
            name, min(xs), max(xs), min(ys), max(ys), min(zs), max(zs), len(obj.data.polygons)))

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, NAME + ".blend"))
    for obj, name in objs:
        export(obj, os.path.join(DATA, "FBX", name + ".fbx"))


main()
