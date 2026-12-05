# Calculator: C logic in the browser

This document is just a written form of the demo shown, good to follow doing other exercises.

## What we want to build?
We want to build a tiny calculator, that takes 2 integers and adds them together. Also, we want
to put a header text to our website using C instead of html.
This is just very simple hello world example to understand how to use thing. So, you want to learn:

- how to compile C into WebAssembly (exported functions, wrapper)
- how to use your code inside `JS`
- `onRuntimeInitialized`, `ccall`, `cwrap`


## STEP 0
setup docker from main readme if not done before.

## STEP 1 - WRITE LOGIC IN C
Write your C code first. Create `hello.c` file.
What do we need? Something that will give us the text content of header.
So in C it is just a function that returns a string. Nothing else.
<details><summary>Solution</summary>

```c
const char *title(void) {
    return "CALCULATOR";
}
```
</details>

Than write another function that just adds 2 integers - needed for our calculator.
<details><summary>Solution</summary>

```c
int add(int a, int b) {
    return a + b;
}
```
</details>

## STEP 2 - COMPILE
Go to your docker terminal. There use Emscripten to compile your `.c` file into `.wasm`
Compile it to the `.wasm` with `Emscripten`, u have 2 choices:
1. the command yourself:
`emcc hello.c -o hello.js -sEXPORTED_FUNCTIONS=_title,_add -sEXPORTED_RUNTIME_METHODS=ccall,cwrap`
> - The `-sEXPORTED_FUNCTIONS` flag is where we specify which functions should be exported (seen by) to JS.
> - The `-sEXPORTED_RUNTIME_METHODS` flag is where we specify what wrapper methods we want to have in JS glue file.
2. We prewrote this command for you in the Makefile so you can only run `make compile` and it will do the same

The output of this compilation are 2 files:
- `hello.wasm` - the compiled wasm binary format
- `hello.js` - the glue file - that allowes us to use `hello.wasm` inside our JS.


## STEP 3 - DEFINE MODULE
Inside `index.html`, just before the `</body>` closing tag - include our glue js file

```
...
<p>= <span id="result"></span></p>

<script src="hello.js"></script>

</body>
</html>
```

Now lets define our Module with our logic that will run as soon as the `.wasm`
is fully loaded. Need to write it before the `hello.js` glue file - otherwise
we will overwrite its all work.     
See "EXPLENATION" if u want more details on this part.

```
  ...
  <p>= <span id="result"></span></p>

<script>
    var Module = {
        // this code in onRuntimeInitialized is run when the wasm instance is fully ready
        onRuntimeInitialized() {
            // our code here
        },
    };
</script>
<script src="hello.js"></script>

</body>
```

<details><summary>EXPLENATION</summary>

`Module` is just a normal JS object. Think of it as a **settings form** for the glue:
we fill it in first, then `hello.js` reads it.

The first thing `hello.js` does is this line (open `hello.js` and search for `var Module`):

```js
var Module = typeof Module !== 'undefined' ? Module : {};
```

In plain words: **"Is there already a Module? Then use it. If not, create an empty one."**

So there are 2 cases:
- we did NOT define Module - `hello.js` creates an empty one. The wasm loads fine, but
  nobody told it what code to run when it's ready.
- we DID define Module - `hello.js` uses ours, reads our settings from it, and then
  adds its own tools to the same object.

After `hello.js` runs, our Module contains both:

| We put in | `hello.js` adds |
|---|---|
| `onRuntimeInitialized` | `ccall`, `cwrap` |
| | `_title`, `_add` (our C functions) |

Why `onRuntimeInitialized`? The `.wasm` loads asynchronously - when `hello.js` is done,
the `.wasm` can still be downloading and compiling. If we call C too early, it fails.
So we give the glue a function, and the glue calls it when the wasm is ready - like the
buzzer in a restaurant that rings when your food is ready.

That's why the order matters:
```
<script>
    var Module = {                       // 1. we fill in the form
        onRuntimeInitialized() {         //    "call me when the wasm is ready"
            ...
        },
    };
</script>
<script src="hello.js"></script>         <!-- 2. glue reads our Module, adds its tools,
                                                 loads the .wasm and then calls our function -->
```

Rule to remember: **first `Module`, then the glue.**

So now we have space to write the code that should be run as soon as our `.wasm` was loaded.
</details>

## STEP 4 - UPDATE THE HEADER WITH CCALL

### CCALL
Ccall is singular call of a function from `.wasm` - we need to specify our types and values here.
Its mostly used for something we want to call only once - like some setup.
ccall usage:
```
Module.ccall("name_of_function_from_WASM", "return type", ["argument 1 type", "argument 2 type"], ["argument 1 value", "argument 2 value"])

example:
var result = Module.ccall("add", "number", ["number", "number"], [6, 3])
Calls an add fucntion - that returns number type, arguments types are 2 numbers, and the values we want to pass to this function is 6 and 3 
```

Use that to call our C `title()` function to get the string - and place it in our header.

<details><summary>Solution</summary>

```
<script>
    // var with DOM element
    var title = document.getElementById('title'); 
    var Module = {
        // runs when wasm is fully ready
        onRuntimeInitialized() {
            title.textContent = Module.ccall('title', 'string', [], []);
            // two last arguments are empty arrays because there are no arguments for this fucntion - so no types - no values
        },
    };
</script>
<script src="hello.js"></script>
```
</details>

Now go to the browser and check if you can see the header.


## STEP 4 - ADD FUNC WITH CWRAP
Now add the `add` wasm func to the add button. 
Instead of `ccall` (singular call) - we going to use `cwrap` - reusable JS wrapper

### CWRAP
Cwrap allows us to assign the `wasm` function into a JS variable - than we can use it as regular JS func.
Its good to use for a functions that would be reused many times through our code.

`cwrap` usage:
```
// assign function to the JS variable
const calculate = Module.cwrap('wasm_func_name', 'return type', ['arg 1 type', 'arg 2 type']);

example:

const add = Module.cwrap('add', 'number', ['number', 'number']);
// than just use it like this:
var result = add(2, 4);

```


Using `cwrap` attach our `add` function to the button onclick.
Do that also in the scope of `onRuntimeInitialized()` inside `Module`. Why?
Because we want to be sure that `wasm` and its `add` function are loaded before we assign it to the button.

When done - go to browser and check if its working.

<details><summary>Solution</summary>

```
<script>
    // header var
    var title = document.getElementById('title'); 

    // button var
    var addButton = document.getElementById('add');

    var Module = {
        onRuntimeInitialized() {
            title.textContent = Module.ccall('title', 'string', [], []);

            const add = Module.cwrap('add', 'number', ['number', 'number']);
            addButton.onclick = () => {
                const a = Number(document.getElementById('a').value);
                const b = Number(document.getElementById('b').value);
                document.getElementById('result').textContent = add(a, b); 
            }
        },
    };
</script>
<script src="hello.js"></script>
```
</details>

