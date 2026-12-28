# SPDX-License-Identifier: GPL-3.0-or-later
"""Build a scaled flat reference scene from get_pattern_snapshot(include_geometry=true)."""

import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector


def material(name, color):
    result = bpy.data.materials.new(name)
    result.diffuse_color = (*color, 1)
    return result


def points(path, scale, center):
    result = []
    for p in path["points"]:
        v = Vector((p["x"] * scale, -p["y"] * scale, 0)) - center
        if not all(map(math.isfinite, v)):
            raise ValueError("Invalid coordinates")
        if not result or (v - result[-1]).length > 1e-7:
            result.append(v)
    return result


def polyline(panel, name, vertices, style, closed=False):
    if len(vertices) < 2:
        raise ValueError(f"{name} has fewer than two distinct points")
    curve = bpy.data.curves.new(name, "CURVE")
    curve.dimensions = "3D"
    curve.bevel_depth = 0.00055
    curve.bevel_resolution = 1
    curve.materials.append(style)
    spline = curve.splines.new("POLY")
    spline.use_cyclic_u = closed
    spline.points.add(len(vertices) - 1)
    for p, v in zip(spline.points, vertices):
        p.co = (*v, 1)
    obj = bpy.data.objects.new(name, curve)
    obj.parent = panel
    obj.location.z = 0.0007
    panel.users_collection[0].objects.link(obj)
    return obj


def convert(snapshot, output):
    if not bpy.app.background or bpy.data.filepath or "--factory-startup" not in sys.argv:
        raise RuntimeError("Run in a new background Blender process with --factory-startup")
    if output.suffix.lower() != ".blend" or output.exists():
        raise ValueError("Choose a new .blend output path")
    data = json.loads(snapshot.read_text(encoding="utf-8"))
    scale = {"cm": 0.01, "mm": 0.001, "inch": 0.0254}[data["unit"]]
    if not data["pieces"] or any("points" not in p["main_path"] for p in data["pieces"]):
        raise ValueError("Request a snapshot with pieces and include_geometry=true")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.length_unit = "CENTIMETERS"
    scene.name = data.get("name") or "Seamly2D"
    fabric = material("Panel", (0.32, 0.64, 0.72))
    cut = material("Allowance", (0.05, 0.13, 0.22))
    guide = material("Internal", (0.91, 0.23, 0.06))
    blocks = {}
    paths = 0
    for piece in data["pieces"]:
        name = piece["name"]
        block = piece["draft_block"]
        if block not in blocks:
            blocks[block] = bpy.data.collections.new(block)
            scene.collection.children.link(blocks[block])
        bounds = piece["main_path"]["bounds"]
        center = Vector(((bounds["x"] + bounds["width"] / 2) * scale,
                         -(bounds["y"] + bounds["height"] / 2) * scale, 0))
        vertices = points(piece["main_path"], scale, center)
        if len(vertices) > 1 and (vertices[0] - vertices[-1]).length < 1e-7:
            vertices.pop()
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(vertices, [], [list(range(len(vertices)))])
        mesh.update()
        if mesh.validate() or not mesh.polygons:
            raise ValueError(f"Invalid panel geometry for {name}")
        if mesh.polygons[0].normal.z < 0:
            mesh.flip_normals()
        mesh.calc_loop_triangles()
        area = sum(tri.area for tri in mesh.loop_triangles)
        if not math.isclose(area, piece["main_path"]["area"] * scale**2, rel_tol=1e-4):
            raise ValueError(f"Tessellated area differs from the native area for {name}")
        mesh.materials.append(fabric)
        obj = bpy.data.objects.new(name, mesh)
        blocks[block].objects.link(obj)
        obj.location = center
        obj["piece_id"] = piece["id"]
        obj["built_in_allowance"] = piece["built_in"]
        if piece["seam_allowance"] and not piece["built_in"]:
            polyline(obj, name + " · cut", points(piece["seam_allowance_path"], scale, center), cut, True)
        for path in piece["internal_paths"]:
            line = polyline(obj, path["name"] or str(path["path_id"]), points(path, scale, center), guide)
            line["path_id"] = path["path_id"]
            line["length_m"] = path["length"] * scale
            paths += 1
    bpy.context.view_layer.update()
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.shading.color_type = "MATERIAL"
            space.overlay.show_floor = False
            space.overlay.show_axis_x = space.overlay.show_axis_y = False
            space.overlay.show_cursor = False
            space.region_3d.view_rotation = (1, 0, 0, 0)
            space.region_3d.view_perspective = "ORTHO"
            corners = [o.matrix_world @ Vector(v) for o in scene.objects for v in o.bound_box]
            low, high = (Vector([op(c[k] for c in corners) for k in range(3)]) for op in (min, max))
            space.region_3d.view_location = (low + high) / 2
            space.region_3d.view_distance = (high - low).length * 1.2
    bpy.ops.wm.save_as_mainfile(filepath=str(output), check_existing=True)
    print(f"Saved {len(data['pieces'])} panels and {paths} internal paths in {output}")


if __name__ == "__main__":
    source, target = sys.argv[sys.argv.index("--") + 1:]
    convert(Path(source).resolve(), Path(target).resolve())
