# QR code generator: reading C memory from JS

This document is just a written form of the exercise, good to follow step by step.

## What do we want to build?
A page with a text field - you type, and a QR code appears. Then you scan it with your phone.

We don't write the QR code logic ourselves. We use a real, existing C library:
[QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) by Project Nayuki (MIT license).
It was written for normal programs - not for the web. We compile it to WebAssembly together
with a few lines of our own code.

The drawing on the page is already done for you. **Your job is the memory part**: C leaves the
QR code in the wasm memory, and you read it from JS.

So, you want to learn:

- how to compile a library together with your own C code
- what the wasm memory is, and how JS reads it (`HEAPU8`)
- how a 2D picture is stored in 1D memory (rows, `size`, pointer)


## WHAT IS A QR CODE - FOR A COMPUTER?
A QR code is just a square grid of black and white squares (they are called **modules**).
For a computer it's a grid of numbers: **`1` = black, `0` = white**.

This is the QR code for the text `HELLO` - 21 x 21 squares:

```
                    x →
       0 1 2 3 4 5 6 7 8 9 ...                 ... 20
  y  0 1 1 1 1 1 1 1 0 0 1 0 0 1 0 1 1 1 1 1 1 1
  ↓  1 1 0 0 0 0 0 1 0 0 0 1 0 0 0 1 0 0 0 0 0 1
     2 1 0 1 1 1 0 1 0 0 0 0 0 1 0 1 0 1 1 1 0 1
     3 1 0 1 1 1 0 1 0 0 1 1 0 1 0 1 0 1 1 1 0 1
     4 1 0 1 1 1 0 1 0 1 1 0 1 1 0 1 0 1 1 1 0 1
     5 1 0 0 0 0 0 1 0 0 1 1 1 0 0 1 0 0 0 0 0 1
     6 1 1 1 1 1 1 1 0 1 0 1 0 1 0 1 1 1 1 1 1 1
     7 0 0 0 0 0 0 0 0 1 1 0 0 1 0 0 0 0 0 0 0 0
     8 0 0 1 1 0 0 1 1 1 0 1 1 1 1 1 0 1 0 0 0 0
     9 0 1 1 0 1 1 0 0 1 1 0 1 1 1 0 1 0 1 1 1 1
    10 0 0 1 1 1 0 1 0 0 0 1 1 1 0 0 1 1 0 1 0 0
    11 1 1 1 0 1 1 0 0 0 1 0 0 1 0 1 0 0 0 1 1 0
    12 1 0 0 1 1 1 1 1 1 1 1 0 1 1 0 0 1 0 1 0 0
    13 0 0 0 0 0 0 0 0 1 1 1 0 0 0 0 1 0 0 1 1 0
    14 1 1 1 1 1 1 1 0 1 0 0 0 1 0 0 0 1 0 0 1 1
    15 1 0 0 0 0 0 1 0 0 1 0 1 1 1 0 0 0 1 0 0 1
    16 1 0 1 1 1 0 1 0 0 1 0 0 1 1 1 0 0 1 0 0 1
    17 1 0 1 1 1 0 1 0 1 0 0 0 1 1 1 0 1 0 0 1 0
    18 1 0 1 1 1 0 1 0 1 0 1 0 1 1 0 0 1 0 1 0 0
    19 1 0 0 0 0 0 1 0 0 1 1 0 0 1 0 0 1 1 0 0 0
    20 1 1 1 1 1 1 1 0 0 0 0 0 0 1 0 1 0 0 0 1 0
```

See the 3 big squares in the corners (the `1 1 1 1 1 1 1` blocks)? Those are the markers your
phone looks for. Every QR code has them.

The QR code is always a square: **`size` x `size`**. `size` depends on how much text you put in:
21, 25, 29 ... up to 177. Longer text = more squares. The library picks it for you.

### In memory there are no rows
Memory is not a table - it's **one long line of bytes**. So C stores the grid **row by row**:
first all of row 0, right after it all of row 1, and so on. One square = one byte.

```
the grid:               in memory:
  0 1 2   (x)
0 a b c                 index:   0 1 2   3 4 5   6 7 8
1 d e f                 value:   a b c | d e f | g h i
2 g h i                          row 0   row 1   row 2
(y)
```

This is a 3 x 3 example (`size` = 3). Look:
- row 0 starts at index `0`
- row 1 starts at index `3` - because row 0 took 3 bytes
- row 2 starts at index `6` - because rows 0 and 1 took 3 bytes each
- `e` is in row 1, column 1 → index `3 + 1` = `4`

Keep this picture in mind - you will need it in STEP 6.


