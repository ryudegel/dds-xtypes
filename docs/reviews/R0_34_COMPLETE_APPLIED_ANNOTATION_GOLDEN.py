"""Independent fixed Annex B fixture calculation. No production codec imports."""
import hashlib
import struct

class Fixture:
    def __init__(self): self.b = bytearray()
    def raw(self, v): self.b.extend(v)
    def num(self, fmt, v):
        n = struct.calcsize('<'+fmt)
        self.raw(bytes((-len(self.b)) % min(n, 4)))
        self.raw(struct.pack('<'+fmt, v))
    def u8(self,v): self.num('B',v)
    def u16(self,v): self.num('H',v)
    def u32(self,v): self.num('I',v)
    def i32(self,v): self.num('i',v)
    def string(self,v):
        v=v.encode('utf-8')+b'\0'; self.u32(len(v)); self.raw(v)
    def frame(self,body):
        self.u32(0); start=len(self.b); body(); struct.pack_into('<I',self.b,start-4,len(self.b)-start)
    def seq(self,bodies):
        def body():
            self.u32(len(bodies))
            for member in bodies: self.frame(member)
        self.frame(body)
    def result(self): return self.b.hex(),hashlib.md5(self.b).digest()[:14].hex()

def alias():
    w=Fixture()
    def type_builtin():
        w.u8(1); w.frame(lambda:(w.u8(1),w.string('BEFORE_DECLARATION'),w.string('cpp'),w.string('text')))
    def member_builtin():
        w.u8(1)
        w.frame(lambda:(w.u8(1),w.string('m'),w.u8(1),w.u8(4),w.i32(-2),w.u8(1),w.u8(4),w.i32(5),w.u8(0)))
    def body():
        w.u8(0xf2);w.u8(0x30);w.u16(0)
        w.frame(lambda:(type_builtin(),w.u8(0),w.string('M::Measure')))
        w.frame(lambda:(w.u16(0),w.u8(4),member_builtin(),w.u8(0)))
    w.frame(body);return w.result()

def annotated_struct():
    w=Fixture()
    note_id=bytes.fromhex('6c674da01afeda2057407592b359')
    def param():
        w.raw(hashlib.md5(b'count').digest()[:4]);w.u8(4);w.i32(42)
    def application(params):
        w.u8(0xf2);w.raw(note_id);w.u8(params is not None)
        if params is not None: w.seq(params)
    def custom(params):
        w.u8(1);w.seq([lambda:application(params)])
    def member():
        w.u32(1);w.u16(1);w.u8(4);w.string('x');w.u8(0);custom(None)
    def body():
        w.u8(0xf2);w.u8(0x51);w.u16(1)
        w.frame(lambda:(w.u8(0),w.u8(0),custom([param]),w.string('M::Applied')))
        w.seq([member])
    w.frame(body);return w.result()

if __name__=='__main__':
    for name,fn in [('builtin_alias',alias),('custom_struct',annotated_struct)]:
        data,digest=fn();print(name,len(data)//2,data,digest)
