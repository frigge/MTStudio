# III. "hello_culling"

This project deals with the basics of geometry representation and transferring of data between the host and the GPU, as well as the construction of a simple forward render pass.
It consists of the following files:
```
projects/
`-- hello_culling/
    |-- rendergraphs
    |   `-- hello_culling.rg
    |-- src
    |   |-- shaders
    |   |   |-- (frustrum_culling.comp)
    |   |   |-- (hello_culling.frag)
    |   |   `-- (hello_culling.vert)
    |   `-- hello_culling.cpp
    |-- CMakeLists.txt
    `-- hello_culling.prj
```
---

## Launching hello_culling in mtstudio

Refer to the [hello_world](../hello_world/README.md#launching-hello_world-in-mtstudio) documentation for this step.

---

# File by file

## CMakeLists.txt
Refer to the [hello_world](../hello_world/README.md#cmakeliststxt) documentation if you're uncertain about this file.

## Node Syntax

We'll be introducing additional `Node` types for the [previously explained syntax](../hello_world/README.md#node-syntax) below.
Make sure you've understood the basic concepts of the syntax and ask questions if you're uncertain!

## hello_culling.prj
Refer to the [hello_world](../hello_world/README.md#hello_worldprj) documentation if you're uncertain about this file.

## hello_culling.rg

In this exercise, you will encounter a number of `Node` types.

---
```ini
[DescriptorSet:<name>]
    ubos            = <name of a Buffer Node>:<stage flag/mask> ...;
    textures        = <name of an Image Node>:<stage flag/mask> ...;
    sampler         = <linear/nearest>;
    storagebuffers  = <name of a Buffer Node>:<stage flag/mask> ...;
    storageimages   = <name of an Image Node>:<stage flag/mask> ...;
```

