import json,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
PATTERN=re.compile(r'\s+|/\*.*?\*/|(?P<entry>"(?:[^"\\]|\\.)*"\s*=\s*"(?:[^"\\]|\\.)*"\s*;)',re.S)
FMT=re.compile(r'%(?:(\d+)\$)?[-+ #0]*(?:\d+)?(?:\.(?:\d+))?(hh|ll|h|l|q|L|z|t|j)?([@diuoxXfFeEgGcCsSp%])')
def table(path):
 source=Path(path).read_text(encoding='utf-8'); result={}; pos=0
 while pos<len(source):
  match=PATTERN.match(source,pos)
  if not match: raise ValueError(f'{path}: invalid syntax at {pos}')
  if match.group('entry'):
   key,value=map(json.loads,re.findall(r'"(?:[^"\\]|\\.)*"',match.group('entry')))
   if key in result: raise ValueError(f'{path}: duplicate {key}')
   result[key]=value
  pos=match.end()
 return result
def formats(value):
 found=[]; count=0
 for match in FMT.finditer(value):
  if match[3]=='%':continue
  count+=1;found.append([int(match[1] or count),(match[2] or '')+match[3]])
 return sorted(found)
def main():
 reference=json.loads((ROOT/'tests/format-reference.json').read_text(encoding='utf-8'))
 for name in ('Weather','Stocks'):
  actual=table(ROOT/f'locales/{name}.strings'); expected=reference[name]
  missing=set(expected)-set(actual); extra=set(actual)-set(expected)
  assert not missing and not extra,(name,missing,extra)
  for key,value in actual.items():
   assert formats(value)==expected[key],(name,key,formats(value),expected[key])
  print(f'{name}: {len(actual)} response strings verified')
if __name__=='__main__':main()
