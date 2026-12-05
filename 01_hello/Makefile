compile: hello.c 
	emcc hello.c -o hello.js \
		-sEXPORTED_FUNCTIONS=_title,_calculate \
		-sEXPORTED_RUNTIME_METHODS=ccall,cwrap 

clean:
	rm -f hello.js hello.wasm

