const std = @import("std");

fn contains_file(dir : std.fs.IterableDir, file : []const u8) bool {
    var iter = dir.iterate();
    while (iter.next() catch { return false; }) |dir_entry| {
        if (dir_entry.kind == .file and std.mem.eql(u8, dir_entry.name, file)) {
            return true;
        }
    }
    return false;
}

const String = std.ArrayList(u8);

const Project = struct {
    name: String,
    path: String,

    const Self = @This();

    pub fn init(allocator: std.mem.Allocator, name: []const u8, path: []const u8) !Project {
	var self =.{
		.name = String.init(allocator),
		.path = String.init(allocator),
	};

	try self.path.appendSlice(path);
	try self.name.appendSlice(name);
	return self;
    }

    pub fn deinit(self: Self) void {
        self.name.deinit();
        self.path.deinit();
    }
};

pub fn build_projects_list(b: *std.build.Builder, project_dir: []const u8) !void {
    // var buffer: [1024]u8  = undefined;
    // var fba = std.heap.FixedBufferAllocator.init(&buffer);
    // const tmpAllocator = fba.allocator();

    var projectBaseDir = try std.fs.cwd().openIterableDir(project_dir, .{});
    defer projectBaseDir.close();

    std.debug.print("Compiling project list: {s}\n", .{project_dir});

	var walker = try projectBaseDir.walk(b.allocator);

    var project_list = std.ArrayList(Project).init(b.allocator); 
    while (try walker.next()) |dir_entry| {
        if (dir_entry.kind == .directory) {
            var projectDir = try projectBaseDir.dir.openIterableDir(dir_entry.path, .{});
            defer projectDir.close();

            if (contains_file(projectDir, "modules.zig")) {
                std.debug.print("Found project: {s}\n", .{dir_entry.path});
                var project_path = String.init(b.allocator);
                try project_path.appendSlice(dir_entry.path);
                try project_list.append(try Project.init(b.allocator, dir_entry.basename, project_path.items));
            }
        }
    }

    //write this list to a projects.zig file in the projects folder
    var projects_file = try std.fs.cwd().createFile("projects.zig", .{});
    defer projects_file.close();

    for (project_list.items) |project| {
        try std.fmt.format(projects_file.writer(), "pub const {s} = @import(\"projects/{s}/modules.zig\");\n", .{project.name.items, project.path.items});
    }
}

pub fn build_projects(b: *std.build.Builder, project_dir: []const u8) !*std.Build.Step {
    try build_projects_list(b, project_dir);

    const modules_folder = b.pathJoin(&[_][]const u8{b.install_prefix, "modules"});

    std.fs.cwd().makeDir(modules_folder) catch {};

    const run =
    b.addSystemCommand(&[_][]const u8 {
        "zig",
        "build",
        "--build-file",
        "build_projects.zig",
    });
    var build_step = b.step("projects", "build projects");
    build_step.dependOn(&run.step);

    return &run.step;
}
