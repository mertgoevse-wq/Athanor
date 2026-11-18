#!/usr/bin/env python3
"""
tools/blender/generate_glassware_assets.py

Procedural Headless Blender Asset Generator for Labcraft (UE 5.4)
Generates photorealistic laboratory glassware, ground glass joints, condensers,
and ultra-high vacuum particle accelerator beamline drift tubes with collision hulls.

Usage:
    blender --background --python tools/blender/generate_glassware_assets.py -- --output-dir Content/Meshes/Glassware --format fbx
"""

import sys
import os
import math
import argparse

try:
    import bpy
    import bmesh
    from mathutils import Vector, Matrix, Euler
except ImportError:
    print("CRITICAL: This script must be run within Blender's bundled Python environment.")
    print("Example: blender --background --python tools/blender/generate_glassware_assets.py -- [args]")
    sys.exit(1)


# ==============================================================================
# Helper Utilities
# ==============================================================================

def clean_scene():
    """Wipes all existing meshes, curves, materials, and empties from the active scene."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for col in (bpy.data.meshes, bpy.data.materials, bpy.data.objects, bpy.data.curves):
        for item in col:
            col.remove(item, do_unlink=True)


def create_material(name, base_color=(0.92, 0.95, 0.98, 1.0), roughness=0.05, transmission=1.0, ior=1.473):
    """Creates a Principled BSDF material configured for borosilicate glass or metals."""
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    bsdf = nodes.get("Principled BSDF")

    if bsdf:
        bsdf.inputs["Base Color"].default_value = base_color
        bsdf.inputs["Roughness"].default_value = roughness
        if "Transmission Weight" in bsdf.inputs:
            bsdf.inputs["Transmission Weight"].default_value = transmission
        elif "Transmission" in bsdf.inputs:
            bsdf.inputs["Transmission"].default_value = transmission
        bsdf.inputs["IOR"].default_value = ior

    return mat


def assign_vertex_colors(obj, red=1.0, green=0.0, blue=0.0, alpha=1.0):
    """
    Populates vertex color layers:
    R = Glass body mask
    G = Ground glass taper joint mask
    B = Liquid fill level height gradient
    A = Wall thickness Fresnel weighting
    """
    mesh = obj.data
    if not mesh.color_attributes:
        color_layer = mesh.color_attributes.new(name="ChemicalMasks", type='BYTE_COLOR', domain='CORNER')
    else:
        color_layer = mesh.color_attributes.active

    for i, loop in enumerate(mesh.loops):
        vert = mesh.vertices[loop.vertex_index]
        # Blue gradient based on normalized Z height
        norm_z = (vert.co.z + 0.1) / 0.5
        b_val = max(0.0, min(1.0, norm_z))
        color_layer.data[i].color = (red, green, b_val, alpha)


def create_joint_socket_empty(parent_obj, socket_name, location, rotation_euler):
    """Creates an empty actor representing ground-glass socket alignment for Unreal Engine."""
    empty = bpy.data.objects.new(socket_name, None)
    empty.empty_display_type = 'ARROWS'
    empty.empty_display_size = 0.02
    empty.location = location
    empty.rotation_euler = rotation_euler
    bpy.context.collection.objects.link(empty)
    empty.parent = parent_obj
    return empty


def generate_convex_collision_hull(target_obj, hull_name):
    """Generates an Unreal Engine convex collision hull prefixed with UCX_."""
    mesh = bpy.data.meshes.new_from_object(target_obj)
    hull_obj = bpy.data.objects.new(f"UCX_{hull_name}", mesh)
    bpy.context.collection.objects.link(hull_obj)

    # Convert to convex hull via bmesh
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.convex_hull(bm, input=bm.verts)
    bm.to_mesh(mesh)
    bm.free()

    hull_obj.matrix_world = target_obj.matrix_world
    hull_obj.display_type = 'WIRE'
    return hull_obj


# ==============================================================================
# Procedural Glassware Generators
# ==============================================================================

def generate_erlenmeyer_flask(name="SM_ErlenmeyerFlask_250ml", volume_ml=250):
    """
    Procedurally lathed Erlenmeyer flask with conical base, graduated neck,
    and 24/40 Standard Taper female ground glass socket.
    Dimensions in meters (SI).
    """
    # Scale dimensions based on nominal volume
    scale = (volume_ml / 250.0) ** (1.0 / 3.0)
    base_radius = 0.042 * scale
    waist_radius = 0.016 * scale
    top_radius = 0.015
    height = 0.145 * scale
    wall_thickness = 0.0022  # 2.2 mm borosilicate 3.3

    # Generate profile curve points
    profile_points = [
        Vector((0.001, 0.0, 0.0)),
        Vector((base_radius * 0.95, 0.0, 0.0)),
        Vector((base_radius, 0.0, 0.006 * scale)),
        Vector((waist_radius * 1.25, 0.0, height * 0.65)),
        Vector((waist_radius, 0.0, height * 0.78)),
        Vector((top_radius * 1.05, 0.0, height - 0.04)),
        # Standard Taper 24/40 socket (taper 1:10)
        Vector((0.012, 0.0, height - 0.04)),
        Vector((0.0135, 0.0, height)),
        # Reinforced beaded rim
        Vector((0.0165, 0.0, height + 0.003)),
        Vector((0.015, 0.0, height + 0.005)),
        Vector((0.0125, 0.0, height + 0.003))
    ]

    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()

    # Lathe revolution
    segments = 48
    verts = [bm.verts.new(p) for p in profile_points]
    bmesh.ops.spin(
        bm,
        geom=verts,
        axis=Vector((0.0, 0.0, 1.0)),
        cent=Vector((0.0, 0.0, 0.0)),
        dphi=math.radians(360.0),
        steps=segments,
        use_duplicate=False
    )

    # Remove internal doubles and solidify
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0005)
    bm.to_mesh(mesh)
    bm.free()

    # Add Solidify modifier for accurate glass wall thickness
    mod_solid = obj.modifiers.new(name="GlassWallSolidify", type='SOLIDIFY')
    mod_solid.thickness = wall_thickness
    mod_solid.offset = -1.0  # Inward thickness
    mod_solid.use_rim = True

    # Add Subdivision for smooth photorealistic shading
    mod_sub = obj.modifiers.new(name="Subdivision", type='SUBSURF')
    mod_sub.levels = 1
    mod_sub.render_levels = 2

    # Smooth shading
    for poly in mesh.polygons:
        poly.use_smooth = True

    assign_vertex_colors(obj, red=1.0, green=0.0, blue=0.0)

    # Socket empty at top for joint connection
    create_joint_socket_empty(obj, "Joint_Top_24_40_Female", Vector((0.0, 0.0, height)), Euler((0.0, 0.0, 0.0)))
    generate_convex_collision_hull(obj, name)

    return obj


def generate_round_bottom_flask(name="SM_RoundBottomFlask_500ml", volume_ml=500, num_necks=1):
    """
    Spherical boiling flask with single or multi-neck Standard Taper joints.
    """
    scale = (volume_ml / 500.0) ** (1.0 / 3.0)
    sphere_radius = 0.051 * scale
    neck_radius = 0.015
    neck_height = 0.065

    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()
    # Spherical body
    bmesh.ops.create_uvsphere(bm, u_segments=48, v_segments=32, radius=sphere_radius)

    # Remove top vertices to merge with neck
    top_verts = [v for v in bm.verts if v.co.z > sphere_radius * 0.85]
    bmesh.ops.delete(bm, geom=top_verts, context='VERTS')

    # Extrude central neck upwards
    border_edges = [e for e in bm.edges if e.is_boundary]
    neck_res = bmesh.ops.extrude_edge_only(bm, edges=border_edges)
    extruded_verts = [v for v in neck_res['geom'] if isinstance(v, bmesh.types.BMVert)]

    for v in extruded_verts:
        v.co.z += neck_height
        # Standard Taper 24/40
        v.co.x = v.co.x * (neck_radius / sphere_radius)
        v.co.y = v.co.y * (neck_radius / sphere_radius)

    bm.to_mesh(mesh)
    bm.free()

    # Apply solidify
    mod_solid = obj.modifiers.new(name="GlassWallSolidify", type='SOLIDIFY')
    mod_solid.thickness = 0.0022
    mod_solid.offset = -1.0

    assign_vertex_colors(obj, red=1.0, green=0.0, blue=0.0)
    create_joint_socket_empty(obj, "Joint_Center_24_40_Female", Vector((0.0, 0.0, sphere_radius + neck_height)), Euler((0.0, 0.0, 0.0)))

    if num_necks >= 2:
        create_joint_socket_empty(obj, "Joint_SideAngled_14_20_Female",
                                  Vector((sphere_radius * 0.5, 0.0, sphere_radius * 0.8 + neck_height * 0.7)),
                                  Euler((0.0, math.radians(20.0), 0.0)))

    generate_convex_collision_hull(obj, name)
    return obj


def generate_liebig_condenser(name="SM_LiebigCondenser_300mm", jacket_length_mm=300):
    """
    Distillation condenser with coaxial inner vapor tube, water cooling jacket,
    hose barbs, bottom male joint (24/40), and top female joint (24/40).
    """
    jacket_length = jacket_length_mm / 1000.0
    inner_tube_radius = 0.007
    outer_jacket_radius = 0.016

    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()

    # 1. Inner Vapor Tube (Through-bore)
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        cap_tris=False,
        segments=32,
        radius1=inner_tube_radius,
        radius2=inner_tube_radius,
        depth=jacket_length + 0.12,
        matrix=Matrix.Translation(Vector((0.0, 0.0, jacket_length * 0.5)))
    )

    # 2. Outer Cooling Jacket (Cylinder around middle)
    bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=32,
        radius1=outer_jacket_radius,
        radius2=outer_jacket_radius,
        depth=jacket_length,
        matrix=Matrix.Translation(Vector((0.0, 0.0, jacket_length * 0.5)))
    )

    # 3. Water Inlet/Outlet Serrated Barbs (Perpendicular side tubes)
    barb_length = 0.035
    barb_radius = 0.004
    # Bottom inlet
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        segments=16,
        radius1=barb_radius,
        radius2=barb_radius,
        depth=barb_length,
        matrix=Matrix.Translation(Vector((outer_jacket_radius + barb_length * 0.5, 0.0, 0.04))) @ Matrix.Rotation(math.radians(90.0), 4, 'Y')
    )
    # Top outlet
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        segments=16,
        radius1=barb_radius,
        radius2=barb_radius,
        depth=barb_length,
        matrix=Matrix.Translation(Vector((-(outer_jacket_radius + barb_length * 0.5), 0.0, jacket_length - 0.04))) @ Matrix.Rotation(math.radians(-90.0), 4, 'Y')
    )

    bm.to_mesh(mesh)
    bm.free()

    mod_solid = obj.modifiers.new(name="GlassWallSolidify", type='SOLIDIFY')
    mod_solid.thickness = 0.0018
    mod_solid.offset = -1.0

    assign_vertex_colors(obj, red=1.0, green=0.0, blue=0.0)

    # Sockets for pneumatic / fluid circuit
    create_joint_socket_empty(obj, "Joint_Bottom_24_40_Male", Vector((0.0, 0.0, -0.06)), Euler((math.radians(180.0), 0.0, 0.0)))
    create_joint_socket_empty(obj, "Joint_Top_24_40_Female", Vector((0.0, 0.0, jacket_length + 0.06)), Euler((0.0, 0.0, 0.0)))
    create_joint_socket_empty(obj, "Port_CoolingWaterIn", Vector((outer_jacket_radius + barb_length, 0.0, 0.04)), Euler((0.0, math.radians(90.0), 0.0)))
    create_joint_socket_empty(obj, "Port_CoolingWaterOut", Vector((-(outer_jacket_radius + barb_length), 0.0, jacket_length - 0.04)), Euler((0.0, math.radians(-90.0), 0.0)))

    generate_convex_collision_hull(obj, name)
    return obj


def generate_vacuum_takeoff(name="SM_VacuumTakeOffAdapter"):
    """
    Distillation adapter routing distillate to receiving flask with vacuum take-off hose barb.
    """
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()
    # 105 degree bent delivery tube
    tube_radius = 0.010
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        segments=24,
        radius1=tube_radius,
        radius2=tube_radius,
        depth=0.10,
        matrix=Matrix.Translation(Vector((0.0, 0.0, 0.05)))
    )

    # Vacuum serrated sidearm
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        segments=16,
        radius1=0.004,
        radius2=0.004,
        depth=0.04,
        matrix=Matrix.Translation(Vector((0.03, 0.0, 0.06))) @ Matrix.Rotation(math.radians(75.0), 4, 'Y')
    )

    bm.to_mesh(mesh)
    bm.free()

    mod_solid = obj.modifiers.new(name="GlassWallSolidify", type='SOLIDIFY')
    mod_solid.thickness = 0.002
    mod_solid.offset = -1.0

    assign_vertex_colors(obj, red=1.0, green=0.0, blue=0.0)
    create_joint_socket_empty(obj, "Joint_Top_24_40_Female", Vector((0.0, 0.0, 0.10)), Euler((0.0, 0.0, 0.0)))
    create_joint_socket_empty(obj, "Joint_Bottom_24_40_Male", Vector((0.0, 0.0, 0.0)), Euler((math.radians(180.0), 0.0, 0.0)))
    create_joint_socket_empty(obj, "Port_VacuumHose", Vector((0.05, 0.0, 0.06)), Euler((0.0, math.radians(75.0), 0.0)))

    generate_convex_collision_hull(obj, name)
    return obj


def generate_accelerator_drift_tube(name="SM_BeamlineDriftTube_1000mm", length_mm=1000):
    """
    Particle accelerator ultra-high vacuum (UHV) drift tube fabricated from 316L stainless steel.
    Includes ConFlat CF-40 knife-edge flanges, quadrupole magnet mounting collars, and diagnostic port.
    """
    length = length_mm / 1000.0
    tube_outer_radius = 0.025  # 50 mm OD
    flange_radius = 0.057      # CF-40 standard flange OD (114 mm)
    flange_thickness = 0.016   # 16 mm flange thickness

    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    bm = bmesh.new()

    # 1. Stainless Steel Drift Pipe
    bmesh.ops.create_cone(
        bm,
        cap_ends=False,
        segments=48,
        radius1=tube_outer_radius,
        radius2=tube_outer_radius,
        depth=length,
        matrix=Matrix.Translation(Vector((0.0, 0.0, length * 0.5)))
    )

    # 2. ConFlat End Flanges (Both Ends)
    for z_pos in [flange_thickness * 0.5, length - flange_thickness * 0.5]:
        bmesh.ops.create_cone(
            bm,
            cap_ends=True,
            segments=48,
            radius1=flange_radius,
            radius2=flange_radius,
            depth=flange_thickness,
            matrix=Matrix.Translation(Vector((0.0, 0.0, z_pos)))
        )

    # 3. Quadrupole Magnet Support Yokes (Middle collars)
    for z_pos in [length * 0.33, length * 0.66]:
        bmesh.ops.create_cone(
            bm,
            cap_ends=True,
            segments=32,
            radius1=tube_outer_radius * 1.4,
            radius2=tube_outer_radius * 1.4,
            depth=0.04,
            matrix=Matrix.Translation(Vector((0.0, 0.0, z_pos)))
        )

    # 4. Optical Diagnostics Viewport (Perpendicular CF branch)
    bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        segments=32,
        radius1=0.020,
        radius2=0.020,
        depth=0.08,
        matrix=Matrix.Translation(Vector((0.06, 0.0, length * 0.5))) @ Matrix.Rotation(math.radians(90.0), 4, 'Y')
    )

    bm.to_mesh(mesh)
    bm.free()

    # Stainless steel material assignment
    steel_mat = create_material("M_StainlessSteel_CF40", base_color=(0.82, 0.84, 0.86, 1.0), roughness=0.25, transmission=0.0, ior=1.5)
    obj.data.materials.append(steel_mat)

    # Sockets for beamline lattice alignment
    create_joint_socket_empty(obj, "Beamline_Inlet_CF40", Vector((0.0, 0.0, 0.0)), Euler((math.radians(180.0), 0.0, 0.0)))
    create_joint_socket_empty(obj, "Beamline_Outlet_CF40", Vector((0.0, 0.0, length)), Euler((0.0, 0.0, 0.0)))
    create_joint_socket_empty(obj, "Diagnostics_Viewport_CF40", Vector((0.10, 0.0, length * 0.5)), Euler((0.0, math.radians(90.0), 0.0)))

    generate_convex_collision_hull(obj, name)
    return obj


# ==============================================================================
# Export Pipeline
# ==============================================================================

def export_asset_mesh(obj, output_dir, export_format="fbx"):
    """Exports generated mesh and its collision hull to disk for Unreal Engine."""
    os.makedirs(output_dir, exist_ok=True)
    out_file = os.path.join(output_dir, f"{obj.name}.{export_format}")

    # Select target object and its UCX_ collision hulls
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)

    hull_name = f"UCX_{obj.name}"
    if hull_name in bpy.data.objects:
        bpy.data.objects[hull_name].select_set(True)

    # Include child socket empties
    for child in obj.children:
        child.select_set(True)

    bpy.context.view_layer.objects.active = obj

    if export_format.lower() == "fbx":
        bpy.ops.export_scene.fbx(
            filepath=out_file,
            use_selection=True,
            axis_forward='-Z',
            axis_up='Y',
            apply_unit_scale=True,
            apply_scale_options='FBX_SCALE_ALL',
            bake_space_transform=True,
            object_types={'MESH', 'EMPTY'},
            use_mesh_modifiers=True,
            mesh_smooth_type='FACE',
            add_leaf_bones=False
        )
    elif export_format.lower() == "obj":
        bpy.ops.wm.obj_export(
            filepath=out_file,
            export_selected_objects=True,
            forward_axis='NEGATIVE_Z',
            up_axis='Y'
        )

    print(f"[Labcraft Assets] Exported: {out_file}")


# ==============================================================================
# Main Execution Entry Point
# ==============================================================================

def main():
    parser = argparse.ArgumentParser(description="Labcraft Procedural Glassware & Hardware Asset Generator")
    parser.add_argument("--output-dir", default="Content/Meshes/Glassware", help="Destination directory for exported meshes")
    parser.add_argument("--format", default="fbx", choices=["fbx", "obj"], help="Export file format")
    parser.add_argument("--asset", default="all", help="Specific asset name or 'all'")

    # Extract args passed after '--'
    cli_args = sys.argv
    if "--" in cli_args:
        cli_args = cli_args[cli_args.index("--") + 1:]
    else:
        cli_args = []

    args = parser.parse_args(cli_args)

    print("=================================================================")
    print(" Labcraft Headless Asset Pipeline — Unreal Engine 5.4 Export")
    print(f" Target Directory: {os.path.abspath(args.output_dir)}")
    print(f" Format:           {args.format.upper()}")
    print("=================================================================")

    clean_scene()

    generators = [
        ("SM_ErlenmeyerFlask_250ml", lambda: generate_erlenmeyer_flask("SM_ErlenmeyerFlask_250ml", 250)),
        ("SM_ErlenmeyerFlask_500ml", lambda: generate_erlenmeyer_flask("SM_ErlenmeyerFlask_500ml", 500)),
        ("SM_RoundBottomFlask_500ml", lambda: generate_round_bottom_flask("SM_RoundBottomFlask_500ml", 500, 1)),
        ("SM_TwoNeckFlask_500ml", lambda: generate_round_bottom_flask("SM_TwoNeckFlask_500ml", 500, 2)),
        ("SM_LiebigCondenser_300mm", lambda: generate_liebig_condenser("SM_LiebigCondenser_300mm", 300)),
        ("SM_VacuumTakeOffAdapter", lambda: generate_vacuum_takeoff("SM_VacuumTakeOffAdapter")),
        ("SM_BeamlineDriftTube_1000mm", lambda: generate_accelerator_drift_tube("SM_BeamlineDriftTube_1000mm", 1000))
    ]

    for asset_name, gen_func in generators:
        if args.asset != "all" and args.asset != asset_name:
            continue

        clean_scene()
        print(f"[Labcraft Assets] Generating procedural asset: {asset_name}...")
        obj = gen_func()
        export_asset_mesh(obj, args.output_dir, args.format)

    print("=================================================================")
    print(" Procedural asset generation complete.")
    print("=================================================================")


if __name__ == "__main__":
    main()
