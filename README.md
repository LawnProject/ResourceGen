# ResourceGen
ResourceGen is a tool made for SexyAppFramework (PopCap Framework), to easily edit the project's assets library.
It provides an asset tree made out of **Groups**, containing **Resources**.

## FAQ

1. Q: Does it work on every PopCap Game?

A: Yes, however if you find exceptions, please create an Issue.

2. Q: Does it work on every SexyAppFramework project?

A: Yes, unless there were changes made to the resource system.

## How to use?
1. Open the Resource Manifest file in File -> Open or Create a new one in File -> New
2. Start Editing
3. Save in File -> Save
4. Export Source File (.cpp + .h) in File -> Generate Source

## Command line
Without arguments the window opens. With arguments the tool runs on CLI mode:
```sh
ResourceGen generate <manifest> <output>    # write <output>.cpp and <output>.h
```
`--prefix`, `--header` and `--manager` set what the window's fields of the same name do.

## Building
Dependencies (wxWidgets, fmt, tinyxml2) come from [vcpkg](https://vcpkg.io).  
The steps are the same on Windows, Linux and macOS.

### Requirements
- CMake 3.28+ and Ninja
- A C++17 compiler
- vcpkg, with the `VCPKG_ROOT` environment variable set to its directory:
  ```sh
  git clone https://github.com/microsoft/vcpkg
  ./vcpkg/bootstrap-vcpkg.sh    # Windows: .\vcpkg\bootstrap-vcpkg.bat
  ```

### Build
```sh
cmake --list-presets              # shows the presets for your OS
cmake --preset <preset>           # e.g. linux-release, windows-x64-release, macos-release
cmake --build --preset <preset>
```
The first configure builds all dependencies, which takes a while. vcpkg caches the results, so later builds and other projects reuse them.

| OS | Presets | vcpkg triplet |
|---|---|---|
| Windows | `windows-x64-debug`, `windows-x64-release`, `windows-x86-debug`, `windows-x86-release` | `x64-windows-static`, `x86-windows-static` |
| Linux | `linux-debug`, `linux-release` | host default (`x64-linux`, `arm64-linux`) |
| macOS | `macos-debug`, `macos-release` | host default (`arm64-osx`, `x64-osx`) |

All triplets link the dependencies statically. The executable is written to `Export/`.
