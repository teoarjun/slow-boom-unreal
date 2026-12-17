extends Node3D
## Rebuilds levels from ONLY the exported GLB + JSON (Unreal coordinates) next to the real game.
var OUT := ""
var SHOT := ""
var cache := {}
var mats := {}
const QI := Basis(Vector3(0, 0, -1), Vector3(0, 1, 0), Vector3(1, 0, 0))  # undo the Unreal axis turn

func _ready() -> void:
	Game.testing = true
	for a in OS.get_cmdline_user_args():
		if a.begins_with("--out="): OUT = a.trim_prefix("--out=")
		if a.begins_with("--shots="): SHOT = a.trim_prefix("--shots=")
	var spots := [[0, "start", Vector3(1, 2.2, 14), Vector3(0, 1.5, -20)], [0, "palace", Vector3(5, 3, -84), Vector3(-9, 4, -104)], [1, "chhatri", Vector3(0, 3, -52), Vector3(1, 6, -80)], [1, "mandapa", Vector3(34, 2.5, -62), Vector3(44, 2, -80)], [2, "start", Vector3(0, 9, 14), Vector3(0, 2, -50)]]
	var cam := Camera3D.new(); cam.fov = 68; cam.far = 320
	add_child(cam); cam.make_current()
	for s in ([] if "--sheets" in OS.get_cmdline_user_args() else spots):
		cam.look_at_from_position(s[2], s[3])
		var l := Level.new(); l.id = s[0]
		add_child(l)
		cam.make_current()
		for i in 6: await get_tree().physics_frame
		l.process_mode = Node.PROCESS_MODE_DISABLED
		await still("%d_%s_A_game.png" % [s[0], s[1]])
		l.free()
		var r := build(s[0])
		for i in 6: await get_tree().process_frame
		await still("%d_%s_B_export.png" % [s[0], s[1]])
		r.free()
	await sheets()
	get_tree().quit()

func still(n: String) -> void:
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png(SHOT + "/" + n)

func glb(path: String) -> Node:
	var doc := GLTFDocument.new(); var st := GLTFState.new()
	var err := doc.append_from_file(OUT + "/" + path, st)
	if err: push_error("LOAD FAIL " + path)
	return doc.generate_scene(st)

func mesh_path(n: String) -> String:
	if cache.is_empty():
		for c in JSON.parse_string(FileAccess.get_file_as_string(OUT + "/../data/mesh_catalog.json")): cache[c.name] = c.folder.trim_prefix("assets/") + "/" + c.name + ".glb"
	return cache[n]

var meshes := {}
func get_mesh(n: String) -> Mesh:
	if not meshes.has(n):
		var s := glb(mesh_path(n))
		meshes[n] = (s.find_children("*", "MeshInstance3D", true, false)[0] as MeshInstance3D).mesh
		s.free()
	return meshes[n]

func mat(tint := {}, skinned := false) -> ShaderMaterial:
	var key := str(tint) + str(skinned)
	if mats.has(key): return mats[key]
	var m := ShaderMaterial.new(); var sh := Shader.new()
	var src: String = FileAccess.get_file_as_string("res://shaders/surface.gdshader")
	src = src.replace("varying vec4 tint;", "varying vec4 tint;\nuniform vec3 slots[7];").replace("tint = vec4(pow(COLOR.rgb, vec3(2.2)), COLOR.a);", "tint = vec4(COLOR.rgb * slots[int(UV.x + 0.5)], COLOR.a);")
	sh.code = src; m.shader = sh
	var arr := []
	for i in 7:
		var c: Color = tint.get(i, Color.WHITE)
		arr.append(Vector3(pow(c.r, 2.2), pow(c.g, 2.2), pow(c.b, 2.2)))
	m.set_shader_parameter("slots", arr)
	if skinned: m.set_shader_parameter("rim", 0.55)
	mats[key] = m
	return m

func place(p: Node, n: String, e: Dictionary, tint := {}) -> MeshInstance3D:
	var mi := MeshInstance3D.new(); mi.mesh = get_mesh(n)
	var lo: Array = e.location
	var b := Basis(Vector3.UP, -deg_to_rad(e.get("yaw", 0.0))).scaled(Vector3.ONE * e.get("scale", 1.0))
	mi.transform = Transform3D(b * QI, Vector3(lo[1], lo[2], -lo[0]) / 100.0)
	mi.material_override = mat(tint)
	p.add_child(mi)
	return mi

