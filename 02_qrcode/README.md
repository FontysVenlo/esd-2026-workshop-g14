# QR code generator: reading C memory from JS

In this exercise we take a real C program - a QR code generator, built on an existing C library
([QR Code generator library](https://github.com/nayuki/QR-Code-generator) by Project Nayuki, MIT license) -
and run it in the browser. You type a text, click **Generate**, and the QR code appears.
You can scan it with your phone.

The goal:
- see that we can **port a program** written in a language that compiles to WebAssembly (here C)
  and run it in the browser - the C code doesn't even know it runs there
- learn how the **wasm memory** works, and how to reach it from **JS**

## WHAT IS A QR CODE - FOR A COMPUTER?
A QR code is a square grid of black and white squares.
For a computer it's just a grid of numbers: **`1` = black, `0` = white**.

A tiny example, 6 x 6 (a real QR code is bigger - at least 21 x 21 - but the idea is the same):

```
         x →
       | 0 1 2 3 4 5
     --|------------
  y  0 | 1 1 1 0 1 0
  ↓  1 | 1 0 1 0 0 1
     2 | 1 1 1 0 1 1
     3 | 0 0 0 1 0 0
     4 | 1 0 1 1 0 1
     5 | 0 1 0 0 1 1
```

### How is it stored in memory?
Memory is not a table - it's **one long line of bytes**. So the grid is stored **row by row**:
first the whole row 0, right after it the whole row 1, and so on. One square = one byte.

The same 6 x 6 grid in memory:

```
1 1 1 0 1 0 | 1 0 1 0 0 1 | 1 1 1 0 1 1 | 0 0 0 1 0 0 | 1 0 1 1 0 1 | 0 1 0 0 1 1
   row 0         row 1         row 2         row 3         row 4         row 5
```

## THE WASM MEMORY
The wasm has **one continuous block of memory** - one long line of bytes. Everything from C
lives there: variables, arrays, strings... Our QR code too - somewhere in the middle:

```
wasm memory:  ... ? ? ? | 1 1 1 0 1 0 | 1 0 1 0 0 1 | ... | 0 1 0 0 1 1 | ? ? ? ...
                          ^
                          ptr = 70000  (the address where our QR code starts)
```

To find something in this memory you need a **pointer** - and in wasm a pointer is **just a
number**: the index of a byte. So when C returns a pointer to JS, JS gets a plain number,
like `70000`.

### JS can read the wasm memory
JS can't see C variables - it doesn't know `qr_buff` exists. But it can see the **whole wasm
memory**: in JS it is `Module.HEAPU8` - an array of bytes (`U8` = unsigned 8 bit, one byte per
index). It's not a copy - JS looks at the same bytes C wrote.

So the plan is: C tells JS **where** the QR code is (the pointer), and JS reads it from there.

```
┌─ JS (index.html) ──────────────────────────────────────────────┐
│                                                                │
│   ptr = getQr();        // C gives the address: 70000          │
│   Module.HEAPU8[ptr];   // read the byte at address 70000      │
│                                                                │
│                        │                                       │
└────────────────────────┼───────────────────────────────────────┘
                         │ ptr = 70000
┌────────────────────────┼── WASM (qr.c + library) ──────────────┐
│                        ▼                                       │
│   memory:  ... ? ? ? | 1 1 1 0 1 0 | 1 0 1 0 0 1 | ... | ? ? ?  │
│                        qr_buff starts here                     │
│                                                                │
└────────────────────────────────────────────────────────────────┘
```

```js
Module.HEAPU8[ptr]        // the first byte of our QR code
Module.HEAPU8[ptr + 1]    // the next one
```

## THE C CODE
Open `qr.c`. The QR code math is done by the library (`qrcodegen.c`) - our code is just a small,
simple API on top of it. The important parts:

**1. The buffer** - a static array of bytes, where the QR code is stored:
```c
static unsigned char qr_buff[177 * 177];
```
177 x 177 is the biggest possible QR code, so any QR code fits. It's `static` - it lives the whole
time at the same place in the wasm memory.

**2. `make_qr`** - gives the text to the library, and saves the result into `qr_buff`
(row by row, `1` = black, `0` = white):
```c
int make_qr(const char *text);
```
It returns the **size** - how big the square is: how many bytes are in one row (and one column).
For example `25` = 25 x 25 squares = 625 bytes. (`0` = the text is too long.)

**3. `get_qr`** - returns a **pointer** to `qr_buff`:
```c
unsigned char *get_qr(void);
```
That's where in the wasm memory `qr_buff` starts - for JS it's just a number, like `70000`.

So JS needs only these 2 functions: `make_qr` → the size, `get_qr` → where it is.
(`main` and `print_terminal` are only for the terminal version - the browser doesn't use them.)

## JS - LOAD THE WASM
Quick reminder from `01_hello`:

1. Compile - you get `qr.wasm` and the glue `qr.js`. You can use the `Makefile`: `make compile`.
2. The `Module` with `onRuntimeInitialized` is **already defined** for you in `index.html` -
   the code inside it runs when the wasm is fetched and ready. Your code goes there.
3. In `index.html`, at the bottom - just before `</body>`, **after** the `<script>` with the
   `Module` - attach the glue:
   ```html
   <script src="qr.js"></script>
   ```

Remember: **first `Module`, then the glue.** The glue picks up our `Module`, loads `qr.wasm`,
and when it's ready, calls our `onRuntimeInitialized`.

## JS - CALL C WITH CWRAP
Quick reminder from `01_hello`: `cwrap` turns an exported C function into a normal JS function.
Wrap it once, then call it as many times as you want:

```js
const jsFunc = Module.cwrap('c_func_name', 'return type', ['arg 1 type', 'arg 2 type']);

// example from 01_hello:
const add = Module.cwrap('add', 'number', ['number', 'number']);
var result = add(2, 4);
```

Use it to call our C functions from JS - `make_qr` and `get_qr`.
Do it inside `onRuntimeInitialized` - the C functions exist only when the wasm is ready.

## WHAT TO DO - STEP BY STEP

1. **Check the C code** - open `qr.c`, find `qr_buff`, `make_qr` and `get_qr`.

2. **Compile it** with `emcc`, exporting what JS needs. Reminder of how the command looks:
   ```
   emcc file1.c file2.c -o out.js -sEXPORTED_FUNCTIONS=_func1,_func2 -sEXPORTED_RUNTIME_METHODS=cwrap,...
   ```
   - which C functions does JS call? (remember the `_` in front)
   - don't forget the library file - `make_qr` needs it
   - to read the memory from JS you need `HEAPU8` - add it to the runtime methods

   Or just run `make compile` - the full command is prewritten in the `Makefile`
   (open it and compare with yours).

3. **Attach the glue** `qr.js` at the bottom of `index.html` - after the `Module`
   (it's already defined for you).

4. **`cwrap` the C functions** - inside `onRuntimeInitialized`.

5. **Call them and draw the QR code:**
   - call `make_qr` with the text from the input → you get the **size**
   - call `get_qr` → you get the **pointer**
   - use the pointer and `Module.HEAPU8` to go through the wasm memory - row by row,
     square by square
   - for every `1` (black square) draw it on the canvas with the helper `drawCell(x, y, size)`
     (and clear the canvas first with `clearCanvas()`)
   - do it all in one function, and call it from the **Generate** button
