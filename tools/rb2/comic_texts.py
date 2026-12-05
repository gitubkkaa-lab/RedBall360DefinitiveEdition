#!/usr/bin/env python3
"""Writes <outdir>/texts.txt for Red Ball 2: the comics' text fields (the narration boxes and the speech balloons),
in Portuguese, English and Spanish, drawn by the engine over the page in the comics' own font (GROBOLD, baked by
tools/assets/make_comic_font.py as <outdir>/textfont). English keeps the SWF's own words (the original image).

usage: comic_texts.py <swf.xml from JPEXS -swf2xml> <outdir>
"""
import re, sys, os

# id: (pt, en or None for the original image, es)
T = {
    # PreGameComics
    856: ("Um dia a Red Ball, Rei da Monarquia das Bolas, passeava pelo seu país com a sua coroa.", None,
          "Un día la Red Ball, Rey de la Monarquía de las Bolas, paseaba por su país con su corona."),
    852: ("Era um dia muito quente e a Red Ball estava muito feliz.", None,
          "Era un día muy caluroso y la Red Ball estaba muy feliz."),
    851: ("Ei! Que dia incrível!", None, "¡Eh! ¡Qué día tan genial!"),
    847: ("De repente, um vento forte veio do nada e pegou a Red Ball de surpresa...", None,
          "De repente, un fuerte viento salió de la nada y sorprendió a la Red Ball..."),
    838: ("A Red Ball ficou muito preocupada.", None, "La Red Ball se preocupó mucho."),
    839: ("Cadê a minha coroa? Como vão me tratar sem a minha coroa?", None,
          "¿Dónde está mi corona? ¿Cómo me tratarán sin mi corona?"),
    833: ("Ela começou a procurar, mas sem sucesso.", None, "Empezó a buscar, pero sin éxito."),
    834: ("Coroa? Alguém viu a minha coroa???", None, "¿Corona? ¿Alguien ha visto mi corona???"),
    828: ("Claramente ela precisa da sua ajuda... que comece a aventura!", None,
          "Está claro que necesita tu ayuda... ¡que empiece la aventura!"),
    829: ("EU PRECISO ACHAR A MINHA COROA!", None, "¡TENGO QUE ENCONTRAR MI CORONA!"),
    858: ("", "", ""),  # (our own hint says it: A turns the page)
    # AfterGameComics
    879: ("A Red Ball está muito feliz por achar a sua coroa.", None, "La Red Ball está muy feliz de encontrar su corona."),
    880: ("Ei! Obrigado pela ajuda!", None, "¡Eh! ¡Gracias por tu ayuda!"),
    875: ("Mas ela está triste por se despedir de você, e vai sentir falta da sua companhia.", None,
          "Pero está triste por despedirse de ti, y echará de menos tu compañía."),
    876: ("Vou ficar entediada sem você!", None, "¡Me aburriré sin ti!"),
    865: ("Mas... notícias de mais aventuras a animaram!", None, "Pero... ¡noticias de más aventuras la animaron!"),
    866: ("Quer jogar 5 fases bônus?", None, "¿Quieres jugar 5 niveles extra?"),
    882: ("", "", ""),
    # AfterBonusLevelsComics
    888: ("Obrigado por jogar!\nIsto não é o fim...", None, "¡Gracias por jugar!\nEsto no es el final..."),
    893: ("Em breve!", None, "¡Muy pronto!"),
}

xml = open(sys.argv[1], encoding='utf-8').read()
out = []
for m in re.finditer(r'<item type="DefineEditTextTag"([^>]*)>(.*?)</item>', xml, re.S):
    attrs, body = m.group(1), m.group(2)
    cid = int(re.search(r'characterID="(\d+)"', attrs).group(1))
    if cid not in T:
        continue
    a = lambda k: re.search(k + r'="([^"]*)"', attrs).group(1)
    b = re.search(r'<bounds[^>]*Xmax="(-?\d+)" Xmin="(-?\d+)" Ymax="(-?\d+)" Ymin="(-?\d+)"', body)
    xmax, xmin, ymax, ymin = (int(v) / 20 for v in b.groups())
    # html fields: alignment, size and colour are in the text's own <p><font>
    init = re.search(r'initialText="([^"]*)"', attrs)
    init = init.group(1) if init else ''
    init = init.replace('&lt;', '<').replace('&gt;', '>').replace('&quot;', '"').replace('&amp;', '&')
    align = {'left': 0, 'right': 1, 'center': 2}[re.search(r'align="(\w+)"', init).group(1)]
    size = float(re.search(r'size="([\d.]+)"', init).group(1))
    rgb = re.search(r'color="#([0-9a-fA-F]{6})"', init).group(1)
    out.append('TEXT %d %d %g %g %g %g %g %g %s %d %d' % (cid, align, size, int(a('leading')) / 20, xmin, ymin, xmax,
               ymax, rgb, 1 if a('wordWrap') == 'true' else 0, 1))
    for lang, text in zip(('pt', 'en', 'es'), T[cid]):
        if text is not None:
            out.append('%s %s' % (lang, text.replace('\n', '\\n')))
missing = set(T) - {int(l.split()[1]) for l in out if l.startswith('TEXT')}
if missing:
    sys.exit('no text field %s in the SWF' % sorted(missing))
os.makedirs(sys.argv[2], exist_ok=True)
open(os.path.join(sys.argv[2], 'texts.txt'), 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('%d text fields' % len(T))
