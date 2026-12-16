#!/usr/bin/env bash
# Deletes every message on the ntfy topic, urgent ones too, so the display stops showing them.
set -euo pipefail

# readlink, so a link to this from somewhere on the PATH still finds it.
secrets=~/code/andysbullshitdisplay/include/secrets.h
topic=""
if [ -z "$topic" ] && [ -f "$secrets" ]; then
  topic=$(sed -n 's/^#define[[:space:]]*NTFY_TOPIC[[:space:]]*"\(.*\)".*/\1/p' "$secrets")
fi
case $topic in
  '' | your-topic-name | *[!A-Za-z0-9_-]*)
    echo "cleartopic: no topic. Set NTFY_TOPIC, here or in include/secrets.h" >&2; exit 1 ;;
esac



# Configuration
SERVER="https://ntfy.sh"
TOPIC=$topic
TOKEN="" # Optional: Set your tk_... access token for protected topics

# Build authorization header if a token is provided
AUTH_HEADER=()
if [[ -n "$TOKEN" ]]; then
  AUTH_HEADER=(-H "Authorization: Bearer $TOKEN")
fi

# 1. Fetch everything cached, oldest first. Not since=latest: a deleted message stays
# in the cache with a message_delete event after it, and that event would be the latest.
RESPONSE=$(curl -fsS --max-time 15 "${AUTH_HEADER[@]}" "${SERVER}/${TOPIC}/json?poll=1&since=all")

if [[ -z "$RESPONSE" ]]; then
  echo "No cached messages found on topic '${TOPIC}'."
  exit 0
fi

# 2. Find the messages that haven't been deleted yet, whatever their priority. Events
# about the same message share a sequence_id (a message without one goes by its id),
# and the last one counts.
IDS=$(jq -rs '
  map(select(.event == "message" or .event == "message_delete"))
  | to_entries
  | map({pos: .key, event: .value.event, id: (.value.sequence_id // .value.id)})
  | group_by(.id) | map(max_by(.pos))
  | map(select(.event == "message"))
  | sort_by(.pos) | .[].id' <<< "$RESPONSE")

if [[ -z "$IDS" ]]; then
  echo "Every cached message on '${TOPIC}' is already deleted."
  exit 0
fi

# 3. Delete them all. The retries are for ntfy.sh's rate limit, if there are a lot.
COUNT=0
while read -r ID; do
  echo "Deleting ${ID}..."
  curl -fsS --max-time 60 --retry 5 -o /dev/null -X DELETE "${AUTH_HEADER[@]}" "${SERVER}/${TOPIC}/${ID}"
  COUNT=$((COUNT + 1))
done <<< "$IDS"
echo "Done: ${COUNT} deleted. The display catches up on its next pass."
