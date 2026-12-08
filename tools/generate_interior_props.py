#!/usr/bin/env python3
"""Gera os móveis e objetos low-poly de ambientação interna da Fase 2 em
assets/models/interior/ (.obj + interior.mtl), com normais flat por face e
cores em espaço linear harmonizadas com o Medieval Village Pack da Quaternius.

Modelos gerados (1 unidade = 1 metro):
  - Bed.obj       : cama simples de madeira com colchão, manta e travesseiro
  - Table.obj     : mesa de madeira com tampo de tábuas
  - Chair.obj     : cadeira simples de madeira
  - Rug.obj       : tapete fino (< kStepOverHeight, sem colisão)
  - Trough.obj    : cocho rústico de madeira com feno para o celeiro
  - Millstone.obj : base de alvenaria + mó de pedra + eixo central do moinho
  - GrainSack.obj : saco de grãos low-poly amarrado no topo
  - Lantern.obj   : lampião de ferro e vidro âmbar pendurado no teto (y <= 0)
"""

from pathlib import Path
import math

INTERIOR_DIR = Path(__file__).resolve().parent.parent / "assets" / "models" / "interior"
MTL_NAME = "interior.mtl"

# Paleta linear (mesmo padrão de Kd linear exportado pelo Blender nos .mtl da vila)
MATERIALS = {
    "Wood_Dark":    (0.070, 0.032, 0.012),
    "Wood":         (0.122, 0.055, 0.019),
    "Wood_Medium":  (0.213, 0.092, 0.032),
    "Wood_Warm":    (0.307, 0.227, 0.100),
    "Hay_Fill":     (0.431, 0.313, 0.096),
    "Fabric_Red":   (0.340, 0.055, 0.045),
    "Fabric_Cream": (0.480, 0.430, 0.300),
    "Burlap":       (0.315, 0.220, 0.105),
    "Burlap_Tie":   (0.165, 0.100, 0.040),
    "Stone_Mill":   (0.177, 0.211, 0.231),
    "Stone_Base":   (0.105, 0.120, 0.145),
    "Iron":         (0.045, 0.048, 0.055),
    "Lantern_Glow": (0.950, 0.720, 0.320),
}


def write_mtl(path: Path):
    lines = ["# Gerado automaticamente por tools/generate_interior_props.py"]
    for name, (r, g, b) in MATERIALS.items():
        lines.extend([
            "",
            f"newmtl {name}",
            "Ns 64.000000",
            "Ka 1.000000 1.000000 1.000000",
            f"Kd {r:.6f} {g:.6f} {b:.6f}",
            "Ks 0.250000 0.250000 0.250000",
            "Ke 0.000000 0.000000 0.000000",
            "Ni 1.000000",
            "d 1.000000",
            "illum 2",
        ])
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


