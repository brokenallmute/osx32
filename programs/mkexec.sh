#!/bin/bash
INPUT=$1
OUTPUT=$2
SIZE=$(stat -c%s "$INPUT")

printf '\x58\x45' > "$OUTPUT"
printf '\x01\x00' >> "$OUTPUT"
printf '\x00\x00\x00\x00' >> "$OUTPUT"
printf "$(printf '\\x%02x\\x%02x\\x%02x\\x%02x' $((SIZE & 0xFF)) $(((SIZE >> 8) & 0xFF)) $(((SIZE >> 16) & 0xFF)) $(((SIZE >> 24) & 0xFF)))" >> "$OUTPUT"
printf '\x00\x00\x00\x00' >> "$OUTPUT"
printf '\x00\x00\x00\x00' >> "$OUTPUT"
cat "$INPUT" >> "$OUTPUT"
echo "Created $OUTPUT ($(stat -c%s "$OUTPUT") bytes)"
