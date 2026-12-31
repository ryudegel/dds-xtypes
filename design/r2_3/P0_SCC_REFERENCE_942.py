"""Small independent XCDR2 LE encoder for the DCR-942 Annex B fixture only."""
from hashlib import md5
from struct import pack

def digest(data):
    return md5(data, usedforsecurity=False).digest()[:14]

def u32(n):
    return pack('<I', n)

def align(data):
    return data + bytes(-len(data) % 4)

def block(data):
    return u32(len(data)) + data

def string(name):
    return block(name.encode() + bytes(1))

def sequence(items):
    return block(u32(len(items)) + b''.join(align(x) for x in items[:-1]) + items[-1])

def domain(complete):
    kind = bytes([0xf2 if complete else 0xf1])
    def component(group, index):
        return b'\xb0\0' + block(kind + group + b'\0' + u32(2) + u32(index))

    def structure(name, fields):
        header = b'\0'
        if complete:
            header += bytes(3) + string(name)
        members = []
        for i, (field, ref) in enumerate(fields, 1):
            data = u32(i) + b'\1\0' + ref
            detail = align(data) + string(field) + bytes(2) if complete else data + digest(field.encode())[:4]
            members.append(block(detail))
        return block(kind + b'\x51\1\0' + align(block(header)) + sequence(members))

    def recursive(name, label, extra):
        def encode(group):
            root = structure(name, [(label, component(group, 2))] + extra)
            header = u32(4) + bytes(int(complete))
            element = b'\1\0' + component(group, 1) + bytes(2 * int(complete))
            seq = block(kind + b'\x60\0\0' + align(block(header)) + block(element))
            return sequence([root, seq])
        key = digest(encode(bytes(14)))
        return key, encode(key)

    leaf = structure('Leaf', [('value', b'\4')])
    child, child_body = recursive('Child', 'children', [])
    parent, parent_body = recursive('Parent', 'parents',
        [('child', component(child, 1)), ('leaf', kind + digest(leaf))])
    envelope = structure('Envelope', [('payload', component(parent, 1))])
    for key, body in [(parent, parent_body), (digest(leaf), leaf), (child, child_body), (digest(envelope), envelope)]:
        print(key.hex(), len(body), body.hex())

if __name__ == '__main__':
    domain(True)
    domain(False)
