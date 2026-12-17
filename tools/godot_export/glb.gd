class_name Glb
## Minimal GLB 2.0 writer. Input is Godot arrays; output follows the glTF spec
## (right-handed, Y up, metres, counter-clockwise faces, linear COLOR_0).

var bin := PackedByteArray()
var views := []
var accs := []

static func lin(c: Color) -> Array:  # the game's shaders decode with pow 2.2
	return [pow(maxf(c.r, 0.0), 2.2), pow(maxf(c.g, 0.0), 2.2), pow(maxf(c.b, 0.0), 2.2), c.a]

## Props face Unreal +X after import: right -> +Z(glTF) -> +Y(UE), forward -> +X.
static func q(v: Vector3) -> Vector3:
	return Vector3(-v.z, v.y, v.x)

static func oct(n: Vector3) -> Vector2:
	n /= absf(n.x) + absf(n.y) + absf(n.z)
	var o := Vector2(n.x, n.y)
	if n.z < 0.0:
		o = Vector2((1.0 - absf(n.y)) * (1.0 if n.x >= 0 else -1.0), (1.0 - absf(n.x)) * (1.0 if n.y >= 0 else -1.0))
	return o * 0.5 + Vector2(0.5, 0.5)

func acc(bytes: PackedByteArray, count: int, type: String, comp: int, target := 0, lo = null, hi = null) -> int:
	while bin.size() % 4:
		bin.append(0)
	var v := {"buffer": 0, "byteOffset": bin.size(), "byteLength": bytes.size()}
	if target:
		v.target = target
	views.append(v)
	bin.append_array(bytes)
	var a := {"bufferView": views.size() - 1, "componentType": comp, "count": count, "type": type}
	if lo != null:
		a.min = lo
		a.max = hi
	accs.append(a)
	return accs.size() - 1

func floats(f: PackedFloat32Array, type: String, n: int, target := 0, bounds := false) -> int:
	var lo = null
	var hi = null
	if bounds:
		lo = []; hi = []
		for k in n:
			lo.append(INF); hi.append(-INF)
		for i in f.size():
			lo[i % n] = minf(lo[i % n], f[i]); hi[i % n] = maxf(hi[i % n], f[i])
	return acc(f.to_byte_array(), f.size() / n, type, 5126, target, lo, hi)

func prim(V: PackedVector3Array, N: PackedVector3Array, C: Array, uv0: PackedVector2Array, smooth: PackedVector3Array, I: PackedInt32Array) -> Dictionary:
	var f := PackedFloat32Array(); var g := PackedFloat32Array(); var c := PackedFloat32Array()
	var t := PackedFloat32Array(); var s := PackedFloat32Array()
	for i in V.size():
		f.append_array([V[i].x, V[i].y, V[i].z])
		var n := N[i].normalized()
		if n.length_squared() < 0.5: n = Vector3.UP
		g.append_array([n.x, n.y, n.z])
		c.append_array(C[i])
		t.append_array([uv0[i].x, uv0[i].y])
		var o := oct(smooth[i].normalized() if smooth[i].length_squared() > 0.01 else n)
		s.append_array([o.x, o.y])
	var idx := PackedInt32Array()
	for k in range(0, I.size(), 3):
		idx.append_array([I[k], I[k + 2], I[k + 1]])
	return {"attributes": {"POSITION": floats(f, "VEC3", 3, 34962, true), "NORMAL": floats(g, "VEC3", 3, 34962), "COLOR_0": floats(c, "VEC4", 4, 34962), "TEXCOORD_0": floats(t, "VEC2", 2, 34962), "TEXCOORD_1": floats(s, "VEC2", 2, 34962)},
		"indices": acc(idx.to_byte_array(), idx.size(), "SCALAR", 5125, 34963), "material": 0}

func save(path: String, doc: Dictionary) -> void:
	while bin.size() % 4:
		bin.append(0)
	doc.asset = {"version": "2.0", "generator": "Slow-Boom Godot exporter"}
	doc.buffers = [{"byteLength": bin.size()}]
	doc.bufferViews = views
	doc.accessors = accs
	var js := JSON.stringify(doc, "", false).to_utf8_buffer()
	while js.size() % 4:
		js.append(32)
	var h := PackedByteArray()
	h.resize(12)
	h.encode_u32(0, 0x46546C67); h.encode_u32(4, 2); h.encode_u32(8, 12 + 8 + js.size() + 8 + bin.size())
	var c1 := PackedByteArray(); c1.resize(8); c1.encode_u32(0, js.size()); c1.encode_u32(4, 0x4E4F534A)
	var c2 := PackedByteArray(); c2.resize(8); c2.encode_u32(0, bin.size()); c2.encode_u32(4, 0x004E4942)
	var f := FileAccess.open(path, FileAccess.WRITE)
	for b in [h, c1, js, c2, bin]:
		f.store_buffer(b)
	f.close()
