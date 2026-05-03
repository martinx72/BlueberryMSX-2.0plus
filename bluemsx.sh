#!/bin/sh

DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
"$DIR/bluemsx-pi" /romtype1 msxbus /romtype2 msxbus "$@"
