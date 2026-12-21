#!/bin/bash
# cfj_update.sh - Capcom Fighting Jam on the Pinedra GPU, from MiSTer's Scripts menu: the newest release fetched from
# GitHub and installed when it's newer than the one here (cfj_setup.sh --update)
exec bash "$(dirname "$0")/cfj_setup.sh" --update "$@"
