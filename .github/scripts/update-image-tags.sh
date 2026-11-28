#!/usr/bin/env bash
# Opens (or updates) a pull request with the new image tags of the services that changed.
#
# There is no service list here. Every top-level `<service>_tag` variable in the Ansible variables is
# a service (`api_gateway_tag` is `api-gateway`), so a new service only needs its variable there.
#
# Needs GITHUB_SHA (the commit the images were built from), GH_TOKEN, and a checkout of `main` with
# the full history. Run it from the repository root.
set -euo pipefail

backend_dir=vehicle-tracker-backend
vars_file=vehicle-tracker-infrastructure/ansible/inventory/production/group_vars/all.yml
branch=chore/update-image-tags
tag="${GITHUB_SHA:0:10}" # same tag as buildAndPushContainer.sh

# Prints the paths that go into the image of a service: the sources of the COPY lines in its
# Containerfile (all arguments except the last one, which is the destination).
image_sources() {
    local containerfile="$backend_dir/$1/container/Containerfile"
    awk -v dir="$backend_dir" \
        '$1 == "COPY" && $2 !~ /^--/ { for (i = 2; i < NF; i++) print dir "/" $i }' "$containerfile"
}

# Succeeds if the image of a service is different between a commit and GITHUB_SHA. Exits the script
# if it cannot tell, so an error is never read as "changed" or "not changed".
image_changed() {
    local service=$1 since=$2 sources status=0

    # 1. Without paths, `git diff` would compare the whole repository
    sources=$(image_sources "$service")
    if [ -z "$sources" ]; then
        echo "No COPY sources found for $service" >&2
        exit 1
    fi

    # 2. Exit status 0 means equal, 1 means different, anything else is an error
    mapfile -t paths <<< "$sources"
    git diff --quiet "$since" "$GITHUB_SHA" -- "${paths[@]}" || status=$?
    if [ "$status" -gt 1 ]; then
        echo "Could not compare $since with $GITHUB_SHA" >&2
        exit "$status"
    fi
    [ "$status" -eq 1 ]
}

updated=()

# 1. Set the new tag of each service whose image changed. The comparison is with the tag on `main`,
#    not with the previous push, so a change is not lost if a build fails or a pull request is not merged.
for variable in $(sed -nE 's/^([a-z0-9_]+_tag):.*/\1/p' "$vars_file"); do
    service=${variable%_tag}
    service=${service//_/-}
    current=$(sed -nE "s/^$variable: \"([0-9a-f]{10})\"$/\1/p" "$vars_file")

    if [ -z "$current" ]; then
        echo "$variable must be a quoted 10-character commit tag" >&2
        exit 1
    fi
    git cat-file -e "$current^{commit}" # fails if the current tag is not a known commit

    if image_changed "$service" "$current"; then
        sed -i "s/^$variable: .*/$variable: \"$tag\"/" "$vars_file"
        updated+=("$service")
    else
        echo "$service has not changed since $current"
    fi
done

if git diff --quiet -- "$vars_file"; then
    echo "No tags to update"
    exit 0
fi

# 2. Commit the new tags. The branch only holds this commit, so a newer build replaces it. It still
#    includes the earlier changes, because they are not on `main` yet.
names=$(printf '%s, ' "${updated[@]}")
title="chore(infrastructure): deploy ${names%, } $tag"
body="Images built from $GITHUB_SHA. Merging this pull request deploys: ${names%, }."

git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git switch -c "$branch"
git commit -m "$title" -- "$vars_file"
git push --force origin "$branch"

# 3. Open the pull request, or update the one that is already open
if [ -z "$(gh pr list --head "$branch" --base main --state open --json number --jq '.[].number')" ]; then
    gh pr create --head "$branch" --base main --title "$title" --body "$body"
else
    gh pr edit "$branch" --title "$title" --body "$body"
fi