func build(id: int) -> Node3D:
	var r := Node3D.new(); add_child(r)
	var j: Dictionary = JSON.parse_string(FileAccess.get_file_as_string(OUT + "/../data/levels/L%d.json" % (id + 1)))
	r.add_child(LevelData.day(LevelData.LOOKS[id])); r.add_child(LevelData.key_light(LevelData.LOOKS[id]))
	for m in j.meshes: place(r, m.mesh, m)
	for k in j.props:
		for e in j.props[k]: place(r, k, e)
	for v in j.vehicles: place(r, v.mesh, v, {5: Color(v.paint)})
	if j.has("gate"): place(r, "SM_Gate_Stonework", j.gate); place(r, "SM_Gate_Doors", j.gate)
	if j.has("bomb"): place(r, "SM_Bomb", j.bomb)
	for b in j.buildings:
		var h := Node3D.new(); r.add_child(h)
		h.transform = Transform3D(Basis(Vector3.UP, -deg_to_rad(b.yaw)), Vector3(b.location[1], b.location[2], -b.location[0]) / 100.0)
		var wall := Color(b.wall)
		var t := {1: wall, 2: wall.lerp(Color("b98f78"), 0.35), 3: Color(b.trim), 4: Color(b.awning)}
		t[4] = Color(b.awning)
		for c in b.cells:
			var at := Vector3((c[0] + 0.5 - b.cells_wide * 0.5) * 3, (c[1] + 0.5) * 3, (c[2] + 0.5 - b.cells_deep * 0.5) * 3)
			for q in [3, 4]:
				if c[q]: place(h, c[q], {"location": [-at.z * 100, at.x * 100, at.y * 100]}, t)
		if b.has("sign_light"): place(h, "SM_SignBoard_W%d" % b.cells_wide, {"location": [-(b.cells_deep * 150.0 + 10), 0, 282]}, {4: Color(b.awning).darkened(0.1), 6: Color(b.sign_light)})
	var cs := {}
	for c in JSON.parse_string(FileAccess.get_file_as_string(OUT + "/../data/characters.json")): cs[c.id] = c
	for g in j.goons + j.hostages: character(r, cs[g.character], g)
	return r

func character(r: Node, c: Dictionary, e: Dictionary, clip := "") -> Node3D:
	var s: Node3D = glb(c.file.trim_prefix("assets/"))
	var holder := Node3D.new(); r.add_child(holder); holder.add_child(s)
	var lo: Array = e.location
	holder.transform = Transform3D(Basis(Vector3.UP, -deg_to_rad(e.get("yaw", 0.0)) + PI).scaled(Vector3(c.component_scale[0], 1, c.component_scale[0])), Vector3(lo[1], lo[2], -lo[0]) / 100.0)
	for mi in s.find_children("*", "MeshInstance3D", true, false): mi.material_override = mat({}, true)
	var sk: Skeleton3D = s.find_children("*", "Skeleton3D", true, false)[0]
	var ap: AnimationPlayer = s.find_children("*", "AnimationPlayer", true, false)[0]
	var arm := clip if clip else "A_Launcher" if c.type == "hero" else "A_Gun" if c.type == "goon" else "A_HandsUp"
	for a in (["A_Idle", arm] if arm not in ["A_Run", "A_Idle", "A_Jump", "A_Hit", "A_Wave"] else [arm]):
		var an := ap.get_animation(a)
		for t in an.get_track_count():
			var b := sk.find_bone(an.track_get_path(t).get_concatenated_subnames())
			var tm: float = {"A_Run": 0.25, "A_Hit": 0.3, "A_Wave": 0.9}.get(a, 0.0)
			if an.track_get_type(t) == Animation.TYPE_ROTATION_3D: sk.set_bone_pose_rotation(b, an.rotation_track_interpolate(t, tm))
			elif an.track_get_type(t) == Animation.TYPE_POSITION_3D: sk.set_bone_pose_position(b, an.position_track_interpolate(t, tm))
	ap.free()
	if c.has("weapon") and arm in (["A_Gun"] if c.type == "goon" else ["A_Launcher", "A_Kick"]):
		# From the UNREAL numbers, converted back, so those are what is being checked
		var u: Dictionary = c.weapon.unreal_relative
		var L: Array = u.location_cm; var q: Array = u.quaternion_xyzw
		var ba := BoneAttachment3D.new(); ba.bone_name = c.weapon.bone; sk.add_child(ba)
		var w := MeshInstance3D.new(); w.mesh = get_mesh(c.weapon.mesh); w.material_override = mat()
		w.transform = Transform3D(Basis(Quaternion(-q[0], -q[2], -q[1], q[3]).normalized()), Vector3(L[0], L[2], L[1]) / 100.0)
		ba.add_child(w)
	return holder

func sheets() -> void:
	var cat: Array = JSON.parse_string(FileAccess.get_file_as_string(OUT + "/../data/mesh_catalog.json"))
	var vp := get_viewport()
	var look: Dictionary = LevelData.LOOKS[0].duplicate(); look.dir = Vector3(-0.35, 0.7, 0.6)
	var env := LevelData.day(look); env.environment.background_mode = Environment.BG_COLOR; env.environment.background_color = Color("dfe8f5"); env.environment.fog_enabled = false
	env.environment.glow_enabled = false; env.environment.tonemap_mode = Environment.TONE_MAPPER_LINEAR; env.environment.tonemap_exposure = 0.72; env.environment.adjustment_enabled = false; add_child(env); add_child(LevelData.key_light(look))
	var cam := Camera3D.new(); cam.projection = Camera3D.PROJECTION_ORTHOGONAL; cam.far = 500; add_child(cam); cam.make_current()
	var groups := {"street": ["vehicles", "props"], "landmarks": ["landmarks"], "weapons_fx": ["weapons", "fx"], "building_cells": ["building_cells"]}
	var demo := {1: Color("ffb84a"), 2: Color("ffb84a").lerp(Color("b98f78"), 0.35), 3: Color("fff4dc"), 4: Color("f0433f"), 5: Color("2f86eb"), 6: Color("62e6e8")}
	for g in groups:
		var list := cat.filter(func(c): return c.folder.get_file() in groups[g] and (g != "building_cells" or not c.name.contains("Detail")))
		if g == "building_cells": list = list.slice(0, 48)
		var cols := ceili(sqrt(list.size() * 16.0 / 9.0)); var rows := ceili(float(list.size()) / cols)
		var root := Node3D.new(); add_child(root); var tags := CanvasLayer.new(); add_child(tags)
		var sz := Vector2(vp.get_visible_rect().size); cam.size = 9.0
		var cw := 16.0 / cols; var chh := 9.0 / rows
		cam.look_at_from_position(Vector3(0, 0, 100), Vector3.ZERO)
		for i in list.size():
			var c: Dictionary = list[i]
			var mi := MeshInstance3D.new(); mi.mesh = get_mesh(c.name); mi.material_override = mat(demo)
			var bb := mi.mesh.get_aabb(); var s := minf(cw, chh) * 0.78 / bb.size.length()
			var view := Basis(Vector3.RIGHT, 0.42) * Basis(Vector3.UP, (0.6 if g != "street" else 0.75 + PI * float(c.folder.ends_with("vehicles")))) * QI
			mi.basis = view.scaled(Vector3.ONE * s)
			var p := Vector3(-8 + cw * (i % cols + 0.5), 4.5 - chh * (i / cols + 0.46), 0)
			mi.position = p - mi.basis * bb.get_center()
			root.add_child(mi)
			var lb := Label.new(); lb.text = c.name.trim_prefix("SM_"); lb.add_theme_font_size_override("font_size", 10 if list.size() > 20 else 14); lb.add_theme_color_override("font_color", Color("2a2060"))
			lb.position = Vector2(sz.x * (i % cols) / cols, sz.y * ((i / cols) + 0.88) / rows); lb.size = Vector2(sz.x / cols, 14); lb.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
			tags.add_child(lb)
		await still("sheet_%s.png" % g)
		root.free(); tags.free()
	var root := Node3D.new(); add_child(root); var tags := CanvasLayer.new(); add_child(tags)
	var cs: Array = JSON.parse_string(FileAccess.get_file_as_string(OUT + "/../data/characters.json"))
	cam.size = 5.2; cam.look_at_from_position(Vector3(0, 2.1, 50), Vector3(0, 2.1, 0))
	for i in cs.size():
		character(root, cs[i], {"location": [-0.0, -385 + i * 77, 230], "yaw": 150.0})
	var clips := ["A_Idle", "A_Run", "A_Jump", "A_Hit", "A_Wave", "A_Launcher", "A_Kick", "A_Gun", "A_HandsUp", "A_Hold"]
	for i in clips.size():
		character(root, cs[0], {"location": [0, -385 + i * 85, 0], "yaw": 150.0}, clips[i])
		var lb := Label.new(); lb.text = clips[i]; lb.add_theme_color_override("font_color", Color("2a2060")); lb.add_theme_font_size_override("font_size", 14)
		var sz := Vector2(vp.get_visible_rect().size); lb.position = Vector2(sz.x * 0.5 + (-3.85 + i * 0.85) / 5.2 * sz.y - 30, sz.y - 40); tags.add_child(lb)
	await still("sheet_characters.png")
