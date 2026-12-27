"""Names the containers of bpe_shaders (and those of the executable, tools/renut_shader_dump.py) as the renderer looks them
up: <vs|ps>_<xxh3_64>.bin. usage: collect_shaders.py RAW_DIR OUT_DIR"""
import os, struct, sys, xxhash
n = 0
for f in os.listdir(sys.argv[1]):
    b = open(os.path.join(sys.argv[1], f), 'rb').read()
    k = 'vs' if struct.unpack_from('>I', b)[0] & 1 else 'ps'
    open(os.path.join(sys.argv[2], f'{k}_{xxhash.xxh3_64_hexdigest(b)}.bin'), 'wb').write(b); n += 1
print(n, 'named;', len(os.listdir(sys.argv[2])), 'in', sys.argv[2])
