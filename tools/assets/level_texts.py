#!/usr/bin/env python3
"""Writes <outdir>/texts.txt: the text fields of Red Ball's levels, with the layout the SWF gives them (box, size,
colour, alignment) and their text in Portuguese, English and Spanish. The engine draws those itself instead of the
baked image; a language with no text here shows the original image (the SWF's English).

usage: level_texts.py <swf.xml from JPEXS -swf2xml> <outdir>
"""
import re, sys, os

# id: (pt, en or None for the original image, es). "\n" breaks lines; "{jump}" is the jump buttons the settings
# give ("A or Up"). Keyboard hints become the controller's buttons in every language.
T = {
    398: ("Fase 1: Mover e pular", None, "Nivel 1: Moverse y saltar"),
    390: ("Use o analógico ou o direcional para mover", "Use the stick or the D-pad to move",
          "Usa el stick o la cruceta para moverte"),
    391: ("Aperte {jump} para pular", "Press {jump} to jump", "Pulsa {jump} para saltar"),
    392: ("Este é o objetivo da fase", None, "Este es el objetivo del nivel"),
    351: ("Fase 2: Bola divertida", None, "Nivel 2: Pelota divertida"),
    352: ("Espere a plataforma\nmóvel", None, "Espera la plataforma\nmóvil"),
    353: ("X: reiniciar\nSTART: pausar\nBACK: sair", "X: restart\nSTART: pause\nBACK: quit",
          "X: reiniciar\nSTART: pausa\nBACK: salir"),
    354: ("Ponto de controle", None, "Punto de control"),
    573: ("Fase 3: Elevadores e espinhos", None, "Nivel 3: Ascensores y espinas"),
    574: ("Perigo!", None, "¡Peligro!"),
    558: ("Fase 4: Machados", None, "Nivel 4: Hachas"),
    560: ("Machados! =)", None, "¡Hachas! =)"),
    97: ("Fase 5: Pule!", None, "Nivel 5: ¡Salta!"),
    432: ("Fase 6: Trampolins", None, "Nivel 6: Trampolines"),
    286: ("Fase 7: Ponte de caixas", None, "Nivel 7: Puente de cajas"),
    388: ("Fase 8: Carro", None, "Nivel 8: Coche"),
    247: ("Fase 9: Ninja na ponte", None, "Nivel 9: Ninja en el puente"),
    204: ("Fase 10: Red Ball na bola", None, "Nivel 10: Red Ball sobre la pelota"),
    80: ("Fase 11: Trem", None, "Nivel 11: Tren"),
    86: ("Chegue ao primeiro vagão!", None, "¡Llega al primer vagón!"),
    160: ("Fase 12: Ladeira escorregadia", None, "Nivel 12: Pendiente resbaladiza"),
    123: ("Aperte o botão para destruir a parede", None, "Pulsa el botón para destruir la pared"),
    576: ("Fase 13: Pakman", None, "Nivel 13: Pakman"),
    494: ("Fase 14: Catapulta", None, "Nivel 14: Catapulta"),
    435: ("Fase 15: Assalto à loja", None, "Nivel 15: Robo en la tienda"),
    288: ("Fase 16: Atalho", None, "Nivel 16: Atajo"),
    475: ("Fase 17: O Rei", None, "Nivel 17: El Rey"),
    124: ("Aperte X para reiniciar", "Press X to restart", "Pulsa X para reiniciar"),
    492: ("Aperte X para reiniciar", "Press X to restart", "Pulsa X para reiniciar"),
    535: ("Aperte X para reiniciar", "Press X to restart", "Pulsa X para reiniciar"),
    323: ("Caminho errado!", None, "¡Camino equivocado!"),
    # the sponsor's "Want to play more games? Visit King.com!" at the end of level 17: a site this edition has
    # nothing to do with, so it shows in no language
    491: ("", "", ""),
}

# Fields wrap as in the original, but for the level titles: one line there, they stay one line however long the
# translation (their boxes were sized to the English).
TITLES = {398, 351, 573, 558, 97, 432, 286, 388, 247, 204, 80, 160, 576, 494, 435, 288, 475}

xml = open(sys.argv[1], encoding='utf-8').read()
out = []
for m in re.finditer(r'<item type="DefineEditTextTag"([^>]*)>(.*?)</item>', xml, re.S):
    attrs, body = m.group(1), m.group(2)
    cid = int(re.search(r'characterID="(\d+)"', attrs).group(1))
    if cid not in T:
        continue
    a = lambda k: re.search(k + r'="([^"]*)"', attrs).group(1)
    b = re.search(r'<bounds[^>]*Xmax="(-?\d+)" Xmin="(-?\d+)" Ymax="(-?\d+)" Ymin="(-?\d+)"', body)
    c = re.search(r'<textColor[^>]*blue="(\d+)" green="(\d+)" red="(\d+)"', body)
    xmax, xmin, ymax, ymin = (int(v) / 20 for v in b.groups())
    rgb = '%02x%02x%02x' % (int(c.group(3)), int(c.group(2)), int(c.group(1)))
    out.append('TEXT %d %s %g %g %g %g %g %g %s %d' % (cid, a('align'), int(a('fontHeight')) / 20,
               int(a('leading')) / 20, xmin, ymin, xmax, ymax, rgb, 1 if a('wordWrap') == 'true' and cid not in TITLES else 0))
    for lang, text in zip(('pt', 'en', 'es'), T[cid]):
        if text is not None:
            out.append('%s %s' % (lang, text.replace('\n', '\\n')))
missing = set(T) - {int(l.split()[1]) for l in out if l.startswith('TEXT')}
if missing:
    sys.exit('no text field %s in the SWF' % sorted(missing))
os.makedirs(sys.argv[2], exist_ok=True)
open(os.path.join(sys.argv[2], 'texts.txt'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('%d text fields' % len(T))
