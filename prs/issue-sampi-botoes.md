Title: X and Y are swapped compared to the retail Switch game

The controller mapping in runtime/SmapiNx.Boot/Program.cs says "label layout like the retail Switch game". That is right for A and B, but X and Y end up swapped: on the retail game Y (left) uses the tool and X (top) opens the menu. With SAMPI-NX v1.0 it is the other way around.

The PC game uses the tool with Xbox X (left) and opens the menu with Xbox Y (top), so those two should stay positional. In SwitchPadMapping that means

    x:b3,y:b2

instead of

    x:b2,y:b3

I now set this mapping from a small SMAPI mod, but haven't tested it on the console yet.
