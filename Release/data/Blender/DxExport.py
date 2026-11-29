# Blenderのスクリプトから使う共通の処理
#   ・配布モデル(FBX)を読み込んで、ステージに置ける形(面ごとの頂点とUV)にする
#   ・DxLibがFBX無しで読めるDirectXの.x(テキスト)で書き出す
#     (このプロジェクトのDxLibはFBXを読めないので、.xを MV1SaveModelToMV1File でMV1にする)
import os

import bpy
import mathutils


def load_prop(fbx_path, texture_out):
    """配布モデルを読み込んで、原点を底面の中心にした面のリストを返す
    返すのは [(頂点の座標のリスト, UVのリスト), ...]。色のテクスチャは texture_out にjpgで書き出す"""
    before = set(bpy.data.objects)
    bpy.ops.wm.fbx_import(filepath=fbx_path)
    objs = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in objs if o.type == "MESH"]

    faces = []
    image = None
    for o in meshes:
        mesh = o.data
        uv = mesh.uv_layers.active.data
        for poly in mesh.polygons:
            co = [o.matrix_world @ mesh.vertices[mesh.loops[li].vertex_index].co for li in poly.loop_indices]
            faces.append((co, [tuple(uv[li].uv) for li in poly.loop_indices]))
        for mat in mesh.materials:
            for node in mat.node_tree.nodes if mat and mat.use_nodes else []:
                if node.type == "TEX_IMAGE" and node.image and image is None:
                    image = node.image

    pts = [p for co, _ in faces for p in co]
    cx = (min(p.x for p in pts) + max(p.x for p in pts)) * 0.5
    cy = (min(p.y for p in pts) + max(p.y for p in pts)) * 0.5
    z0 = min(p.z for p in pts)
    offset = mathutils.Vector((cx, cy, z0))
    faces = [([p - offset for p in co], uvs) for co, uvs in faces]

    if image is not None:
        #そのまま保存すると元の形式(tga)のまま書かれるので、jpgに変換して書き出す
        settings = bpy.context.scene.render.image_settings
        settings.file_format = "JPEG"
        settings.color_mode = "RGB"
        settings.quality = 90
        image.save_render(texture_out)

    for o in objs:
        bpy.data.objects.remove(o)
    return faces


def prop_size(faces):
    """面のリストの大きさ(x, y, z)"""
    pts = [p for co, _ in faces for p in co]
    return tuple(max(getattr(p, a) for p in pts) - min(getattr(p, a) for p in pts) for a in "xyz")


def _material_info(mat, fbm_name):
    """マテリアルの色とテクスチャ(FBXから作ったMV1と同じ色にする)"""
    if mat and mat.use_nodes:
        #色に使っているテクスチャ(Base Colorにつながっているもの。法線マップなどは使わない)
        images = []
        for link in mat.node_tree.links:
            if link.to_socket.name == "Base Color" and link.from_node.type == "TEX_IMAGE" and link.from_node.image:
                images.append(link.from_node.image)
        images += [n.image for n in mat.node_tree.nodes if n.type == "TEX_IMAGE" and n.image]
        for image in images:
            name = os.path.basename(bpy.path.abspath(image.filepath_raw or image.filepath).replace("\\", "/"))
            return (0.8, 0.8, 0.8), "%s/%s" % (fbm_name, name)
    color = tuple(mat.diffuse_color[:3]) if mat else (0.8, 0.8, 0.8)
    return color, None


def write_x(objects, path, fbm_name):
    """メッシュをまとめて.xで書き出す
    座標はFBXから作ったMV1と同じになるように、(x, z, y)の順にしてcmにする"""
    pos, nor, tex, faces, face_mats = [], [], [], [], []
    materials = []
    for obj in objects:
        mesh = obj.data
        mesh.calc_loop_triangles()
        uv = mesh.uv_layers.active.data if mesh.uv_layers.active else None
        normals = mesh.corner_normals
        mw = obj.matrix_world
        nw = mw.to_3x3().inverted().transposed()
        slot_index = []
        for mat in mesh.materials:
            if mat not in materials:
                materials.append(mat)
            slot_index.append(materials.index(mat))
        for t in mesh.loop_triangles:
            base = len(pos)
            for li in t.loops:
                co = mw @ mesh.vertices[mesh.loops[li].vertex_index].co * 100.0
                n = (nw @ normals[li].vector).normalized()
                u, v = uv[li].uv if uv else (0.0, 0.0)
                pos.append("%.4f;%.4f;%.4f;" % (co.x, co.z, co.y))
                nor.append("%.5f;%.5f;%.5f;" % (n.x, n.z, n.y))
                tex.append("%.6f;%.6f;" % (u, 1.0 - v))
            #DxLibの.xの読み込みでは、Blenderと逆回りにしないと表が裏になる
            faces.append("3;%d,%d,%d;" % (base, base + 2, base + 1))
            face_mats.append(str(slot_index[t.material_index] if slot_index else 0))

    out = ["xof 0302txt 0032", "Frame Root {", "Mesh {"]
    out += [str(len(pos)) + ";", ",\n".join(pos) + ";", str(len(faces)) + ";", ",\n".join(faces) + ";"]
    out += ["MeshNormals {", str(len(nor)) + ";", ",\n".join(nor) + ";", str(len(faces)) + ";", ",\n".join(faces) + ";", "}"]
    out += ["MeshTextureCoords {", str(len(tex)) + ";", ",\n".join(tex) + ";", "}"]
    out += ["MeshMaterialList {", "%d;" % len(materials), "%d;" % len(faces), ",\n".join(face_mats) + ";"]
    for mat in materials:
        (r, g, b), texture = _material_info(mat, fbm_name)
        out += ["Material %s {" % mat.name, "%.6f;%.6f;%.6f;1.000000;;" % (r, g, b), "1.000000;",
                "%.6f;%.6f;%.6f;;" % (r * 0.25, g * 0.25, b * 0.25), "0.000000;0.000000;0.000000;;"]
        if texture:
            out.append('TextureFilename { "%s"; }' % texture)
        out.append("}")
    out += ["}", "}", "}"]
    with open(path, "w", encoding="ascii") as f:
        f.write("\n".join(out) + "\n")
