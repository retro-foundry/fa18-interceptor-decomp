# Carrier-clamped query Y — 2026-10-14

C149BE can attempt a scaled descent, clamp the actor to its support height and
clear the stored vertical velocity. C26322 then constructs the C26EBE query
point using the current rates. The time adapter's cached increment still
contained the discarded descent. Subtracting that increment when the source
rate was zero displaced the query above the clamped actor.

The query now preserves zero vertical offset when its vertical rate is zero.
It uses the previous fine-step increment for a nonzero rate as before. Original
inactive-adapter behavior is unchanged. The correction adds one zero check,
with no division, wide arithmetic, table, allocation or trajectory feedback.

The actual ordered source and fine calls establish a focused contract: a
grounded actor with zero vertical rate passes its own Y as query Y. The original
model satisfies it in all 277 captured calls at each rate. Before the fix,
1,826 fine calls at 50 Hz and 2,347 at 60 Hz violated that contract. Afterwards,
all 1,931/2,482 fine calls pass. The original RAM replay remains exact for all
2,087 cases, and its live trajectory matches all 2,051 reference boundaries.

The whole desktop demo retains all 17,563 actor boundaries exactly. Its newly
linked executable matches that capture and reports 60 Hz with interpolation.
The stale offset does not alter this recording's rounded geometry decisions;
the hit remains delayed and the return crash remains. Full gameplay
qualification still fails, and no acceptance gate was relaxed. Ground response
and contact update ordering remain a separate unresolved error.

Evidence and executable hashes are in
[desktop-ground-query.json](desktop-ground-query.json). The diagnostic can
enforce the contract on a newly captured ordered-stage file:

```powershell
python tools/native/analyze_flight_stages.py build/stages.jsonl --output build/stages-analysis --check-ground-query
```

The retained pre-fix captures fail this same check at both rates. Testing and
captures in this batch are desktop only; no physical Amiga claim is made.
