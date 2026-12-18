#!/usr/bin/env bash
# Prints the services whose image must be built and pushed, separated by spaces.
#
# A service changed if a file copied into its image is different from the last commit that was
# delivered. Without a delivered commit, or with REBUILD_ALL=true, every service is printed.
#
# Takes the service names as arguments. Needs GITHUB_SHA and a checkout with the full history.
# LAST_DELIVERED_SHA is the commit of the last successful delivery, empty if there is none.
# Run it from the repository root.
set -euo pipefail

backend_dir=vehicle-tracker-backend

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

since=${LAST_DELIVERED_SHA:-}
changed=()

for service in "$@"; do
    if [ "${REBUILD_ALL:-}" = true ] || [ -z "$since" ]; then
        changed+=("$service")
        continue
    fi

    # The messages go to stderr, because stdout is the list
    if image_changed "$service" "$since"; then
        changed+=("$service")
    else
        echo "$service has not changed since $since" >&2
    fi
done

echo "${changed[*]}"
