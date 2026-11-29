# ボス戦のステージ(物流倉庫の外のトラックヤード)を組み立てて、BossYard.blend と FBX を書き出すスクリプト
# 使い方: blender -b --python data/Blender/BossYard_Build.py
# 木箱とドラム缶は Props/ の配布モデル(Box.fbx, Barrel.fbx)を置く
#
# マス座標は他のステージと同じ(1マス=2m、xは東、yは南に増える。マス(x,y)の左上の角はBlenderの(2x, -2y))
# 20×16マスで外周1マスは壁。歩けないマス・投げ物の車の位置は、前のボスステージ(街の広場)と同じにしてある
#   南:物流倉庫の外壁(搬入口のシャッター。プレイヤーは真ん中のシャッターの前から始まる)
#   北:フェンスとゲート(外に道路・トレーラー・別の倉庫)
#   東西:積み上げた海上コンテナ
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
FBM_DIR = os.path.join(FBX_DIR, "BossYard_Draw.fbm")

CELL = 2.0
NUM_X = 20
NUM_Y = 16

random.seed(7)

# ----------------------------------------------------------------------------
# 歩けないマス(ナビメッシュに入れないマス)と、そこに置く物
# ----------------------------------------------------------------------------
PALLET_CELLS = [(12, 8), (13, 8), (12, 9), (13, 9)]   # 中央の荷物の山(前は噴水)
LAMP_CELLS = [(3, 11), (7, 2), (17, 5)]                # ヤード照明(前は街灯)
BOLLARD_CELLS = [(4, 3), (16, 12)]                     # 車止めポール(前は枯れ木)
CRATE_CELLS = [(1, 1), (1, 2), (2, 1)]                 # 北西の木箱の山(前は瓦礫)
DRUM_PILE_CELLS = [(17, 14), (18, 13), (18, 14)]       # 南東のドラム缶とパレット(前は瓦礫)
DRUM_CELLS = [(6, 7)]                                  # ドラム缶の集まり(前は瓦礫)
DUMPSTER_CELLS = [(15, 3)]                             # ゴミ収集コンテナ

BLOCKED = set(PALLET_CELLS + LAMP_CELLS + BOLLARD_CELLS + CRATE_CELLS + DRUM_PILE_CELLS + DRUM_CELLS + DUMPSTER_CELLS)

# 南の倉庫の搬入口(中心のxマス座標)。真ん中はプレイヤーが出てきたシャッター(半分開いている)
SHUTTER_CENTERS = [4.5, 10.5, 15.5]
OPEN_SHUTTER = 10.5
SHUTTER_WIDTH = 3.6
SHUTTER_HEIGHT = 4.2

# 壁の高さ(当たり判定)
SOUTH_WALL_HEIGHT = 11.0
NORTH_WALL_HEIGHT = 4.0
SIDE_WALL_HEIGHT = 5.2

# テクスチャ1枚が何mぶんか
TILE = {
    "M_Ground": 4.0, "M_Asphalt": 4.0, "M_Floor_Warehouse": 6.0, "M_Facade": 2.5,
    "M_Shutter": 1.2, "M_Iron": 1.0, "M_Container_Red": 2.4, "M_Container_Blue": 2.4,
    "M_Container_Green": 2.4, "M_Crate": 1.0, "M_Crate_Dark": 1.0, "M_Barrel": 1.2,
    "M_Cardboard": 0.8, "M_Tarp": 1.0, "M_Wood_Dark": 1.5,
}

# テクスチャのファイル(色だけ)。Noneは色だけのマテリアル
TEXTURE_FILES = {
    "M_Ground": "M_Ground_col.jpg", "M_Asphalt": "M_Asphalt_col.jpg",
    "M_Floor_Warehouse": "M_Floor_Warehouse_col.jpg", "M_Facade": "M_Facade_col.jpg",
    "M_Shutter": "M_Facade_col.jpg", "M_Iron": "M_Iron_col.jpg",
    "M_Container_Red": "M_Container_Red_col.jpg", "M_Container_Blue": "M_Container_Blue_col.jpg",
    "M_Container_Green": "M_Container_Green_col.jpg", "M_Crate": "M_Crate_col.jpg",
    "M_Crate_Dark": "M_Crate_Dark_col.jpg", "M_Barrel": "M_Barrel_col.jpg",
    "M_Cardboard": "M_Cardboard_col.jpg", "M_Tarp": "M_Tarp_col.jpg", "M_Wood_Dark": "M_Wood_Dark_col.jpg",
    "M_WoodBox": "M_WoodBox_col.jpg", "M_Drum": "M_Drum_col.jpg",
}

