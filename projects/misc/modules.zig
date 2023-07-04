const std = @import("std");

pub fn addModules(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget, comptime build: anytype) void {
    build.buildModule(b, optimize, target, build.Module{
        .name = "misc",
        .sourceFiles = &[_][]const u8{},
        .shaderIncludes = &[_][]const u8{},
        .shaders = &[_]build.Shader{
            .{
                .source = thisDir() ++ "/src/shaders/alpha_over.comp",
                .defines = &[_][] const u8{},
            },
            .{ .
                  source = thisDir() ++ "/src/shaders/constant_color.frag",
              .defines = &[_][] const u8{},
              },
            .{
                .source = thisDir() ++ "/src/shaders/constant.frag",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/memset.comp",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/memset_image.comp",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/sine.comp",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/sobel.comp",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/imgui.frag",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/imgui.vert",
                .defines = &[_][] const u8{},
            },
            .{
                .source = thisDir() ++ "/src/shaders/overlay.comp",
                .defines = &[_][] const u8{},
            },
        },
    });
}

inline fn thisDir() []const u8 {
    return comptime std.fs.path.dirname(@src().file) orelse ".";
}
