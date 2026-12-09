# Blur: JS vs WASM - who is faster?

## WRITING TO THE WASM MEMORY
In the QR exercise we only **read** the wasm memory: C made the QR code, and JS looked at it
with `Module.HEAPU8[ptr]`.

Now it's the other way too: the camera frame is in **JS**, and C needs it. C can't see JS
arrays - only its own wasm memory. So JS has to **write** the frame into the wasm memory,
and later **read** the result back.

### `HEAPU8.set` - copy a JS array INTO the wasm memory
```js
Module.HEAPU8.set(array, ptr);
```
"Take all the bytes from `array` and put them into the wasm memory, starting at `ptr`."

Example:
```js
var array = [7, 8, 9];
Module.HEAPU8.set(array, 70000);
// now: HEAPU8[70000] = 7, HEAPU8[70001] = 8, HEAPU8[70002] = 9
```

```
JS:             array = [ 7  8  9 ]
                          │  │  │      .set(array, 70000)
                          ▼  ▼  ▼
wasm memory:  ... ? ? ? [ 7  8  9 ] ? ? ? ...
                          ^
                          ptr = 70000
```

### `HEAPU8.subarray` - take a PIECE of the wasm memory
```js
var piece = Module.HEAPU8.subarray(start, end);
```
"Give me the bytes from `start` to `end`" (`end` not included).

The piece is **not a copy** - it's like a window: you look at the same bytes in the wasm memory,
just only at that part.

Example:
```js
var piece = Module.HEAPU8.subarray(70000, 70003);
// piece = [7, 8, 9] - the 3 bytes at 70000, 70001, 70002
```

```
wasm memory:  ... ? ? ? [ 7  8  9 ] ? ? ? ...
                          ^         ^
                        start      end
                          └────┬────┘
                        piece = [ 7  8  9 ]
```

So to get N bytes from `ptr`: `subarray(ptr, ptr + N)`.

### `.set` on a JS array - copy the piece OUT
`.set` isn't something special from wasm - it's a normal JS function. Every byte array in JS
has it, `HEAPU8` too (`HEAPU8` is just a big JS byte array that looks at the wasm memory).

So the same `.set` works on our JS arrays:
```js
jsArray.set(other);    // copy all bytes from `other` into `jsArray` (from the start)
```

Example - the piece from above into a JS array:
```js
var result = new Uint8Array(3);    // [0, 0, 0]
result.set(piece);                 // [7, 8, 9]
```

```
wasm memory:  ... ? ? ? [ 7  8  9 ] ? ? ? ...
                          │  │  │      subarray(70000, 70003) → piece
                          ▼  ▼  ▼
JS:            result = [ 7  8  9 ]    result.set(piece)
```

### All together
```
              HEAPU8.set(array, ptr)                subarray + .set
   JS array ─────────────────────────▶ wasm memory ─────────────────▶ JS array
                                       (C works here)
```

## HOW THE PROGRAM WORKS
Open the page - it already works with the **JS blur**. Here's what happens:

### 1. The camera frame = a buffer of bytes
Every camera frame is drawn on the canvas, and we take its pixels as one long array - `src`.
Every pixel = **4 bytes: R G B A** (red, green, blue, alpha), row by row:

```
src = [ R G B A | R G B A | R G B A | ... ]
        pixel 0   pixel 1   pixel 2
```

640 x 480 pixels x 4 bytes = about 1.2 MB per frame. The blur reads `src` and writes the
blurred picture into `dst` - an array of the same size.

### 2. `frame()` and the SWITCH button
`frame()` is the JS function that draws the frames on the canvas, again and again - that's
our video. Inside it, the **SWITCH** button decides which blur runs on `src`:

```
               camera
                 │
                 ▼
   src = [ R G B A | R G B A | ... ]
                 │
          SWITCH: JS or WASM?
         ┌───────┴────────────┐
         ▼                    ▼
   blurJS(src, dst)     blurWASM(src, dst)
   already done         YOUR job: call the C blur
         │                    │
         └───────┬────────────┘
                 ▼
   dst = [ R G B A | R G B A | ... ]
                 │
                 ▼
               canvas  +  "blur: 14.2 ms / frame | 45 FPS"
```

**The goal:** connect the C `blur` to `blurWASM`, then SWITCH between JS and WASM and see
the performance difference.

## WHAT TO DO - STEP BY STEP

1. **Inspect the C code** - open `blur.c`. Everything is given:
   - `src_buff` - JS puts the camera frame here
   - `dst_buff` - `blur` puts the result here
   - `get_src()`, `get_dst()` - return where the buffers start (a pointer - for JS just a number)
   - `blur(width, height, r)` - the same blur as `blurJS` in `index.html`, just in C

2. **Compile it** - run `make compile`, or write your own `emcc` command
   (export `_blur`, `_get_src`, `_get_dst` and `HEAPU8` - compare with the `Makefile`).

3. **Jump to line 117 in `index.html`** (`WASM PART - YOUR CODE`) and follow the steps
   in the comments there. Don't forget to attach the glue `blur.js` at the very bottom.

4. **Test it** - click **SWITCH** to WASM and compare the ms / frame and FPS with JS.
