# ステルスのステージ1(Stage1.blend)のゴール前の門の南に、ゾンビの群れが群がっている死体と血だまりを置いて
# Stage1_Draw.fbx と Stage1_Draw.x を書き出し直すスクリプト
# 使い方: blender -b data/Blender/Stage1.blend --python data/Blender/Stage1_Corpse_Edit.py
#
# 決まり
#   ・死体は Player_Anim.blend のプレイヤーに Death の最後のポーズを取らせて、動かないメッシュにしたもの
#     (先に潜入して、変装せずに門を抜けようとして食われた人。頭を門の方へ向けて倒れている)
#   ・色はプレイヤーのテクスチャを暗くして血の染みを足した別のテクスチャ(M_Corpse_col.jpg)にして、プレイヤーと見分けられるようにする
#   ・描画用(Stage1_Draw)にだけ足す。当たり判定・ナビメッシュは触らない(群れの敵の配置は Stage1_Enemy.csv の G7〜G11)
#   ・2回実行しても同じ結果になる(前に足した死体と血だまりは消してから作り直す)
#   ・MV1への変換は .x を MV1SaveModelToMV1File で行う(M_Corpse は M_Crate と同じマテリアルの設定にする)
import bpy
import bmesh
import math
import os
import random
import sys

import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import DxExport  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
FBM_DIRS = [os.path.join(DATA, "FBX", "Stage1_Draw.fbm"), os.path.join(DATA, "MV1", "Stage1_Draw.fbm")]
PLAYER_BLEND = os.path.join(HERE, "Player_Anim.blend")
PLAYER_TEXTURE = os.path.join(DATA, "MV1", "Player.fbm", "Ch18_1001_Diffuse.png")

# マス座標(xは東、yは南に増える。整数がマスの真ん中)。Stage1_Enemy.csv の群れ(G7〜G11)の真ん中
CORPSE_CELL = (13.5, 4.45)
# 頭を向ける方向(北=門の方)
CORPSE_HEAD_DIR = Vector((0.0, 1.0, 0.0))
DEATH_ACTION = "Death"
DEATH_FRAME = 90

CORPSE_MAT = "M_Corpse"
BLOOD_MAT = "M_Corpse_Blood"
CORPSE_TEX = "M_Corpse_col.jpg"
OBJ_CORPSE = "D_Corpse"
OBJ_BLOOD = "D_CorpseBlood"


def cell_to_blender(cx, cy):
    """マス座標(真ん中が整数)をBlenderの座標にする(マス(x,y)の左上の角が(2x, -2y))"""
    return Vector((cx * 2.0 + 1.0, -(cy * 2.0 + 1.0), 0.0))


def remove_old():
    for name in (OBJ_CORPSE, OBJ_BLOOD):
        obj = bpy.data.objects.get(name)
        if obj:
            mesh = obj.data
            bpy.data.objects.remove(obj)
            if mesh and mesh.users == 0:
                bpy.data.meshes.remove(mesh)


def make_corpse_texture():
    """プレイヤーの色のテクスチャを暗く汚して、血の染みを足したものを書き出す"""
    img = bpy.data.images.load(PLAYER_TEXTURE, check_existing=False)
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    rgb = px[:, :, :3]

    #暗くして、少し色を抜く(血の気が引いた感じ)
    gray = rgb.mean(axis=2, keepdims=True)
    rgb = (rgb * 0.6 + gray * 0.4) * 0.55

    #血の染み(UVの上にランダムな丸い染みをいくつも重ねる)
    rng = np.random.default_rng(7)
    ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    stain = np.zeros((h, w), dtype=np.float32)
    for _ in range(70):
        cx, cy = rng.uniform(0, w), rng.uniform(0, h)
        r = rng.uniform(0.015, 0.06) * w
        d = np.sqrt((xs - cx) ** 2 + (ys - cy) ** 2) / r
        stain = np.maximum(stain, np.clip(1.4 - d, 0.0, 1.0) * rng.uniform(0.5, 1.0))
    blood = np.array([0.20, 0.015, 0.01], dtype=np.float32)
    rgb = rgb * (1.0 - stain[:, :, None] * 0.85) + blood * stain[:, :, None] * 0.85

    px[:, :, :3] = np.clip(rgb, 0.0, 1.0)
    img.pixels.foreach_set(px.ravel())

    settings = bpy.context.scene.render.image_settings
    settings.file_format = "JPEG"
    settings.color_mode = "RGB"
    settings.quality = 90
    out = os.path.join(FBM_DIRS[0], CORPSE_TEX)
    img.save_render(out)
    bpy.data.images.remove(img)
    for d in FBM_DIRS[1:]:
        import shutil
        shutil.copy2(out, os.path.join(d, CORPSE_TEX))
    return bpy.data.images.load(out, check_existing=True)


def get_corpse_material(image):
    mat = bpy.data.materials.get(CORPSE_MAT) or bpy.data.materials.new(CORPSE_MAT)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    nodes.clear()
    out = nodes.new("ShaderNodeOutputMaterial")
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    mat.node_tree.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = image
    mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def get_blood_material():
    """テクスチャ無しの暗い赤(.xにはこの色がそのまま入る)"""
    mat = bpy.data.materials.get(BLOOD_MAT) or bpy.data.materials.new(BLOOD_MAT)
    mat.use_nodes = False
    mat.diffuse_color = (0.16, 0.008, 0.006, 1.0)
    return mat