# 配布モデルを置く物(Props/の中のFBX、色のテクスチャ)。main()で読み込む
PROP_FILES = {"M_WoodBox": "Box.fbx", "M_Drum": "Barrel.fbx"}
PROP_FACES = {}
FLAT_COLORS = {
    "M_PaintYellow": (0.75, 0.6, 0.1, 1.0), "M_PaintWhite": (0.7, 0.7, 0.68, 1.0),
    "M_Rubber": (0.05, 0.05, 0.05, 1.0), "M_Lamp": (1.0, 0.92, 0.7, 1.0),
    "M_OpenDark": (0.02, 0.018, 0.015, 1.0), "M_Dumpster": (0.12, 0.22, 0.14, 1.0),
    "M_Tire": (0.03, 0.03, 0.03, 1.0), "M_Window": (0.08, 0.1, 0.12, 1.0),
    "M_Oil": (0.06, 0.06, 0.07, 1.0), "M_Fence": (0.35, 0.36, 0.37, 1.0),
    "M_Cab": (0.55, 0.12, 0.1, 1.0), "M_WarmLight": (0.9, 0.55, 0.25, 1.0),
    "M_Col": (0.5, 0.5, 0.5, 1.0), "M_NavMesh": (0.0, 1.0, 0.0, 1.0),
    "M_Start": (0.2, 0.6, 0.9, 1.0), "M_Goal": (0.95, 0.8, 0.2, 1.0),
}

# UVを90度回す(シャッターの波板を横向きにする)マテリアル
UV_ROTATE = {"M_Shutter"}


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

    def model(self, mat, pos, height, rot_z=0.0, lying=False):
        """配布モデルを置く。pos=底面の中心、height=高さ(寝かせるときは長さ)に合わせて大きさを変える
        lying=Trueならx方向に寝かせる"""
        faces = PROP_FACES[mat]
        size = DxExport.prop_size(faces)
        scale = height / size[2]
        m = mathutils.Matrix.Translation(pos) @ mathutils.Matrix.Rotation(rot_z, 4, "Z")
        if lying:
            #真ん中を原点にしてからY軸で90度回し、半径ぶん持ち上げる
            m = m @ mathutils.Matrix.Translation((0, 0, size[0] * 0.5 * scale)) \
                @ mathutils.Matrix.Rotation(math.pi / 2, 4, "Y") @ mathutils.Matrix.Translation((0, 0, -height / 2))
        m = m @ mathutils.Matrix.Scale(scale, 4)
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


