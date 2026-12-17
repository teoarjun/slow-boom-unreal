extends Node
## Exports everything Unreal needs by running the real game code.

var OUT := ""
var catalog := []
var modules := {}

func _ready() -> void:
	Game.testing = true
	Game.avatar_id = 0
	for a in OS.get_cmdline_user_args():
		if a.begins_with("--out="): OUT = a.trim_prefix("--out=")
	for d in ["meshes/vehicles", "meshes/props", "meshes/landmarks", "meshes/weapons", "meshes/levels", "meshes/building_cells", "meshes/fx", "characters", "audio", "textures", "../data/levels"]:
		DirAccess.make_dir_recursive_absolute(OUT + "/" + d)
	singles()
	for i in 3:
		var l := Level.new()
		l.id = i
		add_child(l)
		l.process_mode = Node.PROCESS_MODE_DISABLED
		layout(l, "L%d" % (i + 1), i)
		l.process_mode = Node.PROCESS_MODE_INHERIT
		for n in 8: await get_tree().physics_frame
		var t: Texture2D = MeshKit.shader("road").get_shader_parameter("shade")
		t.get_image().save_png(OUT + "/textures/T_SunShade_L%d.png" % (i + 1))
		l.free()
	var m := Menu.new()
	add_child(m)
	layout(m, "Menu", -1)
	m.free()
	Game.avatar_id = 0
	for d in AvatarDefs.HEROES + AvatarDefs.GOONS + AvatarDefs.HOSTAGES:
		character(d)
	save_json("../data/characters.json", chars)
	for k in Sfx._s:
		Sfx._s[k].save_to_wav(OUT + "/audio/S_%s.wav" % k.capitalize())
	MeshKit.grain().get_image().save_png(OUT + "/textures/T_Grain.png")
	GroundLight.soft().get_image().save_png(OUT + "/textures/T_SoftDot.png")
	save_json("../data/mesh_catalog.json", catalog)
	print("DONE meshes=", catalog.size(), " modules=", modules.size())
	get_tree().quit()

func save_json(p: String, d) -> void:
	var f := FileAccess.open(OUT + "/" + p, FileAccess.WRITE)
	f.store_string(JSON.stringify(d, "  ", false) + "\n")

# ---------------------------------------------------------------- static mesh

func arrays(m: Mesh) -> Array:
	return m.surface_get_arrays(0)

## tints: list of [slot, mesh built with that tint white, all others black]; base = all tints black.
func static_mesh(dir: String, name: String, base: Mesh, tints := [], note := "") -> void:
	if base.get_surface_count() == 0: return
	var a := arrays(base)
	var V: PackedVector3Array = a[Mesh.ARRAY_VERTEX]
	var N: PackedVector3Array = a[Mesh.ARRAY_NORMAL]
	var col = a[Mesh.ARRAY_COLOR]
	var uv := PackedVector2Array(); uv.resize(V.size())
	var C := []
	for i in V.size():
		C.append(Glb.lin(col[i]) if col else [1.0, 1.0, 1.0, 1.0])
	for t in tints:
		var w = arrays(t[1])[Mesh.ARRAY_COLOR]
		assert(w.size() == V.size())
		for i in V.size():
			if absf(w[i].r - col[i].r) > 0.02:
				var slot: int = t[0]
				var mul: float = w[i].r - col[i].r
				if slot == 1 and col[i].r > 0.02:  # ground floor: 65% wall + 35% plinth
					slot = 2
					mul /= 0.65
				uv[i] = Vector2(slot, 0)
				mul = minf(mul, 1.0)
				C[i] = Glb.lin(Color(mul, mul, mul, col[i].a))
	var smooth := {}
	for i in V.size():
		var id := Vector3i((V[i] * 500.0).round())
		smooth[id] = smooth.get(id, Vector3.ZERO) + N[i]
	var S := PackedVector3Array()
	var v2 := PackedVector3Array()
	var n2 := PackedVector3Array()
	for i in V.size():
		S.append(Glb.q(smooth[Vector3i((V[i] * 500.0).round())]))
		v2.append(Glb.q(V[i])); n2.append(Glb.q(N[i]))
	var I: PackedInt32Array = a[Mesh.ARRAY_INDEX]
	if I.is_empty():
		for i in V.size(): I.append(i)
	var g := Glb.new()
	var p := g.prim(v2, n2, C, uv, S, I)
	g.save("%s/meshes/%s/%s.glb" % [OUT, dir, name], {"scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"name": name, "mesh": 0}],
		"meshes": [{"name": name, "primitives": [p]}], "materials": [{"name": "M_Toon", "pbrMetallicRoughness": {"metallicFactor": 0.0, "roughnessFactor": 1.0}}]})
	var box := base.get_aabb()
	var used := {}
	for u in uv: used[int(u.x)] = true
	used.erase(0)
	catalog.append({"name": name, "folder": "assets/meshes/" + dir, "triangles": I.size() / 3, "vertices": V.size(),
		"size_cm": [snappedf(box.size.z * 100, 0.1), snappedf(box.size.x * 100, 0.1), snappedf(box.size.y * 100, 0.1)], "tint_slots": used.keys(), "note": note})

