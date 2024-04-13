# Confusion Game Engine

引擎启动后加载 `confusion-engine-data` 目录, 然后尝试读取 `game.[1-n]` 压缩包,
虚拟文件 `confusion-engine.yaml` 是第一个配置文件.


## Build

`git submodule init`
`git submodule update`
`make deps` or `make deps "debug=0"`
options: `make cleanObj`
`make` or `make "debug=0"`
clen: `make clean`

~~ add `add_compile_options("/MT$<$<CONFIG:Debug>:d>")` to `physfs` projects. ~~

on Macos:
  `brew install coreutils [findutils]` 解决 cp 等命令兼容.

# Design

## Mod

mod 目录: `/mods/[modename]/modinfo.txt`
引擎扫描 `/mods/` 目录中的所有子目录并尝试读取 modinfo.txt 文件.

# Reference

* [GUI] https://github.com/ocornut/imgui
* [Render] https://github.com/google/filament
  @doc https://google.github.io/filament/Filament.html
* [Physics] https://github.com/bulletphysics/bullet3
* [Script] https://dascript.org/ 
* [3d space] https://www.openvdb.org/
* [Database] https://github.com/sqlite/sqlite
* [Multiplayer game data assistance] https://github.com/zpl-c/librg
* [Networking] https://github.com/ValveSoftware/GameNetworkingSockets
* [Compression] https://github.com/madler/zlib
* [Sound] https://github.com/jarikomppa/soloud
* [Input] https://github.com/libsdl-org/SDL
* [File system] https://icculus.org/physfs/
* [Event dispatcher] https://github.com/wqking/eventpp
* [Image] https://github.com/bkaradzic/bimg
* [Yaml parse] https://github.com/jbeder/yaml-cpp
* [assimp] https://github.com/assimp/assimp

> https://github.com/jslee02/awesome-graphics-libraries
> https://github.com/Gforcex/OpenGraphic?tab=readme-ov-file


## Abandoned

* [复杂] https://dascript.org/ 
* [性能低] https://chaiscript.com/ 
* [落后] https://www.angelcode.com/angelscript/
* [三年没更新] https://wren.io/ https://github.com/matusnovak/wrenbind17
* [C api] https://github.com/albertodemichelis/squirrel
* [没特点] https://github.com/luau-lang/luau
* [复杂] https://github.com/OGRECave/ogre-next
* [LOD] github.com/JFlynnXYZ/LODGenerator
* [LOG] 