# ----------------------------------------------------------------------------
# 当たり判定用(Col)
# ----------------------------------------------------------------------------
def build_col(coll):
    walkable = {(x, y) for x in range(1, NUM_X - 1) for y in range(1, NUM_Y - 1)}

    # 床(ナビメッシュと同じく、マスごとの四角形を頂点を共有して並べる)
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

    grid("Floor", walkable, 0.0, "M_Col")
    grid("NavMesh_Walkable", walkable - BLOCKED, 0.01, "M_NavMesh")

    # 外周の壁
    walls = Builder("Walls")
    walls.box(cell_x(0), cell_y(0), 0, cell_x(NUM_X), cell_y(1), NORTH_WALL_HEIGHT, "M_Col")
    walls.box(cell_x(0), cell_y(NUM_Y - 1), 0, cell_x(NUM_X), cell_y(NUM_Y), SOUTH_WALL_HEIGHT, "M_Col")
    walls.box(cell_x(0), cell_y(1), 0, cell_x(1), cell_y(NUM_Y - 1), SIDE_WALL_HEIGHT, "M_Col")
    walls.box(cell_x(NUM_X - 1), cell_y(1), 0, cell_x(NUM_X), cell_y(NUM_Y - 1), SIDE_WALL_HEIGHT, "M_Col")
    walls.build(coll)

    # 障害物(描画用の形をおおまかに包む箱)
    obs = Builder("Obstacles")
    for (x, y) in PALLET_CELLS + CRATE_CELLS + DRUM_PILE_CELLS + DRUM_CELLS + DUMPSTER_CELLS:
        height = {**{c: 2.2 for c in PALLET_CELLS}, **{c: 2.1 for c in CRATE_CELLS},
                  **{c: 1.8 for c in DRUM_PILE_CELLS}, **{c: 1.0 for c in DRUM_CELLS},
                  **{c: 1.4 for c in DUMPSTER_CELLS}}[(x, y)]
        obs.box(cell_x(x) + 0.15, cell_y(y) - 0.15, 0, cell_x(x + 1) - 0.15, cell_y(y + 1) + 0.15, height, "M_Col")
    # 照明と車止めは細い柱(前の街灯・木と同じくらいの太さ)
    for (x, y) in LAMP_CELLS:
        cx, cy = cell_center(x, y)
        obs.box(cx - 0.22, cy - 0.22, 0, cx + 0.22, cy + 0.22, 0.6, "M_Col")
        obs.box(cx - 0.1, cy - 0.1, 0.6, cx + 0.1, cy + 0.1, 7.0, "M_Col")
    for (x, y) in BOLLARD_CELLS:
        cx, cy = cell_center(x, y)
        obs.box(cx - 0.16, cy - 0.16, 0, cx + 0.16, cy + 0.16, 1.1, "M_Col")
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
def container(b, x0, y0, z0, length_along_y, mat, along_y=True):
    """海上コンテナ(幅2.44m・高さ2.6m)。along_y=Falseならx方向に長い"""
    w, h = 2.44, 2.6
    if along_y:
        x1, y1 = x0 + w, y0 - length_along_y
    else:
        x1, y1 = x0 + length_along_y, y0 - w
    b.box(x0, y0, z0, x1, y1, z0 + h, mat, bottom=True)
    # 角の柱と上下の枠
    lx0, lx1 = min(x0, x1), max(x0, x1)
    ly0, ly1 = min(y0, y1), max(y0, y1)
    t = 0.12
    for px in (lx0, lx1 - t):
        for py in (ly0, ly1 - t):
            b.box(px - 0.01, py - 0.01, z0, px + t + 0.01, py + t + 0.01, z0 + h + 0.01, "M_Iron")
    for pz in (z0, z0 + h - t):
        b.box(lx0 - 0.02, ly0 - 0.02, pz, lx1 + 0.02, ly0 + t, pz + t, "M_Iron")
        b.box(lx0 - 0.02, ly1 - t, pz, lx1 + 0.02, ly1 + 0.02, pz + t, "M_Iron")


def build_ground(b):
    # ヤードの床(コンクリート)。倉庫の前の1列は荷さばき用の床
    b.box(cell_x(1), cell_y(1), -0.05, cell_x(NUM_X - 1), cell_y(NUM_Y - 2), 0.0, "M_Ground", top=True)
    b.box(cell_x(1), cell_y(NUM_Y - 2), -0.05, cell_x(NUM_X - 1), cell_y(NUM_Y - 1), 0.0, "M_Floor_Warehouse")
    # 外の地面(アスファルト)
    b.quad((-80, -80, -0.02), (120, -80, -0.02), (120, 60, -0.02), (-80, 60, -0.02), "M_Asphalt")

    z = 0.006
    # トラックの駐車線(倉庫から北へ伸びる)
    for lx in (7.4, 13.0, 18.0):
        x = cell_x(lx)
        b.quad((x - 0.07, cell_y(NUM_Y - 1), z), (x + 0.07, cell_y(NUM_Y - 1), z), (x + 0.07, cell_y(10.5), z), (x - 0.07, cell_y(10.5), z), "M_PaintYellow")
    # 歩行帯の線
    for ly in (10.4, 10.6):
        y = cell_y(ly)
        b.quad((cell_x(1), y - 0.05, z), (cell_x(NUM_X - 1), y - 0.05, z), (cell_x(NUM_X - 1), y + 0.05, z), (cell_x(1), y + 0.05, z), "M_PaintYellow")
    # ゲートから入ってくる車線(白い破線)
    for i in range(6):
        y0 = cell_y(1.3 + i * 1.4)
        b.quad((cell_x(10) - 0.07, y0 - 1.4, z), (cell_x(10) + 0.07, y0 - 1.4, z), (cell_x(10) + 0.07, y0, z), (cell_x(10) - 0.07, y0, z), "M_PaintWhite")
    # 油のしみ
    for _ in range(14):
        cx = random.uniform(cell_x(2), cell_x(18))
        cy = random.uniform(cell_y(13.5), cell_y(1.5))
        r = random.uniform(0.4, 1.1)
        pts = [(cx + r * math.cos(a) * random.uniform(0.7, 1.2), cy + r * math.sin(a) * random.uniform(0.7, 1.2)) for a in [2 * math.pi * k / 8 for k in range(8)]]
        base = len(b.verts)
        b.verts += [(x, y, z - 0.002) for (x, y) in pts]
        b.faces.append((tuple(range(base, base + 8)), "M_Oil"))


