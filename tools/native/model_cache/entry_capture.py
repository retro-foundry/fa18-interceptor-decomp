"""Experimental entry selection for qualified model-cache source copies.

The caller supplies a Clang AST made with the exact target defines and source
bytes. Ordinary/recorded functions share file-scope state; function-local static
state and special attributes decline transformation. Only direct calls use an
ordinary clone; callback addresses keep the original entry wrapper.

An explicit ordinary_exports set enables AST-resolved calls to global ordinary
bodies across source units. Generate each providing unit with the same set.
Block-scope typeof declarations preserve the visible function signature;
function-pointer variables and static names retain their original bindings.

This requires the existing synchronous cache/callback protocol. Stage
entry_capture_access.h as game/capture_plain.h in the generated include tree.
Generate outside normal source, qualify complete state/audio/native execution,
and collect fresh checked target feedback before measuring any speed claim.
"""
import hashlib
import re

aliases={'native_storage_view':'mc_plain_view','native_storage_frame_view':'mc_plain_view',
 'model_capture_active':'0','model_private_prefix_active':'0'}
for width in [8,16,32]:
 aliases.update({f'native_data_read{width}':f'mc_plain_read{width}',f'native_data_write{width}':f'mc_plain_write{width}',
  f'native_storage_load{width}':f'mc_plain_load{width}',f'native_storage_store{width}':f'mc_plain_store{width}',
  f'rd_u{width}':f'mc_plain_read{width}',f'rd_s{width}':f'mc_plain_rd_s{width}',
  f'wr_u{width}':f'mc_plain_write{width}',f'wr_s{width}':f'mc_plain_write{width}'})
pattern=re.compile(r'\b(?:'+'|'.join(map(re.escape,aliases))+r')\b')
def sanitized(text):
 return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',lambda m:''.join('\n' if c=='\n' else ' ' for c in m.group()),text,flags=re.S)
def descend(node):
 yield node
 for x in node.get('inner',[]):yield from descend(x)

def direct_function_calls(body, text, brace, end):
 """Resolve source-spelled calls, retaining indirect calls and addresses."""
 seen=set()
 for ref in descend(body):
  if ref.get('kind')!='DeclRefExpr':continue
  target=ref.get('referencedDecl',{});name=target.get('name')
  if target.get('kind')!='FunctionDecl' or not name:continue
  location=ref.get('range',{}).get('begin',{})
  for loc in [location,location.get('spellingLoc',{}),location.get('expansionLoc',{})]:
   offset=loc.get('offset')
   if offset is None or not brace<offset<end:continue
   relative=offset-brace
   if text[relative:relative+len(name)]!=name or not text[relative+len(name):].lstrip().startswith('('):continue
   key=(relative,name,target.get('id'))
   if key not in seen:seen.add(key);yield relative,target
