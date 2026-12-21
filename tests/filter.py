from pathlib import Path as P
import ctypes as ct, os
os.chdir(P(__file__).resolve().parents[1])
loc=P('local'); job=(loc/'test-job.txt').read_text().strip(); d=ct.CDLL(str(loc/job/'libroute.so'))
d.filter.argtypes=[ct.c_char_p,ct.c_int,ct.c_void_p,ct.c_int]; d.filter.restype=ct.c_int
h1='0123456789abcdef0123456789abcdef01234567'
h2='a'*32
h3='1'*64
m1=f'magnet:?xt=urn:btih:{h1}&dn=Movie.Name.mkv'
m2=f'MAGNET:?XT=URN:BTIH:{h2}&dn=中文片名.mkv'
mb=f'magnet:?xt=urn:btmh:1220{h3}&dn=v2.mkv'
e1=f'ed2k://|file|Movie Name.mkv|12345|{h1[:32]}|/'
e2=f'ed2k://|file|中文 片名.mp4|0|{h2}|/'

def filt(value):
    raw=value if isinstance(value,bytes) else value.encode('utf-8')
    out=ct.create_string_buffer(len(raw)*2+2)
    n=d.filter(raw,len(raw),out,len(out))
    return None if n<0 else out.raw[:n].decode('utf-8')

def eq(value,want):
    got=filt(value); assert got==want,(value,got,want)

eq('下载链接：  '+m1+' ！！！🔥\n说明文字',m1)
eq('「'+m2+'」',m2)
eq(mb,mb)
eq('磁力：'+e1+'，谢谢',e1)
eq('请复制：'+e2+'。',e2)
eq('普通文字\n'+m1+'\n'+e1+'\n'+mb+'\n'+e2+'\n'+m1,m1+'\n'+e1+'\n'+mb+'\n'+e2)
eq(m1+'、'+e1+'。 '+m2,m1+'\n'+e1+'\n'+m2)
eq(m1+'\n'+m1+'\n'+e1+'\n'+e1,m1+'\n'+e1)
eq('MAGNET:?XT=URN:BTIH:'+h1.upper(), 'MAGNET:?XT=URN:BTIH:'+h1.upper())
eq('标题 magnet:?xt=urn:btih:'+h1+'&dn=片名（1080p）！', 'magnet:?xt=urn:btih:'+h1+'&dn=片名（1080p）')
eq('magnet:?xt=urn:btih:'+h1+' magnet:?xt=urn:btih:short','magnet:?xt=urn:btih:'+h1)
eq(m1+'。不属于链接的说明',m1)
eq(m1+'!!!尾随说明',m1)
eq(m1+'：尾随说明',m1)
eq(e1+'额外说明',e1)
for bad in ('','ordinary text','https://example.com/a:b','ed2k://|server|host|4661|/',
            'magnet:?xt=urn:btih:short','magnet:?xt=urn:btih:'+('g'*40),
            'ed2k://|file|name|123|'+('z'*32)+'|/',
            'ed2k://|file|name|size|'+h1[:32]+'|/',
            'magnet:?xt=urn:btih:'+h1+'&dn=bad%2'):
    eq(bad,None)
# A malformed byte sequence fails closed; oversized clipboard data is rejected.
eq(b'prefix magnet:?xt=urn:btih:'+h1.encode()+b'\xff',None)
eq(b'x'*65537,None)
# Clipboard monitor: baseline is ignored; only a new stable active-app generation triggers once.
L=ct.c_longlong; I=ct.c_int; D=ct.c_double
obs=L(-1); pending=L(-1)
d.clip_event.argtypes=[I,I,I,I,I,L,ct.POINTER(L),ct.POINTER(L),D];d.clip_event.restype=I

def event(now,ready=1,idle=1,cool=0,front=1,loop=1,age=0):
    return d.clip_event(loop,front,idle,ready,cool,now,ct.byref(obs),ct.byref(pending),age)

assert event(10)==1 and event(10)==0
assert event(11)==2 and pending.value==11
assert event(11,age=.15)==3 and obs.value==11 and pending.value==-1
assert event(11)==0
assert event(12,front=0)==0 and obs.value==11
assert event(12)==2 and event(12,age=1.6)==-1 and obs.value==12
assert event(13,ready=0)==2 and event(13,ready=1,age=.3)==3
assert event(14,cool=1)==2 and event(14,cool=0,age=.4)==3
assert event(3)==1 and obs.value==3 and pending.value==-1
print('clipboard observer: 9 baseline/active/idle/cooldown/stale transitions PASS')
print('filter: 26 extraction, validation, trim, dedupe and multi-link cases PASS')
