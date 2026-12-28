"""usage: patch-heap.py <in base.o> <out base.o>   Native heap share 60 % -> 68 %: 'sub x0,x0,x2' -> 'add x0,x0,x2' ((16-1)*4 -> (16+1)*4) in __libnx_initheap."""
import sys
b = bytearray(open(sys.argv[1], 'rb').read())
I = lambda *w: b''.join(x.to_bytes(4, 'little') for x in w)
old = I(0xd37cec40, 0xcb020000, 0xb24063e2, 0x8b020062, 0x8b000840)
assert b.count(old) == 1, 'pattern not unique'
p = b.index(old) + 4; b[p:p+4] = I(0x8b020000); open(sys.argv[2], 'wb').write(b); print('patched at', hex(p))
