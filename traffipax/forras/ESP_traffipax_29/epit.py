# oldal.html -> oldal_html.h (a 25-os generalt oldal tablazatait atveszi)
import sys, re, gzip
src, ref_h, out_h = sys.argv[1], sys.argv[2], sys.argv[3]
def kibont(h):
    s = open(h).read(); return gzip.decompress(bytes(int(x) for x in re.findall(r'\d+', s[s.index('{')+1:s.rindex('}')])))
ref = kibont(ref_h).decode()
tab = [l for l in ref.split('\n') if l.startswith('const G=[')][0]
html = open(src, encoding='utf-8').read()
html = html.replace('const G=/*G*/[],I=/*I*/{},D=/*D*/{},KM=/*K*/{};', tab)
html = '\n'.join(l.lstrip(' ') for l in html.split('\n')).rstrip('\n')
if len(sys.argv) > 4: print('azonos a referenciaval:', html == ref); sys.exit()
gz = gzip.compress(html.encode(), 9, mtime=0)
sor = ',\n'.join(','.join(str(b) for b in gz[i:i+32]) for i in range(0, len(gz), 32))
open(out_h, 'w').write('// oldal_html.h - GENERALT (epit.py), a telefonos oldal gzip-elve. Forras: oldal.html\n#pragma once\n'
  f'const unsigned int OLDAL_HOSSZ = {len(gz)};\nconst uint8_t OLDAL_GZ[] PROGMEM = {{\n{sor}\n}};\n')
print('kesz:', len(html), 'B html,', len(gz), 'B gzip')
