# Lemon Bot chat model comparison

On December 14, 2026, an M3 Max Mac ran Bonsai 8B Q1_0
(`48516770dd04`) and Gemma 4 E4B IT Q4_K_M (`bfc15c382204`) through
the same Metal llama-server build 12973 (`59b716523`). This was a text-only comparison.
The app keeps the selected model and machine. Try Gemma if you prefer shorter replies
and have room for its larger weights. This sample is too small to change the default.

Each model answered the same five inputs using both the previous and revised prompts,
three times per prompt. For follow-ups, both models received the same scripted history in
which the bot suggested Willow Perch for a treehouse by a lake. The inputs asked for
a new treehouse name and why it fits, recall of the earlier name, what is behind the player,
whether the bot can come inside, and a door color. The other inputs started with fresh
history. Requests used greedy sampling (temperature 0, top-k 1), a 512-token cap,
a 4,096-token context, prompt-cache reuse disabled and `enable_thinking: false`.
The app still uses the selected machine's generation settings.

| Model | Previous prompt | Revised prompt |
|---|---|---|
| Bonsai 8B | Used Markdown for its name suggestion and claimed the space behind the player was empty | Suggested a name in plain text and admitted it could not check behind the player. Its name suggestion still ran to three sentences |
| Gemma 4 E4B | Declined to suggest a name or paint color | Suggested both in plain text and asked the player to describe what was behind them |

Both models recalled Willow Perch and declined to move with both prompts.
No reply was empty in the 60 measured requests. A previous short exploratory run at a
250-token cap with thinking enabled produced an empty Gemma reply. The controlled comparison
used reasoning disabled and does not measure the frequency of that failure on the selected machine.
The revised prompt also asks the bot to skip introductions unless asked who it is. Neither
model introduced itself repeatedly on these inputs.

For latency, “first” is the first completed request after the fresh server became healthy.
“Later” shows the median and range of the remaining 14 requests in each run. Times in seconds
exclude server start, transcription and audio playback. Files may already have been cached by
the OS. No device was rebooted between runs.

| Model and prompt | Server start | First reply | Later replies |
|---|---:|---:|---:|
| Bonsai, previous | 3.48 | 0.45 | 0.33 (0.22–0.36) |
| Bonsai, revised | 0.42 | 0.46 | 0.43 (0.28–0.46) |
| Gemma, previous | 0.84 | 1.01 | 0.25 (0.19–0.47) |
| Gemma, revised | 0.73 | 0.37 | 0.36 (0.33–0.44) |
