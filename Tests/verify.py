"""Check 64-bit Universal 2 Mach-O bundles and ad hoc CodeDirectory hashes, no Mac required."""
import hashlib
import pathlib
import plistlib
import struct
import sys

def verify(bundle):
    base = pathlib.Path(bundle) / 'Contents'
    pl = (base/'Info.plist').read_bytes()
    info = plistlib.loads(pl)
    binary = base/'MacOS'/info['CFBundleExecutable']
    assert binary.stat().st_mode & 0o111
    payload = binary.read_bytes()
    resources = (base/'_CodeSignature'/'CodeResources').read_bytes()
    plistlib.loads(resources)
    assert struct.unpack_from('>2I',payload)==(0xcafebabe,2)
    if 'AudioComponents' in info:
        unit=info['AudioComponents'][0]
        assert [unit[k] for k in ('type','subtype','manufacturer','version')]==['aufx','Rft1','RftA',2304]
        expected={'_'+unit['factoryFunction']}
    else:
        expected={'_GetPluginFactory','_bundleEntry','_bundleExit'}
    archs=set()
    for i in range(2):
        cpu,sub,offset,size,align=struct.unpack_from('>5I',payload,8+i*20)
        assert not offset % (1<<align)
        archs.add(cpu)
        buf=payload[offset:offset+size]
        assert len(buf)==size
        magic,arch,_,filetype,n,_,flags,_=struct.unpack_from('<8I',buf)
        assert magic==0xfeedfacf and arch==cpu and filetype==8 and flags&1
        assert buf.count(b'\x89PNG\r\n\x1a\n')>=1
        p=32; symbols=set(); entries={}
        for j in range(n):
            op,length=struct.unpack_from('<II',buf,p)
            if op==2:
                symoff,nsyms,stroff,strsize=struct.unpack_from('<4I',buf,p+8)
                for k in range(nsyms):
                    idx,typ,sect,desc,addr=struct.unpack_from('<IBBHQ',buf,symoff+16*k)
                    if typ&1 and sect and addr:
                        name=buf[stroff+idx:buf.index(b'\0',stroff+idx)].decode()
                        symbols.add(name)
            if op==0xc:
                off=struct.unpack_from('<I',buf,p+8)[0]
                assert buf[p+off:p+length].startswith((b'/System/Library/',b'/usr/lib/'))
            if op==0x32:
                assert struct.unpack_from('<II',buf,p+8)==(1,11<<16)
            if op==0x1d:
                start,sz=struct.unpack_from('<2I',buf,p+8)
                sig=buf[start:start+sz]
                m,total,blobs=struct.unpack_from('>3I',sig)
                assert m==0xfade0cc0 and total<=sz
                for b in range(blobs):
                    slot,off=struct.unpack_from('>2I',sig,12+8*b)
                    blen=struct.unpack_from('>I',sig,off+4)[0]
                    entries[slot]=sig[off:off+blen]
            p+=length
        assert expected<=symbols
        cd=entries[0]
        magic,_,version,flags,h,ident,special,pages,limit,dsize,method,platform,pg=struct.unpack_from('>9I4B',cd)
        assert magic==0xfade0c02 and flags&2 and dsize==32 and method==2 and special>=3 and limit==start
        assert cd[ident:cd.index(b'\0',ident)].decode()==info['CFBundleIdentifier']
        def check(j,data):
            pos=h+j*dsize
            assert hashlib.sha256(data).digest()==cd[pos:pos+dsize],j
        check(-1,pl);check(-2,entries[2]);check(-3,resources)
        assert pages==1+((limit-1)>>pg)
        for j in range(pages):check(j,buf[j<<pg:min(limit,(j+1)<<pg)])
        print(base.parent.name, 'arm64' if cpu==0x100000c else 'x86_64', 'OK:',pages,'code pages, metadata, resources and exports')
    assert archs=={0x100000c,0x1000007}
for path in sys.argv[1:]:verify(path)
