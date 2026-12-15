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
models. The machine needs Whisper-Base for speech recognition. For a machine in your own
Nexus group, see [Nexus](Nexus.md). Changing machines stops the current conversation.

Hold or select your bot, choose **Start Conversation**, and allow microphone access. Speak
when its face shows a waveform, then pause. A soft tone acknowledges that the bot captured
your question. The face shows a spinning ring while Lemonade processes the turn. The bot's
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
