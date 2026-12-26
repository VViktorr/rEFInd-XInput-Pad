import sys,struct
b=open(sys.argv[1],'rb').read()
pe=struct.unpack_from('<I',b,60)[0]
assert b[pe:pe+4]==b'PE\0\0'
base=struct.unpack_from('<Q',b,pe+48)[0]
size=struct.unpack_from('<I',b,pe+80)[0]
assert size>0
print(hex(base+((size+4095)&~4095)))
