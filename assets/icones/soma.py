# Acrescenta à letra de ícones os desenhos de novos.txt (código, nome no Phosphor e traço), sem precisar da pasta do Phosphor.
# Uso, depois do gera.py ou sozinho: python soma.py icones.ttf   (precisa do fonttools)
import os, sys
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.svgLib.path import parse_path
from fontTools.ttLib import TTFont
f = TTFont(sys.argv[1]); k = f["head"].unitsPerEm / 256
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "novos.txt"), encoding="utf-8"):
	cod, _, d = l.strip().split(" ", 2); g = "u" + cod
	pen = TTGlyphPen(None); parse_path(d, TransformPen(Cu2QuPen(pen, .8), (k, 0, 0, -k, 0, 256 * k)))
	if g not in f.getGlyphOrder(): f.setGlyphOrder(f.getGlyphOrder() + [g])
	f["glyf"][g] = n = pen.glyph(); n.recalcBounds(f["glyf"]); f["hmtx"][g] = (int(256 * k), n.xMin)
	for t in f["cmap"].tables: t.cmap[int(cod, 16)] = g
f.save(sys.argv[1]); print(len(f.getBestCmap()), "ícones")