def bake_corpse(mat):
    """プレイヤーにDeathの最後のポーズを取らせて、動かないメッシュにする"""
    with bpy.data.libraries.load(PLAYER_BLEND, link=False) as (src, dst):
        dst.objects = ["Player", "PlayerMesh"]
        dst.actions = [DEATH_ACTION]
    arm, body = dst.objects
    action = dst.actions[0]
    scene = bpy.context.scene
    scene.collection.objects.link(arm)
    scene.collection.objects.link(body)

    if arm.animation_data is None:
        arm.animation_data_create()
    arm.animation_data.action = action
    if hasattr(arm.animation_data, "action_slot") and arm.animation_data.action_slot is None and len(action.slots) > 0:
        arm.animation_data.action_slot = action.slots[0]
    scene.frame_set(DEATH_FRAME)
    dg = bpy.context.evaluated_depsgraph_get()
    dg.update()

    mesh = bpy.data.meshes.new_from_object(body.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    mesh.transform(body.matrix_world)

    #体の向き(腰から頭)を骨の位置で調べる
    pose = arm.pose.bones
    head = arm.matrix_world @ pose["mixamorig:Head"].head
    hips = arm.matrix_world @ pose["mixamorig:Hips"].head

    #頭を門の方へ向け、体の真ん中を死体の位置に置き、一番低い所を床に合わせる
    axis = Vector((head.x - hips.x, head.y - hips.y, 0.0))
    yaw = math.atan2(CORPSE_HEAD_DIR.y, CORPSE_HEAD_DIR.x) - math.atan2(axis.y, axis.x)
    center = (head + hips) * 0.5
    mesh.transform(Matrix.Rotation(yaw, 4, "Z") @ Matrix.Translation(Vector((-center.x, -center.y, 0.0))))
    z0 = min(v.co.z for v in mesh.vertices)
    target = cell_to_blender(*CORPSE_CELL)
    mesh.transform(Matrix.Translation(Vector((target.x, target.y, -z0 + 0.005))))

    mesh.materials.clear()
    mesh.materials.append(mat)
    for poly in mesh.polygons:
        poly.material_index = 0
    mesh.name = OBJ_CORPSE

    #読み込んだプレイヤーは消す
    for o in (body, arm):
        data = o.data
        bpy.data.objects.remove(o)
        if data and data.users == 0:
            if isinstance(data, bpy.types.Mesh):
                bpy.data.meshes.remove(data)
            else:
                bpy.data.armatures.remove(data)
    if action.users == 0:
        bpy.data.actions.remove(action)

    obj = bpy.data.objects.new(OBJ_CORPSE, mesh)
    return obj


def blob(bm, uv, center, radius, points, rough, z, rng):
    """ゆがんだ円(血だまり)を扇形の面で作る。縁は周期の違う波を重ねて、なめらかにでこぼこさせる"""
    c = bm.verts.new((center.x, center.y, z))
    waves = [(k, rng.uniform(0.0, 2.0 * math.pi), rough / (1.0 + idx)) for idx, k in enumerate((3, 5, 8))]
    points = max(points, 40)
    ring = []
    for i in range(points):
        a = 2.0 * math.pi * i / points
        r = radius * (1.0 + sum(amp * math.sin(k * a + ph) for k, ph, amp in waves))
        ring.append(bm.verts.new((center.x + math.cos(a) * r, center.y + math.sin(a) * r, z)))
    for i in range(points):
        f = bm.faces.new((c, ring[i], ring[(i + 1) % points]))
        for loop in f.loops:
            loop[uv].uv = (0.5, 0.5)


def make_blood(mat):
    """死体の下の血だまりと、門の方へ引きずった跡"""
    rng = random.Random(11)
    me = bpy.data.meshes.new(OBJ_BLOOD)
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    base = cell_to_blender(*CORPSE_CELL)
    #大きな血だまり(体の下)
    blob(bm, uv, base, 1.05, 28, 0.28, 0.012, rng)
    #まわりの小さな血だまり
    for dx, dy, r in ((0.9, -0.7, 0.35), (-0.8, 0.5, 0.3), (0.3, 1.1, 0.25), (-1.1, -0.6, 0.22), (1.2, 0.4, 0.2)):
        blob(bm, uv, base + Vector((dx, dy, 0.0)), r, 14, 0.35, 0.013, rng)
    #門の方(北)へ引きずった跡
    for i in range(5):
        blob(bm, uv, base + Vector((rng.uniform(-0.15, 0.15), 1.0 + i * 0.32, 0.0)), 0.22 - i * 0.03, 12, 0.3, 0.014, rng)
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat)
    return bpy.data.objects.new(OBJ_BLOOD, me)


def export_draw():
    """Stage1_Props_Edit.py と同じく、テクスチャはStage1_Draw.fbmを指すようにして書き出す(.xも書き出す)"""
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
    meshes = [o for o in coll.objects if o.type == "MESH"]
    DxExport.write_x(meshes, os.path.join(DATA, "FBX", "Stage1_Draw.x"), "Stage1_Draw.fbm")
    for img, path in old_paths.items():
        img.filepath = path


def main():
    remove_old()
    coll = bpy.data.collections["Stage1_Draw"]
    corpse = bake_corpse(get_corpse_material(make_corpse_texture()))
    blood = make_blood(get_blood_material())
    coll.objects.link(blood)
    coll.objects.link(corpse)
    bpy.ops.wm.save_mainfile()
    export_draw()
    print("DONE")


main()
