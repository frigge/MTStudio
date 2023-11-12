#! /usr/bin/env bash

function check_source {
	cd $1
	git status --porcelain --untracked-files=no
	cd - >/dev/null
}

function check_dirty {
	for f in projects/*; do
		if [[ -d $f/.git ]]; then
			if [[ $(check_source $f | wc -l) -ne 0 ]]; then
				echo $f
			fi
		fi
	done | fzf --preview "cd {}; git status"
}

function check_is_repo {
	for f in projects/*; do
		if [[ -d $f/.git ]]; then
			echo $f
		fi
	done | fzf --preview "cd {}; git status"
}

if [ -z $1 ]; then
	check_dirty
else
	case $1 in
		dirty) shift; check_dirty $@;;
		repo) shift; check_is_repo $@;;
		*) echo "unrecognized parameter"; exit 1
	esac
fi