class MeshBuilder:
    """Construtor simples de malhas low-poly com normais flat calculadas por face."""

    def __init__(self, obj_name: str):
        self.obj_name = obj_name
        self.verts = []
        self.norms = []
        self.faces = []  # lista de (mtl, [(vi, ni), ...])

    def add_poly(self, mtl: str, pts: list):
        assert len(pts) >= 3
        ax, ay, az = pts[0]
        bx, by, bz = pts[1]
        cx, cy, cz = pts[2]
        ux, uy, uz = bx - ax, by - ay, bz - az
        vx, vy, vz = cx - ax, cy - ay, cz - az
        nx = uy * vz - uz * vy
        ny = uz * vx - ux * vz
        nz = ux * vy - uy * vx
        length = math.sqrt(nx * nx + ny * ny + nz * nz)
        if length < 1e-9:
            return
        ni = len(self.norms) + 1
        self.norms.append((nx / length, ny / length, nz / length))
        face_pts = []
        for p in pts:
            vi = len(self.verts) + 1
            self.verts.append(p)
            face_pts.append((vi, ni))
        self.faces.append((mtl, face_pts))

    def add_box(self, mtl: str, x0: float, y0: float, z0: float,
                x1: float, y1: float, z1: float, top_mtl: str = None,
                omit_bottom: bool = False):
        t_mtl = top_mtl or mtl
        # +Z (frente)
        self.add_poly(mtl, [(x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)])
        # -Z (trás)
        self.add_poly(mtl, [(x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0)])
        # -X (esquerda)
        self.add_poly(mtl, [(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)])
        # +X (direita)
        self.add_poly(mtl, [(x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1)])
        # +Y (topo)
        self.add_poly(t_mtl, [(x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0)])
        # -Y (base)
        if not omit_bottom:
            self.add_poly(mtl, [(x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1)])

    def add_frustum_ring(self, mtl: str, y0: float, y1: float,
                         rx0: float, rz0: float, rx1: float, rz1: float,
                         sides: int = 8, cap_top: bool = False, cap_bottom: bool = False,
                         top_mtl: str = None, bottom_mtl: str = None, phase: float = 0.0):
        ring0 = []
        ring1 = []
        for i in range(sides):
            ang = phase + 2.0 * math.pi * i / sides
            ca, sa = math.cos(ang), math.sin(ang)
            ring0.append((rx0 * ca, y0, rz0 * sa))
            ring1.append((rx1 * ca, y1, rz1 * sa))

        for i in range(sides):
            j = (i + 1) % sides
            # Em coordenadas mão-direita (X direita, Y cima, Z frente), ângulo crescente
            # gira de +X para +Z (sentido horário visto de cima), logo j -> i no anel dá CCW externo.
            if rx0 > 1e-6 and rx1 > 1e-6:
                self.add_poly(mtl, [ring0[j], ring0[i], ring1[i], ring1[j]])
            elif rx0 <= 1e-6:
                self.add_poly(mtl, [(0.0, y0, 0.0), ring1[i], ring1[j]])
            else:
                self.add_poly(mtl, [ring0[j], ring0[i], (0.0, y1, 0.0)])

        if cap_top and rx1 > 1e-6:
            c_mtl = top_mtl or mtl
            center = (0.0, y1, 0.0)
            for i in range(sides):
                j = (i + 1) % sides
                self.add_poly(c_mtl, [center, ring1[j], ring1[i]])

        if cap_bottom and rx0 > 1e-6:
            c_mtl = bottom_mtl or mtl
            center = (0.0, y0, 0.0)
            for i in range(sides):
                j = (i + 1) % sides
                self.add_poly(c_mtl, [center, ring0[i], ring0[j]])

    def save(self, path: Path):
        lines = [
            "# Gerado automaticamente por tools/generate_interior_props.py",
            f"mtllib {MTL_NAME}",
            f"o {self.obj_name}",
        ]
        for vx, vy, vz in self.verts:
            lines.append(f"v {vx:.5f} {vy:.5f} {vz:.5f}")
        for nx, ny, nz in self.norms:
            lines.append(f"vn {nx:.5f} {ny:.5f} {nz:.5f}")

        cur_mtl = None
        for mtl, pts in self.faces:
            if mtl != cur_mtl:
                cur_mtl = mtl
                lines.append(f"usemtl {cur_mtl}")
            lines.append("f " + " ".join(f"{vi}//{ni}" for vi, ni in pts))

        path.write_text("\n".join(lines) + "\n", encoding="utf-8")
        xs = [v[0] for v in self.verts]
        ys = [v[1] for v in self.verts]
        zs = [v[2] for v in self.verts]
        size = (max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs))
        print(f"[{path.name}] verts={len(self.verts)} faces={len(self.faces)} "
              f"size=({size[0]:.2f} x {size[1]:.2f} x {size[2]:.2f})")


def build_bed():
    m = MeshBuilder("Bed")
    # 4 postes dos cantos (cabeceira em -Z com 0.80 m de altura, peseira em +Z com 0.50 m)
    post = 0.08
    for sx in (-1, 1):
        x0 = -0.48 if sx < 0 else 0.48 - post
        x1 = x0 + post
        m.add_box("Wood_Dark", x0, 0.0, -0.93, x1, 0.80, -0.93 + post)
        m.add_box("Wood_Dark", x0, 0.0, 0.93 - post, x1, 0.50, 0.93)

    # Longarinas laterais e estrado
    m.add_box("Wood", -0.46, 0.18, -0.86, -0.40, 0.30, 0.86)
    m.add_box("Wood", 0.40, 0.18, -0.86, 0.46, 0.30, 0.86)
    m.add_box("Wood", -0.42, 0.18, -0.87, 0.42, 0.30, 0.87)

    # Tábuas da cabeceira (-Z) e peseira (+Z)
    m.add_box("Wood_Medium", -0.42, 0.36, -0.91, 0.42, 0.54, -0.87)
    m.add_box("Wood_Warm", -0.42, 0.57, -0.91, 0.42, 0.74, -0.87)
    m.add_box("Wood_Medium", -0.42, 0.33, 0.87, 0.42, 0.46, 0.91)

    # Colchão de linho claro + manta bordô cobrindo os 2/3 inferiores + travesseiro
    m.add_box("Fabric_Cream", -0.41, 0.30, -0.85, 0.41, 0.41, 0.85)
    m.add_box("Fabric_Red", -0.425, 0.31, -0.28, 0.425, 0.43, 0.86)
    # Travesseiro chanfrado perto da cabeceira
    m.add_box("Fabric_Cream", -0.28, 0.41, -0.78, 0.28, 0.49, -0.48)
    m.save(INTERIOR_DIR / "Bed.obj")


