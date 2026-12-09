# for the browser: export blur and the 2 getters, and HEAPU8 to reach the memory from JS
# -O3: let the compiler optimize - try without it and compare the times!
compile: blur.c
	emcc blur.c -o blur.js -O3 \
		-sEXPORTED_FUNCTIONS=_blur,_get_src,_get_dst \
		-sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8

clean:
	rm -f blur.js blur.wasm

.PHONY: compile clean
