# ステルスのステージ1(Stage1.blend)の木箱とドラム缶を、配布モデル(Props/Box.fbx, Barrel.fbx)に置き換えて
# Stage1_Draw.fbx と Stage1_Draw.x を書き出し直すスクリプト
# 使い方: blender -b data/Blender/Stage1.blend --python data/Blender/Stage1_Props_Edit.py
#
# 決まり
#   ・置き換えるのは描画用(D_Crates, D_Barrels, D_Cart)だけ。当たり判定用(Crates, Barrels, Cart)は触らない
#   ・木箱:下の大きい箱は2×2個の箱、上の箱は1個の箱にする(同じ場所・向き・高さ)
#   ・ドラム缶:前の円柱と同じ太さ・高さにする(鉄の帯も消す)。真ん中の鉄の箱は残す
#   ・台車の荷物の木箱は、同じ大きさの箱にする
#   ・2回実行しても同じ結果になる(置き換え済みなら何もしない)
import bpy
import bmesh
import math
import os
import shutil
import sys

from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import DxExport  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
PROPS = os.path.join(HERE, "Props")
FBM_DIRS = [os.path.join(DATA, "FBX", "Stage1_Draw.fbm"), os.path.join(DATA, "MV1", "Stage1_Draw.fbm")]

# 新しいマテリアル -> (配布モデル, 色のテクスチャ)
PROP_FILES = {"M_WoodBox": ("Box.fbx", "M_WoodBox_col.jpg"), "M_Drum": ("Barrel.fbx", "M_Drum_col.jpg")}
PROP_FACES = {}

# 消す前の木箱のマテリアル
CRATE_MATS = {"M_Crate", "M_Crate_Dark"}


def load_props():
    for mat_name, (fbx, tex) in PROP_FILES.items():
        tex_path = os.path.join(FBM_DIRS[0], tex)
        PROP_FACES[mat_name] = DxExport.load_prop(os.path.join(PROPS, fbx), tex_path)
        shutil.copy2(tex_path, os.path.join(FBM_DIRS[1], tex))


def get_material(name):
    """色のテクスチャだけのマテリアル(テクスチャはStage1_Draw.fbmの中)"""
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.node_tree.nodes.clear()
    out = mat.node_tree.nodes.new("ShaderNodeOutputMaterial")
    bsdf = mat.node_tree.nodes.new("ShaderNodeBsdfPrincipled")
    mat.node_tree.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(os.path.join(FBM_DIRS[0], PROP_FILES[name][1]), check_existing=True)
    mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def material_index(obj, name):
    mat = get_material(name)
    if mat.name not in obj.data.materials:
        obj.data.materials.append(mat)
    return list(obj.data.materials).index(mat)


def parts(bm):
    """つながっている面のまとまりに分ける"""
    seen = set()
    result = []
    for f in bm.faces:
        if f in seen:
            continue
        stack, comp = [f], []
        seen.add(f)
        while stack:
            g = stack.pop()
            comp.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h not in seen:
                        seen.add(h)
                        stack.append(h)
        result.append(comp)
    return result


def box_shape(comp):
    """箱の形のまとまりの、底面の中心・向き・大きさ(幅, 奥行き, 高さ)"""
    verts = {v for f in comp for v in f.verts}
    z0 = min(v.co.z for v in verts)
    z1 = max(v.co.z for v in verts)
    top = max(comp, key=lambda f: f.normal.z)
    a, b, c = top.verts[0].co, top.verts[1].co, top.verts[2].co
    yaw = math.atan2(b.y - a.y, b.x - a.x)
    center = sum((v.co for v in top.verts), Vector()) / len(top.verts)
    return Vector((center.x, center.y, z0)), yaw, ((b - a).length, (c - b).length, z1 - z0)


def add_model(bm, uv_layer, mat_name, mat_index, pos, yaw, size):
    """配布モデルを、底面の中心pos・向きyaw・大きさsize(幅, 奥行き, 高さ)に合わせて置く"""
    faces = PROP_FACES[mat_name]
    src = DxExport.prop_size(faces)
    m = Matrix.Translation(pos) @ Matrix.Rotation(yaw, 4, "Z") @ Matrix.Diagonal(
        (size[0] / src[0], size[1] / src[1], size[2] / src[2], 1.0))
    for co, uvs in faces:
        verts = [bm.verts.new(m @ p) for p in co]
        face = bm.faces.new(verts)
        face.material_index = mat_index
        for loop, uv in zip(face.loops, uvs):
            loop[uv_layer].uv = uv


