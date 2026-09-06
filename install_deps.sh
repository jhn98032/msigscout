#!/bin/bash
#
# Will checkout and build all dependencies needed
#
set -e



# Clones and checkout the latest tag
# Arguments:
#   $1: Git repository URL (Required)
#   $2: Destination directory (Optional)
clone_latest_tag() {
    local repo_url="$1"
    
    if [ -z "${repo_url}" ]; then
        echo "Error: Repository URL is required." >&2
        return 1
    fi

    # Determine destination directory (default to repo name)
    local dest_dir="${2:-$(basename "${repo_url}" .git)}"

    if [ -e "${dest_dir}" ];then
        echo "Updating repo '${dest_dir}'..."
        git pull
    else
        echo "Cloning repository into '${dest_dir}'..."
        git clone "${repo_url}" "${dest_dir}"
    fi
    
    # Navigate to directory in a subshell-safe way or return on error
    pushd "${dest_dir}" || return 1

    echo "Fetching all tags..."
    git fetch --tags --force

    # Find the latest tag based on version sorting (v1.2.0 > v1.10.0 > v1.1.0)
    local latest_tag
    latest_tag=$(git tag -l | sort -V | tail -n 1)

    if [ -z "${latest_tag}" ]; then
        echo "Warning: No tags found in repository. Staying on default branch."
        return 0
    fi

    echo "Checking out latest tag: ${latest_tag}"
    git checkout "tags/${latest_tag}"
    
    echo "Successfully checked out tag '${latest_tag}'."

    popd
}

mkdir -p deps

# Build libmqtutil
clone_latest_tag  https://github.com/jhn98032/libmqtutil  deps/libmqtutil
pushd deps/libmqtutil
./configure --prefix=/usr/local
make
sudo make install
popd

# Build libmtreefile
clone_latest_tag  https://github.com/jhn98032/libmtreefile  deps/libmtreefile
pushd deps/libmtreefile
./configure --prefix=/usr/local
make
sudo make install
popd

sudo ldconfig

