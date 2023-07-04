const std = @import("std");
const projects = @import("projects/projects.zig");
const vkr = @import("lib/vkrenderer/build.zig");
const mtstudio = @import("build.zig");

pub const Shader = struct {
    source: []const u8,
    defines: []const []const u8,
};

pub const Module = struct {
    name: []const u8,
    sourceFiles: []const []const u8,
    shaders: []const Shader,
    shaderIncludes: []const []const u8,
};

fn buildShaderDependencies(b: *std.Build, module: *const Module, shader: *const Shader) *std.Build.Step {
    // for (shader.defines) |define| {
    //     b.addFileDependency(define);
    // }
    const depCreation = b.addSystemCommand(&[_][]const u8 {
        "glslc",
        "-M",
        shader.source,
    });

    var depFile = depCreation.captureStdOut();
    _ = depFile;
    if (module.shaderIncludes.len > 0) {
        depCreation.addArg("-I");
        for (module.shaderIncludes) |include| {
            depCreation.addArg(include);
        }
    }
    for (shader.defines) |define| {
        depCreation.addArg("-D");
        depCreation.addArg(define);
    }

    return &depCreation.step;

  // #create makefile dependencies
  // add_custom_command(
  //   COMMAND
  //   	glslc
  //   	${filepath}
  //   	-M
  //   	${defines}
  //   	${include_path} > ${depfile}
  //   OUTPUT ${depfile}
  //   MAIN_DEPENDENCY ${filepath})
}


fn buildShader(b: *std.Build, module: *const Module, shader: *const Shader) *std.Build.Step {
    var shaderDir = b.pathJoin(&[_][]const u8 {b.install_prefix, "shaders"});
    std.fs.cwd().makeDir(shaderDir) catch {};

    var shaderDependencyStep = buildShaderDependencies(b, module,  shader);

    const run =
    b.addSystemCommand(&[_][]const u8 {
        "glslc",
        shader.source,
    });
    if (module.shaderIncludes.len > 0) {
        run.addArg("-I");
        for (module.shaderIncludes) |include| {
            run.addArg(include);
        }
    }

    for (shader.defines) |define| {
        run.addArg("-D");
        run.addArg(define);
    }
    run.addArg("-o");
    var outputFileName = std.fmt.allocPrint(b.allocator,
                                            "{s}.spv",
                                            .{std.fs.path.basename(shader.source)})
        catch {
            @panic("dafuq, no memory for shader file name?");
        };

    run.addArg(b.pathJoin(&[_][]const u8 {shaderDir, outputFileName}));

    run.step.dependOn(shaderDependencyStep);

    return &run.step;
}

pub fn buildModule(b: *std.Build,
                   optimize: std.builtin.Mode,
                   target: std.zig.CrossTarget,
                   module: Module) void {
    var moduleStep = b.step(module.name, "");
    b.default_step.dependOn(moduleStep);

    for (module.shaders) |shader| {
        var shaderStep = buildShader(b, &module, &shader);
        moduleStep.dependOn(shaderStep);
    }

    if (module.sourceFiles.len == 0) {
        return;
    }

    var lib = b.addSharedLibrary(.{
        .name = module.name,
        .target = target,
        .optimize = optimize,
    });
    moduleStep.dependOn(&lib.step);

    for (vkr.include_paths) |path| {
        lib.addIncludePath(path);
    }

    for (mtstudio.include_paths) |path| {
        lib.addIncludePath(path);
    }

    lib.linkSystemLibrary("vulkan");
    lib.linkLibC();
    lib.linkSystemLibrary("c++");
    lib.addLibraryPath("zig-out/lib");
    lib.linkSystemLibrary("mtstudio_core");
    // lib.addRpath("../");

    std.debug.print("build module {s}\n", .{module.name});
	//set_property(TARGET ${target_name} PROPERTY POSITION_INDEPENDENT_CODE ON)
	//set_property(TARGET ${target_name} PROPERTY BUILD_RPATH "../")
	
	//if (WITH_CUDA)
	//  set_property(TARGET ${target_name} PROPERTY CUDA_SEPARABLE_COMPILATION ON)
	//  target_link_libraries(${target_name} PUBLIC ${CUDA_LIBRARIES})
	//endif ()

    const flags = [_][]const u8{ "-std=c++20", "-pthread", "-Dlinux", "-DVKR_LIB", "-DMT_MODULE_LIB" };
    lib.addCSourceFiles(module.sourceFiles, &flags);
    b.installArtifact(lib);
}

pub fn build(b : *std.Build) !void {
    std.debug.print("build projects\n", .{});
    const optimize = b.standardOptimizeOption(.{});
    const target = b.standardTargetOptions(.{});
    b.lib_dir = b.pathJoin(&[_][] const u8 {b.install_prefix, "modules"});
    switch(@typeInfo(projects)) {
        .Struct => |prj| inline for (prj.decls) |decl| {
            std.debug.print("build project {s}\n", .{decl.name});
            const module = @field(projects, decl.name);
            module.addModules(b, optimize, target, @This());
        },
        else => unreachable,
    }
}
