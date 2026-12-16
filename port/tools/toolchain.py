"""The toolchain a port build directory was configured with (read from its CMakeCache.txt).

    tc = toolchain.Toolchain(build_dir)
    tc.tool("nm")   -> the binutils program for that target (MinGW i686 or arm-vita-eabi)
    tc.sym          -> the prefix C names get in object files: "_" on PE (PC), "" on ELF (Vita)
    tc.pe           -> True for PE/COFF objects (COMDAT sections named .text$name), False for ELF
"""
import os, re


class Toolchain:
    def __init__(self, build):
        cxx = ""
        cache = os.path.join(build, "CMakeCache.txt")
        if os.path.exists(cache):
            for line in open(cache, encoding="utf-8", errors="replace"):
                m = re.match(r"^CMAKE_CXX_COMPILER:\w+=(.*)$", line.strip())
                if m:
                    cxx = m.group(1)
                    break
        base = os.path.basename(cxx)
        m = re.match(r"^(.*-)(?:g\+\+|c\+\+)(?:\.exe)?$", base)
        self.prefix = m.group(1) if m else ""          # "arm-vita-eabi-" or ""
        self.bindir = os.path.dirname(cxx) if cxx else r"C:\msys64\mingw32\bin"
        self.pe = "vita" not in self.prefix and "linux" not in self.prefix
        self.sym = "_" if self.pe else ""
        self.cxx = cxx or self.tool("g++")

    def tool(self, name):
        for d in (self.bindir, r"C:\msys64\mingw32\bin", "/c/msys64/mingw32/bin"):
            for n in (self.prefix + name,):  # never a host tool for a cross target
                p = os.path.join(d, n + ".exe")
                if os.path.exists(p):
                    return p
                p = os.path.join(d, n)
                if os.path.isfile(p):
                    return p
        return self.prefix + name
