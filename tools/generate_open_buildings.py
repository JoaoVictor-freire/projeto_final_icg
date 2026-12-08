#!/usr/bin/env python3
"""Gera as versões abertas (*_Open.obj) e as portas separadas (*_Door.obj)
de House_1, Stable e Mill sem alterar os arquivos .obj originais.

Cada *_Door.obj mantém o .mtl original e posiciona a origem local (0, 0, 0)
no eixo vertical da dobradiça (com y = 0 no nível do chão da construção),
de modo que um giro positivo (+95 graus) em torno de Y abra a porta para
dentro do ambiente.

Cada *_Open.obj remove as 11 ilhas da folha da porta, recorta o vão na parede
externa e adiciona um revestimento interno limpo (paredes e teto do térreo)
para esconder as costas ocas dos tijolos e vigas decorativas externas.
"""

from pathlib import Path
import math

VILLAGE_DIR = Path(__file__).resolve().parent.parent / "assets" / "models" / "village"


def parse_obj(path: Path):
    mtllib = ""
    verts = []
    uvs = []
    norms = []
    faces = []

    cur_obj = "Object"
    cur_mtl = ""
    cur_s = ""

    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("mtllib "):
            mtllib = line.split(None, 1)[1].strip()
        elif line.startswith("o "):
            cur_obj = line.split(None, 1)[1].strip()
        elif line.startswith("usemtl "):
            cur_mtl = line.split(None, 1)[1].strip()
        elif line.startswith("s "):
            cur_s = line.split(None, 1)[1].strip()
        elif line.startswith("v "):
            p = line.split()
            verts.append((float(p[1]), float(p[2]), float(p[3])))
        elif line.startswith("vt "):
            p = line.split()
            uvs.append((float(p[1]), float(p[2])))
        elif line.startswith("vn "):
            p = line.split()
            norms.append((float(p[1]), float(p[2]), float(p[3])))
        elif line.startswith("f "):
            pts = []
            for tok in line.split()[1:]:
                sp = tok.split("/")
                vi = int(sp[0]) - 1
                ti = int(sp[1]) - 1 if len(sp) > 1 and sp[1] else None
                ni = int(sp[2]) - 1 if len(sp) > 2 and sp[2] else None
                pts.append((vi, ti, ni))
            faces.append({"obj": cur_obj, "mtl": cur_mtl, "s": cur_s, "pts": pts})

    return mtllib, verts, uvs, norms, faces


def find_islands(num_verts: int, faces: list):
    parent = list(range(num_verts))

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    for f in faces:
        r0 = find(f["pts"][0][0])
        for vi, _, _ in f["pts"][1:]:
            parent[find(vi)] = r0

    islands = {}
    for fi, f in enumerate(faces):
        r = find(f["pts"][0][0])
        islands.setdefault(r, []).append(fi)
    return islands


def island_bbox(verts, faces, face_indices):
    xs = [verts[vi][0] for fi in face_indices for vi, _, _ in faces[fi]["pts"]]
    ys = [verts[vi][1] for fi in face_indices for vi, _, _ in faces[fi]["pts"]]
    zs = [verts[vi][2] for fi in face_indices for vi, _, _ in faces[fi]["pts"]]
    return (min(xs), max(xs)), (min(ys), max(ys)), (min(zs), max(zs))


