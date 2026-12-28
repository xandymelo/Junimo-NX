Fixes #2

With TURBO_JIT=1, MonoGame is no longer compiled with LLVM. When a mod patches SpriteBatch.Draw (SpaceCore does), the JIT code passes the Vector2 arguments of SpriteBatchItem.Set in a different layout than the LLVM code reads, and rotated sprites come out wrong. The details and screenshots are in the issue.

Builds without JIT are not affected, and xTile and the framework still use LLVM.

Testing: I've been running my turbo build with TURBO_LLVM_EXCLUDE=MonoGame.Framework, which makes the same choice as this change. On my Switch the tools and the grass are drawn correctly again. I haven't done a separate console build from this exact branch, only checked which assemblies the script now picks for LLVM.

The downside is speed. In docs/PROGRESS.md, LLVM for MonoGame and xTile together took the median from 50 to 55 FPS, so some of that will be lost. I haven't measured how much. If you'd rather keep LLVM for most of MonoGame, skipping only the affected methods might work, but I haven't tried it.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