## STEP 0
Setup docker from main readme if not done before.
In your docker terminal go to this exercise:
```
cd 03_qrcode
```


## STEP 1 - LOOK AT THE FILES

| File | Who wrote it | What it is |
|---|---|---|
| `qrcodegen.c`, `qrcodegen.h` | the library author | the library, **not changed** - ~1000 lines of QR code math |
| `qr.c` | us | our small C API on top of the library + `main` for the terminal |
| `index.html` | us | the page, with ready-made drawing helpers |

The library itself is not easy to call - look at `qrcodegen_encodeText` in `qrcodegen.h`:
8 arguments, 2 buffers, enums... So in `qr.c` we made a **simple API** - 3 functions:

| Function | What it does |
|---|---|
| `int make_qr(const char *text)` | makes the QR code for `text` and stores it in `qr_buff`. Returns `0` if the text is too long |
| `unsigned char *get_qr(void)` | returns a **pointer** to `qr_buff` - where the squares are |
| `int get_size(void)` | returns `size` - how many squares in one row |

`qr_buff` is the grid from above: `size * size` bytes, row by row, `1` = black, `0` = white.


## STEP 2 - RUN IT IN THE TERMINAL
First, as a normal program:
1. the command yourself: `gcc qr.c qrcodegen.c -o qr`
2. or `make native`

```
./qr "https://webassembly.org"
```

