# ボスが殴って飛ばすフォークリフトを組み立てて、Throw_Forklift.blend と FBX を書き出すスクリプト
# 使い方: blender -b --python data/Blender/Throw_Forklift_Build.py
#
# Throw_Car と同じ決まりで作る
#   ・1つのメッシュ。長い向きはBlenderのY(フォークは+Y側)
#   ・原点は底面の中心
#   ・大きさ:長さ約3.3m(フォーク込み) × 幅約1.4m(タイヤ込み) × 高さ約2.4m(マスト)
import bpy
import math
import os
import shutil

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
TEXTURES = os.path.join(HERE, "Textures")
NAME = "Throw_Forklift"

# テクスチャ1枚が何mぶんか
TILE = {"M_ForkliftPaint": 0.8, "M_Iron": 0.6}

TEXTURE_FILES = {"M_ForkliftPaint": "M_ForkliftPaint_col.jpg", "M_Iron": "M_Iron_col.jpg"}
FLAT_COLORS = {
    "M_Tire": (0.03, 0.03, 0.03, 1.0),
    "M_Rubber": (0.06, 0.06, 0.06, 1.0),
    "M_Lamp": (1.0, 0.92, 0.7, 1.0),
    "M_Hub": (0.55, 0.45, 0.1, 1.0),
}


def make_paint_texture():
    """錆びた鉄のテクスチャを黄色の塗装にする(錆は残す)"""
    dst = os.path.join(TEXTURES, TEXTURE_FILES["M_ForkliftPaint"])
    img = bpy.data.images.load(os.path.join(TEXTURES, "M_Iron_col.jpg"))
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(-1, 4)
    lum = (px[:, 0] * 0.3 + px[:, 1] * 0.59 + px[:, 2] * 0.11)[:, None]
    rust = np.clip((px[:, 0] - px[:, 2]) * 2.5, 0, 1)[:, None]
    paint = np.clip(lum * np.array((2.2, 1.7, 0.35), dtype=np.float32), 0, 1)
    px[:, :3] = paint * (1 - rust * 0.6) + px[:, :3] * (rust * 0.6)
    out = bpy.data.images.new("ForkliftPaint", w, h)
    out.pixels.foreach_set(px.ravel())
    out.filepath_raw = dst
    out.file_format = "JPEG"
    out.save()


MATERIALS = {}


