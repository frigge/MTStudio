# I. "hello_world"

This project is designed as a very quick and simple test that environment is configured correctly. It consists of the following files:
```
projects/
`-- hello_world/
    |-- rendergraphs
    |   `-- hello_world.rg
    |-- src
    |   `-- hello_world.cpp
    |-- CMakeLists.txt
    `-- hello_world.prj
```
---
## Launching hello_world in mtstudio


To launch the project, simply run your `mtstudio` executable from within your build folder and pass the relative path to `hello_world.prj` along as the first and only parameter.
Note that depending on your operating system, IDE, or other configuration choices, your build folder may have different names or locations.

```shell
Peter@Tommy ~/mtstudio/cmake-build-debug (master)
$ ./mtstudio ../projects/hello_world/hello_world.prj
```
Once working, you should be presented with animated text that changes color as it moves.

--- 

# File by file

In order to use `mtstudio` properly, you should be able to have an understanding of the intuition behind each of the files in a project.

## CMakeLists.txt
Modules are registered as CMake targets via the `add_module` command:
```cmake
add_module(<project name> <source files ...>)
```
If shaders exist for a given module, they also have to be registered as source files.

Compiling the module's target will generate a library file which `mtstudio` can then load to execute specific C++ code at runtime.

## Node Syntax
The project files (here: `hello_world.prj`) and rendergraph files (here: `rendergraphs/hello_world.rg`) share a common syntax.
All variables are defined as key-value pairs that are properties of named Nodes.
If two entries exist of the same node, the second one may override the second.

```ini
# A node is declared as "[<type>:<name>]" followed by semicolon-separated "<key> = <value>" pairs. 
[Cat:tom]
    color = grey;
# As these Toms are of different types, the nodes can coexist.
[Tanuki:tom]
    last_name = nook;
    job       = realtor; 
# We can extend Tom Cat's node by writing the same Node head again:
[Cat:tom]
    last_name = cat;
```

In addition to explicitly defining Nodes, it is possible to include other Node-syntax files by using `Include` directives:

```ini
# Say we have a file called "cats.rg" that contains relevant cats, we can include it like this:
[Include:cats] path = cats.rg;

# We can then reference the cats by prepending the Include's name, forming a path:
[Cat:cats/tom]
    last_name = cat;
```

## hello_world.prj
The project file is essentially the entry point to the runtime configuration.
The most important component here is the `[Project]` Node, which does not require a name and determines the rendergraph structure (we'll get to this in later exercises) and the C++ code that should be loaded:
```ini
[Project]
    rendergraph = <relative path to .rg file>;
    modules     = <first project to be loaded> <second project to be loaded ...>;
```
The name of each module is the one that was provided in `CMakelists.txt`, typically the project folder's name.

## hello_world.rg
You do not require a detailed understanding of the rendergraph files quite yet.

In this project, we're simply using an `Include` Node as previously explained to load the `imgui` module. It typically forms the final component of each rendergraph file, as `mstudio` defines default UI behavior that can be accessed through it.

[Dear ImGui](https://github.com/ocornut/imgui) is a lightweight library that allows us to render UI elements - in later projects, you will be interacting with this as well.

## hello_world.cpp

On the C++ side of each module, there are two basic functions in which special behavior can be implemented.
I recommend looking at the C++ file itself to see the inner workings...

The first one is the `init`-function. It is called _once per module_, _after_ .prj and .rg files have been parsed and the Vulkan Renderer, GLFW context, etc. have been created, but _before_ any Textures, Buffers, etc. have been allocated.
```c
void init(App &, RenderGraph::Graph &, Renderer &, const SceneConfig &);
```
During its execution, it is possible to access each node's parsed properties via the `RenderGraph::Graph` object - properties may be modified, added, etc.


The other function, `update`, is called _once per frame_, _before_ said frame is rendered.
```c
void update(App &, RenderGraph::Graph &, Renderer &, uint32_t idx, float delta);
```
This function can be used e.g. to upload data to the GPU for the upcoming frame or provide a user interface to control properties introduced by the module.

---
