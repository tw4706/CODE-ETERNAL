# チュートリアル(1面:物資集積所の地下)のステージを組み立てて、Tutorial.blend と FBX を書き出すスクリプト
# 使い方: blender -b --python data/Blender/Tutorial_Build.py
# 木箱とドラム缶は Props/ の配布モデル(Box.fbx, Barrel.fbx)を置く
#
# マス座標は他のステージと同じ(1マス=2m、xは東、yは南に増える。マス(x,y)の左上の角はBlenderの(2x, -2y))
# Start_Marker(1,14) と Goal_Marker(17,1) でマス座標を合わせる決まり(Stage.cpp)なので、20×16マスで作る
#
# 部屋ごとに1つずつアクションを教える(南西から入って、北東の出口へ)
#   R1 スタートの部屋 : 敵なし。移動とカメラ。出口の手前で変装を教える
#   R2 見張りの広間   : ゾンビ2体が通路を横切る。変装したまま歩いて抜ける(走ると見破られる)
#   R3 戦う部屋       : ゾンビ2体と戦う(手前の1体を殴って蹴る、奥から遅れて来る1体を撃つ)
#   R4 出口の部屋     : 槍ゾンビ1体をパリィして倒す(倒すまで出口から出られない)
import bpy
import math
import os
import random
import shutil
import sys

import mathutils

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import DxExport  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
TEXTURES = os.path.join(HERE, "Textures")
PROPS = os.path.join(HERE, "Props")
FBX_DIR = os.path.join(DATA, "FBX")
FBM_DIR = os.path.join(FBX_DIR, "Tutorial_Draw.fbm")

CELL = 2.0
NUM_X = 20
NUM_Y = 16

random.seed(11)


def rect(x0, y0, x1, y1):
    """(x0,y0)から(x1,y1)まで(両端を含む)のマスの集合"""
    return {(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)}


# ----------------------------------------------------------------------------
# 部屋と通路(ここに入っていないマスは全部壁)
# ----------------------------------------------------------------------------
ROOM_START = rect(1, 10, 5, 14)     # R1
ROOM_HALL = rect(7, 5, 12, 14)      # R2
ROOM_FIGHT = rect(14, 8, 18, 14)    # R3
ROOM_EXIT = rect(14, 1, 18, 5)      # R4
DOORS = {(6, 12), (13, 11), (16, 6), (16, 7)}

WALKABLE = ROOM_START | ROOM_HALL | ROOM_FIGHT | ROOM_EXIT | DOORS

# 歩けないマス(ナビメッシュに入れないマス)に置く物。部屋の隅だけに置き、通り道はふさがない
CRATE_CELLS = [(1, 10), (5, 10), (7, 5), (12, 5), (18, 14)]
DRUM_CELLS = [(12, 14), (14, 14), (18, 8)]
SHELF_CELLS = [(14, 1), (15, 1)]
BLOCKED = set(CRATE_CELLS + DRUM_CELLS + SHELF_CELLS)

# 柱(広間の真ん中。ゾンビの視線を切る物陰になる)
PILLAR_CELLS = [(10, 9)]
BLOCKED |= set(PILLAR_CELLS)

WALL_HEIGHT = 4.0

TILE = {
    "M_Floor_Warehouse": 6.0, "M_Wall_Warehouse": 3.0, "M_Pillar": 2.0, "M_Crate": 1.0,
    "M_Crate_Dark": 1.0, "M_Barrel": 1.2, "M_Shelf": 2.0, "M_Cardboard": 0.8, "M_Iron": 1.0,
}
TEXTURE_FILES = {
    "M_Floor_Warehouse": "M_Floor_Warehouse_col.jpg", "M_Wall_Warehouse": "M_Wall_Warehouse_col.jpg",
    "M_Pillar": "M_Pillar_col.jpg", "M_Crate": "M_Crate_col.jpg", "M_Crate_Dark": "M_Crate_Dark_col.jpg",
    "M_Barrel": "M_Barrel_col.jpg", "M_Shelf": "M_Shelf_col.jpg", "M_Cardboard": "M_Cardboard_col.jpg",
    "M_Iron": "M_Iron_col.jpg", "M_WoodBox": "M_WoodBox_col.jpg", "M_Drum": "M_Drum_col.jpg",
}

# 配布モデルを置く物(Props/の中のFBX、色のテクスチャ)。main()で読み込む
PROP_FILES = {"M_WoodBox": "Box.fbx", "M_Drum": "Barrel.fbx"}
PROP_FACES = {}
FLAT_COLORS = {
    "M_PaintYellow": (0.75, 0.6, 0.1, 1.0), "M_PaintRed": (0.55, 0.08, 0.06, 1.0),
    "M_Lamp": (1.0, 0.92, 0.7, 1.0), "M_Exit": (0.1, 0.85, 0.3, 1.0),
    "M_Col": (0.5, 0.5, 0.5, 1.0), "M_NavMesh": (0.0, 1.0, 0.0, 1.0),
    "M_Start": (0.2, 0.6, 0.9, 1.0), "M_Goal": (0.95, 0.8, 0.2, 1.0),
}
UV_ROTATE = set()


