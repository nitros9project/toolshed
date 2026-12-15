#!/bin/sh
# Add the fragments in doc/changelog-fragments to the [Unreleased] section of
# doc/changelog.md, and delete them with git rm. Fragments go in the order
# they were first committed; uncommitted ones go last. See
# doc/changelog-fragments/README.md.

set -e

top=$(git rev-parse --show-toplevel)
dir="$top/doc/changelog-fragments"
log="$top/doc/changelog.md"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

found=0
for kind in feature fix build; do
	: > "$tmp/$kind"
	for f in "$dir/$kind"-*.md; do
		[ -f "$f" ] || continue
		t=$(git -C "$top" log --diff-filter=A --format=%ct -1 -- "$f")
		printf '%s\t%s\n' "${t:-9999999999}" "$f"
	done | sort -n | cut -f2- > "$tmp/$kind.list"
	while IFS= read -r f; do
		# Drop blank lines, so fragments join into one list.
		grep -v '^[[:space:]]*$' "$f" >> "$tmp/$kind"
		found=1
	done < "$tmp/$kind.list"
done

for f in "$dir"/*.md; do
	case "$(basename "$f")" in
	README.md|feature-*.md|fix-*.md|build-*.md) ;;
	*) echo "$f: name does not start with feature-, fix- or build-" >&2; exit 1 ;;
	esac
done

if [ "$found" = 0 ]; then
	echo "No changelog fragments to collect."
	exit 0
fi

awk -v feature="$tmp/feature" -v fix="$tmp/fix" -v build="$tmp/build" '
function slurp(path,    line, text) {
	text = ""
	while ((getline line < path) > 0)
		text = text line "\n"
	close(path)
	return text
}
function trim(text) {
	sub(/^\n+/, "", text)
	sub(/\n+$/, "\n", text)
	return text
}
function emit(    i, name) {
	for (i = 1; i <= nnames; i++) {
		name = names[i]
		body[name] = trim(body[name])
		if (body[name] != "")
			printf "### %s\n\n%s\n", name, body[name]
	}
	for (i = 1; i <= nextra; i++) {
		name = extra[i]
		body[name] = trim(body[name])
		if (body[name] != "")
			printf "### %s\n\n%s\n", name, body[name]
	}
	done = 1
}
BEGIN {
	nnames = 3
	names[1] = "New Features & Enhancements"
	names[2] = "Bug Fixes"
	names[3] = "Build, Testing & Documentation"
	known[names[1]] = known[names[2]] = known[names[3]] = 1
	add[names[1]] = slurp(feature)
	add[names[2]] = slurp(fix)
	add[names[3]] = slurp(build)
}
# Before the first release section: there is no [Unreleased] section yet.
/^## / && !seen && $0 != "## [Unreleased]" {
	print "## [Unreleased]\n"
	for (i = 1; i <= nnames; i++)
		body[names[i]] = add[names[i]]
	emit()
	seen = 1
	print
	next
}
$0 == "## [Unreleased]" && !seen {
	seen = 1
	inside = 1
	print
	print ""
	next
}
inside && /^## / {
	for (i = 1; i <= nnames; i++)
		body[names[i]] = trim(body[names[i]]) add[names[i]]
	emit()
	inside = 0
	print
	next
}
inside && /^### / {
	section = substr($0, 5)
	if (!(section in known) && !(section in body))
		extra[++nextra] = section
	next
}
inside {
	body[section] = body[section] $0 "\n"
	next
}
{ print }
END {
	if (inside) {
		for (i = 1; i <= nnames; i++)
			body[names[i]] = trim(body[names[i]]) add[names[i]]
		emit()
	}
}
' "$log" > "$tmp/changelog.md"

cp "$tmp/changelog.md" "$log"
for kind in feature fix build; do
	while IFS= read -r f; do
		git -C "$top" rm -q --cached --ignore-unmatch -- "$f"
		rm -f "$f"
	done < "$tmp/$kind.list"
done
echo "Collected the fragments into doc/changelog.md."