def write_obj(path: Path, mtllib: str, verts, uvs, norms, faces, translate=(0.0, 0.0, 0.0)):
    """Escreve um OBJ compactando apenas os vértices/UVs/normais referenciados."""
    used_v = {}
    used_vt = {}
    used_vn = {}
    new_verts = []
    new_uvs = []
    new_norms = []

    tx, ty, tz = translate

    remapped_faces = []
    for f in faces:
        new_pts = []
        for vi, ti, ni in f["pts"]:
            if vi not in used_v:
                vx, vy, vz = verts[vi]
                used_v[vi] = len(new_verts) + 1
                new_verts.append((vx + tx, vy + ty, vz + tz))
            new_vi = used_v[vi]

            new_ti = None
            if ti is not None:
                if ti not in used_vt:
                    used_vt[ti] = len(new_uvs) + 1
                    new_uvs.append(uvs[ti])
                new_ti = used_vt[ti]

            new_ni = None
            if ni is not None:
                if ni not in used_vn:
                    used_vn[ni] = len(new_norms) + 1
                    new_norms.append(norms[ni])
                new_ni = used_vn[ni]

            new_pts.append((new_vi, new_ti, new_ni))
        remapped_faces.append({**f, "pts": new_pts})

    out = ["# Gerado automaticamente por tools/generate_open_buildings.py", f"mtllib {mtllib}"]
    for vx, vy, vz in new_verts:
        out.append(f"v {vx:.6f} {vy:.6f} {vz:.6f}")
    for u, v in new_uvs:
        out.append(f"vt {u:.6f} {v:.6f}")
    for nx, ny, nz in new_norms:
        out.append(f"vn {nx:.6f} {ny:.6f} {nz:.6f}")

    cur_obj = None
    cur_mtl = None
    cur_s = None
    for f in remapped_faces:
        if f["obj"] != cur_obj:
            cur_obj = f["obj"]
            out.append(f"o {cur_obj}")
            cur_mtl = None
            cur_s = None
        if f["mtl"] != cur_mtl:
            cur_mtl = f["mtl"]
            out.append(f"usemtl {cur_mtl}")
        if f["s"] and f["s"] != cur_s:
            cur_s = f["s"]
            out.append(f"s {cur_s}")
        toks = []
        for vi, ti, ni in f["pts"]:
            if ti is not None and ni is not None:
                toks.append(f"{vi}/{ti}/{ni}")
            elif ni is not None:
                toks.append(f"{vi}//{ni}")
            elif ti is not None:
                toks.append(f"{vi}/{ti}")
            else:
                toks.append(f"{vi}")
        out.append("f " + " ".join(toks))

    path.write_text("\n".join(out) + "\n", encoding="utf-8")
    xs = [v[0] for v in new_verts]
    ys = [v[1] for v in new_verts]
    zs = [v[2] for v in new_verts]
    return (min(xs), min(ys), min(zs)), (max(xs), max(ys), max(zs)), len(new_verts), len(remapped_faces)


def make_arched_wall_faces(verts, uvs, norms, obj_name, mtl_name, s_group,
                           x_left, x_right, y_bottom, y_top, z_wall, cx,
                           normal_z=1.0, tight_inner=False):
    """Recorta o vão em arco (idêntico ao batente de pedra de House_1 e Mill)
    em uma parede plana em z = z_wall com normal (0, 0, normal_z).
    """
    ni = len(norms)
    norms.append((0.0, 0.0, normal_z))
    ti = len(uvs)
    uvs.append((0.0, 0.0))

    def add_v(x, y, z=z_wall):
        idx = len(verts)
        verts.append((x, y, z))
        return (idx, ti, ni)

    bl = add_v(x_left, y_bottom)
    br = add_v(x_right, y_bottom)
    tr = add_v(x_right, y_top)
    tl = add_v(x_left, y_top)

    if tight_inner:
        # Encosta exatamente na face interna do arco de pedra (root=2430 / 3206)
        w0, y1_a = 0.176, 0.490
        w2, y2_a = 0.152, 0.578
        w3, y3_a = 0.088, 0.642
        y_apex = 0.666
    else:
        w0, y1_a = 0.185, 0.495
        w2, y2_a = 0.165, 0.588
        w3, y3_a = 0.098, 0.658
        y_apex = 0.686

    hl0 = add_v(cx - w0, y_bottom)
    hl1 = add_v(cx - w0, y1_a)
    hl2 = add_v(cx - w2, y2_a)
    hl3 = add_v(cx - w3, y3_a)
    htop = add_v(cx, y_apex)
    hr3 = add_v(cx + w3, y3_a)
    hr2 = add_v(cx + w2, y2_a)
    hr1 = add_v(cx + w0, y1_a)
    hr0 = add_v(cx + w0, y_bottom)

    polys = [
        [bl, hl0, hl1, tl],
        [tl, hl1, hl2],
        [tl, hl2, hl3],
        [tl, hl3, htop],
        [tl, htop, tr],
        [tr, htop, hr3],
        [tr, hr3, hr2],
        [tr, hr2, hr1],
        [hr0, br, tr, hr1],
    ]
    if normal_z < 0.0:
        polys = [list(reversed(p)) for p in polys]
    return [{"obj": obj_name, "mtl": mtl_name, "s": s_group, "pts": p} for p in polys]


def add_quad(verts, uvs, norms, obj_name, mtl_name, s_group, normal, corners):
    ni = len(norms)
    norms.append(normal)
    ti = len(uvs)
    uvs.append((0.0, 0.0))
    pts = []
    for c in corners:
        vi = len(verts)
        verts.append(c)
        pts.append((vi, ti, ni))
    return {"obj": obj_name, "mtl": mtl_name, "s": s_group, "pts": pts}