def build_warehouse(b):
    # 南の物流倉庫(ステルスステージの建物)。外壁はヤードの南端(y=-30)
    face_y = cell_y(NUM_Y - 1)
    b.box(-30, face_y, 0, 70, face_y - 30, 12.0, "M_Facade")
    # 屋根の縁
    b.box(-30, face_y + 0.3, 12.0, 70, face_y - 30, 12.6, "M_Iron")
    # 庇と支柱
    b.box(cell_x(1), face_y + 2.6, 5.6, cell_x(NUM_X - 1), face_y, 5.8, "M_Iron", bottom=True)
    for sx in (2.0, 7.5, 13.0, 18.0):
        x = cell_x(sx)
        b.box(x - 0.08, face_y + 2.5, 4.9, x + 0.08, face_y + 2.4, 5.6, "M_Iron")
    # 縦の雨どい
    for px in (-4.0, 13.0, 29.0, 44.0):
        b.box(px - 0.1, face_y + 0.25, 0, px + 0.1, face_y + 0.05, 12.0, "M_Iron")

    for sc in SHUTTER_CENTERS:
        cx = cell_x(sc)
        x0, x1 = cx - SHUTTER_WIDTH / 2, cx + SHUTTER_WIDTH / 2
        # 枠
        b.box(x0 - 0.25, face_y + 0.15, 0, x0, face_y - 0.05, SHUTTER_HEIGHT + 0.25, "M_Iron")
        b.box(x1, face_y + 0.15, 0, x1 + 0.25, face_y - 0.05, SHUTTER_HEIGHT + 0.25, "M_Iron")
        b.box(x0 - 0.25, face_y + 0.15, SHUTTER_HEIGHT, x1 + 0.25, face_y - 0.05, SHUTTER_HEIGHT + 0.5, "M_Iron")
        # シャッターの上の灯り
        b.box(cx - 0.4, face_y + 0.35, SHUTTER_HEIGHT + 0.7, cx + 0.4, face_y, SHUTTER_HEIGHT + 0.9, "M_Lamp")
        # 車が当たる所のゴム
        for bx in (x0 + 0.2, x1 - 0.6):
            b.box(bx, face_y + 0.25, 0.7, bx + 0.4, face_y, 1.2, "M_Rubber")

        #面はヤードのほう(+y)に向ける
        def front_quad(xa, xb, za, zb, offset, mat):
            fy = face_y + offset
            b.quad((xb, fy, za), (xa, fy, za), (xa, fy, zb), (xb, fy, zb), mat)

        if sc == OPEN_SHUTTER:
            # 半分開いたシャッター。下は暗い倉庫の中で、奥にぼんやり暖かい灯り
            open_h = 2.4
            front_quad(x0, x1, open_h, SHUTTER_HEIGHT, 0.04, "M_Shutter")
            front_quad(x0, x1, 0.0, open_h, 0.03, "M_OpenDark")
            front_quad(x0 + 0.9, x1 - 0.9, 0.3, 1.5, 0.035, "M_WarmLight")
        else:
            front_quad(x0, x1, 0.0, SHUTTER_HEIGHT, 0.04, "M_Shutter")


