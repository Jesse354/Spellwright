import json
import math
import os
from PIL import Image, ImageDraw, ImageFont

UI_DIR = "/workspace/spellwright/ui"
ICON_DIR = os.path.join(UI_DIR, "icons")
os.makedirs(ICON_DIR, exist_ok=True)

SILVER = (224, 230, 240, 255)
SILVER_DIM = (142, 152, 168, 255)
GOLD = (218, 178, 92, 255)
DARK = (16, 20, 28, 255)
FIRE = (238, 114, 58, 255)
FIRE_CORE = (255, 214, 120, 255)
SHOCK = (106, 190, 255, 255)
SHOCK_CORE = (225, 246, 255, 255)
FROST = (142, 232, 255, 255)
RESTO = (238, 218, 132, 255)
ALTER = (126, 208, 162, 255)

def make_canvas():
    # Draw at 256x256 and downsample 2x LANCZOS for crisp SkyUI vector edges
    return Image.new("RGBA", (256, 256), (0, 0, 0, 0))

def finish_icon(im, name):
    out = im.resize((128, 128), Image.LANCZOS)
    out.save(os.path.join(ICON_DIR, name))
    return out

def draw_diamond_frame(d, accent=SILVER_DIM):
    pts = [(128, 14), (242, 128), (128, 242), (14, 128)]
    d.polygon(pts, fill=(14, 18, 26, 180), outline=accent)
    # Inner filigree line
    pts2 = [(128, 26), (230, 128), (128, 230), (26, 128)]
    d.line(pts2 + [pts2[0]], fill=accent, width=4)
    for px, py in pts:
        d.ellipse((px-6, py-6, px+6, py+6), fill=GOLD)