def edit(obj_name, fn):
    obj = bpy.data.objects[obj_name]
    if obj.data.users > 1:
        #当たり判定用とメッシュを共有していたら、描画用だけ別にする
        obj.data = obj.data.copy()
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    fn(obj, bm, bm.loops.layers.uv.active)
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def edit_crates(obj, bm, uv):
    index = material_index(obj, "M_WoodBox")
    mats = obj.data.materials
    for comp in parts(bm):
        name = mats[comp[0].material_index].name
        if name not in CRATE_MATS:
            #木箱の帯(M_Wood_Dark)も消す
            bmesh.ops.delete(bm, geom=comp, context="FACES")
            continue
        pos, yaw, (w, d, h) = box_shape(comp)
        bmesh.ops.delete(bm, geom=comp, context="FACES")
        if pos.z < 0.5:
            #下の大きい箱 -> 2×2個
            rot = Matrix.Rotation(yaw, 3, "Z")
            for sx in (-0.25, 0.25):
                for sy in (-0.25, 0.25):
                    p = pos + rot @ Vector((w * sx, d * sy, 0.0))
                    turn = math.pi / 2 if (sx > 0) == (sy > 0) else 0.0
                    add_model(bm, uv, "M_WoodBox", index, p, yaw + turn, (w * 0.49, d * 0.49, h))
        else:
            #上の箱 -> 1個(前より小さめの立方体)
            s = min(1.0, w, d)
            add_model(bm, uv, "M_WoodBox", index, pos, yaw + 0.15, (s, s, h))


def edit_barrels(obj, bm, uv):
    index = material_index(obj, "M_Drum")
    mats = obj.data.materials
    for comp in parts(bm):
        name = mats[comp[0].material_index].name
        verts = {v for f in comp for v in f.verts}
        size = [max(v.co[i] for v in verts) - min(v.co[i] for v in verts) for i in range(3)]
        if name == "M_Barrel":
            pos = Vector(((max(v.co.x for v in verts) + min(v.co.x for v in verts)) / 2,
                          (max(v.co.y for v in verts) + min(v.co.y for v in verts)) / 2, min(v.co.z for v in verts)))
            bmesh.ops.delete(bm, geom=comp, context="FACES")
            add_model(bm, uv, "M_Drum", index, pos, (pos.x * 7 + pos.y * 3) % (2 * math.pi), size)
        elif name == "M_Iron" and size[2] < 0.1:
            #ドラム缶の鉄の帯
            bmesh.ops.delete(bm, geom=comp, context="FACES")


def edit_cart(obj, bm, uv):
    index = material_index(obj, "M_WoodBox")
    mats = obj.data.materials
    for comp in parts(bm):
        if mats[comp[0].material_index].name in CRATE_MATS:
            pos, yaw, size = box_shape(comp)
            bmesh.ops.delete(bm, geom=comp, context="FACES")
            add_model(bm, uv, "M_WoodBox", index, pos, yaw, size)


def export_draw():
    """今までのStage1_Draw.fbxと同じく、テクスチャはStage1_Draw.fbmを指すようにして書き出す(.xも書き出す)"""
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
    # 配っているDxLibはFBXを読めないので、MV1への変換用に.xも書き出す
    meshes = [o for o in coll.objects if o.type == "MESH"]
    DxExport.write_x(meshes, os.path.join(DATA, "FBX", "Stage1_Draw.x"), "Stage1_Draw.fbm")
    for img, path in old_paths.items():
        img.filepath = path


def main():
    if "M_WoodBox" not in bpy.data.objects["D_Crates"].data.materials:
        load_props()
        edit("D_Crates", edit_crates)
        edit("D_Barrels", edit_barrels)
        edit("D_Cart", edit_cart)
        bpy.ops.wm.save_mainfile()
    export_draw()
    print("DONE")


main()
