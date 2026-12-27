# JX Street Trash III Trainer +3

Got a trainer for your game? What about a trainer for the game inside your game?

Take on the zombie hordes in GTA VI's **Street Trash III** with three toggles and a Windows 95-style overlay.

![Street Trash III with the trainer in the upper right](images/Image1.jpg)

## Installation

Copy the `plugins` folder into your game directory.

**Requires VISE.** Version 1.6 targets VODKA x64 build 1.0.2.1 with VISE 0.9.8. The game executable must be named `vodka.exe`.

## Controls

All three options start enabled. Press the corresponding key on the numeric keypad to toggle each one.

| Key | Feature | Effect |
| --- | --- | --- |
| `Num +` | God mode | Triples maximum HP and automatically refills health. Switch it off to restore your earned maximum. |
| `Num -` | Freeze time | Lets the timer run until less than a minute remains. Switch it off to resume the countdown. |
| `Num *` | Fire rate x4 | Multiplies your firing stat by four, including earned upgrades. |

The panel appears during a round while the game window has focus. The checkboxes show the current settings. If the panel stays hidden, try borderless or windowed mode.

**God mode** can still be defeated by a hit or burst that depletes all your HP between refills. **Freeze time** is experimental. The timer may freeze on screen while the round still ends.

## Uninstall

Close the game and remove `plugins/jx_street_trash_godmode.asi`.

## Build and test

The [v1.6 release ZIP](release/JX_Street_Trash_III_Trainer_v1.6.zip) includes the compiled plugin and installation instructions. To build from source on Windows x64, run these commands from the repository root with Zig 0.14.1 in your PATH.

```powershell
zig cc -O2 -shared src/jx_street_trash_godmode.c -luser32 -lgdi32 -o jx_street_trash_godmode.dll
Copy-Item -LiteralPath jx_street_trash_godmode.dll -Destination plugins/jx_street_trash_godmode.asi
zig cc -O2 src/test.c -luser32 -lgdi32 -o selftest.exe
.\selftest.exe
```

The self-test simulates health, upgrades, timer behavior, and hotkeys without starting the game.
