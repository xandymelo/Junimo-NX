Title: Rotated sprites are drawn wrong when a mod patches SpriteBatch.Draw (e.g. SpaceCore), LLVM/JIT calling convention in MonoGame

With SpaceCore installed, every sprite drawn with a rotation shows the wrong part of its texture on the console: tools while swinging, the scythe, grass when you walk through it. Sprites without rotation are fine. This is with v1.0, a turbo build with TURBO_LLVM=1 and TURBO_JIT=1, game 1.6.15 and SpaceCore 1.28.4.

It looks like the same problem as in "JIT session 3" in docs/PROGRESS.md (LLVM code and mono's JIT pass float structs differently), but inside MonoGame, which build_turbo.sh still compiles with LLVM.

What happens:

1. SpaceCore patches several SpriteBatch.Draw overloads with Harmony, so those are compiled by the JIT on the console.
2. For rotated sprites, Draw calls SpriteBatchItem.Set(x, y, dx, dy, w, h, sin, cos, color, texCoordTL, texCoordBR, depth). The first 8 floats use all the float registers, so the two Vector2 go on the stack.
3. The LLVM version of Set reads them at offsets 0, 8, 16, 24. The version compiled without LLVM reads them packed, at 0, 4, 8, 12. I checked this by disassembling both objects.

The overload without rotation has fewer floats, which is probably why normal sprites look right.

Building with TURBO_LLVM_EXCLUDE=MonoGame.Framework fixes it. I tested that on my Switch: tools and grass are drawn correctly again. I haven't measured the FPS cost.

Suggested fix: remove MonoGame from the LLVM list in build_turbo.sh when TURBO_JIT=1. A narrower option could be to keep LLVM for MonoGame and skip only the methods that take Vector2 (or similar structs) on the stack, but I haven't tried that.

I built on macOS (see #1), with the build script and compilers from the release. I'd expect the same on Windows, but I haven't tested it there.
