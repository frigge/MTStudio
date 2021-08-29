# II. "hello_geometry"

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
```ini
[Shader:<name>]
    path = <relative path to the shader file>;
```
Shaders are not the focus of this exercise. However, as you learned in Lecture 02, a vertex- and fragment shader must exist in any rasterization pipeline.
Feel free to take a look at the two shader files in this project anyway!

---
```ini
[Buffer:<name>]
    # All optional
    
    # Whether the host can access this buffer, necessary to up-/download.
    hostvisible          = <true/false, default false>;
    # Necessary to transfer data into this buffer.
    transfer_destination = <true/false, default false>;
    # Necessary to transfer data from this buffer.
    transfer_source      = <true/false, default false>;
    # Buffers can have multiple storage backends, e.g one per element of the swapchain. This isn't necessary in most cases.
    per_swapchain_image  = <true/false, default false>;
    # In some cases, setting the buffer's size (in bytes) in the rendergraph may be beneficial.
    size                 = <integer, default 0>;
```
Buffers allow us to manage blocks of data on the GPU.
Depending on how each buffer is to be used, some flags should be set - each of these parameters can also be configured during the `init` stage of a C++ module, however.
Especially for the size, it often makes sense to compute the exact size necessary rather than setting a fixed value in the rendergraph.

---
```ini
[Asset:<name>]
    index_buffer    = <name of the Buffer Node>;
    attributes      = <names of VertexAttribute Node> ... ;
```

---
```ini
[VertexAttribute:<name>]
    buffer = <name of the Buffer Node>;
    format = <format string as defined below> ... ;
```

---
```ini
[Pipeline:<name>]
    assets = <names of Asset Nodes>;
    shaders = <name of Shader Node>:<stage string as defined below>:<entry point> ... ;
    polygonmode = <fill/line/point>;
    topology = <triangle_list/point_list/line_list/line_strip>;
    color_blend_factors = 
    
```
---
```ini
[Image:<name>]
    
```
---
```ini
[RenderPass:<name>]
    
```

### Shader Stages
```
```


### Supported channel formats

```
8bit Formats
    r8u         single unsigned byte
    r8          single byte
    rgba8       four bytes

16bit Formats
    r16u        single unsigned short
    r16         single short
    rg16        two shorts
    rgba16      four shorts

32bit formats
    r32         single integer or float
    rg32        two integers or float
    rgb32       three integers or float
    rgba32      four integers or float

Depth
    d32         single depth scalar
```