def process_arched_building(src_name: str, open_name: str, door_name: str,
                            door_center_x: float, hinge_local: tuple,
                            building_pos: tuple, building_rot_y: float, scale: float):
    mtllib, verts, uvs, norms, faces = parse_obj(VILLAGE_DIR / src_name)
    islands = find_islands(len(verts), faces)

    door_face_set = set()
    for r, fis in islands.items():
        bx, by, bz = island_bbox(verts, faces, fis)
        if (bx[0] >= door_center_x - 0.165 and bx[1] <= door_center_x + 0.165 and
                by[0] >= 0.110 and by[1] <= 0.650 and
                bz[0] >= 0.815 and bz[1] <= 0.860):
            door_face_set.update(fis)

    wall_fi = None
    for fi, f in enumerate(faces):
        if f["mtl"] == "Stone":
            bx, by, bz = island_bbox(verts, faces, [fi])
            if (bx[1] - bx[0] > 1.2 and by[1] - by[0] > 1.0 and
                    abs(bz[0] - 0.794) < 0.01 and abs(bz[1] - 0.794) < 0.01):
                wall_fi = fi
                break
    assert wall_fi is not None, f"Parede frontal Stone não encontrada em {src_name}"
    assert len(door_face_set) == 213, f"Esperadas 213 faces na porta de {src_name}, obtido {len(door_face_set)}"

    door_faces = [faces[fi] for fi in sorted(door_face_set)]

    wf = faces[wall_fi]
    wx, wy, wz = island_bbox(verts, faces, [wall_fi])
    new_wall_faces = make_arched_wall_faces(
        verts, uvs, norms, wf["obj"], wf["mtl"], wf["s"],
        wx[0], wx[1], wy[0], wy[1], wz[0], door_center_x, normal_z=1.0
    )

    # Revestimento interno do cômodo térreo (dentro da espessura do arco Z=[0.652..0.873]),
    # escondendo 100% das costas ocas dos tijolos decorativos externos.
    ix0 = wx[0] + 0.105
    ix1 = wx[1] - 0.105
    iz0 = -0.665
    iz1 = 0.665
    iy0 = 0.000
    iy1 = 0.850
    inner_faces = []
    # Parede frontal interna (+Z, normal apontando para -Z, encostada no arco interno)
    inner_faces.extend(make_arched_wall_faces(
        verts, uvs, norms, wf["obj"], "Plaster", wf["s"],
        ix0, ix1, iy0, iy1, iz1, door_center_x, normal_z=-1.0, tight_inner=True
    ))
    # Parede traseira interna (-Z, normal +Z)
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Plaster", wf["s"], (0.0, 0.0, 1.0),
        [(ix0, iy0, iz0), (ix1, iy0, iz0), (ix1, iy1, iz0), (ix0, iy1, iz0)]
    ))
    # Parede esquerda interna (-X, normal +X)
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Plaster", wf["s"], (1.0, 0.0, 0.0),
        [(ix0, iy0, iz1), (ix0, iy0, iz0), (ix0, iy1, iz0), (ix0, iy1, iz1)]
    ))
    # Parede direita interna (+X, normal -X)
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Plaster", wf["s"], (-1.0, 0.0, 0.0),
        [(ix1, iy0, iz0), (ix1, iy0, iz1), (ix1, iy1, iz1), (ix1, iy1, iz0)]
    ))
    # Teto interno de madeira/reboco (normal -Y)
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Wood_Side", wf["s"], (0.0, -1.0, 0.0),
        [(ix0, iy1, iz1), (ix0, iy1, iz0), (ix1, iy1, iz0), (ix1, iy1, iz1)]
    ))
    # Prolongamento e espelho interno da soleira de pedra exatamente na largura do vão (±0.176)
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Stone_Light", wf["s"], (0.0, 1.0, 0.0),
        [
            (door_center_x - 0.176, 0.119, 0.772),
            (door_center_x + 0.176, 0.119, 0.772),
            (door_center_x + 0.176, 0.119, iz1),
            (door_center_x - 0.176, 0.119, iz1),
        ],
    ))
    inner_faces.append(add_quad(
        verts, uvs, norms, wf["obj"], "Stone_Light", wf["s"], (0.0, 0.0, -1.0),
        [
            (door_center_x + 0.176, 0.000, iz1),
            (door_center_x - 0.176, 0.000, iz1),
            (door_center_x - 0.176, 0.119, iz1),
            (door_center_x + 0.176, 0.119, iz1),
        ],
    ))

    open_faces = []
    for fi, f in enumerate(faces):
        if fi in door_face_set:
            continue
        if fi == wall_fi:
            open_faces.extend(new_wall_faces)
            open_faces.extend(inner_faces)
        else:
            open_faces.append(f)

    open_min, open_max, open_nv, open_nf = write_obj(
        VILLAGE_DIR / open_name, mtllib, verts, uvs, norms, open_faces
    )
    hx, hy, hz = hinge_local
    door_min, door_max, door_nv, door_nf = write_obj(
        VILLAGE_DIR / door_name, mtllib, verts, uvs, norms, door_faces,
        translate=(-hx, -hy, -hz)
    )

    rad = math.radians(building_rot_y)
    c, s = math.cos(rad), math.sin(rad)
    wx_h = building_pos[0] + scale * (c * hx + s * hz)
    wy_h = building_pos[1] + scale * hy
    wz_h = building_pos[2] + scale * (-s * hx + c * hz)

    print(f"[{open_name}] verts={open_nv} faces={open_nf} bbox={open_min}..{open_max}")
    print(f"[{door_name}] verts={door_nv} faces={door_nf} bbox={door_min}..{door_max}")
    print(f"  -> Hinge mundo: ({wx_h:.4f}, {wy_h:.4f}, {wz_h:.4f}), rotY={building_rot_y}, openDelta=+95, scale={scale}")


