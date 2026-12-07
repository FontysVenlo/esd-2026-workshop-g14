# 1. terminal program: the library + our qr.c, run with ./qr "some text"
native: qr.c qrcodegen.c
	gcc qr.c qrcodegen.c -o qr

# 2. for the browser: the same files, export only our 3 functions
compile: qr.c qrcodegen.c
	emcc qr.c qrcodegen.c -o qr.js \
		-sEXPORTED_FUNCTIONS=_make_qr,_get_qr \
		-sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8

clean:
	rm -f qr qr.js qr.wasm

.PHONY: native compile clean
