Maintainer scripts (not needed to build the APK):
- gen_ui.py       pixel-art touch-control atlas  -> data/images/z3t/ui.png + cpp/assets/ui_atlas.h
- gen_arabic.py   Arabic pixel glyph atlas + shaping tables -> data/images/texte/font_ar.png + cpp/assets/arabic_data.h
- extract_keys.py / make_work.py / build_dict.py   rebuild data/lang/ar.txt from translation/tr/*.txt (+ translation/ar_ui.txt)
They were run from the original working folder (paths inside are absolute); adjust the paths before re-running.
build_host.sh builds a Linux smoke-test binary.
