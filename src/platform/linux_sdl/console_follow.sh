#!/bin/sh
# Display the log of an already-running PocketOS process.

set -u

LOG_FILE="${1:?PocketOS log path is required}"
POCKETOS_PID="${2:?PocketOS process id is required}"

echo "PocketOS Console"
echo "Following: $LOG_FILE"
echo

tail --pid="$POCKETOS_PID" -n +1 -F "$LOG_FILE"
