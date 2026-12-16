# Lemon Bot

While connected to a world, open the menu and choose **Spawn Lemon Bot**. The bot looks for
walkable ground in front of you and stands nearby if that spot is unavailable. Other players can see
its robot body and yellow and green name tag. Choose **Dismiss Lemon Bot** to take
your bot away. The world removes it when you leave.

The world places and removes the bot. An open visit can have one companion, and dismissal applies
to that visit. The ordinary avatar and presence updates tell people nearby about the companion.
People who see it receive whether it belongs to them.

![Lemon Bot and its Start Conversation button in the Mac world](pictures/lemon-bot.jpg)

## Speak with your bot

In **Settings → Artificial Intelligence**, choose a Lemonade machine and one of its chat
models. On Vision Pro, **On This Device** is the default for speech recognition and sends only
the resulting text to your selected machine. If on-device recognition is unavailable or
permission is denied, Lemon Bot explains the problem and stops that turn. To send your audio
to the selected machine, explicitly choose **Lemonade Whisper** in Artificial Intelligence.
Mac keeps using Lemonade Whisper. That mode requires Whisper-Base on the machine.
For a machine in your own Nexus group, see [Nexus](Nexus.md). Changing machines stops the current conversation.

Hold or select your bot, choose **Start Conversation**, and allow microphone access. Speak
when its face shows a waveform, then pause. Terminal-style rows scroll across its face
while it transcribes your question, works out an answer and prepares its voice. The bot's
mouth moves while its reply plays. When the waveform returns, you can ask a follow-up.

Select the bot again and choose **End Conversation** at any time. Choose **Start Conversation**
to resume or **Start Fresh** to clear the exchange and begin again. Signed-in players can resume
their latest conversation on the same device and machine. Guest history lasts for the current visit.

## Choose a voice

Under **Artificial Intelligence → Lemon Bot voice**, choose Heart, Bella or Emma from Kokoro.
Heart is the default. Choose **System Voice** to speak on the device when the selected machine
does not have Kokoro. Replies play only on the creator's device.

Other clients can send `POST /api/v1/audio/speech` to the selected Lemonade machine with
`model: "kokoro-v1"`, `voice: "af_heart"`, `input` set to the reply,
`response_format: "wav"` and `stream: false`. Use `af_bella` for Bella and `bf_emma` for Emma.
The tested server supplied 24 kHz mono, 32-bit floating-point PCM in a WAV container. Its
header may leave RIFF and data lengths unspecified. Consume the completed response before
starting playback and hold the conversation microphone paused until playback ends.

## Ask about the world

Look or point at an object and ask “What object am I pointing at?” or “Who owns that?”
For other questions, try “Where am I?”, “What is behind me?”, “Who owns this land?” or
“How many players are nearby?” The bot can describe what the game knows around your current
position. Nearby objects may be outside your view or behind an obstacle. If the target is
unclear, the bot asks you which object you mean.

Ask about other nearby towns to hear names from the world's current town records. In a
follow-up, Lemon Bot checks the town again before discussing it. An uncertain match
prompts for clarification. Lemon Bot can tell you when it has no verified route.

The selected Lemonade model can request read-only game facts. The client checks the request
against your question. An inventory question can use the count in your open inventory view.
The bot can describe the closest known object and count nearby players. A shape alone
cannot tell it what an object does, and a count cannot identify a player. If you ask whether
a town name it invented is real, it checks the current nearby towns. When it suggests
several names, choose one for the lookup.

Ask “Find Harbor Square” to search the nearby cities your client knows. A close name match
prompts you to confirm the name. If several names match, the bot asks which one you mean. A land question can
ask the connected game server about the pointed-at land or the land under you. The owner of
a building and the owner of its land are separate facts. The game does not currently expose a
world clock through this feature. If your model cannot request tools or the game cannot supply
the facts, the bot can say that the answer is unknown.

For another client, the game tools are OpenAI-style function calls. They are
`world_location`, `world_surroundings`, `world_selected_object`, `world_land`,
`world_nearby_players`, `world_inventory`, `world_place_search` and `world_time`.
Only place search takes an argument, a `query` string copied from the player's question.
The client checks each requested tool against the question, reads permitted facts locally
or through its existing world connection, and speaks the verified answer directly.

## Inspect a development conversation

A development build keeps up to eight recent Lemon Bot turns. The trace records the
transcribed question, tool names or why the turn fell back, reply, completion status and
elapsed milliseconds. It omits audio, tool data and connection details. Signed-in traces
stay in the app's private Application Support folder at `LemonBotDevelopment/latest.json`.
Guest traces live only in memory. **Start Fresh** clears the trace. A change of account,
world visit or machine replaces it.

For a paired Vision Pro, use Xcode's Devices and Simulators window to download the
development app's container. Find `AppData/Library/Application Support/LemonBotDevelopment/latest.json`
in the downloaded container. If you only need the app's container file, the command is:

```sh
xcrun devicectl device copy from --device DEVICE --domain-type appDataContainer \
  --domain-identifier BUNDLE_ID --source 'Library/Application Support/LemonBotDevelopment/latest.json' \
  --destination ./lemon-bot-development.json
```

On Mac, look in the development app's private Application Support folder. Keep the file
local because it can contain speech and in-game information. Release builds exclude this
trace.

To show a short test instruction in the world, write plain UTF-8 text to a local file,
then copy it to the development app's private container once the app has launched:

```sh
xcrun devicectl device copy to --device DEVICE --domain-type appDataContainer \
  --domain-identifier BUNDLE_ID --source ./message.txt \
  --destination 'Library/Application Support/LemonBotDevelopment/message.txt'
```

The message appears when your bot is present, including before conversation starts.
Keep it short and at most 1,024 bytes. Select your bot and choose **Dismiss Test
Instructions** to hide it. Copy a different message to show it again. The sign does not
record the text in the conversation or system logs and does not share it with other players.

Turn timings in the development trace are in milliseconds. Transcription begins after
the utterance is captured. Reasoning includes read-only lookups and model replies. Voice
generation measures the reply-audio request, when used. Playback runs from the player's
start callback through completion. The following microphone pause is outside playback.
Skipped or unfinished stages may have no measurement.

Each turn uses one of three response styles. Questions about this world use its own facts.
Ordinary conversation and explicitly imagined stories use the selected model, without
access to world tools. Where a model helps choose a read-only lookup, the app checks the
request against the player's question and speaks the verified facts itself.

On the tested Lemonade llama.cpp configurations for Bonsai 8B and Gemma 4 E4B, the
world profile uses temperature 0.2, top-p 0.8 and up to 128 generated tokens. Conversation
uses 0.7, 0.8 and 192. Both disable model thinking. Imagination uses 0.9, 0.95 and 512,
with thinking left to the model. The app checks the selected machine's model catalog
before using those settings. Unverified servers and models keep their existing request
settings. A matching installed Qwen4 model from Lemonade’s Loom catalog receives token
limits and disables thinking. Loom uses greedy decoding. Development builds can validate the
specific Loom backend by passing both `-LemonDevelopmentLoomEndpoint ENDPOINT` and
`-LemonDevelopmentLoomModel loom-fun/Qwen-Qwen4-35B-A3B-loom` at launch. Both
arguments must match the current selection exactly. These arguments do not change the
selected endpoint or model, are never saved, and are excluded from Release.


While Lemon Bot starts listening, it can ask an idle Lemonade machine to load the selected
chat model. It checks that the exact model is installed and that the machine reports no
loaded models. The request contains the model name. Microphone capture continues while the
machine prepares. If warmup is unavailable, the first chat request proceeds normally.
