"""Reject damaged catalogue strings and implicit C-string format conversions."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
def check(text):
    if re.search(r'[\ufffd\u0080-\u009f]|(?:[ÐÑ][\x80-\xbf\u2000-\u2122]){2,}|(?:[РС][\u0400-\u045f\u00a0-\u00bf]){3,}',text):
        raise ValueError('повреждённая кодировка')
for bad in ['РџСЂРёРІРµС‚','Ð¡ÐµÑ\x82Ð¸','\ufffd']:
    try: check(bad)
    except ValueError: continue
    raise AssertionError(bad)
check('Ёжик · №1 — 250 ₽ · м³/ч · кВт·ч')
count=0
for folder in ('Core','iOS'):
    for path in (root/folder).rglob('*'):
        if path.suffix not in ('.inc','.hpp','.mm','.json','.strings','.plist','.h','.metal'):continue
        for line,value in enumerate(path.read_text(encoding='utf-8').splitlines(),1):
            try: check(value)
            except ValueError: raise SystemExit(f'{path}:{line} {value}')
            assert not re.search(r'@"[^"]*%(?:\d+\$)?[sS]',value),(path,line)
            count+=len(re.findall(r'"[^"]*[а-яА-ЯёЁ][^"]*"',value))
print('UTF-8 OK',count)
