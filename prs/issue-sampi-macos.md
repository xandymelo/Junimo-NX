Title: Suggestion: support building on macOS (it already works with a few workarounds)

Hi, and thanks for this project. I got a full turbo build running on my Switch from an Apple Silicon Mac, using the v1.0 builder package and the macOS Steam copy of the game (1.6.15). I didn't have to change any of your sources, but the builder itself only runs on Windows, so I had to replace those steps by hand. This is what I needed, in case you want to support it officially.

1. Build-Core.ps1 depends on WSL, robocopy and Windows paths. I rewrote the "game files", "mods" and "save code" steps as a small bash script.

2. The macOS game has a different layout. The DLLs and Stardew Valley.deps.json are in "Stardew Valley/Contents/MacOS" and Content is in "Stardew Valley/Contents/Resources/Content". The macOS DLLs worked as they are.

3. savecode is only shipped for win-x64. Publishing tools/savecode with "-r osx-x64" works under Rosetta. osx-arm64 builds, but then it can't load the game DLLs ("The assembly architecture is not compatible with the current process architecture").

4. build_turbo.sh runs unmodified in a linux/amd64 container (Colima with Rosetta). The bundled mono-aot-cross needs glibc 2.43, so the devkitpro/devkita64 image is too old by itself. This worked:

    FROM devkitpro/devkita64:latest AS dkp
    FROM ubuntu:26.04
    RUN apt-get update && apt-get install -y --no-install-recommends python3 zlib1g libzstd1 libgmp10 libmpfr6 libmpc3
    COPY --from=dkp /opt/devkitpro /opt/devkitpro
    ENV DEVKITPRO=/opt/devkitpro

With TURBO_LLVM=1, TURBO_JIT=1, TURBO_JOBS=3 and 9 GB of RAM for the VM, a clean build took between 9 and 17 minutes. The game starts, loads saves and runs with my mods on the console.

What would help most:
- a savecode build for osx-x64 in the release (and maybe linux-x64), or a note on how to publish it
- a build.sh next to Build-Core.ps1 that does the same steps, with the turbo step in a container
- a mention in the README of the glibc version the kit needs

The same approach would probably work on Linux too, but I haven't tried it. I can clean up my scripts and open a PR if you're interested.
