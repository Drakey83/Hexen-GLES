#!/bin/bash
# the setup program, out/setup/HexenGLES-Setup.exe (Git Bash on Windows, Python 3.12 with PyInstaller, numpy and Pillow)
cd "$(dirname "$0")/../.."; PY=${PY:-python}; T=tools; S=src/hhexen-master; R=$(pwd -W); mkdir -p out/setup; cp wm/hexengles.ico out/setup/icon.ico
M="fetch songs build levels_to_ppc kokak_fmt kokak_to_ppc pvr3 repack_sprites make_textures pvrtc xarp_to_ppc xarp ded mesh_cut thin_models"
nice $PY -m PyInstaller --noconfirm --clean --onefile --windowed --log-level WARN --name HexenGLES-Setup --distpath out/setup --workpath out/setup/work --specpath out/setup \
 --paths "$R/tools" --paths "$R/tools/pvrtc" --paths "$R/tools/setup" $(for m in $M; do echo --hidden-import $m; done) \
 --add-data "$R/tools/xarp_to_ppc.py;." --add-data "$R/tools/mesh_cut.py;." --add-data "$R/tools/xarp.py;." \
 --add-data "$R/$S/base/info.c;src/base" --add-data "$R/$S/include/info.h;src/include" --icon "$R/wm/hexengles.ico" --add-data "$R/out/setup/icon.ico;." \
 $(for m in matplotlib scipy pandas IPython pytest setuptools PIL.AvifImagePlugin PIL.WebPImagePlugin PIL.ImageQt PIL.ImageCms; do echo --exclude-module $m; done) tools/setup/HexenGLES-Setup.py
ls -la out/setup/HexenGLES-Setup.exe
