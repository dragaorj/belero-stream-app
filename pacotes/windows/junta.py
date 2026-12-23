# Junta o que vai dentro do instalador do Windows: o app, a Simone e só as peças do motor (OBS) que o app usa.
# Uso: python junta.py <pasta Release do app> <pasta do OBS> <pasta do Visual C++ (…/x64/Microsoft.VC143.CRT)> <pasta de saída, nova>
import pathlib, shutil, sys
app, obs, crt, sai = map(pathlib.Path, sys.argv[1:5]); raiz = pathlib.Path(__file__).resolve().parents[2]
if sai.exists(): sys.exit(f'{sai} já existe: escolha uma pasta nova')
def leva(de, para): para.parent.mkdir(parents=True, exist_ok=True); shutil.copyfile(de, para)
def pasta(de, para, fora=('.pdb', '.map')):
    for f in de.rglob('*'):
        if f.is_file() and f.suffix.lower() not in fora and 'virtualcam' not in f.name: # a câmera virtual pede administrador, e o app não usa
            leva(f, para / f.relative_to(de))
for n in ('BeleroStream.exe', 'obs-ffmpeg-mux.exe', 'obs-nvenc-test.exe', 'obs-amf-test.exe', 'obs-qsv-test.exe'): leva(app / n, sai / n)
pasta(app / 'simone', sai / 'simone')
M = sai / 'motor'
for n in '''obs obs-frontend-api libobs-d3d11 libobs-winrt w32-pthreads zlib avcodec-62 avdevice-62 avfilter-11 avformat-62 avutil-60
            swresample-6 swscale-9 libx264-164 librist srt libcurl Qt6Core Qt6Gui Qt6Widgets'''.split(): leva(obs / f'bin/64bit/{n}.dll', M / f'bin/64bit/{n}.dll')
for n in '''win-capture win-dshow win-wasapi obs-x264 obs-nvenc obs-qsv11 obs-ffmpeg obs-outputs rtmp-services obs-filters obs-text
            image-source obs-browser'''.split(): pasta(obs / 'core' / n, M / 'core' / n)
pasta(obs / 'data/libobs', M / 'data/libobs')
for n in ('msvcp140', 'msvcp140_1', 'msvcp140_2', 'vcruntime140', 'vcruntime140_1'): leva(crt / f'{n}.dll', sai / f'{n}.dll')
for n in ('LICENCAS.md', 'assets/GPL-2.0.txt', 'assets/GPL-3.0.txt', 'assets/OFL-1.1.txt', 'assets/licencas-terceiros.txt'): leva(raiz / n, sai / 'licencas' / pathlib.Path(n).name)
fs = [f for f in sai.rglob('*') if f.is_file()]; print(len(fs), 'arquivos,', sum(f.stat().st_size for f in fs) // 2**20, 'MB')