def gen_icons():
    icons = {}

    # 1. Fire (Flames / Firebolt)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, FIRE)
    d.polygon([(128, 44), (176, 118), (168, 184), (128, 206), (88, 184), (80, 118)], fill=FIRE)
    d.polygon([(128, 86), (156, 136), (148, 184), (128, 198), (108, 184), (100, 136)], fill=FIRE_CORE)
    d.polygon([(128, 126), (140, 162), (128, 188), (116, 162)], fill=SILVER)
    icons["icon_fire"] = finish_icon(im, "icon_fire.png")

    # 2. Shock (Sparks / Lightning)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, SHOCK)
    bolt = [(154, 42), (96, 128), (132, 128), (102, 214), (168, 116), (130, 116)]
    d.polygon(bolt, fill=SHOCK)
    d.line([(146, 56), (110, 122), (142, 122), (114, 198)], fill=SHOCK_CORE, width=6)
    icons["icon_shock"] = finish_icon(im, "icon_shock.png")

    # 3. Frost (Frostbite)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, FROST)
    for ang in range(0, 180, 60):
        rad = math.radians(ang)
        x1, y1 = 128 + math.cos(rad) * 74, 128 + math.sin(rad) * 74
        x2, y2 = 128 - math.cos(rad) * 74, 128 - math.sin(rad) * 74
        d.line((x1, y1, x2, y2), fill=FROST, width=10)
        for sign in (1, -1):
            bx, by = 128 + sign * math.cos(rad) * 46, 128 + sign * math.sin(rad) * 46
            for da in (-45, 45):
                ar = math.radians(ang + da)
                d.line((bx, by, bx + sign * math.cos(ar) * 22, by + sign * math.sin(ar) * 22), fill=SILVER, width=6)
    d.polygon([(128, 108), (148, 128), (128, 148), (108, 128)], fill=SILVER)
    icons["icon_frost"] = finish_icon(im, "icon_frost.png")

    # 4. Restoration (Healing)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, RESTO)
    d.ellipse((68, 68, 188, 188), outline=RESTO, width=10)
    d.polygon([(128, 52), (144, 112), (204, 128), (144, 144), (128, 204), (112, 144), (52, 128), (112, 112)], fill=RESTO)
    d.ellipse((112, 112, 144, 144), fill=SILVER)
    icons["icon_restoration"] = finish_icon(im, "icon_restoration.png")

    # 5. Alteration (Oakflesh / Ward)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, ALTER)
    d.polygon([(74, 66), (182, 66), (182, 142), (128, 206), (74, 142)], fill=(28, 48, 40, 255), outline=ALTER)
    d.line([(74, 66), (182, 66), (182, 142), (128, 206), (74, 142), (74, 66)], fill=ALTER, width=10)
    d.line([(128, 78), (128, 192)], fill=GOLD, width=8)
    d.line([(92, 122), (164, 122)], fill=GOLD, width=8)
    icons["icon_alteration"] = finish_icon(im, "icon_alteration.png")

    # 6. Layered Dual-Element Combo (Flames + Sparks!)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, GOLD)
    # Left fire arc + right shock bolt intertwined
    d.polygon([(104, 58), (138, 116), (128, 184), (96, 196), (70, 166), (76, 112)], fill=FIRE)
    d.polygon([(104, 96), (122, 138), (104, 180), (88, 148)], fill=FIRE_CORE)
    d.polygon([(176, 54), (128, 126), (156, 126), (132, 204), (188, 116), (158, 116)], fill=SHOCK)
    # Gold ring binding them
    d.ellipse((98, 98, 158, 158), outline=GOLD, width=8)
    icons["icon_layered_combo"] = finish_icon(im, "icon_layered_combo.png")

    # 7. Delivery: Concentration (continuous stream)
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, SILVER)
    d.ellipse((54, 104, 102, 152), fill=GOLD, outline=SILVER)
    for dy in (-22, 0, 22):
        d.line((102, 128, 204, 128 + dy), fill=SILVER if dy == 0 else SILVER_DIM, width=8 if dy == 0 else 5)
    d.polygon([(204, 128), (182, 112), (182, 144)], fill=GOLD)
    icons["icon_delivery_concentration"] = finish_icon(im, "icon_delivery_concentration.png")

    # 8. Delivery: Aimed Projectile
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, SILVER)
    d.polygon([(62, 128), (160, 96), (198, 128), (160, 160)], fill=SILVER)
    d.ellipse((140, 106, 184, 150), fill=GOLD)
    d.line((54, 104, 104, 104), fill=SILVER_DIM, width=5)
    d.line((46, 152, 96, 152), fill=SILVER_DIM, width=5)
    icons["icon_delivery_projectile"] = finish_icon(im, "icon_delivery_projectile.png")

    # 9. Delivery: Self
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, SILVER)
    d.ellipse((104, 66, 152, 114), fill=SILVER)
    d.pieslice((76, 122, 180, 218), 180, 360, fill=SILVER)
    d.arc((54, 54, 202, 202), 200, 340, fill=GOLD, width=8)
    icons["icon_delivery_self"] = finish_icon(im, "icon_delivery_self.png")

    # 10. Spellwright Altar / Emblem
    im = make_canvas(); d = ImageDraw.Draw(im)
    draw_diamond_frame(d, GOLD)
    # Runic pedestal + floating arcane quill/crystal
    d.polygon([(72, 184), (184, 184), (168, 142), (88, 142)], fill=SILVER_DIM)
    d.rectangle((62, 184, 194, 200), fill=SILVER)
    d.polygon([(128, 50), (156, 98), (128, 134), (100, 98)], fill=SHOCK)
    d.polygon([(128, 66), (144, 98), (128, 120), (112, 98)], fill=SHOCK_CORE)
    d.arc((80, 82, 176, 136), 0, 360, fill=GOLD, width=5)
    icons["icon_altar"] = finish_icon(im, "icon_altar.png")

    manifest = {
        "style": "SkyUI_Nordic_Monochrome_Elemental",
        "size": 128,
        "icons": {k: f"ui/icons/{k}.png" for k in icons.keys()}
    }
    with open(os.path.join(ICON_DIR, "icons_manifest.json"), "w") as fp:
        json.dump(manifest, fp, indent=2)
    return icons