def build_table():
    m = MeshBuilder("Table")
    # 4 pernas firmes
    leg = 0.075
    for sx in (-1, 1):
        for sz in (-1, 1):
            cx = sx * 0.34
            cz = sz * 0.48
            m.add_box("Wood_Dark", cx - leg * 0.5, 0.0, cz - leg * 0.5,
                      cx + leg * 0.5, 0.71, cz + leg * 0.5)

    # Saia estrutural sob o tampo
    m.add_box("Wood", -0.35, 0.62, -0.49, 0.35, 0.71, -0.44)
    m.add_box("Wood", -0.35, 0.62, 0.44, 0.35, 0.71, 0.49)
    m.add_box("Wood", -0.36, 0.62, -0.45, -0.31, 0.71, 0.45)
    m.add_box("Wood", 0.31, 0.62, -0.45, 0.36, 0.71, 0.45)

    # Tampo dividido em 4 tábuas low-poly (altura total 0.76 m)
    planks = ["Wood_Medium", "Wood_Warm", "Wood_Medium", "Wood_Warm"]
    x_start, x_end = -0.43, 0.43
    dx = (x_end - x_start) / len(planks)
    for i, mtl in enumerate(planks):
        xa = x_start + i * dx + 0.003
        xb = x_start + (i + 1) * dx - 0.003
        m.add_box(mtl, xa, 0.71, -0.58, xb, 0.76, 0.58)
    m.save(INTERIOR_DIR / "Table.obj")


def build_chair():
    m = MeshBuilder("Chair")
    leg = 0.05
    # Pernas dianteiras (+Z) até o assento e traseiras (-Z) subindo até o encosto (0.86 m)
    for sx in (-1, 1):
        cx = sx * 0.175
        m.add_box("Wood_Dark", cx - leg * 0.5, 0.0, 0.175 - leg * 0.5,
                  cx + leg * 0.5, 0.43, 0.175 + leg * 0.5)
        m.add_box("Wood_Dark", cx - leg * 0.5, 0.0, -0.175 - leg * 0.5,
                  cx + leg * 0.5, 0.86, -0.175 + leg * 0.5)

    # Travessas de reforço e assento
    m.add_box("Wood", -0.18, 0.18, -0.18, -0.14, 0.22, 0.18)
    m.add_box("Wood", 0.14, 0.18, -0.18, 0.18, 0.22, 0.18)
    m.add_box("Wood_Medium", -0.22, 0.42, -0.21, 0.22, 0.46, 0.22)

    # Ripas horizontais do encosto
    m.add_box("Wood_Warm", -0.16, 0.56, -0.195, 0.16, 0.65, -0.155)
    m.add_box("Wood_Medium", -0.16, 0.71, -0.195, 0.16, 0.81, -0.155)
    m.save(INTERIOR_DIR / "Chair.obj")


def build_rug():
    m = MeshBuilder("Rug")
    # Tapete fino em camadas (altura máxima 0.018 m < kStepOverHeight = 0.70 m -> sem colisão)
    m.add_box("Fabric_Red", -0.65, 0.000, -0.80, 0.65, 0.010, 0.80, omit_bottom=True)
    m.add_box("Fabric_Cream", -0.53, 0.010, -0.68, 0.53, 0.014, 0.68, omit_bottom=True)
    m.add_box("Fabric_Red", -0.43, 0.014, -0.58, 0.43, 0.017, 0.58, omit_bottom=True)
    # Losango central decorativo
    y_d = 0.0185
    m.add_poly("Fabric_Cream", [(0.0, y_d, 0.30), (0.22, y_d, 0.0), (0.0, y_d, -0.30), (-0.22, y_d, 0.0)])
    m.save(INTERIOR_DIR / "Rug.obj")


def build_trough():
    m = MeshBuilder("Trough")
    # Suportes laterais robustos (0.72 m de altura -> gera colisão limpa no celeiro)
    for sx in (-1, 1):
        cx = sx * 0.71
        m.add_box("Wood_Dark", cx - 0.04, 0.0, -0.29, cx + 0.04, 0.72, -0.21)
        m.add_box("Wood_Dark", cx - 0.04, 0.0, 0.21, cx + 0.04, 0.72, 0.29)
        m.add_box("Wood", cx - 0.035, 0.16, -0.22, cx + 0.035, 0.44, 0.22)

    # Calha de madeira do cocho
    m.add_box("Wood", -0.68, 0.18, -0.24, 0.68, 0.24, 0.24)
    m.add_box("Wood_Medium", -0.68, 0.24, -0.28, 0.68, 0.58, -0.21)
    m.add_box("Wood_Medium", -0.68, 0.24, 0.21, 0.68, 0.58, 0.28)

    # Feno volumoso low-poly acomodado dentro do cocho
    m.add_box("Hay_Fill", -0.66, 0.44, -0.21, 0.66, 0.55, 0.21, omit_bottom=True)
    m.add_box("Hay_Fill", -0.52, 0.55, -0.15, 0.50, 0.62, 0.15, omit_bottom=True)
    m.save(INTERIOR_DIR / "Trough.obj")


