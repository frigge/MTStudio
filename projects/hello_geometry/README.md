# "hello_geometry"

This project deals with the basics of geometry representation and transferring of data between the host and the GPU, as well as the construction of a simple forward render pass.
It consists of the following files:
```
projects/
`-- hello_geometry/
    |-- rendergraphs
    |   `-- hello_geometry.rg
    |-- src
    |   |-- shaders
    |   |   |-- (hello_geometry.frag)
    |   |   `-- (hello_geometry.vert)
    |   `-- hello_geometry.cpp
    |-- CMakeLists.txt
    `-- hello_geometry.prj
```
---

## Launching hello_geometry in mtstudio

Refer to the [hello_world](../hello_world/README.md#launching-hello_world-in-mtstudio) documentation for this step.

---

# File by file

## CMakeLists.txt
Refer to the [hello_world](../hello_world/README.md#cmakeliststxt) documentation if you're uncertain about this file.

## Node Syntax

We'll be introducing some specific `Node` types for the [previously explained syntax](../hello_world/README.md#node-syntax) below.
Make sure you've understood the basic concepts of the syntax and ask questions if you're uncertain!

## hello_geometry.prj
Refer to the [hello_world](../hello_world/README.md#hello_worldprj) documentation if you're uncertain about this file.

## hello_geometry.rg

In this exercise, you will encounter a number of `Node` types.

---
```
[Shader:<name>]
    path = <relative path to the shader file>;
```
Shaders are not the focus of this exercise. However, as you learned in Lecture 02, a vertex- and fragment shader must exist in any rasterization pipeline.
Feel free to take a look at the two shader files in this project even though it is not necessary for this exercise!

---
```
[Buffer:<name>]
    # All optional
    
    # Whether the host can access this buffer, necessary to up/download.
    hostvisible          = <true/false>;
    # Necessary to transfer data into this buffer.
    transfer_destination = <true/false>;
    # Necessary to transfer data from this buffer.
    transfer_source      = <true/false>;
    # Buffers can have multiple storage backends, e.g one per element of the swapchain. This isn't necessary in most cases.
    per_swapchain_image  = <true/false>;
    # In some cases, setting the buffer's size (in bytes) in the rendergraph may be beneficial.
    size                 = <integer>;
```
Buffers allow us to manage blocks of data on the GPU.
Depending on how each buffer is to be used, some of the flags should be set - each of these parameters can also be configured during the `init` stage of a C++ module, however.
Especially for the size, it often makes sense to compute the exact size necessary rather than setting a fixed value in the rendergraph.

---
```
[Asset:<name>]
    
```

---
```
[VertexAttribute:<name>]
    
```
---
```
[Pipeline:<name>]
    
```
---
```
[Image:<name>]
    
```
---
```
[RenderPass:<name>]
    
```