#!/bin/sh
# The submodules shallow at their pinned commits, sparse where the build reads only part of one (make setup, CI's init).
# A submodule already checked out is left as it is, wherever it points;
# with FORCE=1 (CI, whose self-hosted runner keeps the last run's checkouts) it is moved to the pin instead.
# Patterns go straight into info/sparse-checkout: CI's git 2.30 has no `sparse-checkout set --no-cone`.
set -e

patterns() {
	case "$1" in
	s2sdk) printf '%s\n' '/*' '!/tests/' '!/thirdparty/protobuf-3.21.8/*' '/thirdparty/protobuf-3.21.8/src/' ;;
	metamod-source) printf '%s\n' '/*' '!/*/' '/core/' '/hl2sdk-manifests/' '/third_party/khook/' ;;
	esac
}

# The pin's blobs come only for the sparse paths (partial clone).
checkout() {
	if [ -n "$(patterns "$2")" ]; then
		git -C "$1" config core.sparseCheckout true
		patterns "$2" >"$(git -C "$1" rev-parse --absolute-git-dir)/info/sparse-checkout"
	fi
	git -C "$1" config remote.origin.promisor true
	git -C "$1" config remote.origin.partialclonefilter blob:none
	git -C "$1" fetch -q --depth 1 --filter=blob:none origin "$3"
	git -C "$1" checkout -q -f --detach FETCH_HEAD
	# Applies new patterns to files the checkout left alone: a full checkout from before turns sparse.
	git -C "$1" read-tree -mu HEAD
}

subs=$(git config -f .gitmodules --get-regexp '\.path$' | sed 's/.* /.:/')
for spec in $subs metamod-source:hl2sdk-manifests metamod-source:third_party/khook; do
	parent=${spec%%:*}
	sub=${spec#*:}
	dir=$parent/$sub
	dir=${dir#./}
	pin=$(git -C "$parent" rev-parse "HEAD:$sub")
	if [ -e "$dir/.git" ]; then
		[ -n "$FORCE" ] || continue
		echo "setup: $dir to the pinned commit"
		checkout "$dir" "$sub" "$pin"
		continue
	fi
	echo "setup: $dir (shallow, at the pinned commit)"
	git -C "$parent" submodule init "$sub"
	git init -q "$dir"
	git -C "$dir" remote add origin "$(git -C "$parent" config "submodule.$sub.url")"
	checkout "$dir" "$sub" "$pin"
	git -C "$parent" submodule absorbgitdirs "$sub"
done
