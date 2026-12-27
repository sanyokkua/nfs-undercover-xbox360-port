# Where this port's code comes from

This port starts from no other port. Its basis is the porting kit's shared code (`kit.lock` lists the files) and maintained tools and
libraries ([THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)).

[SpeedBreaker](https://github.com/SpeedBreakerProject/speedbreaker) (GPL-3.0) ported this game before. Facts and ideas may be learned from it;
its code may not come in, not even rewritten. So the work was split:

| Role | May read | Writes |
|---|---|---|
| Reader | other projects' sources, changelogs and issues; public documents about the console | fact sheets in own words: addresses, formats, behaviour, known faults. No code |
| Writer | the fact sheets, the game's own program and behaviour, public documents, MIT-licensed tools | the code here and in the kit |

A writer never opens the sources of SpeedBreaker or of ports made from it. Reading and writing were kept apart; only the fact
sheets passed between them. The fact sheets are private working notes and are not published.

| Code | Written by | From |
|---|---|---|
| `engine/x360/` | the porting kit, by the same author | [engine/x360/PROVENANCE.md](../engine/x360/PROVENANCE.md) |
| `games/undercover/` | this project | the fact sheet about this game (addresses, controls), the program's own analysis |
| `tools/recomp/xenonrecomp/` | XenonRecomp (MIT) with our changes | the changes were written here; SpeedBreaker's patches to it were not used |
| `overlay/`, `installer/`, `mac/`, `tools/` | the porting kit | own code; Dear ImGui and Roboto as noted |
| `third_party/ffmpeg/` | FFmpeg (LGPL-2.1-or-later) with a patch | the official release archive |

Keep this page current: a new file whose facts come from elsewhere gets a line here.