def process_stable():
    src_name = "Stable.obj"
    open_name = "Stable_Open.obj"
    door_name = "Stable_Door.obj"
    mtllib, verts, uvs, norms, faces = parse_obj(VILLAGE_DIR / src_name)
    islands = find_islands(len(verts), faces)

    door_face_set = set()
    for r, fis in islands.items():
        bx, by, bz = island_bbox(verts, faces, fis)
        if (bx[0] >= -3.445 and bx[1] <= -3.400 and
                by[0] >= 0.100 and by[1] <= 0.620 and
                bz[0] >= -0.330 and bz[1] <= -0.010):
            door_face_set.update(fis)

    wall_fi = None
    for fi, f in enumerate(faces):
        if f["mtl"] == "Beige":
            bx, by, bz = island_bbox(verts, faces, [fi])
            if (abs(bx[0] - (-3.386)) < 0.01 and abs(bx[1] - (-3.386)) < 0.01 and
                    by[1] - by[0] > 0.8 and bz[1] - bz[0] > 1.0):
                wall_fi = fi
                break
    assert wall_fi is not None, "Parede lateral Beige -X não encontrada em Stable.obj"
    assert len(door_face_set) == 213, f"Esperadas 213 faces na porta de Stable.obj, obtido {len(door_face_set)}"

    door_faces = [faces[fi] for fi in sorted(door_face_set)]

    wf = faces[wall_fi]
    wx, wy, wz = island_bbox(verts, faces, [wall_fi])
    x_wall = wx[0]
    y0, y1 = wy[0], wy[1]
    z0, z1 = wz[0], wz[1]
    hz0, hz1 = -0.360, 0.020
    hy1 = 0.645
    n_wall = (-1.0, 0.0, 0.0)
    new_wall_faces = [
        add_quad(verts, uvs, norms, wf["obj"], wf["mtl"], wf["s"], n_wall,
                 [(x_wall, y0, z0), (x_wall, y0, hz0), (x_wall, y1, hz0), (x_wall, y1, z0)]),
        add_quad(verts, uvs, norms, wf["obj"], wf["mtl"], wf["s"], n_wall,
                 [(x_wall, hy1, hz0), (x_wall, hy1, hz1), (x_wall, y1, hz1), (x_wall, y1, hz0)]),
        add_quad(verts, uvs, norms, wf["obj"], wf["mtl"], wf["s"], n_wall,
                 [(x_wall, y0, hz1), (x_wall, y0, z1), (x_wall, y1, z1), (x_wall, y1, hz1)]),
    ]

    # Revestimento interno limpo da ala esquerda (dentro do batente X=[-3.460..-3.238])
    ix0 = -3.260
    ix1 = -0.800
    iz0 = -0.745
    iz1 = 0.390
    iy0 = 0.000
    iy1 = 0.760
    ihz0, ihz1, ihy1 = -0.345, 0.006, 0.625
    inner_faces = [
        # Parede interna da porta (-X, normal +X), encostada no batente interno root=3321
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (1.0, 0.0, 0.0),
                 [(ix0, iy0, ihz0), (ix0, iy0, iz0), (ix0, iy1, iz0), (ix0, iy1, ihz0)]),
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (1.0, 0.0, 0.0),
                 [(ix0, ihy1, ihz1), (ix0, ihy1, ihz0), (ix0, iy1, ihz0), (ix0, iy1, ihz1)]),
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (1.0, 0.0, 0.0),
                 [(ix0, iy0, iz1), (ix0, iy0, ihz1), (ix0, iy1, ihz1), (ix0, iy1, iz1)]),
        # Parede divisória interna (+X, normal -X)
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (-1.0, 0.0, 0.0),
                 [(ix1, iy0, iz0), (ix1, iy0, iz1), (ix1, iy1, iz1), (ix1, iy1, iz0)]),
        # Parede traseira interna (-Z, normal +Z)
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (0.0, 0.0, 1.0),
                 [(ix0, iy0, iz0), (ix1, iy0, iz0), (ix1, iy1, iz0), (ix0, iy1, iz0)]),
        # Parede frontal interna (+Z, normal -Z)
        add_quad(verts, uvs, norms, wf["obj"], "Beige", wf["s"], (0.0, 0.0, -1.0),
                 [(ix1, iy0, iz1), (ix0, iy0, iz1), (ix0, iy1, iz1), (ix1, iy1, iz1)]),
        # Teto interno de madeira (normal -Y)
        add_quad(verts, uvs, norms, wf["obj"], "Wood_Side", wf["s"], (0.0, -1.0, 0.0),
                 [(ix0, iy1, iz1), (ix0, iy1, iz0), (ix1, iy1, iz0), (ix1, iy1, iz1)]),
        # Soleira interna de pedra na largura exata do vão (ihz0..ihz1)
        add_quad(verts, uvs, norms, wf["obj"], "Stone_Light", wf["s"], (0.0, 1.0, 0.0),
                 [
                     (-3.364, 0.108, ihz0),
                     (-3.364, 0.108, ihz1),
                     (ix0, 0.108, ihz1),
                     (ix0, 0.108, ihz0),
                 ]),
        add_quad(verts, uvs, norms, wf["obj"], "Stone_Light", wf["s"], (1.0, 0.0, 0.0),
                 [
                     (ix0, y0, ihz1),
                     (ix0, y0, ihz0),
                     (ix0, 0.108, ihz0),
                     (ix0, 0.108, ihz1),
                 ]),
    ]

    open_faces = []
    for fi, f in enumerate(faces):
        if fi in door_face_set:
            continue
        if fi == wall_fi:
            open_faces.extend(new_wall_faces)
            open_faces.extend(inner_faces)
        else:
            open_faces.append(f)

    open_min, open_max, open_nv, open_nf = write_obj(
        VILLAGE_DIR / open_name, mtllib, verts, uvs, norms, open_faces
    )
    hx, hy, hz = (-3.410, 0.0, -0.320)
    door_min, door_max, door_nv, door_nf = write_obj(
        VILLAGE_DIR / door_name, mtllib, verts, uvs, norms, door_faces,
        translate=(-hx, -hy, -hz)
    )

    scale = 3.0
    wx_h = 10.0 + scale * hx
    wy_h = 0.0 + scale * hy
    wz_h = -28.0 + scale * hz
    print(f"[{open_name}] verts={open_nv} faces={open_nf} bbox={open_min}..{open_max}")
    print(f"[{door_name}] verts={door_nv} faces={door_nf} bbox={door_min}..{door_max}")
    print(f"  -> Hinge mundo: ({wx_h:.4f}, {wy_h:.4f}, {wz_h:.4f}), rotY=0.0, openDelta=+95, scale={scale}")


if __name__ == "__main__":
    process_arched_building(
        "House_1.obj", "House_1_Open.obj", "House_1_Door.obj",
        door_center_x=0.0,
        hinge_local=(-0.150, 0.0, 0.8265),
        building_pos=(-6.0, 0.0, -26.0),
        building_rot_y=0.0,
        scale=3.0,
    )
    process_stable()
    process_arched_building(
        "Mill.obj", "Mill_Open.obj", "Mill_Door.obj",
        door_center_x=0.0057,
        hinge_local=(-0.144, 0.0, 0.8265),
        building_pos=(30.0, 0.0, -36.0),
        building_rot_y=-30.0,
        scale=3.0,
    )
