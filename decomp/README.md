Decomp
======

The source in `src/` compiles with Turbo C++ 3.0 to the exact same bytes as the original CARNAGE.EXE.  
All 179 functions and all the initialised data match.  
Names come from the debug info left in the original exe. Nothing is guessed.

| Module | Functions | Bytes |
|---|---|---|
| XTERM1 | 11 / 11 | 14,135 / 14,135 |
| COLLIDE | 23 / 23 | 9,763 / 9,763 |
| FASTCLOK | 5 / 5 | 191 / 191 |
| FILEOPS | 9 / 9 | 1,015 / 1,015 |
| GLIB1 | 23 / 23 | 3,688 / 3,688 |
| KEYBOARD | 9 / 9 | 1,077 / 1,077 |
| MONSTER | 60 / 60 | 42,503 / 42,503 |
| MYXMS | 7 / 7 | 440 / 440 |
| OPTIONS | 22 / 22 | 13,102 / 13,102 |
| SOUND | 10 / 10 | 2,324 / 2,324 |
| **Total** | **179 / 179** | **88,238 / 88,238** |

`DWS.H` is a rebuilt header for the DiamondWare Sound ToolKit 2.21 the game used.  
`CARNAGE.H` has every global and prototype.

Setup
-----
None of these are included, you need your own copies.
- `CARNAGE.EXE` from the game, in this folder (or set `CARNAGE_EXE`)
- Turbo C++ 3.0 in `tc/` (or set `TC_DIR`)
- Borland C++ 3.1 in `bc/` (or set `BC_DIR`). Only TASM is used, for the inline asm
- DOSBox and Python 3

The scripts are for Linux or WSL. DOSBox runs without a window.

Tools
-----
- `tools/buildall.sh` Builds every module and prints the table above
- `tools/build.sh MODULE [function...]` Builds one module and compares it with the original
- `tools/view.sh function...` Compact disassembly of an original function, one source line per row
- `tools/diffasm.py OBJ function` Instruction diff of our function against the original
- `tools/status.py` Prints the match table from the built OBJs
- `tools/tdinfo.py`, `tdtypes.py`, `scopes.py` Read the Turbo Debugger info (names, types, locals, scopes, line numbers)
- `tools/mkheader.py`, `mkdata.py` Made `CARNAGE.H` and the initialised data
- `tools/dis.py`, `cdis.py`, `omf.py`, `match.py`, `strfilt.py` Disassembler, OBJ reader and byte compare

Build flags are `tcc -c -ml -1 -v` (large model, 186, debug info on).

Notes
-----
Things that matter when matching Turbo C++ 3.0 output:
- Locals get stack slots in the order they are declared, mid-function declarations included. Arrays go after all scalars.
- Debug info lists locals in reverse order. A block's scope starts at its first declaration.
- Calls to functions above in the same file are near, later ones are far. Keep the original function order.
- `return;` can get merged into the function tail. Where the original didn't merge it, it used a `goto`.
- `a[x - 1][1]` stays unfolded in places, written as `*(a[x - 1] + 1)`. `*(p + i)` and `p[i]` give different code for far pointers.
- The `*` operand that needs more work is done first, so `y * width` and `width * y` differ.
- Decimal constants above 32767 need a `U`, or they turn into longs.
- `a = b = x;` stores the rightmost first.
- Inline asm forward jumps need `jmp short`.
- The original has some bugs, like `x | y == 1` and stray `;` after an `if`. They are kept.
