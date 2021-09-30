function check_source {
	cd $1
	git status --porcelain --untracked-files=no
	cd - >/dev/null
}

for f in projects/*; do
	if [[ -d $f/.git ]]; then
		if [[ $(check_source $f | wc -l) -ne 0 ]]; then
			echo $f
		fi
	fi
done
