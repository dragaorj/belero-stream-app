# Roda no Windows de verdade e grava as respostas dele em ouro.txt: o gabarito do sistema.cpp. Os pedidos ficam em pedidos.txt.
import ctypes as c, os
k=c.windll.kernel32
F=os.path.abspath('ouro.ini')
W=c.c_wchar_p
k.GetPrivateProfileStringW.argtypes=[W,W,W,c.c_void_p,c.c_uint,W]
k.GetPrivateProfileIntW.argtypes=[W,W,c.c_int,W]; k.GetPrivateProfileIntW.restype=c.c_uint
k.WritePrivateProfileStringW.argtypes=[W]*4
E=lambda s: '\\N' if s is None else s.replace('\\','\\\\').replace('\t','\\t').replace('\n','\\n').replace('\r','\\r').replace('\0','\\0')
cm=open('pedidos.txt','w',encoding='utf-8',newline='\n'); ou=open('ouro.txt','w',encoding='utf-8',newline='\n')
def put(*a): cm.write('\t'.join(E(x) if x is None or isinstance(x,str) else str(x) for x in a)+'\n')
def res(x): ou.write(x+'\n')
def R(t):
    open(F,'wb').write(b'\xff\xfe'+t.encode('utf-16-le')); put('R',t); k.WritePrivateProfileStringW(None,None,None,F); res('ok')
def I(s,key,d): put('I',s,key,d); res(str(c.c_int(k.GetPrivateProfileIntW(s,key,d,F)).value))
def S(s,key,d,n=200):
    b=(c.c_uint16*300)(*([0x23]*300)); r=k.GetPrivateProfileStringW(s,key,d,b,n,F)
    put('S',s,key,d,n); res('%d %s'%(r,E(bytes(b)[:(r+(2 if key is None or s is None else 1))*2].decode('utf-16-le','replace')) if n else ''))
def Wr(s,key,v): put('W',s,key,v); res(str(int(k.WritePrivateProfileStringW(s,key,v,F)!=0)))
def D():
    k.WritePrivateProfileStringW(None,None,None,F); put('D'); res(E(open(F,'rb').read().decode('utf-16').replace('\r\n','\n')))
R('; topo\r\n[app]\r\nnum=12\r\nneg=-5\r\nhex=0x1F\r\nvazio=\r\nlixo=12abc\r\nabc=abc\r\nesp =  7 \r\nmais=+9\r\ngrande=99999999999\r\nq="a b "\r\nq1=\'x y\'\r\nq2="ab\r\nq3="a"b"\r\nq4=""\r\nq5="\r\nsem\r\n = v\r\nigual=a=b\r\n;coment=1\r\n  recuo=3\r\ntab\t=\tz\t\r\npv=a;b\r\nAcento=ação 🎮\r\nnum=99\r\n\r\n[APP]\r\nsoaqui=1\r\n[ dois ]\r\na=1\r\n[tres\r\nb=2\r\n[]\r\nc=3\r\n  [qu]atro] x\r\nd=4\r\n[cinco] ; oi\r\ne=5\r\n')
for x in 'num neg hex vazio lixo abc esp mais grande q igual recuo tab nada sem'.split(): I('app',x,77)
I('nada','x',-3); I(' APP ','NUM',1); I('app',' num ',1)
for x in 'num vazio esp q q1 q2 q3 q4 q5 sem igual ;coment coment recuo tab pv acento ACENTO nada soaqui'.split(): S('app',x,'pad')
S('app','','pad'); S('app','nada','  pad  '); S('app','nada',None); S('app','nada','"pad"')
for s,x in (('dois','a'),(' dois ','a'),('tres','b'),('','c'),('qu','d'),('qu]atro','d'),('cinco','e')): S(s,x,'pad')
for n in (0,1,2,3,5,6,7): S('app','igual','pad',n)
S(None,None,'pad'); S('app',None,'pad'); S('nada',None,'pad'); S('nada',None,'')
for n in (1,2,3,5,8,12): S('app',None,'',n); S(None,None,'',n)
Wr('app','num','13'); Wr('APP','NEG','x'); Wr('app','novo','1'); Wr('dois','b',' com espaco '); Wr('novas','k','v'); Wr('app','vazio',None); Wr('app','nada',None); Wr('nada','nada',None); D()
Wr('tres',None,None); Wr('app','q','"aspas"'); Wr('app','ac','é 🎮'); Wr('novas','w',''); Wr(' esp ',' k ','v'); D()
S('app','ac',''); S('novas','w','pad'); S('esp','k','pad'); Wr('app',None,None); D()
R(''); Wr('a','b','c'); Wr('a','d','e'); Wr('b','b','c'); Wr('a','f','g'); D()
R('[a]\r\nx=1'); Wr('a','y','2'); D(); Wr('b','y','2'); D()
R('[a]\r\nx=1\r\n\r\n\r\n[b]\r\ny=1\r\n\r\n'); Wr('a','z','2'); Wr('b','z','2'); Wr('c','z','2'); D()
R('[a]\r\nx=1\r\n; fim\r\n\r\n[b]\r\n'); Wr('a','z','2'); Wr('b','z','2'); Wr('a','X','5'); Wr('a','x','5'); D()
R('[a]\r\nx = 1\r\n[a]\r\nx=2\r\n'); Wr('a','x','9'); D(); Wr('a','x',None); D(); Wr('a',None,None); D()
# texto
for h in ('41','c3a7','f09f8eae','ff41','c341','e28241','f09f8e41','f08080','c080','eda080','f4908080','e2','80','f09f','c3','f8888080'):
    b=bytes.fromhex(h); o=(c.c_uint16*50)(); n=k.MultiByteToWideChar(65001,0,b,len(b),o,50)
    s=bytes(o)[:n*2].decode('utf-16-le','surrogatepass').encode('utf-32-le','surrogatepass'); put('M',h); res(' '.join('%x'%int.from_bytes(s[i:i+4],'little') for i in range(0,len(s),4)))
nz=c.windll.normaliz.NormalizeString; nz.argtypes=[c.c_int,c.c_wchar_p,c.c_int,c.c_void_p,c.c_int]
for s in ('ação','PÔRRA','Ǖ ẫ','한국어','é̱','a\u0301\u0323','ώ','й','Å','🎮x','日本が'):
    u=len(s.encode('utf-16-le'))//2; o=(c.c_uint16*99)(); n=nz(2,s,u,o,99); put('N',s); res(' '.join('%x'%ord(q) for q in bytes(o)[:n*2].decode('utf-16-le')))
k.lstrcmpiW.argtypes=[W,W]
for a,b in (('a','B'),('B','a'),('á','b'),('z','é'),('Ação','acao'),('Acao','ação'),('abc','ABC'),('abc','ABCD'),('Á','á'),('Contraste','Cor'),('É','F'),('nível','nitidez'),('','a'),('10','9'),('a b','ab'),('ç','c'),('ç','d')):
    r=k.lstrcmpiW(a,b); put('C',a,b); res(str((r>0)-(r<0)))
cm.close(); ou.close()
