# Glyntern

<div align="center">
    <img src="https://img.shields.io/badge/C%2B%2B-single--file-blue?style=flat-square" alt="C++ single file"/>
    <img src="https://img.shields.io/badge/physics-custom%20mini%20engine-orange?style=flat-square" alt="custom mini physics engine"/>
    <img src="https://img.shields.io/badge/render-nexFrame-brightgreen?style=flat-square" alt="nexFrame based generation"/>
    <img src="https://img.shields.io/badge/license-see%20repo-lightgrey?style=flat-square" alt="license"/>
    <img src="https://img.shields.io/badge/Windows-0078D6?style=flat-square&logo=windows&logoColor=white" alt="Windows"/>
    <img src="https://img.shields.io/badge/Linux-FCC624?style=flat-square&logo=linux&logoColor=black" alt="Linux"/>
    <img src="https://img.shields.io/badge/macOS-000000?style=flat-square&logo=apple&logoColor=white" alt="macOS"/>
</div>

<div align="center">a <b>cross platform</b> c++ single file based flying chinesse lantern concept having both - a trustable glyph micro design and a c++ implementation of the lantern's flight dynamics.</div>

<div align="center">
<img src="gifs/2.gif" alt="Glyntern"/>
</div>

including - **custom mini physics engine** and  **nexFrame based generation** of lanterns in the terminal.

## what is it?
Glyntern is a project that combines the aesthetic design of a traditional lantern with proper lighting and a flight simulation with nexFrame based generation.

## why?
for my personal intrest coz when i searched "flying lantern ascii" and similar combinations, i found nothing that was both a trustable glyph micro design and look terminal ascii let alone having a code implementation in any language. so i decided to make one myself.

## why single file c++?
it meant to be accessible so anyone can just use it in their own projects without having to worry about dependencies or complex build systems. A single file implementation allows for easy integration and experimentation as well as lightweight distribution.

## what about other languages?
i have plans but in case i don't then i don't limit you to me - just give my code to ai and it will extract design patterns, architecture, and idea let alone glyph design to implement in any language you want. I will be happy to see it in other languages too myself.

here are both maine files - architecture and idea
[architecture](ARCHITECTURE.md) and [idea](IDEA.md)

## how to use it?
i directly linking demo file so it become understadable:
[demo](testCodes/demo.cpp)

directly run it in terminal and see the demo.

## API and Documentation
it's single file so just do
```cpp
#include "glyntern.cpp"
```

then
```cpp
Glyntern lantern(
    10, // x position
    5,  // y position
);
```

values are default set, later to change these values you can use the setter methods
```cpp
// helper methods - to change things at runtime - like wind and gravity and all
    int setWind(float left, float right)
    int setGravity(float down)
    int setLift(float up)
    int setBallonIlluminationGradient(std::string colorA, std::string colorB)
    int setElementIlluminationGradient(std::string colorA, std::string colorB)
    int setBallonColor(std::string hexCode)
    int setElementColor(std::string hexCode)
```

## about physics engine
it's very simple:
four varible floats
- upward force
- downward force
- leftward force
- rightward force

each opposite ones cancel each other wich is just basic maths in itslef yet it does work great and optimised enough for such cases.

so these four variables later decides what and where to render next.

logic is insider nextFrame() if you wanna tweak.

## about cross platform
not tested honestly but compatibility is there for all three major platforms - windows, linux, macos. if you find any issue then please report it.

## can i use it in my project?
sure to, just remember it might need a bit of tweaking to fit your project, otherwise it can be a great addition.

## about designs of these lanterns
almost all are supported 4x3 so they are interchangable fine without any issue. if you want to add your own design then you can do it by following the same 4x3 format.

feel free to take them or suggest if you have better designs. i will be happy to add them in the repo.

## where can i contribute?
you can contribute by creating pull requests, reporting issues, or suggesting improvements. If you have ideas for new features or enhancements, feel free to share them. Your contributions are welcome and appreciated!