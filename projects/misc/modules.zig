const std = @import("std");

pub fn addModules(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget, comptime build: anytype) void {
    _ = optimize;
    _ = target;
    build.buildShaders(b, .{
        .shaders = &[_]build.Shader{
            .{
                .source = cwd() ++ "/src/shaders/alpha_over.comp",
            },
            .{
                .source = cwd() ++ "/src/shaders/constant_color.frag",
            },
            .{
                .source = cwd() ++ "/src/shaders/constant.frag",
            },
            .{
                .source = cwd() ++ "/src/shaders/memset.comp",
            },
            .{
                .source = cwd() ++ "/src/shaders/memset_image.comp",
            },
            .{
                .source = cwd() ++ "/src/shaders/sine.comp",
            },
            .{
                .source = cwd() ++ "/src/shaders/sobel.comp",
            },
            .{
                .source = cwd() ++ "/src/shaders/imgui.frag",
            },
            .{
                .source = cwd() ++ "/src/shaders/imgui.vert",
            },
            .{
                .source = cwd() ++ "/src/shaders/overlay.comp",
            },
        },
    });
}

inline fn cwd() []const u8 {
    return comptime (std.fs.path.dirname(@src().file) orelse ".") ++ "/";
}