func kit(dir: String, name: String, k: MeshKit, note := "") -> void:
	static_mesh(dir, name, k.mesh(), [], note)

func vehicle_mesh(kind: String, c: Color) -> Mesh:
	var v := Vehicle.new()
	v.kind = kind
	v.paint = c
	var m: Mesh = v._model().mesh(true)
	v.free()
	return m

func singles() -> void:
	for kind in Vehicle.KINDS:
		static_mesh("vehicles", "SM_" + kind.capitalize(), vehicle_mesh(kind, Color.BLACK), [[5, vehicle_mesh(kind, Color.WHITE)]])
	var w := MeshKit.new()
	Vehicle._wheels(w, [Vector3.ZERO])
	kit("vehicles", "SM_Wheel", w, "Flies off when a vehicle explodes")
	for id in ["chai", "fruit", "scooter", "pots", "tree", "lamp", "kerb", "dash"]:
		var k := MeshKit.new()
		Callable(Props, "_" + id).call(k)
		kit("props", "SM_" + {"chai": "ChaiStall", "fruit": "FruitCart", "scooter": "Scooter", "pots": "Pots", "tree": "Tree", "lamp": "StreetLamp", "kerb": "Kerb", "dash": "RoadDash"}[id], k)
	kit("landmarks", "SM_Gate_Stonework", Gate.stonework(), "Shaniwar Wada gate")
	kit("landmarks", "SM_Gate_Doors", Gate.doors(), "Slides up 520 cm when opened")
	for e in [["palace", "SM_AgaKhanPalace"], ["mandapa", "SM_PataleshwarMandapa"], ["lit_temple", "SM_HillTemple"]]:
		var l := Level.new()
		match e[0]:
			"palace": Landmarks.palace(l, Transform3D.IDENTITY)
			"mandapa": Landmarks.mandapa(l, Vector3.ZERO)
			"lit_temple": Landmarks.lit_temple(l, Vector3.ZERO, 0.0, 1.0)
		for c in l.get_children():
			if c is MeshInstance3D: static_mesh("landmarks", e[1], c.mesh)
		l.free()
	kit("landmarks", "SM_ShindeChhatri", Landmarks.chhatri_kit(Transform3D.IDENTITY))
	var pl := MeshKit.new()
	LevelData.plane_kit(pl, Transform3D.IDENTITY)
	kit("landmarks", "SM_Airliner", pl)
	var mi := Missile.new()
	add_child(mi)
	static_mesh("weapons", "SM_Missile", mi._body.mesh)
	var trail: Node3D = mi._body.get_child(0)
	static_mesh("weapons", "SM_MissileFlame", trail.get_child(1).mesh, [], "Attach 75 cm behind the missile centre")
	mi.free()
	Sfx.whoosh(false)
	var n := Player.launcher(); static_mesh("weapons", "SM_Launcher", n.mesh, [], "Attach to bone Chest"); n.free()
	n = Goon.rifle(); static_mesh("weapons", "SM_Rifle", n.mesh, [], "Attach to bone Wrist_R"); n.free()
	var b := MeshKit.new()
	b.lit().ball(Vector3.ZERO, Vector3(0.1, 0.1, 0.1), Color("ff7a4a"), 8, 6)
	kit("weapons", "SM_Bullet", b)
	var bomb := Bomb.new()
	add_child(bomb)
	for c in bomb.get_children():
		if c is MeshInstance3D and c.mesh is ArrayMesh: static_mesh("weapons", "SM_Bomb", c.mesh)
	bomb.free()
	for r in [["SM_Ring_Hostage", 0.64, 0.7, 20, 5, 0.3], ["SM_Ring_Bomb", 2.54, 2.6, 64, 5, 0.3], ["SM_Ring_Shockwave", 0.93, 1.0, 36, 4, 1.0]]:
		var t := TorusMesh.new()
		t.inner_radius = r[1]; t.outer_radius = r[2]; t.rings = r[3]; t.ring_segments = r[4]
		static_mesh("fx", r[0], squash(t, r[5]), [], "White; colour comes from the material")
	var s := SphereMesh.new()
	s.radius = 0.5; s.height = 1.0; s.radial_segments = 12; s.rings = 6
	static_mesh("fx", "SM_Puff", squash(s, 1.0), [], "Niagara mesh particle for fire and smoke")
	for white in [0]:
		var dk := func(c: Color): return MeshKit.new().box(Vector3.ZERO, Vector3(1.425, 1.425, 1.8), c).box(Vector3(0, 0, 0.75), Vector3(0.9975, 0.9975, 0.54), Color("b15634")).mesh()
		static_mesh("fx", "SM_DebrisChunk", dk.call(Color.BLACK), [[1, dk.call(Color.WHITE)]], "Quarter of a shattered building cell")
		static_mesh("fx", "SM_DebrisPanel", MeshKit.new().box(Vector3.ZERO, Vector3.ONE, Color.BLACK).mesh(), [[5, MeshKit.new().box(Vector3.ZERO, Vector3.ONE, Color.WHITE).mesh()]], "1 m cube; scale it per piece")
	for wd in [2, 3]:
		var sg := func(c: Color, d: Color):
			var k := MeshKit.new()
			k.box(Vector3.ZERO, Vector3(wd * 3.0 * 0.82, 0.62, 0.14), c)
			k.lit().box(Vector3(0, -0.34, 0.02), Vector3(wd * 3.0 * 0.82, 0.03, 0.14), d)
			return k.mesh()
		static_mesh("building_cells", "SM_SignBoard_W%d" % wd, sg.call(Color.BLACK, Color.BLACK), [[4, sg.call(Color.WHITE, Color.BLACK)], [6, sg.call(Color.BLACK, Color.WHITE)]], "Shop name board, %d cells wide" % wd)
	var cc := MeshKit.new()
	var list := ["ffffff", "808080", "f0433f", "ffd02e", "2a2060"]
	for i in 5: cc.box(Vector3(i * 0.5 - 1.0, 0.25, 0), Vector3.ONE * 0.45, Color(list[i]))
	cc.gloss().box(Vector3(1.5, 0.25, 0), Vector3.ONE * 0.45, Color("808080"))
	cc.lit().box(Vector3(2.0, 0.25, 0), Vector3.ONE * 0.45, Color("808080"))
	kit("fx", "SM_ColourCheck", cc, "Import test: see the document, section 4.3")

