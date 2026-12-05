import xml.etree.ElementTree as ET, json, sys, pickle
def load(path):
    root = ET.parse(path).getroot()
    tags = root.find('tags')
    chars = {}
    symbols = {}
    def mat(m):
        if m is None: return None
        a = float(m.get('scaleX', 1)) if m.get('hasScale')=='true' else 1.0
        d = float(m.get('scaleY', 1)) if m.get('hasScale')=='true' else 1.0
        b = float(m.get('rotateSkew0', 0)) if m.get('hasRotate')=='true' else 0.0
        c = float(m.get('rotateSkew1', 0)) if m.get('hasRotate')=='true' else 0.0
        return [a,b,c,d,float(m.get('translateX'))/20,float(m.get('translateY'))/20]
    def cxf(c):
        if c is None: return None
        r = {}
        for k in ['redMultTerm','greenMultTerm','blueMultTerm','alphaMultTerm','redAddTerm','greenAddTerm','blueAddTerm','alphaAddTerm']:
            if c.get(k) is not None: r[k]=int(c.get(k))
        r['hasMult']=c.get('hasMultTerms')=='true'; r['hasAdd']=c.get('hasAddTerms')=='true'
        return r
    def timeline(items):
        frames=[]; dl={}; labels=[]; label=None
        for it in items:
            t = it.get('type')
            if t in ('PlaceObject2Tag','PlaceObject3Tag','PlaceObjectTag'):
                dep=int(it.get('depth'))
                move = it.get('placeFlagMove')=='true'
                e = dict(dl[dep]) if (move and dep in dl) else {}
                if it.get('placeFlagHasCharacter')=='true' or it.get('characterId'):
                    if it.get('characterId') is not None and it.get('placeFlagHasCharacter')=='true':
                        e['char']=int(it.get('characterId'))
                if it.get('placeFlagHasMatrix')=='true': e['m']=mat(it.find('matrix'))
                if it.get('placeFlagHasName')=='true': e['name']=it.get('name')
                if it.get('placeFlagHasColorTransform')=='true': e['cx']=cxf(it.find('colorTransform'))
                if it.get('placeFlagHasClipDepth')=='true': e['clip']=int(it.get('clipDepth'))
                if it.get('placeFlagHasRatio')=='true': e['ratio']=int(it.get('ratio'))
                if it.get('placeFlagHasFilterList')=='true':
                    e['filters']=True
                    for f in it.iter():
                        if f.get('type')=='BLURFILTER': e['blur']=(float(f.get('blurX')),float(f.get('blurY')))
                if it.get('placeFlagHasBlendMode')=='true': e['blend']=int(it.get('blendMode'))
                if it.get('placeFlagHasClassName')=='true': e['cls']=it.get('className')
                if it.get('placeFlagHasVisible')=='true': e['visible']=int(it.get('visible'))
                dl[dep]=e
            elif t=='RemoveObject2Tag' or t=='RemoveObjectTag':
                dl.pop(int(it.get('depth')),None)
            elif t=='FrameLabelTag':
                label=it.get('name')
            elif t=='ShowFrameTag':
                frames.append({'label':label,'dl':{k:dict(v) for k,v in dl.items()}}); label=None
        return frames
    for it in tags:
        t=it.get('type')
        if t and t.startswith('DefineShape'):
            r=it.find('shapeBounds')
            chars[int(it.get('shapeId'))]={'kind':'shape','bounds':[int(r.get(k))/20 for k in ('Xmin','Ymin','Xmax','Ymax')]}
        elif t=='DefineSpriteTag':
            chars[int(it.get('spriteId'))]={'kind':'sprite','frames':timeline(it.find('subTags'))}
        elif t and t.startswith('DefineBits'):
            chars[int(it.get('characterID'))]={'kind':'bitmap'}
        elif t and t.startswith('DefineEditText'):
            r=it.find('bounds')
            chars[int(it.get('characterID'))]={'kind':'text','bounds':[int(r.get(k))/20 for k in ('Xmin','Ymin','Xmax','Ymax')],'var':it.get('variableName'),'init':it.get('initialText'),'html':it.get('html')}
        elif t and t.startswith('DefineButton'):
            chars[int(it.get('buttonId'))]={'kind':'button'}
        elif t and t.startswith('DefineMorphShape'):
            chars[int(it.get('characterId'))]={'kind':'morph'}
        elif t and t.startswith('DefineText'):
            r=it.find('textBounds')
            chars[int(it.get('characterID'))]={'kind':'stext','bounds':[int(r.get(k))/20 for k in ('Xmin','Ymin','Xmax','Ymax')]}
        elif t and t.startswith('DefineSound'):
            chars[int(it.get('soundId'))]={'kind':'sound'}
        elif t=='SymbolClassTag':
            ids=[int(x.text) for x in it.find('tags')]; names=[x.text for x in it.find('names')]
            for i,n in zip(ids,names): symbols[n]=i
    main=timeline(tags)
    return chars,symbols,main
if __name__=='__main__':
    chars,symbols,main=load(sys.argv[1])
    pickle.dump((chars,symbols,main),open(sys.argv[2],'wb'))
    print(len(chars),len(symbols),len(main))
