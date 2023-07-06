const std = @import("std");
const projects = @import("projects/projects.zig");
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

const ReadDependencies = struct {
    step: std.build.Step,
    file: ?*std.Build.FileSource = null,
    owner: *std.Build,
    const Self = @This();

    fn make(step: *std.Build.Step, prog_node: *std.Progress.Node) !void {
        _ = prog_node;
        const b = step.owner;
        _ = b;
        const self = @fieldParentPtr(ReadDependencies, "step", step);

        if (self.file == null) {
            return;
        }
        if (self.file.?.* != .generated) {
            return;
        }

        std.debug.print("reading dependencies from {s}\n", .{self.file.?.generated.getPath()});
        // var file = std.fs.cwd().openFile(self.file.?.generated.getPath(), .{.mode = .read_only}) catch unreachable;
        // defer file.close();

        // const fileSize = file.getEndPos() catch unreachable;
        // var contents = b.allocator.alloc(u8, fileSize) catch unreachable;
        // defer b.allocator.free(contents);
        // _ = file.readAll(contents) catch unreachable;

        // var iter = std.mem.splitScalar(u8, contents, '\n');
        // while (iter.next()) |line| {
        //     std.debug.print("line: {s}\n", .{line});
        // }
    }
    
    pub fn create(owner: *std.Build, name: []const u8) *ReadDependencies {
        const self = owner.allocator.create(ReadDependencies) catch @panic("alloc failed");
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
};

fn addBuildShaderDependencies(b: *std.Build, name: []const u8, depFile: *std.Build.FileSource) *ReadDependencies {
    const readDependencies = ReadDependencies.create(b, b.fmt("{s}.d", .{name}));
    readDependencies.file = depFile;
    return readDependencies;
}

pub fn buildShaders(b: *std.Build, shaders: ShadersDesc) void {
    var shaderDir = b.pathJoin(&[_][]const u8 {b.install_prefix, "shaders"});
    std.fs.cwd().makeDir(shaderDir) catch {};

    for (shaders.shaders) |shader| {
        const depCreation = b.addSystemCommand(&[_][]const u8 {
            "glslc",
            "-M",
        });
        depCreation.addFileSourceArg(.{.path = shader.source});

        if (shader.defines) |defines| {
            for (defines) |def| {
                depCreation.addArg(std.fmt.allocPrint(b.allocator, "-D{s}", .{def}) catch unreachable);
            }
        }

        if (shaders.includes) |includes| {
            for (includes) |inc| {
                depCreation.addArg("-I");
                depCreation.addArg(inc);
            }
        }
        var depFile = depCreation.captureStdOut();
        var readDependencies = addBuildShaderDependencies(b, "", &depFile);
        readDependencies.step.dependOn(depFile.generated.step);

        const run =
            b.addSystemCommand(&[_][]const u8 {
                "glslc",
                shader.source,
                "--target-env=vulkan1.3",
        });
        if (shaders.includes) |includes| {
            for (includes) |inc| {
                run.addArg("-I");
                run.addArg(inc);
            }
        }

        if (shader.defines) |defines| {
            for (defines) |define| {
                run.addArg(std.fmt.allocPrint(b.allocator, "-D{s}", .{define}) catch unreachable);
            }
        }
        run.addArg("-o");

        var outputFileName: []const u8 = undefined;
        if (shader.output) |output| {
            var ext = std.fs.path.extension(shader.source);
            outputFileName = std.fmt.allocPrint(b.allocator, "{s}{s}.spv", .{output, ext}) catch unreachable;
        } else {
            outputFileName = std.fmt.allocPrint(b.allocator, "{s}.spv", .{std.fs.path.basename(shader.source)}) catch unreachable;
        }

        run.addFileSourceArg(.{ .path = b.pathJoin(&[_][]const u8 {shaderDir, outputFileName}) });

        run.step.dependOn(&readDependencies.step);
        b.default_step.dependOn(&run.step);
    }
}

pub fn buildModule(b: *std.Build,
                   optimize: std.builtin.Mode,
                   target: std.zig.CrossTarget,
                   module: Module) void {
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