def build_side_containers(b):
    # 東西の壁は積み上げたコンテナ(内側の面がヤードの端に来るように置く)
    colors = ["M_Container_Red", "M_Container_Blue", "M_Container_Green"]
    for side in (0, 1):
        inner_x = cell_x(1) if side == 0 else cell_x(NUM_X - 1)
        for layer in range(3):
            # 外側ほど高く積む
            for row in range(2):
                x0 = inner_x - 2.44 * (row + 1) if side == 0 else inner_x + 2.44 * row
                if row == 0 and layer == 2:
                    continue
                y = 1.0
                k = 0
                while y > -33.0:
                    length = 12.19 if (k + layer + row + side) % 3 else 6.06
                    if layer == 0 or random.random() < 0.85:
                        container(b, x0, y, layer * 2.62, length, colors[(k + layer * 2 + row + side) % 3])
                    y -= length + 0.05
                    k += 1
    # さらに外にも積んで奥行きを出す
    for side in (0, 1):
        for i in range(5):
            x0 = (-14.0 - i * 5) if side == 0 else (46.0 + i * 5)
            for layer in range(random.randint(2, 4)):
                container(b, x0, 8.0 - i * 3, layer * 2.62, 12.19, colors[(i + layer + side) % 3])


def build_north_fence(b):
    # 北はフェンス(金網)とゲート
    y = cell_y(0) - 1.4
    x_start, x_end = cell_x(0), cell_x(NUM_X)
    gate0, gate1 = cell_x(8), cell_x(12)
    height = 3.0
    # 支柱
    px = x_start
    while px <= x_end + 0.01:
        b.box(px - 0.06, y + 0.06, 0, px + 0.06, y - 0.06, height + 0.4, "M_Fence")
        # 上の有刺鉄線の腕(外向き)
        b.box(px - 0.03, y + 0.6, height + 0.3, px + 0.03, y, height + 0.36, "M_Fence")
        px += 2.5
    # 横の桟
    for z in (0.1, 1.5, height):
        b.box(x_start, y + 0.03, z, x_end, y - 0.03, z + 0.06, "M_Fence")
    # 金網(細い縦線と横線)
    gx = x_start
    while gx < x_end:
        if not (gate0 < gx < gate1):
            b.box(gx - 0.012, y + 0.012, 0.1, gx + 0.012, y - 0.012, height, "M_Fence", top=False)
        gx += 0.3
    for z in [0.4 + 0.4 * i for i in range(7)]:
        for a, c in ((x_start, gate0), (gate1, x_end)):
            b.box(a, y + 0.012, z, c, y - 0.012, z + 0.02, "M_Fence")
    # 有刺鉄線
    for k in range(3):
        b.box(x_start, y + 0.2 + k * 0.15, height + 0.32 + k * 0.03, x_end, y + 0.18 + k * 0.15, height + 0.34 + k * 0.03, "M_Fence")
    # 閉まったゲート(枠と斜めの補強)
    b.box(gate0, y + 0.08, 0.1, gate1, y - 0.08, 0.25, "M_Iron")
    b.box(gate0, y + 0.08, height - 0.15, gate1, y - 0.08, height, "M_Iron")
    for gxx in (gate0, (gate0 + gate1) / 2, gate1):
        b.box(gxx - 0.08, y + 0.08, 0.1, gxx + 0.08, y - 0.08, height, "M_Iron")
    for i in range(16):
        gxx = gate0 + 0.25 + i * 0.5
        b.box(gxx - 0.025, y + 0.03, 0.25, gxx + 0.025, y - 0.03, height - 0.15, "M_Iron", top=False)