func squash(p: PrimitiveMesh, y: float) -> ArrayMesh:
	var a := p.get_mesh_arrays()
	var V: PackedVector3Array = a[Mesh.ARRAY_VERTEX]
	for i in V.size(): V[i].y *= y
	a[Mesh.ARRAY_VERTEX] = V
	a[Mesh.ARRAY_TANGENT] = null
	var col := PackedColorArray(); col.resize(V.size()); col.fill(Color.WHITE)
	a[Mesh.ARRAY_COLOR] = col
	var m := ArrayMesh.new()
	m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, a)
	return m

# ---------------------------------------------------------------- level layout

static func loc(p: Vector3) -> Array:
	return [snappedf(-p.z * 100, 0.1), snappedf(p.x * 100, 0.1), snappedf(p.y * 100, 0.1)]

static func ext(s: Vector3) -> Array:
	return [snappedf(s.z * 100, 0.1), snappedf(s.x * 100, 0.1), snappedf(s.y * 100, 0.1)]

static func yaw(b: Basis) -> float:
	return snappedf(-rad_to_deg(b.get_euler().y), 0.01)

func cell_mesh(b: Building, c: Vector3i, fine: bool, w: Color, t: Color, a: Color) -> Mesh:
	b.wall = w; b.trim = t; b.awning = a
	var k := MeshKit.new()
	var d := MeshKit.new()
	b._cell(k, d, c, Vector3.ZERO)
	return (d if fine else k).mesh()