def build_millstone():
    m = MeshBuilder("Millstone")
    # Base cilíndrica facetada de alvenaria de pedra (10 lados) + cinta de madeira
    m.add_frustum_ring("Stone_Base", 0.0, 0.38, 0.58, 0.58, 0.55, 0.55,
                       sides=10, cap_top=True, cap_bottom=False)
    m.add_frustum_ring("Wood_Dark", 0.36, 0.43, 0.565, 0.565, 0.565, 0.565,
                       sides=10, cap_top=True, cap_bottom=True)
    # Mó superior de pedra clara chanfrada
    m.add_frustum_ring("Stone_Mill", 0.43, 0.62, 0.49, 0.49, 0.49, 0.49,
                       sides=10, cap_top=False, cap_bottom=False)
    m.add_frustum_ring("Stone_Mill", 0.62, 0.66, 0.49, 0.49, 0.42, 0.42,
                       sides=10, cap_top=True, cap_bottom=False)
    # Eixo vertical central de madeira (altura total 0.96 m >= kStepOverHeight)
    m.add_frustum_ring("Wood_Dark", 0.66, 0.96, 0.085, 0.085, 0.075, 0.075,
                       sides=8, cap_top=True, cap_bottom=False)
    m.save(INTERIOR_DIR / "Millstone.obj")


def build_grain_sack():
    m = MeshBuilder("GrainSack")
    # Corpo abaulado do saco de estopa (8 lados), gargalo amarrado e boca aberta no topo
    m.add_frustum_ring("Burlap", 0.0, 0.16, 0.19, 0.16, 0.24, 0.20,
                       sides=8, cap_bottom=True, phase=0.2)
    m.add_frustum_ring("Burlap", 0.16, 0.36, 0.24, 0.20, 0.21, 0.17,
                       sides=8, phase=0.2)
    m.add_frustum_ring("Burlap", 0.36, 0.47, 0.21, 0.17, 0.095, 0.085,
                       sides=8, phase=0.2)
    # Corda amarrando o gargalo
    m.add_frustum_ring("Burlap_Tie", 0.46, 0.50, 0.108, 0.098, 0.108, 0.098,
                       sides=8, cap_top=True, cap_bottom=True, phase=0.2)
    # Topo franzido do saco
    m.add_frustum_ring("Burlap", 0.50, 0.60, 0.09, 0.08, 0.145, 0.125,
                       sides=8, cap_top=True, phase=0.2)
    m.save(INTERIOR_DIR / "GrainSack.obj")


def build_lantern():
    m = MeshBuilder("Lantern")
    # Origem y = 0.0 encosta no teto; o lampião desce até y = -0.42 m
    # (altura 0.42 m < kStepOverHeight = 0.70 m -> não gera obstáculo no chão).
    # Base de fixação e haste/corrente no teto
    m.add_frustum_ring("Iron", -0.025, 0.0, 0.07, 0.07, 0.08, 0.08,
                       sides=6, cap_bottom=True)
    m.add_frustum_ring("Iron", -0.15, -0.025, 0.018, 0.018, 0.018, 0.018,
                       sides=6)
    # Chapéu metálico superior com refletor interno claro voltado para baixo (-Y)
    m.add_frustum_ring("Iron", -0.22, -0.15, 0.15, 0.15, 0.04, 0.04,
                       sides=6, cap_top=True, cap_bottom=True, bottom_mtl="Lantern_Glow")
    # Cristal/vidro âmbar afunilado para baixo: ambas as faixas têm inclinação
    # suficiente para receber luz direta da Point Light posicionada em y = -0.54 m.
    m.add_frustum_ring("Lantern_Glow", -0.31, -0.22, 0.088, 0.088, 0.135, 0.135,
                       sides=6)
    m.add_frustum_ring("Lantern_Glow", -0.39, -0.31, 0.032, 0.032, 0.088, 0.088,
                       sides=6, cap_bottom=True)
    # Ponteira inferior de ferro
    m.add_frustum_ring("Iron", -0.42, -0.39, 0.012, 0.012, 0.048, 0.048,
                       sides=6, cap_top=True, cap_bottom=True)
    m.save(INTERIOR_DIR / "Lantern.obj")


def main():
    INTERIOR_DIR.mkdir(parents=True, exist_ok=True)
    write_mtl(INTERIOR_DIR / MTL_NAME)
    build_bed()
    build_table()
    build_chair()
    build_rug()
    build_trough()
    build_millstone()
    build_grain_sack()
    build_lantern()


if __name__ == "__main__":
    main()
