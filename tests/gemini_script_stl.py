"""  
serve apenas como um atalho caso queira imprimir em 15–20 minutos uma fatia real da sua carcaça definitiva (com a curvatura exata e as paredes finais) 
para testar o encaixe entre a tampa superior e a base antes de gastar ~7 horas e ~90 g de filamento imprimindo o corpo inteiro.

Lembrando: os oficiais .stl estão na raiz (o multipad_top e multipad_bottom)
"""
from pathlib import Path
import trimesh

PROJETO_DIR = Path(__file__).resolve().parent.parent

top_path = next(PROJETO_DIR.rglob("multipad_top.stl"), None)
bottom_path = next(PROJETO_DIR.rglob("multipad_bottom.stl"), None)

if not top_path or not bottom_path:
    downloads = Path.home() / "Downloads"
    top_path = top_path or next(downloads.rglob("multipad_top.stl"), None)
    bottom_path = bottom_path or next(downloads.rglob("multipad_bottom.stl"), None)

if not top_path or not bottom_path:
    raise FileNotFoundError(
        f"STLs não encontrados em {PROJETO_DIR} nem em Downloads. "
        "Verifique o nome exato da extensão (.stl)."
    )

print(f"Carregando top de: {top_path}")
print(f"Carregando bottom de: {bottom_path}")

top = trimesh.load(top_path)
bottom = trimesh.load(bottom_path)

SAIDA_DIR = Path(__file__).resolve().parent

caixa_corte_top = trimesh.creation.box(bounds=[[20, 20, -1], [85, 75, 20]])
top.intersection(caixa_corte_top).export(SAIDA_DIR / "verificacao_recorte_top.stl")

caixa_corte_bottom = trimesh.creation.box(bounds=[[10, 10, -1], [70, 65, 25]])
bottom.intersection(caixa_corte_bottom).export(SAIDA_DIR / "verificacao_recorte_bottom.stl")

print(f"Recortes salvos em: {SAIDA_DIR}")