func module(b: Building, c: Vector3i, fine: bool):
	var keep := [b.wall, b.trim, b.awning]
	var K := Color.BLACK
	var W := Color.WHITE
	var base := cell_mesh(b, c, fine, K, K, K)
	if base.get_surface_count() == 0:
		b.wall = keep[0]; b.trim = keep[1]; b.awning = keep[2]
		return null
	var tints := [[1, cell_mesh(b, c, fine, W, K, K)], [3, cell_mesh(b, c, fine, K, W, K)], [4, cell_mesh(b, c, fine, K, K, W)]]
	b.wall = keep[0]; b.trim = keep[1]; b.awning = keep[2]
	var h := HashingContext.new()
	h.start(HashingContext.HASH_MD5)
	var ar := arrays(base)
	h.update((ar[Mesh.ARRAY_VERTEX] as PackedVector3Array).to_byte_array())
	h.update((ar[Mesh.ARRAY_COLOR] as PackedColorArray).to_byte_array())
	var id := h.finish().hex_encode()
	if not modules.has(id):
		var front := c.z == b.cells.z - 1
		var kind := "Terminal" if b.glass else "Shop" if front and c.y == 0 else "Window" if front else "Back"
		var n := 1
		for m in modules.values():
			if m.begins_with("SM_Cell%s_%s_" % ["Detail" if fine else "", kind]): n += 1
		modules[id] = "SM_Cell%s_%s_%02d" % ["Detail" if fine else "", kind, n]
		static_mesh("building_cells", modules[id], base, tints, "Hide beyond 3200 cm" if fine else "")
	return modules[id]

