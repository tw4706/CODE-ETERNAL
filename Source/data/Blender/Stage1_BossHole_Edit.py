# ステルスのステージ1(Stage1.blend)の北の壁に、ボスが飛び出してくる穴を開けて、Stage1_Draw.fbx を書き出し直すスクリプト
# 使い方: blender -b data/Blender/Stage1.blend --python data/Blender/Stage1_BossHole_Edit.py
#
# 決まり
#   ・穴を開けるのは描画用(D_Walls)だけ。当たり判定用(Walls)は触らないので、プレイヤーは穴から外へ出られない
#   ・穴は北の通路の柱と柱の間(Blenderのx 20.3〜23.7、高さ0〜4.6m)。マス(10.5, 0.5)が穴の手前の真ん中
#   ・穴の奥には暗い小部屋(D_BossHole)を置く。ボスはここに隠れていて、ここへ戻る
#   ・穴は普段、BossWall.mv1(壁と同じ見た目の板)でふさいでおき、ボスが飛び出したらBossWall_Broken.mv1に差し替える
#   ・2回実行しても同じ結果になる(穴が開いていたら何もしない)
import bpy
import bmesh
import os

from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
FBM_DIRS = [os.path.join(DATA, "FBX", "Stage1_Draw.fbm"), os.path.join(DATA, "MV1", "Stage1_Draw.fbm")]

# 穴の範囲(Blender座標。m)
HOLE_X0 = 20.3
HOLE_X1 = 23.7
HOLE_Z = 4.6

# 北の壁の箱(x 12〜40、y -2〜0、高さ6.85)
WALL_X0, WALL_X1 = 12.0, 40.0
WALL_Y_IN, WALL_Y_OUT = -2.0, 0.0
WALL_H = 6.85

# 奥の小部屋の奥行き(壁の外側の面からの距離)
ROOM_DEPTH = 4.5

# 北の壁のテクスチャの貼り方(元の面から読み取った値:横3mで1枚、高さ6.85mで1.167枚)
U_PER_M = 1.0 / 3.0
V_PER_M = 1.16667 / 6.85

WALL_MAT = "M_Wall_Warehouse"
DARK_MAT = "M_BossHole_Dark"


def find_wall_faces(bm):
    """北の壁の箱の、通路側(-y)と外側(+y)の面を探す"""
    inner, outer = None, None
    for f in bm.faces:
        xs = [v.co.x for v in f.verts]
        ys = [v.co.y for v in f.verts]
        zs = [v.co.z for v in f.verts]
        if abs(min(xs) - WALL_X0) > 0.01 or abs(max(xs) - WALL_X1) > 0.01:
            continue
        if abs(min(zs)) > 0.01 or abs(max(zs) - WALL_H) > 0.01:
            continue
        if max(ys) - min(ys) > 0.01:
            continue
        if abs(ys[0] - WALL_Y_IN) < 0.01:
            inner = f
        elif abs(ys[0] - WALL_Y_OUT) < 0.01:
            outer = f
    return inner, outer


def add_quad(bm, uv_layer, pts, uvs, mat_index, want_normal):
    verts = [bm.verts.new(p) for p in pts]
    face = bm.faces.new(verts)
    face.material_index = mat_index
    face.normal_update()
    if face.normal.dot(Vector(want_normal)) < 0:
        face.normal_flip()
    for loop in face.loops:
        idx = verts.index(loop.vert)
        loop[uv_layer].uv = uvs[idx]
    return face


def wall_face(bm, uv, x0, x1, z0, z1, y, mat_index, normal_y, u_sign):
    pts = [(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)]
    uvs = [(u_sign * p[0] * U_PER_M, p[2] * V_PER_M) for p in pts]
    add_quad(bm, uv, pts, uvs, mat_index, (0, normal_y, 0))