def build_outside_north(b):
    # フェンスの外:道路・止まったトレーラー・別の倉庫
    road_y = 9.0
    for i in range(30):
        x0 = -40 + i * 4
        b.quad((x0, road_y - 0.08, 0.0), (x0 + 2, road_y - 0.08, 0.0), (x0 + 2, road_y + 0.08, 0.0), (x0, road_y + 0.08, 0.0), "M_PaintWhite")
    # トレーラー(コンテナを載せた台車とトラックの頭)
    for (tx, ty, color) in ((4.0, 5.5, "M_Container_Blue"), (26.0, 13.5, "M_Container_Red")):
        b.box(tx, ty, 1.1, tx + 12.5, ty - 2.5, 1.35, "M_Iron", bottom=True)
        container(b, tx + 0.1, ty - 0.03, 1.35, 12.19, color, along_y=False)
        for wx in (tx + 9.0, tx + 10.3, tx + 11.6):
            for wy in (ty - 0.1, ty - 2.4):
                b.lying_prism(wx, wy, 0.5, 0.1, 0.5, "M_Tire")
        # 頭
        cab_x = tx - 3.2
        b.box(cab_x, ty, 0.6, cab_x + 3.0, ty - 2.5, 3.4, "M_Cab", bottom=True)
        b.box(cab_x - 0.02, ty - 0.2, 2.0, cab_x + 0.3, ty - 2.3, 3.1, "M_Window")
        for wy in (ty - 0.1, ty - 2.4):
            b.lying_prism(cab_x + 0.9, wy, 0.55, 0.1, 0.55, "M_Tire")
    # 向かいの倉庫
    b.box(-40.0, 20.0, 0, 80.0, 45.0, 13.0, "M_Facade")
    b.box(-40.0, 19.7, 13.0, 80.0, 45.0, 13.6, "M_Iron")
    for sx in range(-30, 75, 9):
        b.quad((sx, 19.98, 0), (sx + 4.0, 19.98, 0), (sx + 4.0, 19.98, 4.5), (sx, 19.98, 4.5), "M_Shutter")
    # 道路の灯り
    for lx in (-12.0, 14.0, 40.0, 66.0):
        b.box(lx - 0.1, road_y + 1.4, 0, lx + 0.1, road_y + 1.2, 7.0, "M_Iron")
        b.box(lx - 0.5, road_y + 1.6, 6.8, lx + 0.5, road_y + 0.6, 7.0, "M_Lamp")