func layout(l: Node3D, tag: String, id: int) -> void:
	var j := {"name": tag, "units": "cm, Unreal axes (X forward, Y right, Z up), yaw in degrees"}
	var buildings := []; var vehicles := []; var goons := []; var hostages := []; var solids := []; var meshes := []; var props := {}
	var kit_name := {"chai": "SM_ChaiStall", "fruit": "SM_FruitCart", "scooter": "SM_Scooter", "pots": "SM_Pots", "tree": "SM_Tree", "lamp": "SM_StreetLamp", "kerb": "SM_Kerb", "dash": "SM_RoadDash"}
	if id >= 0:
		j.title = l.title; j.hint = LevelData.HINTS[id]; j.place = LevelData.PLACES[id]
		j.time_seconds = l.time_left; j.missiles = l.missiles; j.goon_quota = l.quota; j.is_finale = l.finale
		j.goons_total = l.goons_total; j.goons_needed = l.goons_needed()
		j.sun_shade_area = {"min_x": -(l.shade_area.position.y + l.shade_area.size.y) * 100, "min_y": l.shade_area.position.x * 100, "size_x": l.shade_area.size.y * 100, "size_y": l.shade_area.size.x * 100}
		var k: Dictionary = LevelData.LOOKS[id]
		j.look = {"sky_top": k.top, "sky_mid": k.mid, "sky_horizon": k.glow, "direction_to_sun": [-k.dir.z, k.dir.x, k.dir.y], "sun_colour": k.sun, "sun_intensity": k.sun_e, "ambient_colour": k.amb, "ambient_intensity": k.amb_e, "fog_colour": k.fog, "fog_density_per_metre": k.fog_d, "clouds": k.clouds}
	var landmark := {}
	for c in catalog:
		if c.folder.ends_with("landmarks"): landmark[c.vertices] = c.name
	var solo := []
	for n in l.get_children():
		if n is Building:
			var cells := []
			for c: Vector3i in n._alive:
				cells.append([c.x, c.y, c.z, module(n, c, false), module(n, c, true)])
			var e := {"location": loc(n.position), "yaw": yaw(n.basis), "cells_wide": n.cells.x, "floors": n.cells.y, "cells_deep": n.cells.z,
				"wall": n.wall.to_html(false), "trim": n.trim.to_html(false), "awning": n.awning.to_html(false), "sign": n.sign_text, "glass": n.glass, "tiled_roof": n.tiled, "cells": cells}
			if n.sign_text != "" and not n.glass:
				e.sign_light = ["ffa64d", "62e6e8", "ff6a5a"][n.sign_text.length() % 3]
			buildings.append(e)
		elif n is Vehicle:
			vehicles.append({"mesh": "SM_" + n.kind.capitalize(), "kind": n.kind, "location": loc(n.position), "yaw": yaw(n.basis), "paint": n.paint.to_html(false)})
		elif n is Goon:
			goons.append({"location": loc(n.position), "patrol_radius": snappedf(n.patrol * 100, 0.1), "character": n.avatar.def.id})
		elif n is Hostage:
			hostages.append({"location": loc(n.position), "yaw": yaw(n.basis), "character": n.avatar.def.id})
		elif n is Player:
			j.player_start = {"location": loc(n.position), "yaw": snappedf(-rad_to_deg(n.yaw), 0.01)}
		elif n is Gate:
			j.gate = {"location": loc(n.position), "yaw": yaw(n.basis)}
		elif n is Bomb:
			j.bomb = {"location": loc(n.position), "yaw": yaw(n.basis)}
		elif n is MultiMeshInstance3D:
			for p in Props._kits:
				if Props._kits[p] == n.multimesh.mesh:
					if not props.has(kit_name[p]): props[kit_name[p]] = []
					for i in n.multimesh.instance_count:
						var x: Transform3D = n.transform * n.multimesh.get_instance_transform(i)
						var r := {"location": loc(x.origin), "yaw": yaw(x.basis.orthonormalized())}
						var sc := x.basis.get_scale().x
						if absf(sc - 1.0) > 0.001: r.scale = snappedf(sc, 0.001)
						props[kit_name[p]].append(r)
		elif n is StaticBody3D:
			for c in n.get_children():
				if c is CollisionShape3D:
					var x: Transform3D = n.transform * c.transform
					var s: Vector3 = c.shape.size
					solids.append({"location": loc(x.origin), "yaw": yaw(x.basis), "size": ext(s), "invisible_boundary": s.y > 15.0})
		elif n is MeshInstance3D and n.mesh is ArrayMesh and n.mesh.get_surface_count():
			solo.append(n)
	for n in solo:
		var mat: Material = n.material_override
		var kind := "Static"
		if mat == MeshKit.shader("road"): kind = "Road"
		elif mat == MeshKit.shader("skyline"): kind = "Skyline"
		var vc: int = arrays(n.mesh)[Mesh.ARRAY_VERTEX].size()
		if kind == "Static" and landmark.has(vc):
			meshes.append({"mesh": landmark[vc], "location": [0, 0, 0], "yaw": 0, "FIX": true} if n.transform == Transform3D.IDENTITY else {"mesh": landmark[vc], "location": loc(n.position), "yaw": yaw(n.basis)})
			continue
		if tag == "Menu" and n.position != Vector3.ZERO:
			meshes.append({"mesh": "SM_Car", "location": loc(n.position), "yaw": yaw(n.basis), "paint": "ff5a4a"})
			continue
		var idx := 1
		for m in meshes:
			if m.mesh.begins_with("SM_%s_%s" % [tag, kind]): idx += 1
		var nm := "SM_%s_%s%d" % [tag, kind, idx]
		static_mesh("levels", nm, n.mesh, [], {"Road": "Use M_Road", "Skyline": "Use M_Skyline", "Static": ""}[kind])
		meshes.append({"mesh": nm, "location": [0, 0, 0], "yaw": 0})
	# landmarks are baked at their place in the Godot level: give their real transforms instead
	var at := {"L1": {"SM_AgaKhanPalace": [Vector3(-11.5, 0, -104), PI / 2, 1.0]}, "L2": {"SM_ShindeChhatri": [Vector3(1, 0, -80.5), 0.0, 1.0], "SM_PataleshwarMandapa": [Vector3(43, 0, -80.5), 0.0, 1.0], "SM_HillTemple": [Vector3(150, 6, -92), -PI / 2, 1.5]}}
	for m in meshes:
		if m.has("FIX"):
			m.erase("FIX")
			var a: Array = at[tag][m.mesh]
			m.location = loc(a[0]); m.yaw = snappedf(-rad_to_deg(a[1]), 0.01)
			if a[2] != 1.0: m.scale = a[2]
	j.meshes = meshes; j.buildings = buildings; j.vehicles = vehicles; j.goons = goons; j.hostages = hostages; j.props = props; j.collision_boxes = solids
	save_json("../data/levels/%s.json" % tag, j)
	print(tag, " buildings ", buildings.size(), " vehicles ", vehicles.size(), " goons ", goons.size(), " solids ", solids.size(), " meshes ", meshes.map(func(x): return x.mesh), " props ", props.keys())

