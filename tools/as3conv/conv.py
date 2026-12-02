import re, sys
src = open(sys.argv[1]).read()
n = int(re.search(r'Level_(\d+)', sys.argv[1]).group(1))
# class body
m = re.search(r'public class Level_\d+ extends Level\s*\{(.*)\n   \}\s*\n\}', src, re.S)
body = m.group(1)
clips = re.findall(r'public var (\w+):', body)
fields = re.findall(r'private var (\w+):([\w\*]+)(?: = ([^;]+))?;', body)
statics = re.findall(r'public static var (\w+):(\w+) = ([^;]+);', body)
def fn(name):
    mm = re.search(r'(?:override )?public function ' + name + r'\([^)]*\)[^{]*\{(.*?)\n      \}', body, re.S)
    return mm.group(1) if mm else ''
ctor = fn('Level_%d' % n); upd = fn('Update')
def conv(code):
    # shape lists into strings
    out = []; i = 0
    while True:
        j = code.find('CreateBody(', i)
        if j < 0: out.append(code[i:]); break
        out.append(code[i:j]); k = j + len('CreateBody(')
        depth = 1; p = k
        while depth:
            if code[p] == '(': depth += 1
            elif code[p] == ')': depth -= 1
            p += 1
        args = code[k:p-1]
        b = args.find(',[')
        if b >= 0:
            arr = re.sub(r'\s+', '', args[b+1:])
            args = args[:b] + ',"' + arr + '"'
        out.append('CreateBody(' + args + ')'); i = p
    code = ''.join(out)
    code = re.sub(r'var (_loc\d+_):b2Body = ', r'b2Body *\1 = ', code)
    code = re.sub(r'var (_loc\d+_):(b2\w+Def) = new b2\w+Def\(\);', r'\2 \1;', code)
    code = re.sub(r'var (_loc\d+_):(b2\w+Def) = null;', r'\2 \1;', code)
    code = re.sub(r'(_loc\d+_) = new (b2\w+Def)\(\);', r'\1 = \2();', code)
    code = re.sub(r'var (_loc\d+_):b2Body = null;', r'b2Body *\1 = nullptr;', code)
    code = re.sub(r'var (_loc\d+_):int = ', r'int \1 = ', code)
    code = re.sub(r'var (_loc\d+_):b2FilterData = new b2FilterData\(\);', r'b2FilterData \1;', code)
    code = re.sub(r'var (_loc\d+_):b2Shape = ', r'b2Shape *\1 = ', code)
    code = code.replace('new b2Vec2(', 'b2Vec2(').replace('super();', '').replace('super.Update(param1);', 'Level::Update();')
    code = re.sub(r'm_world\.CreateJoint\((_loc\d+_)\) as (b2\w+Joint)', r'(\2 *)m_world->CreateJoint(&\1)', code)
    code = re.sub(r'm_world\.CreateJoint\((_loc\d+_)\)', r'm_world->CreateJoint(&\1)', code)
    code = code.replace('m_world.', 'm_world->')
    code = re.sub(r'myContactListener\.playerContactBodies\.indexOf\(([^)]+)\) != -1', r'myContactListener->has(\1)', code)
    code = code.replace('playerBox.IsLive()', 'playerBox->IsLive()').replace('playerBox.y', 'playerBox->y()').replace('playerBox.x', 'playerBox->x()')
    code = re.sub(r'playerBox\.hitTestObject\((\w+)\)', r'playerBox->hitTestObject(C("\1"))', code)
    code = code.replace('Math.PI', 'b2_pi').replace('Math.', '')
    # pointer members
    for name, typ, _ in fields:
        if typ.startswith('b2') or typ == '*':
            code = re.sub(r'\b' + name + r'\.', name + '->', code)
    code = re.sub(r'(_loc\d+_)\.(Get\w+|SetFilterData|SetAngularVelocity|SetLinearVelocity)', r'\1->\2', code)
    for c in clips:
        code = re.sub(r'(?<![\w"])' + c + r'\.(x|y)\b(?!\s*[-+]?=)', r'C("%s")->\1()' % c, code)
        code = re.sub(r'(?<![\w"])' + c + r'\.currentFrame', r'C("%s")->current_frame()' % c, code)
        code = re.sub(r'(?<![\w"])' + c + r'\.gotoAndStop', r'C("%s")->goto_and_stop' % c, code)
        code = re.sub(r'(?<![\w"])' + c + r'\.stop\(\)', r'C("%s")->stop()' % c, code)
        code = re.sub(r'(?<![\w"])' + c + r'\.visible = ', r'C("%s")->visible = ' % c, code)
    code = re.sub(r'(\w+SoundChannel) = (\w+)Sound\.play\(0,1\);', r'\1.play(snd.\2);', code)
    code = code.replace('Game.soundIs', 'soundIs')
    code = code.replace('.toString()', '')
    code = re.sub(r'\n\s*\w+\.addEventListener\([^;]*\);', '', code)
    code = re.sub(r'(\w+)\.soundTransform = (\w+);', r'\1.volume(\2);', code)
    code = re.sub(r'"(\w*)" \+ (_loc\d+_)', r'std::string("\1") + std::to_string(\2)', code)
    code = re.sub(r'\+ (_loc\d+_) \+', r'+ std::to_string(\1) +', code)
    code = re.sub(r'\n\s*\n', '\n', code)
    return code
out = []
out.append('// ---- Level_%d' % n)
out.append('class Level_%d : public Level {' % n)
out.append('public:')
for name, typ, init in statics:
    out.append('\tstatic bool %s;' % name)
for name, typ, init in fields:
    ct = {'b2Body': 'b2Body *', 'int': 'int ', 'Boolean': 'bool ', 'b2PrismaticJoint': 'b2PrismaticJoint *', 'b2RevoluteJoint': 'b2RevoluteJoint *', '*': 'b2Body *', 'Array': 'std::vector<b2Body *> ', 'SoundChannel': 'Channel '}.get(typ)
    if ct is None: out.append('\t// %s %s' % (typ, name)); continue
    v = ''
    if init and typ in ('int', 'Boolean'): v = ' = ' + init
    elif typ == 'int': v = ' = 0'
    elif typ == 'Boolean': v = ' = false'
    elif ct.endswith('*'): v = ' = nullptr'
    out.append('\t%s%s%s;' % (ct, name, v))
out.append('\tLevel_%d(Library *lib) : Level(lib, "Levels.Level_%d", %d) {' % (n, n, n))
out.append(conv(ctor))
out.append('\t}')
out.append('\tvoid Update() override {')
out.append(conv(upd))
out.append('\t}')
out.append('};')
print('\n'.join(out))
