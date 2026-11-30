"""Write a C source defining `const unsigned char <name>[]` + `<name>_size` from a file."""
import sys
src, dst, name = sys.argv[1:4]
data = open(src, "rb").read()
with open(dst, "w") as f:
    f.write("#include <stddef.h>\nconst unsigned char %s[] = {\n" % name)
    for i in range(0, len(data), 16):
        f.write("  " + ",".join(str(b) for b in data[i:i + 16]) + ",\n")
    f.write("};\nconst size_t %s_size = %d;\n" % (name, len(data)))
