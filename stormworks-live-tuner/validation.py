"""Structural validation for locally generated Track Workshop components."""
import re
import struct
import xml.etree.ElementTree as ET

ASSETS={'stock_link.mesh','editor_preview.mesh','stock_roller.mesh','stock_drive.mesh',
        'track.lua','track_rattle.ogg','track_frame.mesh'}

def validate_bin(data):
    if not 8<=len(data)<=32*1024*1024 or struct.unpack_from('<I',data)[0]!=len(data)-4:
        raise ValueError('BIN のサイズが不正です。')
    pos=4
    def take(size):
        nonlocal pos
        if size>len(data)-1-pos:
            raise ValueError('BIN が途中で切れています。')
        pos+=size
        return data[pos-size:pos]
    def string(limit):
        end=data.find(b'\0',pos,pos+limit+1)
        if end<0:
            raise ValueError('BIN の文字列が不正です。')
        return take(end-pos+1)[:-1].decode('utf-8')
    xml=string(1024*1024)
    if '<!' in xml:
        raise ValueError('未対応の定義 XML です。')
    try:
        root=ET.fromstring(xml)
    except ET.ParseError as exc:
        raise ValueError('定義 XML が壊れています。') from exc
    if (root.tag!='definition' or root.get('type')!='66' or root.get('lua_filename')!='track.lua'
        or not root.get('name') or root.get('mesh_data_name')!='track_frame.mesh'):
        raise ValueError('Workshop の履帯定義を選んでください。')
    n=struct.unpack('<H',take(2))[0]
    if n not in (7,8):
        raise ValueError('未対応の素材構成です。')
    expected=ASSETS|({'workshop-design.json'} if n==8 else set())
    names=set()
    for _ in range(n):
        name=string(128)
        if name not in expected or name in names:
            raise ValueError('素材名が不正です。')
        names.add(name)
        payload=take(struct.unpack('<I',take(4))[0])
        if not payload:
            raise ValueError('空の素材があります。')
        if name=='track.lua' and not all(re.search(rb'(?m)^local '+k+rb'=[0-9]',payload) for k in (b'ROTOR_MASS',b'ROLLING')):
            raise ValueError('調整用の定数がありません。')
    if pos!=len(data)-1 or data[pos]!=0:
        raise ValueError('BIN 末尾が不正です。')
    return xml,names