def gen_ui_mockup(icons):
    # Sleek 1280x760 SkyUI-styled Spellwright Crafting Menu preview + icon showcase
    W, H = 1280, 760
    img = Image.new("RGBA", (W, H), (11, 14, 20, 255))
    d = ImageDraw.Draw(img)

    # Subtle radial vignette / dark Nordic header
    d.rectangle((28, 24, W - 28, H - 150), fill=(15, 19, 28, 245), outline=(128, 138, 156, 255), width=2)
    d.line((44, 84, W - 44, 84), fill=(196, 162, 86, 255), width=2)

    # Header
    emblem = icons["icon_altar"].resize((48, 48), Image.LANCZOS)
    img.paste(emblem, (48, 30), emblem)
    d.text((108, 42), "SPELLWRIGHT  |  ARCANE SPELLCRAFTING FORGE  (SkyUI / Scaleform Spec v0.1)", fill=(240, 242, 248, 255))
    d.text((W - 280, 44), "MAGICKA: 240 / 240   |   DESTRUCTION 45", fill=(168, 180, 200, 255))

    # 3 Panes
    # Left Pane: Component Palette
    d.rectangle((44, 102, 390, 588), fill=(19, 24, 35, 255), outline=(92, 102, 120, 255), width=1)
    d.text((60, 116), "KNOWN COMPONENTS", fill=GOLD)
    d.line((56, 138, 378, 138), fill=(72, 80, 96, 255), width=1)
    items = [
        ("icon_fire", "Flames", "Destruction  |  Concentration  |  Primary", True),
        ("icon_shock", "Sparks", "Destruction  |  Concentration  |  Layered", True),
        ("icon_frost", "Frostbite", "Destruction  |  Concentration", False),
        ("icon_fire", "Firebolt", "Destruction  |  Aimed Projectile", False),
        ("icon_restoration", "Healing", "Restoration  |  Self", False),
        ("icon_alteration", "Oakflesh", "Alteration  |  Self", False),
    ]
    y = 152
    for ik, title, sub, active in items:
        bg = (36, 46, 66, 255) if active else (24, 30, 42, 255)
        bdr = GOLD if active else (58, 66, 82, 255)
        d.rectangle((58, y, 376, y + 60), fill=bg, outline=bdr, width=1)
        ic = icons[ik].resize((42, 42), Image.LANCZOS)
        img.paste(ic, (66, y + 9), ic)
        d.text((118, y + 12), title, fill=(244, 246, 250, 255))
        d.text((118, y + 32), sub, fill=(160, 172, 190, 255))
        y += 68

    # Center Pane: Spell Forge
    d.rectangle((408, 102, 916, 588), fill=(19, 24, 35, 255), outline=(92, 102, 120, 255), width=1)
    d.text((426, 116), "SPELL FORGE  (NATIVE SKSE DUAL-LAYER CAST)", fill=GOLD)
    d.line((422, 138, 902, 138), fill=(72, 80, 96, 255), width=1)

    # Name & Delivery
    d.rectangle((426, 152, 898, 194), fill=(26, 33, 46, 255), outline=(110, 122, 144, 255), width=1)
    d.text((440, 166), "NAME:  Tempest Flame", fill=(245, 247, 252, 255))
    d.text((710, 166), "DELIVERY:  Concentration", fill=SHOCK)

    # Primary Slot
    d.rectangle((426, 212, 898, 332), fill=(28, 30, 42, 255), outline=FIRE, width=1)
    img.paste(icons["icon_fire"].resize((48, 48), Image.LANCZOS), (440, 224), icons["icon_fire"].resize((48, 48), Image.LANCZOS))
    d.text((500, 228), "SLOT 1 (PRIMARY):  Flames", fill=FIRE_CORE)
    d.text((500, 250), "Magnitude: 14 pts/sec   |   Primary Hand VisualEffect", fill=(205, 212, 224, 255))
    # Slider bar
    d.rectangle((500, 284, 868, 296), fill=(16, 20, 28, 255), outline=(88, 96, 112, 255))
    d.rectangle((500, 284, 650, 296), fill=FIRE)

    # Secondary Layered Slot
    d.rectangle((426, 350, 898, 470), fill=(24, 32, 46, 255), outline=SHOCK, width=1)
    img.paste(icons["icon_shock"].resize((48, 48), Image.LANCZOS), (440, 362), icons["icon_shock"].resize((48, 48), Image.LANCZOS))
    d.text((500, 366), "SLOT 2 (LAYERED):  Sparks", fill=SHOCK_CORE)
    d.text((500, 388), "Magnitude: 10 pts/sec   |   Secondary Aim-Vector Projectile + Hand VFX", fill=(205, 212, 224, 255))
    d.rectangle((500, 422, 868, 434), fill=(16, 20, 28, 255), outline=(88, 96, 112, 255))
    d.rectangle((500, 422, 610, 434), fill=SHOCK)

    # Layered Combo Preview Strip
    d.rectangle((426, 490, 898, 568), fill=(22, 28, 38, 255), outline=GOLD, width=1)
    img.paste(icons["icon_layered_combo"].resize((54, 54), Image.LANCZOS), (440, 502), icons["icon_layered_combo"].resize((54, 54), Image.LANCZOS))
    d.text((506, 508), "LAYERED DUAL-VFX ACTIVE:  Fire Stream + Shock Arc", fill=GOLD)
    d.text((506, 532), "Hooked via SKSE cast event (no merged NIF required)", fill=(176, 186, 204, 255))

    # Right Pane: Arcane Summary & Forge Button
    d.rectangle((934, 102, W - 44, 588), fill=(19, 24, 35, 255), outline=(92, 102, 120, 255), width=1)
    d.text((952, 116), "ARCANE SUMMARY", fill=GOLD)
    d.line((948, 138, W - 58, 138), fill=(72, 80, 96, 255), width=1)
    stats = [
        ("School:", "Destruction", SILVER),
        ("Spell Tier:", "Apprentice (Req. 25)", ALTER),
        ("Magicka Cost:", "34 / sec", SHOCK),
        ("Dual-Layer Tax:", "+15% Synergy Cost", GOLD),
        ("Anti-Exploit:", "Passed (Clean)", ALTER),
    ]
    sy = 160
    for k, v, col in stats:
        d.text((954, sy), k, fill=(156, 166, 184, 255))
        d.text((954, sy + 20), v, fill=col)
        sy += 56

    # Craft Button
    d.rectangle((954, 468, W - 64, 518), fill=(48, 62, 88, 255), outline=GOLD, width=2)
    d.text((1008, 486), "[ E ]  FORGE & LEARN SPELL", fill=(252, 246, 224, 255))
    d.rectangle((954, 530, W - 64, 570), fill=(26, 30, 40, 255), outline=(96, 104, 120, 255), width=1)
    d.text((1026, 544), "[ TAB ]  CLOSE ALTAR", fill=(180, 188, 202, 255))

    # Bottom Icon Strip
    d.text((44, 622), "CUSTOM SKYUI ICON PACK  (128x128 PNG, ui/icons/)", fill=GOLD)
    order = [
        "icon_fire", "icon_shock", "icon_frost", "icon_restoration", "icon_alteration",
        "icon_layered_combo", "icon_delivery_concentration", "icon_delivery_projectile",
        "icon_delivery_self", "icon_altar"
    ]
    ix = 44
    for key in order:
        ic = icons[key].resize((82, 82), Image.LANCZOS)
        img.paste(ic, (ix, 646), ic)
        lbl = key.replace("icon_", "").replace("delivery_", "")[:11]
        d.text((ix + 6, 732), lbl, fill=(176, 184, 200, 255))
        ix += 120

    img.save(os.path.join(UI_DIR, "ui_mockup.png"))

if __name__ == "__main__":
    ic = gen_icons()
    gen_ui_mockup(ic)
    print("Generated Spellwright UI icons and mockup in", UI_DIR)