You should see a QR code in the terminal. **Scan it with your phone** - it works.
(If it's too big, make the terminal bigger or use a shorter text.)

Look at `print_terminal` in `qr.c` - this is the C version of what you will do in JS.


## STEP 3 - COMPILE FOR THE BROWSER
```
emcc qr.c qrcodegen.c -o qr.js -sEXPORTED_FUNCTIONS=_make_qr,_get_qr,_get_size -sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8
```
Or `make compile` - same command.

- 2 `.c` files → one `qr.wasm`. The library is inside it too, but JS can only see the 3 functions
  we exported.
- `HEAPU8` - new in the list. You need it to read the memory - see the next step.
- You'll see a warning: `main is defined ... but _main is not in EXPORTED_FUNCTIONS`.
  That's fine - `main` is for the terminal. In the browser, our page calls the functions.


## STEP 4 - THE WASM MEMORY AND HEAPU8
Read this before you code.

The wasm has **one block of memory** - one long line of bytes. Everything from C lives there:
the stack, global and static variables (our `qr_buff` too), strings, `malloc`...

```
wasm memory
┌─────────┬─────────────────────────────────────┬──────────────┐
│  stack  │  globals, static arrays, strings... │  malloc ...  │
└─────────┴─────────────────────────────────────┴──────────────┘
byte 0                ↑
                      qr_buff is somewhere here, e.g. at byte 69120
```

- A **pointer** in wasm is just a **number** - the index of a byte in this memory.
  So `get_qr()` doesn't give JS an array - it gives a number like `69120`:
  "qr_buff starts at byte 69120".
- **`Module.HEAPU8`** is this whole memory, seen from JS as an array of bytes.
  `U8` = unsigned 8 bit = one byte per index, values 0-255.
  It's not a copy - JS looks at the same bytes C wrote.

Example: if a pointer is `500`, then:
```js
Module.HEAPU8[500]       // the byte at address 500 - the first one
Module.HEAPU8[500 + 1]   // the next byte
Module.HEAPU8[500 + 7]   // 7 bytes further
```

> Why "HEAP" if `qr_buff` is a static array, not `malloc`? It's just an old Emscripten name -
> `HEAP` means the **whole** wasm memory, not only the C heap.


## STEP 5 - CALL C, GET THE POINTER AND THE SIZE
In `index.html` you find a `<script>` with the **GIVEN** helpers. Don't change it. Below it,
where it says `your script goes here`, set up the `Module` and the glue - same as in the
previous exercises. **First `Module`, then the glue** - this time `qr.js`.

Inside `onRuntimeInitialized`:
1. `cwrap` the 3 functions. Remember how it looks:
   ```js
   // example from 01_hello:
   const add = Module.cwrap('add', 'number', ['number', 'number']);
   ```
   - `make_qr` takes a `'string'`, returns a `'number'`
   - `get_qr` and `get_size` take nothing (`[]`), return a `'number'`
2. call `makeQr` with the text from the input (`#text`)
3. get the pointer and the size, `console.log` both

**Check:** for `https://webassembly.org` the size is `25`. The pointer is some big number.


## STEP 6 - READ THE SQUARES FROM MEMORY
This is the main part. You have `ptr` and `size`. Where is the square in column `x`, row `y`?

Go back to the 3 x 3 picture above, and think:
- the first square (`x = 0`, `y = 0`) is at `ptr`
- row 0 is the first `size` bytes. So square `x` of row 0 is at `ptr + x`
- where does row 1 start? Row 2? Row `y`?

Example - printing the first 5 squares of row 0 to the console:
```js
let line = '';
for (let x = 0; x < 5; x++) {
    line += Module.HEAPU8[ptr + x] + ' ';
}
console.log(line);    // 1 1 1 1 1 - the top of the left corner marker
```

**Your task:** print the **whole** QR code to the console - all rows, all squares - like the
`HELLO` grid at the top. You need 2 loops: one for `y` (rows), one for `x` (squares in a row).
The hard part is the index: square `x` in row `y`. Find the formula with the 3 x 3 example
(`e` = row 1, column 1 → index 4).

**Check:** try the text `HELLO` - your console should show exactly the grid from the top.
The corners should have the `1 1 1 1 1 1 1` markers.

> Wrong formula? A typical result: the corners are not square, or the grid looks shifted.


## STEP 7 - DRAW IT
Now use the same 2 loops, but instead of `console.log` draw the black squares.
The helpers from the GIVEN part:

| Helper | What it does |
|---|---|
| `clearCanvas()` | paints the canvas white - call it first |
| `drawSquare(x, y, size)` | draws **one** black square at column `x`, row `y` |
| `showInfo(text)` | shows a text under the QR code, e.g. the size |

Example:
```js
clearCanvas();
drawSquare(0, 0, 25);   // black square in the top left corner
drawSquare(24, 0, 25);  // black square in the top right corner
```

You only draw the **black** squares (where the byte is `1`) - the white ones are already there.

**Check:** reload, scan it with your phone.


## STEP 8 - UPDATE WHILE TYPING
Make it live: every time the text changes, make the QR code again and draw it.
Put your code from `makeQr(...)` to the end into a function `draw()`, then:
```js
input.oninput = draw;   // call draw() on every change of the input
draw();                 // and once at the start
```

Type something - the QR code changes on every key. Watch `showInfo`/the console:
the longer the text, the bigger `size` (21, 25, 29...).

The whole idea once more:
**JS** gives a string → **C** (with the library) writes the squares into `qr_buff` in the
**wasm memory** → **JS** gets only 2 numbers (the pointer and the size) → reads the bytes
through `HEAPU8` → draws.
Only numbers crossed the bridge - the QR code itself never left the memory.


## EXTRA TASKS

### 1. Too long text
Paste a very long text (a few thousand characters). `make_qr` returns `0` then - the text
doesn't fit even in the biggest QR code. Show `text too long` instead of drawing.

### 2. Download as PNG
Add a button that downloads the QR code as a picture.
Hint: `canvas.toDataURL('image/png')` gives the picture as a link - put it into an `<a>` with a
`download` attribute and call `.click()` on it.

### 3. Error correction - change the C side
QR codes still scan when a part is covered. How much depends on the error correction level:
`LOW` (7%), `MEDIUM` (15%), `QUARTILE` (25%), `HIGH` (30%). Now it's always `MEDIUM` (in `qr.c`).
Add an `int` argument to `make_qr` (0 = low ... 3 = high), pass it to the library instead of
`qrcodegen_Ecc_MEDIUM` (as `(enum qrcodegen_Ecc)ecl`), and add a `<select>` to the page.
Recompile - with a higher level the same text gives a bigger QR code.

### 4. Mirror it
Change only the index formula so the QR code is drawn mirrored (or rotated). Does your phone
still scan it?


## When something doesn't work

| Problem | Fix |
|---|---|
| `undefined symbol: qrcodegen_...` / `undefined reference` | you forgot `qrcodegen.c` in the compile command |
| `./qr: cannot execute binary file` / `exec format error` | it's a Linux program - on Windows or macOS run it in the docker terminal |
| the QR code in the terminal doesn't scan | make the terminal bigger, so the lines don't wrap |
| `'HEAPU8' was not exported` | add it to `EXPORTED_RUNTIME_METHODS` |
| `Cannot call unknown function get_size` | add `_get_size` to `EXPORTED_FUNCTIONS` |
| `onRuntimeInitialized` never runs | `var Module = {...}` must be **before** `<script src="qr.js">` |
| `clearCanvas is not defined` | your script must be **after** the GIVEN `<script>` |
| the console shows only `0`s / `undefined` | call `makeQr` **before** `getQr` and `getSize` |
| the picture is a mess, the corners are not squares | check the index formula - see the 3 x 3 example |

Stuck? The full solution is in the `solution/` folder.
