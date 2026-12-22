"""Rebuilds src/fonts.inc from the font files in res/ (run from the project folder: python3 tools/make_fonts_inc.py)."""
import os
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONTS = [('FONT_INTER', 'inter-latin-400-normal.ttf'), ('FONT_INTER_SEMI', 'inter-latin-600-normal.ttf'), ('FONT_RAJDHANI_BOLD', 'rajdhani-latin-700-normal.ttf')]
out = ["// Fonts (SIL Open Font License): Inter and Rajdhani, converted from the web editor's files.", '#pragma once', '#include <cstddef>']
for name, f in FONTS:
    b = open(os.path.join(HERE, 'res', f), 'rb').read()
    out.append('static const unsigned char %s[%d] = {' % (name, len(b)))
    out += [','.join(str(x) for x in b[i:i + 24]) + ',' for i in range(0, len(b), 24)]
    out.append('};')
open(os.path.join(HERE, 'src', 'fonts.inc'), 'w').write('\n'.join(out) + '\n')
print('src/fonts.inc written')
