# Monta a letra de ícones do Linux e do Mac com desenhos do Phosphor (MIT), nos mesmos códigos que o app já usa.
# Uso: python gera.py <pasta dist/defs do @phosphor-icons/react> ../icones.ttf   (precisa do fonttools)
import re, sys
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.svgLib.path import parse_path
MAPA = """E706 Sun|E708 Moon|E70D CaretDown|E70E CaretUp|E70F PencilSimple|E710 Plus|E711 X|E712 DotsThree:bold|E713 GearSix|E714 VideoCamera|E716 Users|E71A Stop|E71B LinkSimpleHorizontal|E71C Funnel
E71E MagnifyingGlass|E720 Microphone|E721 MagnifyingGlass|E724 PaperPlaneRight|E72B ArrowLeft|E72C ArrowClockwise|E72E Lock|E734 Star|E735 Star:fill|E737 AppWindow|E738 Minus|E73E Check|E73F ArrowsInSimple|E740 ArrowsOutSimple
E74D Trash|E74E FloppyDisk|E74F SpeakerX|E750 Backspace|E751 ArrowElbowDownLeft|E752 ArrowFatUp|E759 ArrowsOutCardinal|E75F DotsNine:bold|E765 Keyboard|E767 SpeakerHigh|E768 Play|E769 Pause|E76B CaretLeft|E76C CaretRight
E774 Globe|E776 PersonArmsSpread|E77B User|E785 LockOpen|E790 Palette|E7A7 ArrowUUpLeft|E7A8 Crop|E7AC FilmSlate|E7B3 Eye|E7B8 Gift|E7C1 Flag|E7C8 Record:fill|E7C9 Cursor|E7F4 Monitor
E7F5 SpeakerHifi|E7F6 Headphones|E7FC GameController|E7FD ArrowLineRight|E80F House|E895 FlipHorizontal|E896 DownloadSimple|E898 UploadSimple|E89F SquareSplitHorizontal|E8A3 MagnifyingGlassPlus|E8A7 ArrowSquareOut|E8A9 SquaresFour|E8AB ArrowsLeftRight|E8B2 FilmStrip
E8B7 Folder|E8B9 Image|E8BB X|E8BD ChatCircleText|E8C6 Scissors|E8C7 CreditCard|E8C8 Copy|E8D2 TextAa|E8D6 MusicNotes|E8E9 ArrowFatLineUp|E8EA DeviceMobile|E8F2 ChatsCircle|E90D SidebarSimple|E916 Timer
E921 Minus|E922 Square|E923 CopySimple|E92C ArrowsInSimple|E93E Broadcast|E945 Lightning|E992 SpeakerNone|E99A Robot|E9A6 FrameCorners|E9D2 ChartLine|E9D9 Pulse|E9E9 SlidersHorizontal|EA18 Shield|EA86 PuzzlePiece
EB51 Heart|ED1A EyeSlash|F781 MicrophoneSlash"""
EM = 2048
GRANDES = "E921 E922 E923 E8BB E92C"  # os botões da janela ocupam a letra inteira
nomes, tab, glifos = [".notdef"], {}, {}
vazio = TTGlyphPen(None); glifos[".notdef"] = vazio.glyph()
for p in MAPA.replace("\n", "|").split("|"):
	cod, nome = p.split(" "); nome, _, peso = nome.partition(":")
	t = open(f"{sys.argv[1]}/{nome}.es.js", encoding="utf-8").read()
	t = t[t.index(f'"{peso or "regular"}"'):]
	fim = re.search(r'\n  \[\n', t); t = t[:fim.start()] if fim else t
	ds = re.findall(r'\bd: "([^"]+)"', t); assert ds, nome
	assert "circle" not in t and "opacity" not in t, nome
	pen = TTGlyphPen(None); k = EM / 256 * (1.35 if cod in GRANDES else 1); m = EM * (1 - k * 256 / EM) / 2
	for d in ds: parse_path(d, TransformPen(Cu2QuPen(pen, .8), (k, 0, 0, -k, m, EM - m)))
	g = "u" + cod; nomes.append(g); tab[int(cod, 16)] = g; glifos[g] = pen.glyph()
fb = FontBuilder(EM, isTTF=True)
fb.setupGlyphOrder(nomes); fb.setupCharacterMap(tab); fb.setupGlyf(glifos)
fb.setupHorizontalMetrics({n: (EM, getattr(glifos[n], "xMin", 0) if n != ".notdef" else 0) for n in nomes})
fb.setupHorizontalHeader(ascent=EM, descent=0)
fb.setupNameTable(dict(familyName="Belero Icones", styleName="Regular", copyright="Desenhos: Phosphor Icons, (c) 2020 Phosphor Icons, licenca MIT"))
fb.setupOS2(sTypoAscender=EM, sTypoDescender=0, sTypoLineGap=0, usWinAscent=EM, usWinDescent=0)
fb.setupPost(); fb.save(sys.argv[2]); print(len(tab), "ícones")
