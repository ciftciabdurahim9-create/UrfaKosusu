"""URFA KOŞUSU karakter dışa aktarma betiği (Blender 4.x, bpy).

UYARI: Bu betik bu geliştirme ortamında ÇALIŞTIRILMADI (Blender yok).
Kullanım (Blender arka plan modu):
  blender -b runner.blend -P tools/blender/export_runner_glb.py -- assets/models/runner.glb

Beklenen sahne:
  - Tek bir Armature (kemikler) ve bu armature'a bağlı Mesh (Armature modifier).
  - Eylem (Action) adları: idle, run, jump, slide, swim  (kod bu adları arar).
  - Tüm mesh'ler: uygulanmış modifier yok (Apply), üçgenlenmiş veya quad (glTF dışa aktarma üçgenler).
  - Materyaller: Principled BSDF; Base Color, Metallic, Roughness doğru girilmiş olmalı.
  - Birim: 1 Blender birimi = 1 metre; karakter yaklaşık 2.1 birim boyunda, ayakları z=0'da.
Dışa aktarılan GLB: Y-up, TRS düğümler, LINEAR interpolasyon (oyun yalnızca bunları destekler).
"""
import sys

import bpy

argv = sys.argv
out_path = argv[argv.index("--") + 1] if "--" in argv else "runner.glb"

ACTIONS = ["idle", "run", "jump", "slide", "swim", "hit", "fall"]

# Yalnızca Armature ve bağlı mesh'leri seç
bpy.ops.object.select_all(action="DESELECT")
armatures = [o for o in bpy.data.objects if o.type == "ARMATURE"]
if not armatures:
    raise SystemExit("Armature bulunamadı")
arm = armatures[0]
arm.select_set(True)
for o in bpy.data.objects:
    if o.type == "MESH" and any(m.type == "ARMATURE" and m.object == arm for m in o.modifiers):
        o.select_set(True)
bpy.context.view_layer.objects.active = arm

# Eylemleri NLA ile dışa aktarılabilir hâle getir (her eylem ayrı klip olarak)
arm.animation_data_create()
missing = [a for a in ACTIONS if a not in bpy.data.actions]
if missing:
    print("UYARI: eksik runtime animasyonlari:", missing)
    print("Bu klipler oyunda yedek poz/animasyonla gosterilir; tam karakter icin yedi klibi de ekleyin.")
else:
    print("Runtime animasyonlari hazir:", ", ".join(ACTIONS))

bpy.ops.export_scene.gltf(
    filepath=out_path,
    export_format="GLB",
    use_selection=True,
    export_yup=True,
    export_apply=True,
    export_animations=True,
    export_animation_mode="ACTIONS",
    export_skins=True,
    export_materials="EXPORT",
    export_texcoords=True,
    export_normals=True,
    export_morph=False,
)
print("GLB yazildi:", out_path)
