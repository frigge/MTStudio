const std = @import("std");

pub fn addModules(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget, comptime build: anytype) void {
    build.buildModule(b, optimize, target, .{
        .name = "pipelines",
        .sourceFiles = &[_][]const u8{thisDir() ++ "/src/pipelines.cpp",},
    });
}

inline fn thisDir() []const u8 {
    return comptime std.fs.path.dirname(@src().file) orelse ".";
}