def get_material(name, fbm_dir):
    if name in MATERIALS:
        return MATERIALS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.85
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
    """形を集めて1つのメッシュにする(BossYard_Build.pyと同じ作り)"""

    def __init__(self):
        self.verts = []
        self.faces = []

    def quad(self, a, b, c, d, mat):
        base = len(self.verts)
        self.verts += [a, b, c, d]
        self.faces.append(((base, base + 1, base + 2, base + 3), mat))

    def box(self, x0, y0, z0, x1, y1, z1, mat, bottom=True):
        x0, x1 = min(x0, x1), max(x0, x1)
        y0, y1 = min(y0, y1), max(y0, y1)
        self.quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), mat)
        if bottom:
            self.quad((x0, y1, z0), (x1, y1, z0), (x1, y0, z0), (x0, y0, z0), mat)
        self.quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), mat)
        self.quad((x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1), mat)
        self.quad((x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), mat)
        self.quad((x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1), mat)

    def wheel(self, cx, cy, cz, width, r, sides=14):
        """x方向に軸のあるタイヤ(外側の面にホイールの色)"""
        pts = [(cy + r * math.cos(2 * math.pi * i / sides), cz + r * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
        x0, x1 = cx - width / 2, cx + width / 2
        for i in range(sides):
            (ay, az), (by, bz) = pts[i], pts[(i + 1) % sides]
            self.quad((x0, ay, az), (x0, by, bz), (x1, by, bz), (x1, ay, az), "M_Tire")
        for x, order in ((x0, reversed(range(sides))), (x1, range(sides))):
            base = len(self.verts)
            self.verts += [(x, pts[i][0], pts[i][1]) for i in order]
            self.faces.append((tuple(range(base, base + sides)), "M_Tire"))
        # ホイール(外側に少し出す)
        hub_r = r * 0.55
        side_x = x1 + 0.005 if cx > 0 else x0 - 0.005
        hub = [(cy + hub_r * math.cos(2 * math.pi * i / 8), cz + hub_r * math.sin(2 * math.pi * i / 8)) for i in range(8)]
        order = range(8) if cx > 0 else reversed(range(8))
        base = len(self.verts)
        self.verts += [(side_x, hub[i][0], hub[i][1]) for i in order]
        self.faces.append((tuple(range(base, base + 8)), "M_Hub"))

    def build(self, collection, fbm_dir):
        mesh = bpy.data.meshes.new(NAME)
        mesh.from_pydata(self.verts, [], [f for f, _ in self.faces])
        mesh.update()
        obj = bpy.data.objects.new(NAME, mesh)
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


def build_forklift(b):
    # 後ろ(-Y)が運転席とおもり、前(+Y)がマストとフォーク
    # 車体
    b.box(-0.55, -1.15, 0.22, 0.55, 0.62, 1.0, "M_ForkliftPaint")
    # 後ろのおもり(少し幅広く、高い)と、後ろのゴムのバンパー
    b.box(-0.6, -1.32, 0.22, 0.6, -0.95, 1.22, "M_ForkliftPaint")
    b.box(-0.58, -1.38, 0.35, 0.58, -1.32, 0.6, "M_Rubber")
    # エンジンカバーと座席
    b.box(-0.48, -0.98, 1.0, 0.48, -0.2, 1.18, "M_ForkliftPaint")
    b.box(-0.26, -0.78, 1.18, 0.26, -0.38, 1.32, "M_Rubber")
    b.box(-0.26, -0.82, 1.32, 0.26, -0.72, 1.78, "M_Rubber")
    # ハンドル
    b.box(-0.04, 0.12, 1.0, 0.04, 0.2, 1.42, "M_Iron")
    b.box(-0.18, 0.04, 1.42, 0.18, 0.26, 1.46, "M_Rubber")
    # ステップ
    for sx in (-0.62, 0.55):
        b.box(sx, -0.25, 0.3, sx + 0.07, 0.15, 0.36, "M_Iron")

    # 屋根(ヘッドガード)
    posts = [(-0.5, -0.86), (0.44, -0.86), (-0.5, 0.42), (0.44, 0.42)]
    for (px, py) in posts:
        b.box(px, py, 1.0, px + 0.06, py + 0.06, 2.12, "M_ForkliftPaint")
    b.box(-0.52, -0.88, 2.12, 0.52, 0.5, 2.18, "M_ForkliftPaint")
    # 屋根の格子
    for gy in [-0.7 + 0.22 * i for i in range(6)]:
        b.box(-0.5, gy, 2.18, 0.5, gy + 0.04, 2.21, "M_Iron")
    # ライト
    for lx in (-0.5, 0.44):
        b.box(lx - 0.02, 0.48, 1.95, lx + 0.08, 0.56, 2.05, "M_Lamp")

    # マスト(左右の柱と横の桟)
    for mx in (-0.42, 0.34):
        b.box(mx, 0.7, 0.12, mx + 0.08, 0.84, 2.42, "M_Iron")
    for mz in (0.45, 1.5, 2.34):
        b.box(-0.42, 0.72, mz, 0.42, 0.82, mz + 0.08, "M_Iron")
    # 油圧シリンダー
    b.box(-0.05, 0.62, 0.3, 0.05, 0.7, 2.0, "M_Iron")

    # フォークを付ける板と、荷物の背もたれの格子
    b.box(-0.52, 0.86, 0.2, 0.52, 0.92, 0.95, "M_Iron")
    for bx in [-0.48 + 0.16 * i for i in range(7)]:
        b.box(bx, 0.86, 0.95, bx + 0.04, 0.9, 1.45, "M_Iron")
    b.box(-0.52, 0.86, 1.42, 0.52, 0.9, 1.48, "M_Iron")

    # フォーク(縦の部分と、前に伸びる爪)
    for fx in (-0.34, 0.24):
        b.box(fx, 0.92, 0.08, fx + 0.1, 0.98, 0.85, "M_Iron")
        b.box(fx, 0.92, 0.08, fx + 0.1, 1.92, 0.13, "M_Iron")

    # タイヤ(前が大きい)
    for wx in (-0.6, 0.6):
        b.wheel(wx, 0.36, 0.32, 0.24, 0.32)
        b.wheel(wx, -0.98, 0.27, 0.22, 0.27)


def center_on_origin(b):
    """上から見た中心を原点に、底面をz=0にそろえる"""
    xs = [v[0] for v in b.verts]
    ys = [v[1] for v in b.verts]
    zs = [v[2] for v in b.verts]
    ox = (min(xs) + max(xs)) / 2
    oy = (min(ys) + max(ys)) / 2
    oz = min(zs)
    b.verts = [(x - ox, y - oy, z - oz) for (x, y, z) in b.verts]


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    make_paint_texture()

    # FBXとMV1の隣にテクスチャを置く(MV1も自分の隣のフォルダから読む)
    fbm_dirs = [os.path.join(DATA, "FBX", NAME + ".fbm"), os.path.join(DATA, "MV1", NAME + ".fbm")]
    for folder in fbm_dirs:
        os.makedirs(folder, exist_ok=True)
        for file in TEXTURE_FILES.values():
            shutil.copy2(os.path.join(TEXTURES, file), os.path.join(folder, file))

    coll = bpy.data.collections.new(NAME)
    bpy.context.scene.collection.children.link(coll)

    b = Builder()
    build_forklift(b)
    center_on_origin(b)
    obj = b.build(coll, fbm_dirs[0])

    xs = [v.co.x for v in obj.data.vertices]
    ys = [v.co.y for v in obj.data.vertices]
    zs = [v.co.z for v in obj.data.vertices]
    print("SIZE x %.2f y %.2f z %.2f" % (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)))

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, NAME + ".blend"))
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(DATA, "FBX", NAME + ".fbx"),
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_anim=False,
        add_leaf_bones=False,
        path_mode="RELATIVE",
    )


main()
