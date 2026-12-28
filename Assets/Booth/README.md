# Commentary tracks

Original English lines for Claim Denied 2027. The game ships mono 24 kHz PCM files. There is no runtime model, remote service or voice recording. The samples use the built-in voices of [Qwen3-TTS CustomVoice](https://huggingface.co/mlx-community/Qwen3-TTS-12Hz-1.7B-CustomVoice-4bit) through MLX Audio, generated offline and normalized. No reference voice was supplied. Captions, hosts and endings are in Unreal/Source/Claims/Commentary.h. A line listed there without a WAV is shown as a caption only.

| Files | Performance |
| --- | --- |
| action, airbags, duel, parking and 17 ending lines | Ryan, enthusiastic game show delivery |
| care, villa, pause, recast, saved and 18 ending lines | Aiden, dry commentary |
| golf-bail, golf-roll | Ryan, ejection and rollover (seeds 2028 and 2031) |
| golf-time | Aiden, expired membership (seed 2030) |
| ten call-* lines | The phone in the district: one per event, plus moved, last chance and dropped. See Commentary::call |
| crew-whoa, crew-watch, crew-look | The marshal by the stop bar, shouting (built-in voice Eric, seeds 2027, 2031, 2028). Never captioned. See Commentary::shout |
| count-3, count-2, count-1 | Ryan, the downhill and slingshot countdown (seeds 2027, 2028, 2028). Never captioned: the number is already on screen. See Commentary::count |
| crew-next | The man who kicks you off the slab (Eric, seed 2030). Never captioned. See Commentary::next |
| cast-yell | The performer leaving the slab (Eric, seed 2028), cut to 0.87 s and faded. One yell for every performer. See Commentary::yell |
| heart-lost, heart-saved | Original synthesized pulse pairs, monitor tones and bass, timed to Mac/FinalTake.h |

No Chatterbox samples, model weights or source videos are bundled. Keep the voice and monitor levels independent. Cue on the live game event only, never from a draw call.


`scripts/booth.py` renders missing lines, masters them to -17 LUFS with a -1.5 dBTP ceiling and compares a Whisper transcript with the caption. It needs the Qwen3-TTS weights (about 2.31 GB, Apache-2.0) in the local Hugging Face cache. The original nine lines were re-levelled with the same gain stage.