def transform_source(original: bytes, ast: dict, *, ordinary_exports=frozenset()) -> tuple[bytes, dict]:
 """Return a generated C copy and its exact transformation manifest."""
 text=original.decode('latin1');clean=sanitized(text);result=original
 depth=[];level=0
 for c in clean:
  depth.append(level)
  if c=='{':level+=1
  elif c=='}':level-=1
 definitions=[];skipped=[]
 for n in ast.get('inner',[]):
  if n.get('kind')!='FunctionDecl':continue
  body=next((x for x in n.get('inner',[]) if x.get('kind')=='CompoundStmt'),None)
  if not body:continue
  fn=n['name'];at=n.get('loc',{}).get('offset');start=n.get('range',{}).get('begin',{}).get('offset');brace=body.get('range',{}).get('begin',{}).get('offset');end=body.get('range',{}).get('end',{}).get('offset')
  if None in [at,start,brace,end] or not (0<=start<=at<brace<=end<len(clean)):continue
  if clean[at:at+len(fn)]!=fn or clean[brace]!='{' or clean[end]!='}' or depth[at]!=0 or depth[brace]!=0:continue
  if not pattern.search(clean[brace:end]):continue
  params=[x.get('name') for x in n.get('inner',[]) if x.get('kind')=='ParmVarDecl']
  unsafe=[]
  if n.get('variadic') or any(x is None for x in params):unsafe.append('unnamed/variadic arguments')
  if any(x.get('kind','').endswith('Attr') for x in n.get('inner',[])):unsafe.append('attributed function')
  if any(x.get('kind')=='VarDecl' and x.get('storageClass')=='static' for x in descend(body)):unsafe.append('function-local static state')
  body_clean=clean[brace:end+1]
  if re.search(r'\b(?:model_capture_active|model_private_prefix_active)\s*(?:=(?!=)|\+=|-=|\+\+|--)|&\s*(?:model_capture_active|model_private_prefix_active)\b',body_clean):unsafe.append('writes/escapes recorder state')
  if unsafe:skipped.append({'name':fn,'reasons':unsafe});continue
  definitions.append({'name':fn,'start':start,'at':at,'brace':brace,'end':end,'params':params,'void':n['type']['qualType'].startswith('void ('),'external':n.get('storageClass')!='static','node':n,'body':body})
 # Cross-unit calls require a visible, external function declaration. A local
 # function pointer or a static function with the same name never qualifies.
 declaration_classes={n['id']:n.get('storageClass') for n in descend(ast) if n.get('kind')=='FunctionDecl' and 'id' in n} if ordinary_exports else {}
 visible={};seen=set()
 for node in ast.get('inner',[]):
  if node.get('kind')=='FunctionDecl':
   seen.add(node.get('name'));visible[node.get('id')]=set(seen)
 exported={n['name'] for n in definitions if n['external'] and n['name'] in ordinary_exports}
 direct=re.compile(r'\b('+'|'.join(re.escape(x['name']) for x in definitions)+r')(?=\s*\()') if definitions else None
 changes=[];cross_calls=[]
 for n in definitions:
  start,at,brace,end=(n[k] for k in ['start','at','brace','end']);fn=n['name'];signature=text[start:brace].rstrip();relative=at-start
  def renamed(label):
   sig=signature[:relative]+label+signature[relative+len(fn):]
   if not sig.startswith('static ') and not (label=='mc_plain_fn_'+fn and fn in exported):sig='static '+sig
   return sig
  body=text[brace:end+1]
  # Only C tokens are replaced: strings/comments and callback identities stay intact.
  raw_clean=sanitized(body);edits=[]
  for m in pattern.finditer(raw_clean):
   if ordinary_exports and m.group() not in ['model_capture_active','model_private_prefix_active'] and not raw_clean[m.end():].lstrip().startswith('('):continue
   edits.append((m.start(),m.end(),aliases[m.group()]))
  resolved=list(direct_function_calls(n['body'],raw_clean,brace,end)) if ordinary_exports else []
  if ordinary_exports:
   local_names={x['name'] for x in definitions}
   for relative_call,target in resolved:
    if target['name'] in local_names:edits.append((relative_call,relative_call+len(target['name']),'mc_plain_fn_'+target['name']))
  else:
   for m in direct.finditer(raw_clean):edits.append((m.start(),m.end(),'mc_plain_fn_'+m.group(1)))
  prototypes_needed=set()
  if ordinary_exports:
   for relative_call,target in resolved:
    name=target['name']
    if name not in ordinary_exports or declaration_classes.get(target.get('id'))=='static':continue
    if name not in visible.get(n['node'].get('id'),set()):continue
    # A selected static definition in this unit shadows a global elsewhere.
    if any(x['name']==name and not x['external'] for x in definitions):continue
    edits.append((relative_call,relative_call+len(name),'mc_plain_fn_'+name));prototypes_needed.add(name)
    cross_calls.append({'caller':fn,'callee':name,'offset':brace+relative_call})
  unique={}
  for first,last,value in edits:
   assert (first,last) not in unique or unique[first,last]==value
   unique[first,last]=value
  edits=[(first,last,value) for (first,last),value in unique.items()]
  for first,last,value in sorted(edits,reverse=True):body=body[:first]+value+body[last:]
  if prototypes_needed:
   declarations='\n'.join('extern __typeof__('+name+') mc_plain_fn_'+name+';' for name in sorted(prototypes_needed))
   body='{\n'+declarations+'\n'+body[1:]
  args=','.join(n['params']);ordinary='mc_plain_fn_'+fn;recorded='mc_record_fn_'+fn
  wrapper=('if(model_capture_active){'+recorded+'('+args+');return;}'+ordinary+'('+args+');') if n['void'] else ('if(model_capture_active)return '+recorded+'('+args+');return '+ordinary+'('+args+');')
  replacement=renamed(ordinary)+body+'\n'+renamed(recorded)+text[brace:end+1]+'\n'+signature+'{'+wrapper+'}'
  changes.append((start,end+1,replacement))
 # Direct ordinary calls may point forward; declare every ordinary clone first.
 prototypes=[]
 for n in definitions:
  sig=text[n['start']:n['brace']].rstrip();relative=n['at']-n['start'];sig=sig[:relative]+'mc_plain_fn_'+n['name']+sig[relative+len(n['name']):]
  if not sig.startswith('static ') and n['name'] not in exported:sig='static '+sig
  prototypes.append((n['start'],sig+';\n'))
 # A prototype must stay after its original local typedefs/preprocessor guards.
 # Put each next to its definition; forward calls retain the wrapper instead.
 names_at={n['name']:n['start'] for n in definitions}
 for i,(first,last,body) in enumerate(changes):
  n=definitions[i]
  for target,target_at in names_at.items():
   if target_at>first and target not in exported:body=re.sub(r'\bmc_plain_fn_'+re.escape(target)+r'(?=\s*\()',target,body)
  changes[i]=(first,last,prototypes[i][1]+text[n['start']:n['brace']].rstrip()+';\n'+body)
 for first,last,value in sorted(changes,reverse=True):text=text[:first]+value+text[last:]
 if definitions:
  header='#include "game/capture_plain.h"\n'
  if '#include "render/storage_view_plain.h"' in text:
   text=text.replace('#include "render/storage_view_plain.h"','#include "render/storage_view_plain.h"\n'+header,1)
  else:text=header+text
  result=text.encode('latin1')
 return result,{'changed':bool(definitions),'functions':[n['name'] for n in definitions],'external_functions':[n['name'] for n in definitions if n['external']],'exported_ordinary_functions':sorted(exported),'ordinary_direct_calls':sorted({(x['caller'],x['callee'],x['offset']) for x in cross_calls}),'skipped':skipped,'before_sha256':hashlib.sha256(original).hexdigest(),'after_sha256':hashlib.sha256(result).hexdigest()}
