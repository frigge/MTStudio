[Include:reduce_rows] path = compute.rg;
	shaderpath = shaders/reduce_rows.comp.spv;

[Include:reduce_columns] path = compute.rg;
	shaderpath = shaders/reduce_columns.comp.spv;
	dependency = reduce_rows/rp;