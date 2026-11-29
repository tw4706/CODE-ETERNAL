# 配布モデルのフォークリフト(ForakLift.fbx)を Throw_Forklift の決まりに合わせて書き出すスクリプト
# 使い方: blender -b --python data/Blender/Throw_Forklift_Import.py -- <ForakLift.fbxのパス>
#
# Throw_Forklift_Build.py で作っていたものと同じ決まりにする
#   ・1つのメッシュ。長い向きはBlenderのY(フォークは+Y側)
#   ・原点は底面の中心
#   ・長さを元のフォークリフトと同じ3.3mに合わせる(幅・高さは同じ倍率)
import bpy
import os
import shutil
import sys

import mathutils

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import DxExport  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.dirname(HERE)
NAME = "Throw_Forklift"

# 長さ(m)
LENGTH = 3.3

# テクスチャの一辺の最大(元は4096で大きすぎるので縮める)
MAX_TEX = 2048

# マテリアルごとに貼るテクスチャ(書き出すファイル名)
TEXTURE_FILES = {
    "ForkLoader_Map": "ForkLoader_Map.jpg",
    "indicator": "ForkLoader_Indicator.png",
    "Light_front": "ForkLoader_Light.png",
}

# 読み込んだモデルでの、マテリアルの色のテクスチャ
SOURCE_IMAGES = {
    "ForkLoader_Map": "ForkLoader_Map.png",
    "indicator": "indicator.png",
    "Light_front": "Light front.png",
}


def save_textures(folder):
    """色のテクスチャを縮めて書き出す"""
    os.makedirs(folder, exist_ok=True)
    for mat, src in SOURCE_IMAGES.items():
        img = bpy.data.images[src].copy()
        w, h = img.size
        if max(w, h) > MAX_TEX:
            img.scale(w * MAX_TEX // max(w, h), h * MAX_TEX // max(w, h))
        path = os.path.join(folder, TEXTURE_FILES[mat])
        img.file_format = "JPEG" if path.endswith(".jpg") else "PNG"
        img.filepath_raw = path
        img.save()


def rebuild_material(mat, tex_path):
    """色のテクスチャだけのマテリアルにする"""
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    nodes.clear()
    out = nodes.new("ShaderNodeOutputMaterial")
    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(tex_path)
    links = mat.node_tree.links
    links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])


def main():
    src = sys.argv[sys.argv.index("--") + 1]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # ASCII形式のFBXなので新しい読み込みを使う
    bpy.ops.wm.fbx_import(filepath=src)

    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    fork = next(o for o in meshes if o.name.endswith("_Fork"))
    fork_y = (fork.matrix_world @ mathutils.Vector(fork.bound_box[0])).y

    # 1つのメッシュにまとめて、回転・大きさを頂点に焼き込む
    for o in meshes:
        world = o.matrix_world.copy()
        o.parent = None
        o.matrix_world = world
    bpy.ops.object.select_all(action="DESELECT")
    for o in meshes:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshes[0]
    bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    obj.name = NAME
    for o in list(bpy.data.objects):
        if o != obj:
            bpy.data.objects.remove(o)
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    mesh = obj.data
    vs = [v.co for v in mesh.vertices]
    mn = mathutils.Vector((min(v.x for v in vs), min(v.y for v in vs), min(v.z for v in vs)))
    mx = mathutils.Vector((max(v.x for v in vs), max(v.y for v in vs), max(v.z for v in vs)))
    center = mathutils.Vector(((mn.x + mx.x) * 0.5, (mn.y + mx.y) * 0.5, mn.z))
    scale = LENGTH / (mx.y - mn.y)
    # フォークが-Y側なら180度回して+Y側にする
    flip = -1.0 if fork_y < center.y else 1.0
    for v in mesh.vertices:
        p = (v.co - center) * scale
        v.co = mathutils.Vector((p.x * flip, p.y * flip, p.z))
    mesh.update()

    fbm_dirs = [os.path.join(DATA, "FBX", NAME + ".fbm"), os.path.join(DATA, "MV1", NAME + ".fbm")]
    save_textures(fbm_dirs[0])
    for file in TEXTURE_FILES.values():
        shutil.copy2(os.path.join(fbm_dirs[0], file), os.path.join(fbm_dirs[1], file))
    for mat in mesh.materials:
        rebuild_material(mat, os.path.join(fbm_dirs[0], TEXTURE_FILES[mat.name]))

    xs = [v.co.x for v in mesh.vertices]
    ys = [v.co.y for v in mesh.vertices]
    zs = [v.co.z for v in mesh.vertices]
    print("SIZE x %.2f y %.2f z %.2f" % (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)))

    # 配っているDxLibはFBXを読めないので、MV1への変換用に.xも書き出す
    DxExport.write_x([obj], os.path.join(DATA, "FBX", NAME + ".x"), NAME + ".fbm")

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
