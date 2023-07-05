const std = @import("std");

pub fn addModules(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget, comptime build: anytype) void {
    build.buildModule(b, optimize, target, build.Module{
        .name = "misc",
        .shaders = &[_]build.Shader{
            .{
                .source = thisDir() ++ "/src/shaders/alpha_over.comp",
            },
            .{ .
                  source = thisDir() ++ "/src/shaders/constant_color.frag",
              },
            .{
                .source = thisDir() ++ "/src/shaders/constant.frag",
            },
            .{
                .source = thisDir() ++ "/src/shaders/memset.comp",
            },
            .{
                .source = thisDir() ++ "/src/shaders/memset_image.comp",
            },
            .{
                .source = thisDir() ++ "/src/shaders/sine.comp",
            },
            .{
                .source = thisDir() ++ "/src/shaders/sobel.comp",
            },
            .{
                .source = thisDir() ++ "/src/shaders/imgui.frag",
            },
            .{
                .source = thisDir() ++ "/src/shaders/imgui.vert",
            },
            .{
                .source = thisDir() ++ "/src/shaders/overlay.comp",
            },
        },
    });
}

inline fn thisDir() []const u8 {
    return comptime std.fs.path.dirname(@src().file) orelse ".";
}
