#!/bin/bash

# Remember the caller's directory under a name that env.sh does not overwrite
# (env.sh assigns its own aCurrentPath when sourced, which would point at this script's folder).
aDrawCurrentPath="$PWD"
aScriptPath=${BASH_SOURCE%/*}; if [ -d "${aScriptPath}" ]; then cd "$aScriptPath"; fi; aScriptPath="$PWD";

source "${aScriptPath}/env.sh" "$1"

echo 'Hint: use "pload ALL" command to load standard commands'
cd "${aDrawCurrentPath}"
DRAWEXE
