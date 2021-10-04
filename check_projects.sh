# Traverses all directories in projects/ and checks whether there are dirty repositories in there.

# For all subdirectories of projects/ except for .git ones:
find projects -mindepth 1 -type d |	grep -v ".git" |
		while read dir ; do
		  # If it is a git root ...
			[[ -n $(cd "$dir"; git rev-parse --show-cdup) ]] ||
			# have a look at git status, echo if not empty.
				([[ -z $(cd "$dir"; git status -s) ]] || echo "$dir is dirty");
		done

# There are likely a million better ways to do this. c: