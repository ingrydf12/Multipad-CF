from pathlib import Path
import numpy as np
import trimesh

# Cria um micro-assento plano de 0,4 mm (2 camadas de 0,20 mm) no ponto mais baixo
# da base curva para evitar que a peça solte da mesa durante a impressão.
ACHATAR_BASE_BOTTOM_MM = 0.4


def localizar_arquivo(nome_arquivo: str, pasta_projeto: Path) -> Path:
    caminho = next(pasta_projeto.rglob(nome_arquivo), None)
    if not caminho:
        caminho = next((Path.home() / "Downloads").rglob(nome_arquivo), None)
    if not caminho:
        raise FileNotFoundError(
            f"Arquivo '{nome_arquivo}' não encontrado em '{pasta_projeto}' nem em Downloads."
        )
    return caminho


def reparar_malha(mesh: trimesh.Trimesh) -> trimesh.Trimesh:
    mesh.update_faces(mesh.nondegenerate_faces())
    mesh.merge_vertices()
    mesh.remove_unreferenced_vertices()
    trimesh.repair.fix_winding(mesh)
    trimesh.repair.fix_inversion(mesh)
    trimesh.repair.fix_normals(mesh)
    return mesh


def main():
    script_dir = Path(__file__).resolve().parent
    projeto_dir = script_dir.parent  # ...\Multipad-CF
    saida_dir = script_dir / "pronto_para_impressao"
    saida_dir.mkdir(exist_ok=True)

    top = reparar_malha(trimesh.load(localizar_arquivo("multipad_top.stl", projeto_dir), force="mesh"))
    bottom = reparar_malha(trimesh.load(localizar_arquivo("multipad_bottom.stl", projeto_dir), force="mesh"))

    # Usa o centro X/Y da base como referência única para manter o encaixe original dos pinos
    centro_xy_comum = (bottom.bounds[0][:2] + bottom.bounds[1][:2]) / 2.0

    # Alinha TOP na mesa (Z = 0) preservando a posição relativa ao BOTTOM
    top.apply_translation([-centro_xy_comum[0], -centro_xy_comum[1], -top.bounds[0][2]])

    # Alinha BOTTOM na mesa (Z = 0) e aplica o micro-assento plano na base curva
    bottom.apply_translation([-centro_xy_comum[0], -centro_xy_comum[1], -bottom.bounds[0][2]])
    if ACHATAR_BASE_BOTTOM_MM > 0:
        verts = bottom.vertices.copy()
        verts[verts[:, 2] < ACHATAR_BASE_BOTTOM_MM, 2] = ACHATAR_BASE_BOTTOM_MM
        bottom.vertices = verts
        bottom = reparar_malha(bottom)
        bottom.apply_translation([0.0, 0.0, -bottom.bounds[0][2]])

    top_out = saida_dir / "multipad_top_final.stl"
    bottom_out = saida_dir / "multipad_bottom_final.stl"

    top.export(top_out)
    bottom.export(bottom_out)

    print("Arquivos prontos para fatiar:")
    print(f"1. {top_out} | Dimensões: {np.round(top.extents, 2)} mm | Manifold: {top.is_watertight}")
    print(f"2. {bottom_out} | Dimensões: {np.round(bottom.extents, 2)} mm | Manifold: {bottom.is_watertight}")


if __name__ == "__main__":
    main()