# Vorbis decoder

`stb_vorbis.c` is stb_vorbis v1.22, Sean Barrett, MIT/public-domain dual license
(retained at the end of the source). Imported from the local clowncd checkout's
`audio/libraries/stb_vorbis.c`; its `clowncd_` symbol prefix is retained.
Source SHA256 before local modification:
`86b2310f25906c397c610dfe20e397bb8fbbccca82a1f13f573b0a79a5f4b7c6`.

Local change: the memory seek range check compares the integer offset with the
buffer length before forming a pointer, avoiding out-of-range pointer arithmetic
and the Clang tautological-comparison build error. The original end-exclusive
seek behavior is preserved. Only memory/pull decoding is enabled in play_audio.c.
