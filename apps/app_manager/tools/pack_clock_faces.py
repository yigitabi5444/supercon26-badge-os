"""Encode BCF1 Custom Clock Faces; minute updates, 960x672 coordinates, no executable code.

Edit examples/clock_faces.json. IDs start custom- (15 chars max). At most4faces,
32commands each; preset0 only. LINE w/h are endpoints, CIRCLE w is radius/h0.
TEXT binds LITERAL/TIME/DATE/WEEKDAY/HOUR/MINUTE; PROGRESS binds DAY/HOUR_PROGRESS.
Sign unsigned-manifest.json separately; publish it as manifest.json with manifest.sig
and payload.bin at the configured channel's clock_faces/ path. Use Clock Faces.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct

OPS={'RECT':1,'LINE':2,'CIRCLE':3,'TEXT':4,'PROGRESS':5}
BIND={'LITERAL':0,'TIME':1,'DATE':2,'WEEKDAY':3,'HOUR':4,'MINUTE':5,'DAY_PROGRESS':7,'HOUR_PROGRESS':8}
def require(ok,message):
    if not ok:raise ValueError(message)
def fields(value,allowed):
    require(type(value)==dict and not value.keys()-set(allowed),'Unknown field')
def integer(value,limit):
    require(type(value)==int and 0<=value<=limit,'Integer out of range')
    return value
def text(value,size,required=True):
    require(type(value)==str and (value or not required) and len(value)<size and all(32<=ord(c)<=126 for c in value),'Invalid text')
    return value.encode().ljust(size,b'\0')
def unique(pairs):
    result={}
    for key,value in pairs:
        require(key not in result,'Duplicate JSON key');result[key]=value
    return result
def encode(source):
    fields(source,('version','default_face','faces'))
    version=source['version'];require(re.fullmatch(r'(0|[1-9][0-9]{0,5})(\.(0|[1-9][0-9]{0,5})){2}',version),'Invalid release version')
    faces=source['faces'];require(type(faces)==list and 1<=len(faces)<=4,'Use1..4faces')
    ids=[f['id'] for f in faces];require(len(set(ids))==len(ids),'Duplicate face ID')
    default=source.get('default_face');require(default is None or default in ids,'Unknown default face')
    data=bytearray(struct.pack('<4sBBH',b'BCF1',len(faces),255 if default is None else ids.index(default),0))
    for face in faces:
        fields(face,('id','name','author','version','preset','commands'))
        require(re.fullmatch(r'custom-[a-z0-9_-]{1,8}',face['id']),'Use custom- IDs, max15chars')
        require(re.fullmatch(r'[A-Za-z0-9._-]{1,15}',face['version']),'Invalid face version')
        require(face.get('preset',0)==0,'V1 preset must be0')
        commands=face['commands'];require(type(commands)==list and 1<=len(commands)<=32,'Use1..32commands')
        data+=text(face['id'],16)+text(face['name'],32)+text(face['author'],24)+text(face['version'],16)+bytes((len(commands),0,0,0))
        for c in commands:
            fields(c,('op','ink','scale','binding','x','y','w','h','text'))
            op=OPS[c['op']];binding=BIND[c.get('binding','LITERAL')]
            ink=integer(c.get('ink',1),1);scale=integer(c.get('scale',1 if op in (2,3,4) else 0),16)
            x=integer(c['x'],959);y=integer(c['y'],671);w=integer(c.get('w',0),960);h=integer(c.get('h',0),672)
            label=c.get('text','');packed=text(label,28,False)
            if op==4:
                require(1<=scale<=16 and binding<=5 and not w and not h and (binding==0 or not label),'Invalid text command')
                length=(0,5,10,9,2,2)[binding] if binding else len(label)
                require(length and x+length*8*scale<=960 and y+8*scale<=672,'Text outside canvas')
            else:
                require(not label,'Only TEXT has literal text')
                if op in (1,5):
                    require(not scale and w and h and x+w<=960 and y+h<=672,'Invalid rectangle')
                    require(binding==0 if op==1 else binding in (7,8),'Invalid rectangle binding')
                elif op==2:require(1<=scale<=8 and not binding and max(x,w)+scale<=960 and max(y,h)+scale<=672,'Invalid line')
                else:require(not h and 1<=scale<=min(8,w) and not binding and x>=w and y>=w and x+w<960 and y+w<672,'Invalid circle')
            data+=struct.pack('<4B4H28s',op,ink,scale,binding,x,y,w,h,packed)
    require(len(data)<=8192,'Pack exceeds8192bytes')
    manifest=dict(schema=1,id='clock_faces',version=version,target='clock_faces',abi=1,sdk='data',loader='none',bytes=len(data),sha256=hashlib.sha256(data).hexdigest())
    return data,manifest

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input',type=Path);parser.add_argument('--output',required=True,type=Path)
    args=parser.parse_args()
    try:data,manifest=encode(json.loads(args.input.read_text(),object_pairs_hook=unique))
    except (KeyError,TypeError,ValueError) as error:parser.error(str(error))
    args.output.mkdir(parents=True,exist_ok=True)
    (args.output/'payload.bin').write_bytes(data)
    (args.output/'unsigned-manifest.json').write_text(json.dumps(manifest,sort_keys=True,indent=2)+'\n')
    print(f'Prepared {len(data)}B clock_faces {manifest["version"]}: {manifest["sha256"]}')