# ----------------------------------------------------------------------------
# マテリアル
# ----------------------------------------------------------------------------
MATERIALS = {}


def get_material(name):
    if name in MATERIALS:
        return MATERIALS[name]
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Roughness"].default_value = 0.9
    if name in TEXTURE_FILES:
        image_path = os.path.join(FBM_DIR, TEXTURE_FILES[name])
        image = bpy.data.images.load(image_path, check_existing=True)
        tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = image
        mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    else:
        color = FLAT_COLORS[name]
        bsdf.inputs["Base Color"].default_value = color
        mat.diffuse_color = color
    MATERIALS[name] = mat
    return mat


# ----------------------------------------------------------------------------
# 形を集めてメッシュにする
# ----------------------------------------------------------------------------
class Builder:
    def __init__(self, name):
        self.name = name
        self.verts = []
        self.faces = []          # (頂点番号のタプル, マテリアル名)
        self.face_uvs = {}       # 面の番号 -> UVのリスト(配布モデルの面だけ。他は箱で投影する)

    def model(self, mat, pos, height, rot_z=0.0):
        """配布モデルを置く。pos=底面の中心、height=高さに合わせて大きさを変える"""
        faces = PROP_FACES[mat]
        scale = height / DxExport.prop_size(faces)[2]
        m = mathutils.Matrix.Translation(pos) @ mathutils.Matrix.Rotation(rot_z, 4, "Z") @ mathutils.Matrix.Scale(scale, 4)
        for co, uvs in faces:
            base = len(self.verts)
            self.verts += [tuple(m @ p) for p in co]
            self.face_uvs[len(self.faces)] = uvs
            self.faces.append((tuple(range(base, base + len(co))), mat))

    def quad(self, a, b, c, d, mat):
        base = len(self.verts)
        self.verts += [a, b, c, d]
        self.faces.append(((base, base + 1, base + 2, base + 3), mat))

    def box(self, x0, y0, z0, x1, y1, z1, mat, bottom=False, top=True):
        x0, x1 = min(x0, x1), max(x0, x1)
        y0, y1 = min(y0, y1), max(y0, y1)
        if top:
            self.quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), mat)
        if bottom:
            self.quad((x0, y1, z0), (x1, y1, z0), (x1, y0, z0), (x0, y0, z0), mat)
        self.quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), mat)   # -y
        self.quad((x1, y1, z0), (x0, y1, z0), (x0, y1, z1), (x1, y1, z1), mat)   # +y
        self.quad((x0, y1, z0), (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), mat)   # -x
        self.quad((x1, y0, z0), (x1, y1, z0), (x1, y1, z1), (x1, y0, z1), mat)   # +x

    def prism(self, cx, cy, z0, z1, r, mat, sides=10, cap_mat=None):
        """縦向きの多角柱(ドラム缶やポール)"""
        pts = [(cx + r * math.cos(2 * math.pi * i / sides), cy + r * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
        for i in range(sides):
            (ax, ay), (bx, by) = pts[i], pts[(i + 1) % sides]
            self.quad((ax, ay, z0), (bx, by, z0), (bx, by, z1), (ax, ay, z1), mat)
        base = len(self.verts)
        self.verts += [(x, y, z1) for (x, y) in pts]
        self.faces.append((tuple(range(base, base + sides)), cap_mat or mat))

    def lying_prism(self, cx, cy, cz, length, r, mat, sides=10):
        """x方向に寝かせた多角柱(倒れたドラム缶)"""
        pts = [(cy + r * math.cos(2 * math.pi * i / sides), cz + r * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
        x0, x1 = cx - length / 2, cx + length / 2
        for i in range(sides):
            (ay, az), (by, bz) = pts[i], pts[(i + 1) % sides]
            self.quad((x0, ay, az), (x0, by, bz), (x1, by, bz), (x1, ay, az), mat)
        #ふたは外向き(x0側は-x、x1側は+x)
        for x, order in ((x0, reversed(range(sides))), (x1, range(sides))):
            base = len(self.verts)
            self.verts += [(x, pts[i][0], pts[i][1]) for i in order]
            self.faces.append((tuple(range(base, base + sides)), mat))

    def build(self, collection):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.verts, [], [f for f, _ in self.faces])
        mesh.update()
        obj = bpy.data.objects.new(self.name, mesh)
        collection.objects.link(obj)

        names = []
        for _, m in self.faces:
            if m not in names:
                names.append(m)
        for m in names:
            obj.data.materials.append(get_material(m))
        for poly, (_, m) in zip(mesh.polygons, self.faces):
            poly.material_index = names.index(m)

        #テクスチャは面の向きに合わせて箱で投影する
        uv = mesh.uv_layers.new(name="UVMap")
        for i, (poly, (_, m)) in enumerate(zip(mesh.polygons, self.faces)):
            if i in self.face_uvs:
                for li, face_uv in zip(poly.loop_indices, self.face_uvs[i]):
                    uv.data[li].uv = face_uv
                continue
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
                if m in UV_ROTATE:
                    u, v = v, -u
                uv.data[li].uv = (u / tile, v / tile)
        return obj


def cell_x(cx):
    return cx * CELL


def cell_y(cy):
    return -cy * CELL


def cell_center(cx, cy):
    return (cx * CELL + CELL / 2, -(cy * CELL + CELL / 2))


def wall_cells():
    """部屋と通路以外のマスのうち、歩けるマスに隣り合うもの(見える壁だけ作る)"""
    cells = set()
    for x in range(NUM_X):
        for y in range(NUM_Y):
            if (x, y) in WALKABLE:
                continue
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    if (x + dx, y + dy) in WALKABLE:
                        cells.add((x, y))
    return cells


# ----------------------------------------------------------------------------
# 当たり判定用(Col)
# ----------------------------------------------------------------------------
def build_col(coll):
    def grid(name, cells, z, mat):
        b = Builder(name)
        index = {}

        def v(gx, gy):
            if (gx, gy) not in index:
                index[(gx, gy)] = len(b.verts)
                b.verts.append((gx * CELL, -gy * CELL, z))
            return index[(gx, gy)]

        for (x, y) in sorted(cells):
            b.faces.append(((v(x, y + 1), v(x + 1, y + 1), v(x + 1, y), v(x, y)), mat))
        return b.build(coll)

    grid("Floor", WALKABLE, 0.0, "M_Col")
    grid("NavMesh_Walkable", WALKABLE - BLOCKED, 0.01, "M_NavMesh")

    # 壁(1マスずつの箱。視線もこれで切れる)
    walls = Builder("Walls")
    for (x, y) in sorted(wall_cells()):
        walls.box(cell_x(x), cell_y(y), 0, cell_x(x + 1), cell_y(y + 1), WALL_HEIGHT, "M_Col")
    walls.build(coll)

    # 障害物(描画用の形をおおまかに包む箱)
    obs = Builder("Obstacles")
    heights = {**{c: 1.6 for c in CRATE_CELLS}, **{c: 1.0 for c in DRUM_CELLS}, **{c: 2.4 for c in SHELF_CELLS}}
    for (x, y), h in heights.items():
        obs.box(cell_x(x) + 0.15, cell_y(y) - 0.15, 0, cell_x(x + 1) - 0.15, cell_y(y + 1) + 0.15, h, "M_Col")
    for (x, y) in PILLAR_CELLS:
        obs.box(cell_x(x) + 0.3, cell_y(y) - 0.3, 0, cell_x(x + 1) - 0.3, cell_y(y + 1) + 0.3, WALL_HEIGHT, "M_Col")
    obs.build(coll)

    # マス座標の基準の目印(Stage.cppの決まりで(1,14)と(17,1))
    for name, (x, y), mat in (("Start_Marker", (1, 14), "M_Start"), ("Goal_Marker", (17, 1), "M_Goal")):
        b = Builder(name)
        cx, cy = cell_center(x, y)
        b.box(cx - 0.8, cy - 0.8, 0.0, cx + 0.8, cy + 0.8, 0.03, mat)
        b.build(coll)


# ----------------------------------------------------------------------------
# 描画用(Draw)
# ----------------------------------------------------------------------------
def build_floor(b):
    for (x, y) in WALKABLE:
        b.quad((cell_x(x), cell_y(y + 1), 0), (cell_x(x + 1), cell_y(y + 1), 0),
               (cell_x(x + 1), cell_y(y), 0), (cell_x(x), cell_y(y), 0), "M_Floor_Warehouse")


def build_walls(b):
    for (x, y) in wall_cells():
        b.box(cell_x(x), cell_y(y), 0, cell_x(x + 1), cell_y(y + 1), WALL_HEIGHT, "M_Wall_Warehouse")


def build_props(b):
    for (x, y) in CRATE_CELLS:
        cx, cy = cell_center(x, y)
        #下に2×2、上に1つ(上は前と同じく木箱か段ボール)
        for ox, oy in ((-0.4, -0.4), (0.4, -0.4), (-0.4, 0.4), (0.4, 0.4)):
            b.model("M_WoodBox", (cx + ox, cy + oy, 0), 0.8, rot_z=math.pi / 2 if (ox > 0) == (oy > 0) else 0.0)
        if random.choice(["M_Crate_Dark", "M_Cardboard"]) == "M_Cardboard":
            b.box(cx - 0.55, cy - 0.5, 0.8, cx + 0.45, cy + 0.5, 1.6, "M_Cardboard")
        else:
            b.model("M_WoodBox", (cx - 0.05, cy, 0.8), 0.8, rot_z=0.2)
    for (x, y) in DRUM_CELLS:
        cx, cy = cell_center(x, y)
        for i, (ox, oy) in enumerate(((-0.4, -0.4), (0.4, -0.35), (-0.35, 0.4), (0.4, 0.4))):
            b.model("M_Drum", (cx + ox, cy + oy, 0), 1.0, rot_z=i * 1.3)
    for (x, y) in SHELF_CELLS:
        x0, y0 = cell_x(x) + 0.1, cell_y(y) - 0.2
        x1, y1 = cell_x(x + 1) - 0.1, cell_y(y) - 1.0
        for i in range(4):
            z = 0.1 + i * 0.75
            b.box(x0, y0, z, x1, y1, z + 0.06, "M_Shelf")
        for px in (x0, x1 - 0.08):
            for py in (y0, y1 + 0.08):
                b.box(px, py, 0, px + 0.08, py - 0.08, 2.4, "M_Iron")
    for (x, y) in PILLAR_CELLS:
        b.box(cell_x(x) + 0.3, cell_y(y) - 0.3, 0, cell_x(x + 1) - 0.3, cell_y(y + 1) + 0.3, WALL_HEIGHT, "M_Pillar")

    # 天井の照明(壁の上に渡した梁と、ぼんやり光る箱。暗い地下の目印)
    for (x, y) in [(3, 12), (9, 7), (9, 12), (16, 11), (16, 3)]:
        cx, cy = cell_center(x, y)
        b.box(cx - 0.6, cy - 0.15, WALL_HEIGHT - 0.25, cx + 0.6, cy + 0.15, WALL_HEIGHT - 0.15, "M_Lamp")

    # 出口の扉(ゴールの北の壁に、地上へ上がる鉄の扉と緑の非常灯)
    gx, gy = cell_center(17, 1)
    b.box(gx - 0.9, cell_y(1), 0, gx + 0.9, cell_y(1) - 0.08, 2.4, "M_Iron")
    b.box(gx - 0.35, cell_y(1), 2.6, gx + 0.35, cell_y(1) - 0.1, 2.85, "M_Exit")


def build_draw(coll):
    f = Builder("D_Floor")
    build_floor(f)
    f.build(coll)

    w = Builder("D_Walls")
    build_walls(w)
    w.build(coll)

    p = Builder("D_Props")
    build_props(p)
    p.build(coll)


# ----------------------------------------------------------------------------
# 書き出し
# ----------------------------------------------------------------------------
def copy_textures():
    #MV1に変換したモデルもMV1の隣のフォルダからテクスチャを読むので、両方に置く
    mv1_fbm_dir = os.path.join(DATA, "MV1", "Tutorial_Draw.fbm")
    for folder in (FBM_DIR, mv1_fbm_dir):
        os.makedirs(folder, exist_ok=True)
        for file in set(TEXTURE_FILES.values()):
            shutil.copy2(os.path.join(TEXTURES, file), os.path.join(folder, file))


def export(coll, path, with_textures):
    bpy.ops.object.select_all(action="DESELECT")
    for obj in coll.objects:
        obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=path,
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_anim=False,
        add_leaf_bones=False,
        path_mode="RELATIVE" if with_textures else "AUTO",
    )


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for mat, file in PROP_FILES.items():
        PROP_FACES[mat] = DxExport.load_prop(os.path.join(PROPS, file), os.path.join(TEXTURES, TEXTURE_FILES[mat]))
    copy_textures()

    scene = bpy.context.scene
    col_coll = bpy.data.collections.new("Tutorial_Col")
    draw_coll = bpy.data.collections.new("Tutorial_Draw")
    scene.collection.children.link(col_coll)
    scene.collection.children.link(draw_coll)

    build_col(col_coll)
    build_draw(draw_coll)

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "Tutorial.blend"))
    export(col_coll, os.path.join(FBX_DIR, "Tutorial_Col.fbx"), False)
    export(draw_coll, os.path.join(FBX_DIR, "Tutorial_Draw.fbx"), True)
    # 配っているDxLibはFBXを読めないので、MV1への変換用に.xも書き出す
    DxExport.write_x(list(draw_coll.objects), os.path.join(FBX_DIR, "Tutorial_Draw.x"), "Tutorial_Draw.fbm")


main()
