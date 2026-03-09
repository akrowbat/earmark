Interactive Mode
================

Overview
--------
Interactive mode (--interactive) lets you step through files one at a time and edit tags with guided prompts. It is useful when automatic batch changes would be too blunt or when fields vary track-to-track.

Behavior
--------
- The interactive prompt displays current tag values for each file.
- If you provided fields on the command line (for example --artist or --album), interactive will display those values as "(preset)" and will not prompt you for those fields.
- If you provide --autonumber N, interactive mode will treat that as a preset for the track field: it will display the computed track number for each file (N, N+1, N+2, ...) as "(autonumber)" and will skip prompting for track numbers.
- After you walk through all files and make edits, interactive mode queues the modifications and asks once whether to save all changes. This avoids a per-file confirmation dialog.

Controls
--------
- Press Enter to keep the current value for a field.
- Type a new value to replace the current value.
- Type 'n' to skip the current file and move to the next one without saving changes.
- Type 'q' to quit interactive mode immediately (no queued changes will be saved).

Examples
--------
Provide artist/album and autonumber while prompting only for title/genre/year:

    earmark --artist "Some Artist" --album "Some Album" --autonumber 1 --interactive *.mp3

Notes
-----
- Autonumber starts at the provided value and increments by 1 for each file in the order they appear on the command line.
- If you want interactive mode to prompt for Track despite providing --autonumber, request that behavior and it can be added (current design treats autonumber as authoritative preset)."