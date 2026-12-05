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
One big


