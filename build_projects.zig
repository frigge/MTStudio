const std = @import("std");
const projects = @import("projects.zig");
const vkr = @import("lib/vkrenderer/build.zig");
const mtstudio = @import("build.zig");

pub const Shader = struct {
    source: []const u8,
    defines: ?[]const []const u8 = null,
    output: ?[]const u8 = null,
};

pub const ShadersDesc = struct {
    shaders: []const Shader,
    includes: ?[]const []const u8 = null,
};

pub const Module = struct {
    name: []const u8,
    sourceFiles:  []const []const u8,
};

fn addBuildShaderDependencies(b: *std.Build, name_: []const u8, depFile: std.Build.FileSource) *std.Build.Step {
    const readDependencies = struct {
        step: std.build.Step,
        file: ?std.Build.FileSource = null,
        owner: *std.Build,
        const Self = @This();

        fn make(step: *std.Build.Step, prog_node: *std.Progress.Node) !void {
            _ = prog_node;
            const self = @fieldParentPtr(Self, "step", step);

            if (self.file == null) {return;}
            if (self.file.? != .generated) {return;}

            var man = self.owner.cache.obtain();
            defer man.deinit();
            var filePath = self.file.?.generated.getPath();

            if (try step.cacheHit(&man)) {
                step.result_cached = true;
                return;
            }
            try man.addDepFilePost(std.fs.cwd(), filePath);
        }
    
        pub fn create(owner: *std.Build, name: []const u8) *Self {
            const self = owner.allocator.create(Self) catch @panic("alloc failed");
            self.* = .{
                .step = std.Build.Step.init(.{
                    .id = .custom,
                    .name = name,
                    .owner = owner,
                    .makeFn = &make,
                }),
                .owner = owner,
            };
            return self;
        }
    }.create(b, name_);

    readDependencies.file = depFile;
    return &readDependencies.step;
}

pub fn buildShaders(b: *std.Build, shaders: ShadersDesc) void {
    var shaderDir = b.pathJoin(&[_][]const u8 {b.install_prefix, "shaders"});
    std.fs.cwd().makeDir(shaderDir) catch {};

    for (shaders.shaders) |shader| {
        const depCreation = b.addSystemCommand(&[_][]const u8 {"glslc", "-M",});
        depCreation.addFileSourceArg(.{.path = shader.source});

        if (shader.defines) |defines| {
            for (defines) |def| {
                depCreation.addArg(b.fmt("-D{s}", .{def}));
            }
        }

        if (shaders.includes) |includes| {
            for (includes) |inc| {
                depCreation.addArg(b.fmt("-I{s}", .{inc}));
            }
        }

        var outputFileName: []const u8 = undefined;
        if (shader.output) |output| {
            var ext = std.fs.path.extension(shader.source);
            outputFileName = b.fmt("{s}{s}.spv", .{output, ext});
        } else {
            outputFileName = b.fmt("{s}.spv", .{std.fs.path.basename(shader.source)});
        }

        var depFile = depCreation.captureStdOut();
        const name = b.fmt("{s}.d", .{outputFileName});
        var readDependenciesStep = addBuildShaderDependencies(b, name, depFile);
        readDependenciesStep.dependOn(depFile.generated.step);

        const run = b.addSystemCommand(&[_][]const u8 {"glslc", shader.source, "--target-env=vulkan1.3",});
        if (shaders.includes) |includes| {
            for (includes) |inc| {
                run.addArg(b.fmt("-I{s}", .{inc}));
            }
        }

        if (shader.defines) |defines| {
            for (defines) |define| {
                run.addArg(b.fmt("-D{s}", .{define}));
            }
        }
        run.addArg("-o");

        var outputFile = b.pathJoin(&[_][]const u8 {shaderDir, outputFileName});
        run.addArg(outputFile);

        run.step.dependOn(readDependenciesStep);
        b.default_step.dependOn(&run.step);
    }
}

pub fn buildModule(b: *std.Build,
                   optimize: std.builtin.Mode,
                   target: std.zig.CrossTarget,
                   module: Module) *std.Build.Step.Compile {
    var moduleStep = b.step(module.name, "");
    b.default_step.dependOn(moduleStep);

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

    std.debug.print("build module {s}\n", .{module.name});
    const flags = [_][]const u8{ "-std=c++20", "-pthread", "-Dlinux", "-fno-sanitize=undefined", "-DVKR_LIB", "-DMT_MODULE_LIB" };
    lib.addCSourceFiles(module.sourceFiles, &flags);
    b.installArtifact(lib);

    return lib;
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
