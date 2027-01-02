# What build.sh and the scripts in tools/ share.

sum() { sha256sum | cut -c1-64; }
is() { [ "$(cat "$1" 2> /dev/null || true)" = "$2" ]; }   # <note> <inputs>: whether a step was done with these inputs

fetch() {   # <SHA-256> <file> <address ...>: downloads the file, unless it is there already
	local want=$1 file=$2 address; shift 2
	for address in "$@"; do
		! echo "$want  $file" | sha256sum -c --status 2> /dev/null || return 0
		curl -sfL --retry 2 -o "$file" "$address" || true
	done
	echo "$want  $file" | sha256sum -c --quiet || { echo "${file##*/}: the download failed or the file is another one"; return 1; }
}
