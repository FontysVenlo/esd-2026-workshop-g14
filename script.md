# AGENDA
1. Fundamental Concepts
2. Do you know your browser?
3. What is WebAssembly
4. How do we even use it? - demo
5. Exercises


# OLEK PART
# Fundamental Concepts

1. What is the difference between compiled and interpreted language?

**Compiled** 

- What is the output? For whom it is?
> The compiler translates our soruce code **ahead of time** to the machine code -
> instructuions that CPU (hardware) understands and executes directly.
- So that mean every machine can read this?
> No - its architecture specific - ARM different than x86.
- So if its for architecture every PC with that architecture can run this?
> No, because another variable is OS. Your program cannot do almost nothing on ur pc.
> Cannot open files, use monitor etc. It needs to kindly ask OS to do it for it.
> It does it through the **system calls** which is an OS API provided by ur OS.
- So compiled binary is targeted for combo of cpu architecture + OS.
- Examples: C, C++, Rust, Go

**Interpreted**
- So how it works? Whats happening there?
> The interpreter (compiled binary) reads the script while running, and **translates it and executes
it step by step**
> So the interpreter have ready made machine instructions for every case u can write and executes this.
> For example sees '+' sign in the script and have already the machine code for this
> The interpreter is compiled binary for ur specific architecture + OS - but someone already did that 
for each platform - so your script can run enywhere that have that interpreter.
- Examples? BASH

**Pros and Cons**
|   | Compiled | Interpreted |
|---|----------|-------------|
|speed | fast - nothing to translate | slower, tanslating cost time on every step |
|development | need to recompile on every change | change and run right away |
|portability | ship N binaries for each OS + arch | one script to rull them all |
|errors | can catch them before running | found only when program runs |
|use when | performance matters | development utility, speed not important |


**Middle ground**
So there is also something in the middle.
- Can we get the portability of interpreter and be fast as compiled?
> Many languages does that already. It compiles source code to an universal **bytecode** format.
> So thats the source digested into very simple assembly like instructions made for a virtual machine.
- Every machine has the 'virtual machine' that understands this format.
- Why is this fast?
> Parsing and checking happens once 'ahead of time'
> instructions are simple - so its easy and fast to run them
> Also there is something like JIT - compiler parses the bytecode on the run, but when see that some code
> executes often - it can compile it to the machinecode
> Who does this? Java, Python, JS

# Do u know ur browser?
- So, what language ur browser run? - JS - is it compiled or interpreted.
> Its actually also in the middle. JS takes the source code for you - than **ahead of time** translates
> it into own format bytecode - that is later parsed on the run by JS engine. But also checking for
> JIT usage. So u provide source code, and JS does the rest.
> Cannot do stuff on ur machine - asks Browser API to do so. 
- And what other language can your browser run?
> Its WebAssembly. So its another input to ur browser.
- If needed compare to Java


# LINDSEY PART
# And what is WebAssembly? 

### Some boring stuff
- It is called also "The Forth Language"
- Developed together by Mozilla, Google, Microsoft, Apple
- Anounced at 2015, MVP at 2017, and got W3C standard and reccomendation at 2019.

### What it is?
- It is a standard bytecode format. That is run by the interpreter - in this case  - in ur browser.
- Its low level - similar to assembly - and works on stack
- It have fixed types - and only 4 types - (i32, i64, f32, f64)
- it have own memory - that is just one linear byte array.
- compiles to machine code whan its loaded - so as soon as as ur browser fetches the file - it compiles 
 to machine code and can run at native speed.

### JS and WASM cooperation
**Show the diagram**
- Used to complement JS, not to replace it - JS is still a medium to interact with WASM.
- A wasm instance is closed - have no access to the DOM or browser API to do something. And that is done
with the import/exports:
    * Imports - what WASM can call from outside (JS)
    * Exports - what WASM provides outside (wasm functions JS can call)
- JS have access to the wasm's memory array.

### Languages
- So how do u write a wasm byte code? You dont - u compile to it. But from what language? A lot of them:
    * C / C++
    * Rust
    * Go
    * Zig
    * Java / Kotlin
- **This gives great reusability and portability** - We can use programs that we want outside of JS,
and let them run in the browser.
- Because its fast - we can also delegate the heavy computing into it, and leave JS to do its DOM stuff.

### Usage Examples
- Figma, Adobe programs in web, Google Earth, AutoCAD web, Games in browser..

### Interiors

**Data types**
- What can cross between JS and WASM?
> Only numbers - the 4 wasm types: i32, i64 (integers), f32, f64 (floats).
- So how do I pass a string, an array, a struct?
> You don't - directly. You put the bytes into the wasm memory and pass a **pointer** (just an i32).
- And a pointer is?
> Just a number - the index of a byte in the wasm memory.
- Who does this copying for strings?
> The Emscripten glue (`ccall`/`cwrap` with `'string'`) - copies the string into memory, passes the
> pointer. On return it reads the bytes from the pointer until `\0`.

**Memory**
- What is the wasm memory?
> One continuous block of bytes - a linear byte array. Everything from C lives there: stack, globals,
> static arrays, strings, malloc.
- Who can access it?
> WASM - its own memory, nothing else (sandbox: can't touch JS or browser memory).
> JS - can read and write the whole wasm memory. In Emscripten it's `Module.HEAPU8` (bytes),
> `HEAP32`, `HEAPF64`... - the same memory, different views.
- Is it a copy?
> No - JS looks at the same bytes C wrote. So big data (images, QR codes) doesn't need to cross the
> bridge - only the pointer does.
- Why is it called HEAP?
> Old Emscripten name for the whole memory - not only the C heap.

**Exports / imports**
- Exports?
> What WASM gives to the outside - functions JS can call (`_add`, `_make_qr`), and the memory itself.
> In Emscripten: `EXPORTED_FUNCTIONS` - only listed functions are visible, the rest is removed or hidden.
- Imports?
> What WASM needs from the outside - JS functions it can call. WASM can't print, read time, touch DOM
> by itself, so it imports it from JS.
> Example: `printf` in C -> calls an imported JS function from the glue -> `console.log`.
- What if the import is missing?
> The module doesn't start at all (`LinkError`) - every import must be provided when loading.
- Who wires this all together?
> The glue (`hello.js`) - loads the `.wasm`, gives it the imports, takes the exports, puts them into
> `Module`.

**Security**
- Is it safe to run some random compiled code from a website?
> Yes - as safe as JS. WASM runs in the same browser sandbox, with the same rules (same-origin, permissions).
- Can it read my files or call the OS?
> No - wasm has **no system calls** at all. It can only call the **imports** JS gave it. No import = no way to do it.
- Can it read memory outside its own?
> No - every memory access is checked to be inside its own linear memory. Outside = the program
> stops (trap). It can't see JS memory, browser memory or other tabs.
- Can it jump into some random code (like exploits in native programs)?
> No - the code is **validated** when loaded: types are checked, jumps go only to valid places,
> function calls are type checked. The return addresses (call stack) are not even in the linear
> memory - so a buffer overflow can't overwrite them.
- So it's 100% safe?
> No: bugs inside the wasm memory are still possible - a buffer overflow in C can still break
> its **own** data. But it stays inside the sandbox. And it can do everything JS can do
> (e.g. crypto mining) - so not safer than JS, but not more dangerous either.