def build_props(b):
    # 中央の荷物の山(ラップで巻いた段ボールをパレットに載せたもの)
    x0, y0 = cell_x(12), cell_y(8)
    for (ox, oy, h, mat) in ((0.2, -0.2, 2.2, "M_Cardboard"), (2.1, -0.2, 1.5, "M_Tarp"), (0.2, -2.1, 1.7, "M_Tarp"), (2.1, -2.1, 2.1, "M_Cardboard")):
        px, py = x0 + ox, y0 + oy
        b.box(px, py, 0, px + 1.7, py - 1.7, 0.15, "M_Wood_Dark")
        b.box(px + 0.05, py - 0.05, 0.15, px + 1.65, py - 1.65, h, mat)

    # ヤードの照明(投光器付き)
    for (x, y) in LAMP_CELLS:
        cx, cy = cell_center(x, y)
        b.box(cx - 0.22, cy - 0.22, 0, cx + 0.22, cy + 0.22, 0.6, "M_Iron")
        b.prism(cx, cy, 0.6, 7.0, 0.1, "M_Iron", sides=8)
        b.box(cx - 0.05, cy + 0.05, 6.9, cx + 1.0, cy - 0.05, 7.0, "M_Iron")
        b.box(cx + 0.7, cy + 0.3, 6.6, cx + 1.3, cy - 0.3, 6.9, "M_Iron", bottom=True)
        b.box(cx + 0.75, cy + 0.25, 6.58, cx + 1.25, cy - 0.25, 6.6, "M_Lamp", bottom=True, top=False)

    # 車止めポール(黄色と黒)
    for (x, y) in BOLLARD_CELLS:
        cx, cy = cell_center(x, y)
        b.prism(cx, cy, 0.0, 0.8, 0.15, "M_PaintYellow", sides=12)
        b.prism(cx, cy, 0.8, 0.95, 0.151, "M_Rubber", sides=12)
        b.prism(cx, cy, 0.95, 1.1, 0.15, "M_PaintYellow", sides=12)

    # 北西の木箱の山
    for (x, y) in CRATE_CELLS:
        bx, by = cell_x(x), cell_y(y)
        b.box(bx + 0.15, by - 0.15, 0, bx + 1.85, by - 1.85, 0.15, "M_Wood_Dark")
        layers = 2 if (x, y) != (1, 1) else 3
        for layer in range(layers):
            for (ox, oy) in ((0.2, -0.2), (1.0, -0.2), (0.2, -1.0), (1.0, -1.0)):
                if layer > 0 and random.random() < 0.35:
                    continue
                s = 0.78
                z = 0.15 + layer * 0.8
                #乱数の使い方は前のままにして、他の物の配置を変えない(色の違いは向きの違いにする)
                turn = 0.0 if random.random() < 0.6 else math.pi / 2
                jitter = random.uniform(-0.03, 0.03)
                b.model("M_WoodBox", (bx + ox + s / 2 + jitter, by + oy - s / 2, z), s, rot_z=turn)

    # ドラム缶
    def drums(x, y, count, max_layers):
        bx, by = cell_x(x), cell_y(y)
        spots = [(0.45, -0.45), (1.1, -0.5), (0.5, -1.15), (1.2, -1.25), (0.85, -0.85)]
        for i in range(count):
            ox, oy = spots[i % len(spots)]
            cx, cy = bx + ox + random.uniform(-0.05, 0.05), by + oy + random.uniform(-0.05, 0.05)
            b.model("M_Drum", (cx, cy, 0.0), 0.9, rot_z=i * 1.3)

    for (x, y) in DRUM_PILE_CELLS:
        bx, by = cell_x(x), cell_y(y)
        if (x, y) == (18, 14):
            # パレットと木箱
            b.box(bx + 0.15, by - 0.15, 0, bx + 1.85, by - 1.85, 0.15, "M_Wood_Dark")
            b.box(bx + 0.25, by - 0.25, 0.15, bx + 1.75, by - 1.75, 1.8, "M_Tarp")
        else:
            drums(x, y, 4, 1)
    for (x, y) in DRUM_CELLS:
        drums(x, y, 4, 1)
        # 倒れたドラム缶
        bx, by = cell_x(x), cell_y(y)
        b.model("M_Drum", (bx + 1.0, by - 1.7, 0.0), 0.9, lying=True)

    # ゴミ収集コンテナ
    for (x, y) in DUMPSTER_CELLS:
        bx, by = cell_x(x), cell_y(y)
        b.box(bx + 0.15, by - 0.35, 0.15, bx + 1.85, by - 1.65, 1.25, "M_Dumpster", bottom=True)
        b.box(bx + 0.1, by - 0.3, 1.25, bx + 1.9, by - 1.7, 1.35, "M_Dumpster", bottom=True)
        for wx in (bx + 0.35, bx + 1.65):
            for wy in (by - 0.45, by - 1.55):
                b.prism(wx, wy, 0.0, 0.15, 0.08, "M_Rubber", sides=6)


def build_draw(coll):
    b = Builder("D_Yard")
    build_ground(b)
    build_props(b)
    b.build(coll)

    w = Builder("D_Warehouse")
    build_warehouse(w)
    w.build(coll)

    c = Builder("D_Containers")
    build_side_containers(c)
    c.build(coll)

    f = Builder("D_Fence")
    build_north_fence(f)
    f.build(coll)

    o = Builder("D_Outside")
    build_outside_north(o)
    o.build(coll)


# ----------------------------------------------------------------------------
# 書き出し
# ----------------------------------------------------------------------------
def copy_textures():
    #MV1に変換したモデルもMV1の隣のフォルダからテクスチャを読むので、両方に置く
    mv1_fbm_dir = os.path.join(DATA, "MV1", "BossYard_Draw.fbm")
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
    col_coll = bpy.data.collections.new("BossYard_Col")
    draw_coll = bpy.data.collections.new("BossYard_Draw")
    scene.collection.children.link(col_coll)
    scene.collection.children.link(draw_coll)

    build_col(col_coll)
    build_draw(draw_coll)

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "BossYard.blend"))
    export(col_coll, os.path.join(FBX_DIR, "BossYard_Col.fbx"), False)
    export(draw_coll, os.path.join(FBX_DIR, "BossYard_Draw.fbx"), True)
    # 配っているDxLibはFBXを読めないので、MV1への変換用に.xも書き出す
    DxExport.write_x(list(draw_coll.objects), os.path.join(FBX_DIR, "BossYard_Draw.x"), "BossYard_Draw.fbm")


main()
