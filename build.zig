const std = @import("std");
const fs = std.fs;
const os = std.os;
const vkr = @import("lib/vkrenderer/build.zig");
const prj = @import("zig/projects.zig");

pub const include_paths = [_][]const u8 {
    "lib/imgui",
    "lib/imgui/examples",
    "lib/ImGuizmo",
    "src/",
};

pub const MTStudioCoreLib = struct {
    lib: *std.build.LibExeObjStep,
    vkr_lib: vkr.VKRendererLib,

    pub fn init(b: *std.Build, optimize: std.builtin.Mode, target: std.zig.CrossTarget) !MTStudioCoreLib {
        // Standard release options allow the person running `zig build` to select
        // between Debug, ReleaseSafe, ReleaseFast, and ReleaseSmall.

        var vkr_lib = vkr.VKRendererLib.init(b, optimize, target) catch |err| {
            std.debug.print("Failed to initialize VKRendererLib: {}\n", .{err});
            return err;
        };

        b.installArtifact(vkr_lib.lib);

        const lib = b.addSharedLibrary(.{
            .name = "mtstudio_core",
            .target = target,
            .optimize = optimize,
        });

        const flags = [_][]const u8{ "-std=c++20", "-pthread", "-Dlinux", "-fno-sanitize=undefined", "-DMT_CORE_LIB", "-DVKR_LIB" };


        lib.addIncludePath("lib/imgui/backends");

        for (vkr.include_paths) |path| {
            lib.addIncludePath(path);
        }

        for (include_paths) |path| {
            lib.addIncludePath(path);
        }

        const files = [_][]const u8{
            "src/scene_config.cpp",
            "src/scene_config_parser.cpp",
            "src/experiment.cpp",
            "src/gui.cpp",
            "src/node_editor.cpp"
        };

        const imgui_files = [_][]const u8{
            "lib/imgui/imgui.cpp",
            "lib/imgui/imgui_draw.cpp",
            "lib/imgui/imgui_widgets.cpp",
            "lib/imgui/imgui_tables.cpp",
            "lib/imgui/backends/imgui_impl_glfw.cpp",
            "lib/ImGuizmo/ImGuizmo.cpp",
            "lib/vkrenderer/src/imgui_vkrenderer.cpp"
        };

        lib.addCSourceFiles(&files, &flags);
        lib.addCSourceFiles(&imgui_files, &flags);
        lib.linkLibrary(vkr_lib.lib);
        lib.linkSystemLibrary("glfw");
        lib.linkSystemLibrary("stdc++fs");
        lib.linkSystemLibrary("dl");

        return .{
            .lib = lib,
            .vkr_lib = vkr_lib,
        };
    }
};

pub fn build(b: *std.build.Builder) !void {
    const optimize = b.standardOptimizeOption(.{});
    const target = b.standardTargetOptions(.{});

    var mtstudio_core_lib = MTStudioCoreLib.init(b, optimize, target) catch |err| {
        std.debug.print("Failed to build mtstudio_core: {}\n", .{err});
        return;
    };

    const exe = b.addExecutable(.{
        .name =  "mtstudio",
        .target = target,
        .optimize = optimize,
    });

    const flags = [_][]const u8{ "-std=c++20", "-pthread", "-Dlinux", "-fno-sanitize=undefined" };
    exe.addCSourceFile("src/main.cpp", &flags);

    exe.addIncludePath("lib/imgui");
    for (vkr.include_paths) |path| {
        exe.addIncludePath(path);
    }

    for (include_paths) |path| {
        exe.addIncludePath(path);
    }

    var libInstallStep = b.addInstallArtifact(mtstudio_core_lib.lib);
    exe.step.dependOn(&libInstallStep.step);
    exe.linkLibrary(mtstudio_core_lib.lib);
    exe.linkLibrary(mtstudio_core_lib.vkr_lib.lib);
    exe.linkSystemLibrary("glfw");
    var exeInstallStep = b.addInstallArtifact(exe);
 
    var buildProjectsStep = try prj.build_projects(b, "projects/");
    buildProjectsStep.dependOn(&exeInstallStep.step);

    b.default_step = buildProjectsStep;
}