# ---------------------------------------------------------------- characters

var chars := []

func character(d: Dictionary) -> void:
	var s: Node3D = load("res://assets/characters/%s.scn" % d.id).instantiate()
	var sk: Skeleton3D = s.get_node("Skel")
	var body: MeshInstance3D = sk.get_node("Body")
	var ap: AnimationPlayer = s.get_node("Anim")
	var wide: float = d.get("wide", 1.0)
	# Bake the pack's x100 root scale away and face +Z, as glTF and Unreal expect.
	var M := Basis(Vector3.UP, PI) * Basis.from_scale(Vector3(1.0 / wide, 1, 1.0 / wide)) * sk.transform.basis
	var unit := M.get_scale().x
	var R := M.orthonormalized()
	var g := Glb.new()
	var nb := sk.get_bone_count()
	var nodes := []
	var glob: Array[Transform3D] = []
	var rest: Array[Transform3D] = []
	for b in nb:
		var t := sk.get_bone_rest(b)
		t = Transform3D(t.basis.orthonormalized(), t.origin * unit)
		if sk.get_bone_parent(b) < 0: t = Transform3D(R, Vector3.ZERO) * t
		rest.append(t)
		glob.append(t if sk.get_bone_parent(b) < 0 else glob[sk.get_bone_parent(b)] * t)
		var qn := t.basis.get_rotation_quaternion()
		var nd := {"name": sk.get_bone_name(b).replace(".", "_"), "translation": [t.origin.x, t.origin.y, t.origin.z], "rotation": [qn.x, qn.y, qn.z, qn.w]}
		var kids := []
		for c in nb:
			if sk.get_bone_parent(c) == b: kids.append(c)
		if kids: nd.children = kids
		nodes.append(nd)
	var a := arrays(body.mesh)
	var V: PackedVector3Array = a[Mesh.ARRAY_VERTEX]
	var N: PackedVector3Array = a[Mesh.ARRAY_NORMAL]
	var v2 := PackedVector3Array(); var n2 := PackedVector3Array(); var C := []
	var uv := PackedVector2Array(); uv.resize(V.size())
	for i in V.size():
		v2.append(R * V[i] * unit); n2.append(R * N[i]); C.append(Glb.lin(a[Mesh.ARRAY_COLOR][i]))
	var p := g.prim(v2, n2, C, uv, n2, a[Mesh.ARRAY_INDEX])
	var per: int = a[Mesh.ARRAY_BONES].size() / V.size()
	var J := PackedByteArray(); var W := PackedFloat32Array()
	for i in V.size():
		var e := []
		for k in per: e.append([a[Mesh.ARRAY_WEIGHTS][i * per + k], a[Mesh.ARRAY_BONES][i * per + k]])
		e.sort_custom(func(x, y): return x[0] > y[0])
		e.resize(4)
		var sum := 0.0
		for k in 4: sum += e[k][0]
		for k in 4:
			J.append(body.skin.get_bind_bone(e[k][1]) if e[k][0] > 0 and body.skin.get_bind_bone(e[k][1]) >= 0 else e[k][1] if e[k][0] > 0 else 0)
			W.append(e[k][0] / sum)
	p.attributes.JOINTS_0 = g.acc(J, V.size(), "VEC4", 5121, 34962)
	p.attributes.WEIGHTS_0 = g.floats(W, "VEC4", 4, 34962)
	var ib := PackedFloat32Array()
	for b in nb:
		var t := glob[b].affine_inverse()
		for c in [t.basis.x, t.basis.y, t.basis.z]: ib.append_array([c.x, c.y, c.z, 0.0])
		ib.append_array([t.origin.x, t.origin.y, t.origin.z, 1.0])
	var ibm := g.floats(ib, "MAT4", 16)
	var anims := []
	var posed := {}
	for an in ["idle", "run", "jump", "hit", "wave", "launcher", "kick", "gun", "hands_up", "hold"]:
		var anim := ap.get_animation(an)
		var ch := []; var sm := []
		var now: Array[Transform3D] = rest.duplicate()
		for t in anim.get_track_count():
			var b := sk.find_bone(anim.track_get_path(t).get_concatenated_subnames())
			var ty := anim.track_get_type(t)
			if b < 0 or ty not in [Animation.TYPE_ROTATION_3D, Animation.TYPE_POSITION_3D]: continue
			var root := sk.get_bone_parent(b) < 0
			var T := PackedFloat32Array(); var O := PackedFloat32Array()
			var last := Quaternion.IDENTITY
			for k in anim.track_get_key_count(t):
				var tm := anim.track_get_key_time(t, k)
				if T.size() and tm <= T[-1] + 0.00001: continue
				T.append(tm)
				var val = anim.track_get_key_value(t, k)
				if ty == Animation.TYPE_ROTATION_3D:
					var qq: Quaternion = ((R.get_rotation_quaternion() * val) if root else val).normalized()
					if T.size() > 1 and qq.dot(last) < 0: qq = -qq
					last = qq
					if T.size() == 1: now[b].basis = Basis(qq)
					O.append_array([qq.x, qq.y, qq.z, qq.w])
				else:
					var vv: Vector3 = val * unit
					if root: vv = R * vv
					if T.size() == 1: now[b].origin = vv
					O.append_array([vv.x, vv.y, vv.z])
			if T.size() == 1:  # held pose: two keys so importers keep a length
				T.append(maxf(anim.length, 0.1)); O.append_array(O.slice(0, O.size()))
			var ta := g.floats(T, "SCALAR", 1, 0, true)
			var rot := ty == Animation.TYPE_ROTATION_3D
			sm.append({"input": ta, "interpolation": "LINEAR", "output": g.floats(O, "VEC4" if rot else "VEC3", 4 if rot else 3)})
			ch.append({"sampler": sm.size() - 1, "target": {"node": b, "path": "rotation" if rot else "translation"}})
		anims.append({"name": "A_" + an.to_pascal_case(), "channels": ch, "samplers": sm})
		posed[an] = now
	nodes.append({"name": "SK_" + d.id.to_pascal_case(), "mesh": 0, "skin": 0})
	var joints := range(nb)
	g.save("%s/characters/SK_%s.glb" % [OUT, d.id.to_pascal_case()], {"scene": 0, "scenes": [{"nodes": [0, nb]}], "nodes": nodes, "meshes": [{"name": "SK_" + d.id.to_pascal_case(), "primitives": [p]}],
		"skins": [{"joints": joints, "inverseBindMatrices": ibm, "skeleton": 0}], "animations": anims, "materials": [{"name": "M_ToonCharacter", "pbrMetallicRoughness": {"metallicFactor": 0.0, "roughnessFactor": 1.0}}]})
	var role := "hero" if d in AvatarDefs.HEROES else "goon" if d in AvatarDefs.GOONS else "hostage"
	var rec := {"id": d.id, "file": "assets/characters/SK_%s.glb" % d.id.to_pascal_case(), "type": role, "name": d.name, "role": d.get("role", ""), "component_scale": [wide, wide, 1.0], "triangles": a[Mesh.ARRAY_INDEX].size() / 3, "height_cm": snappedf((v2[0].y), 1)}
	var top := 0.0
	for v in v2: top = maxf(top, v.y)
	rec.height_cm = snappedf(top * 100, 0.1)
	# Idle body + arm pose = the stance in which the weapon is fitted
	if role != "hostage":
		var arm := "launcher" if role == "hero" else "gun"
		var bone := "Chest" if role == "hero" else "Wrist.R"
		var pose: Array[Transform3D] = posed.idle.duplicate()
		for b in nb:
			if CastBaker._upper(sk.get_bone_name(b)): pose[b] = posed[arm][b]
		var b := sk.find_bone(bone)
		var gt := Transform3D.IDENTITY
		while b >= 0:
			gt = pose[b] * gt
			b = sk.get_bone_parent(b)
		var prop := Player.launcher() if role == "hero" else Goon.rifle()
		var x := prop.transform
		x.origin = Vector3(x.origin.x / wide, x.origin.y, x.origin.z / wide)
		prop.free()
		var Q := Basis(Vector3(0, 0, 1), Vector3(0, 1, 0), Vector3(-1, 0, 0))  # columns: q(x), q(y), q(z)
		var rel := gt.affine_inverse() * Transform3D(Basis(Vector3.UP, PI), Vector3.ZERO) * x * Transform3D(Q.inverse(), Vector3.ZERO)
		var r := rel.basis.get_rotation_quaternion()
		rec.weapon = {"mesh": "SM_Launcher" if role == "hero" else "SM_Rifle", "bone": bone.replace(".", "_"),
			"gltf_relative": {"translation_m": [rel.origin.x, rel.origin.y, rel.origin.z], "quaternion_xyzw": [r.x, r.y, r.z, r.w]},
			"unreal_relative": {"location_cm": [snappedf(rel.origin.x * 100, 0.01), snappedf(rel.origin.z * 100, 0.01), snappedf(rel.origin.y * 100, 0.01)], "quaternion_xyzw": [snappedf(-r.x, 0.00001), snappedf(-r.z, 0.00001), snappedf(-r.y, 0.00001), snappedf(r.w, 0.00001)]}}
	chars.append(rec)
	s.free()
