# package multiline {#package-multiline}

Multi-line string defaults must stay inside their indented code block.


## Variables {#Variables}

---

### variable continued {#variable-continued}

__Default:__

    "a long \
    string"

line continuation

---

### variable multi {#variable-multi}

__Default:__

    "first line
    second line
      third line, indented"

string spanning more lines

---

### variable single {#variable-single}

__Default:__

    "one line"

single line string

## Functions {#Functions}

---

### function f {#function-f}

__Syntax:__

```text
f(text="top
bottom")
```

function with a multi-line default

## Modules {#Modules}

---

### module m {#module-m}

__Syntax:__

    m(text="top
    bottom")

module with a multi-line default

