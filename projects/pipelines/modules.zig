const std = @import("std");

pub fn addModules(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget, comptime build: anytype) void {
    build.buildModule(b, optimize, target, build.Module{
        .name = "pipelines",
        .sourceFiles = &[_][]const u8{
            thisDir() ++ "/src/pipelines.cpp",
        },
        .shaderIncludes = &[_][]const u8{},
        .shaders = &[_]build.Shader{},
    });
}

inline fn thisDir() []const u8 {
    return comptime std.fs.path.dirname(@src().file) orelse ".";
}