def cut_hole(obj):
    me = obj.data
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv.active

    inner, outer = find_wall_faces(bm)
    if inner is None or outer is None:
        print("SKIP: 北の壁の面が見つからない(もう穴が開いている)")
        bm.free()
        return False

    mat_index = inner.material_index
    outer_index = outer.material_index

    # 外側の面のUVの向き(元の面が-xを向いた貼り方かどうか)を読む
    loop = outer.loops[0]
    outer_u_sign = 1.0 if abs(loop[uv].uv.x - loop.vert.co.x * U_PER_M) < 0.01 else -1.0

    bmesh.ops.delete(bm, geom=[inner, outer], context="FACES_ONLY")

    # 穴を避けて、通路側と外側の面を3枚ずつ作り直す
    for y, ny, idx, sign in ((WALL_Y_IN, -1, mat_index, 1.0), (WALL_Y_OUT, 1, outer_index, outer_u_sign)):
        wall_face(bm, uv, WALL_X0, HOLE_X0, 0.0, WALL_H, y, idx, ny, sign)
        wall_face(bm, uv, HOLE_X1, WALL_X1, 0.0, WALL_H, y, idx, ny, sign)
        wall_face(bm, uv, HOLE_X0, HOLE_X1, HOLE_Z, WALL_H, y, idx, ny, sign)

    # 穴の内側の面(左右と天井)。壁の厚みの断面
    yi, yo = WALL_Y_IN, WALL_Y_OUT
    pts = [(HOLE_X0, yi, 0.0), (HOLE_X0, yo, 0.0), (HOLE_X0, yo, HOLE_Z), (HOLE_X0, yi, HOLE_Z)]
    add_quad(bm, uv, pts, [(p[1] * U_PER_M, p[2] * V_PER_M) for p in pts], mat_index, (1, 0, 0))
    pts = [(HOLE_X1, yo, 0.0), (HOLE_X1, yi, 0.0), (HOLE_X1, yi, HOLE_Z), (HOLE_X1, yo, HOLE_Z)]
    add_quad(bm, uv, pts, [(p[1] * U_PER_M, p[2] * V_PER_M) for p in pts], mat_index, (-1, 0, 0))
    pts = [(HOLE_X0, yi, HOLE_Z), (HOLE_X0, yo, HOLE_Z), (HOLE_X1, yo, HOLE_Z), (HOLE_X1, yi, HOLE_Z)]
    add_quad(bm, uv, pts, [(p[0] * U_PER_M, p[1] * U_PER_M) for p in pts], mat_index, (0, 0, -1))

    bm.to_mesh(me)
    bm.free()
    me.update()
    return True


def get_dark_material():
    mat = bpy.data.materials.get(DARK_MAT)
    if mat:
        return mat
    mat = bpy.data.materials.new(DARK_MAT)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    bsdf = next((n for n in nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        nodes.clear()
        bsdf = nodes.new("ShaderNodeBsdfPrincipled")
        out = nodes.new("ShaderNodeOutputMaterial")
        mat.node_tree.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    color = (0.035, 0.032, 0.03, 1.0)
    bsdf.inputs["Base Color"].default_value = color
    bsdf.inputs["Roughness"].default_value = 1.0
    mat.diffuse_color = color
    return mat


def add_room():
    """穴の奥の暗い小部屋(内側を向いた箱)。床は穴の中(壁の厚み)から敷く"""
    if "D_BossHole" in bpy.data.objects:
        print("SKIP: D_BossHole はもうある")
        return
    x0, x1 = HOLE_X0, HOLE_X1
    y0, y1 = WALL_Y_IN, WALL_Y_OUT + ROOM_DEPTH
    yr = WALL_Y_OUT
    z0, z1 = 0.005, HOLE_Z
    verts, faces = [], []

    def quad(a, b, c, d):
        base = len(verts)
        verts.extend([a, b, c, d])
        faces.append((base, base + 1, base + 2, base + 3))

    # 床(上向き)
    quad((x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0))
    # 天井(下向き)。壁の厚みの所は壁の穴の天井があるので、小部屋の所だけ
    quad((x0, yr, z1), (x0, y1, z1), (x1, y1, z1), (x1, yr, z1))
    # 奥(南向き)
    quad((x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1))
    # 西の壁(東向き)
    quad((x0, yr, z0), (x0, y1, z0), (x0, y1, z1), (x0, yr, z1))
    # 東の壁(西向き)
    quad((x1, y1, z0), (x1, yr, z0), (x1, yr, z1), (x1, y1, z1))

    me = bpy.data.meshes.new("D_BossHole")
    me.from_pydata(verts, [], faces)
    me.update()
    # 部屋の中心から内側を向くようにそろえる
    center = Vector(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    bm = bmesh.new()
    bm.from_mesh(me)
    for f in bm.faces:
        f.normal_update()
        if f.normal.dot(center - f.calc_center_median()) < 0:
            f.normal_flip()
    bm.to_mesh(me)
    bm.free()
    me.uv_layers.new(name="UVMap")
    me.materials.append(get_dark_material())

    obj = bpy.data.objects.new("D_BossHole", me)
    bpy.data.collections["Stage1_Draw"].objects.link(obj)


def export_draw():
    """今までのStage1_Draw.fbxと同じく、テクスチャはStage1_Draw.fbmを指すようにして書き出す"""
    coll = bpy.data.collections["Stage1_Draw"]
    old_paths = {}
    for img in bpy.data.images:
        if not img.filepath:
            continue
        name = os.path.basename(bpy.path.abspath(img.filepath).replace("\\", "/"))
        target = os.path.join(FBM_DIRS[0], name)
        if not os.path.exists(target):
            continue
        old_paths[img] = img.filepath
        img.filepath = target

    bpy.ops.object.select_all(action="DESELECT")
    for o in coll.objects:
        o.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=os.path.join(DATA, "FBX", "Stage1_Draw.fbx"),
        use_selection=True,
        object_types={"MESH"},
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        bake_anim=False,
        add_leaf_bones=False,
        path_mode="RELATIVE",
    )
    for img, path in old_paths.items():
        img.filepath = path


def main():
    cut_hole(bpy.data.objects["D_Walls"])
    add_room()
    bpy.ops.wm.save_mainfile()
    export_draw()
    print("DONE")


main()
