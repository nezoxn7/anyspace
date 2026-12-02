cc = clang
lflags = -lglfw -lvulkan
cflags ?= -O2
dflags ?= ''
mode ?= 0

ifeq ($(mode),1)
    dflags = -DDEBUG -Wall
endif
ifeq ($(mode),2)
    cflags = -O3 -march=native
	dflags = -DdontCheckFormats
endif

build/anyspace: src/main.c build/frag.spv build/vert.spv build/config.cfg
	$(cc) src/main.c -o build/anyspace $(lflags) $(cflags) $(dflags)

build/vert.spv: src/vert.vert
	glslc src/vert.vert -o build/vert.spv

build/frag.spv: src/frag.frag
	glslc src/frag.frag -o build/frag.spv

build/config.cfg: src/defaultCfg/config.cfg
	cp src/defaultCfg/config.cfg build/

.PHONY: test clean mkbuild

test: build/anyspace
	cd build && ./anyspace

clean:
	rm -rf build && mkdir build

mkbuild:
	mkdir -p build
