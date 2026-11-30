# Leanisator – vocal chain + pitch correction (VST3)

Řetěz: **Tune → Gate → EQ → Comp → De-ess → Drive → Double → Chorus → Delay → Verb → Haze → Limit → Output**
Fialové codeine UI: stékající syrup, bubliny a tekutina, která stoupá podle hlasitosti. 5 presetů (Codeine Dream, Hard Tune, Dark Trap, Wide Pluto, Drowned Lean).
## Poznámky
- Latence je asi 28 ms (Tune), plugin ji hlásí hostiteli.
- Tune je PSOLA (pracuje po periodách hlasu): při tvrdém nastavení (Speed 0) drží tón rovně jako Future/Uzi. Barva hlasu se zachová při běžných korekcích do ~1 půltónu, při velkých skocích (3+ půltóny) se zeslabí nejnižší formant.
- Delay se synchronizuje s tempem hostitele, pokud ho DAW posílá. Audacity ho nejspíš neposílá, tak se použije knob BPM.
- `tests/test_chain.cpp` a `tests/test_quality.cpp` jdou přeložit samotným `g++ -std=c++17` (bez JUCE).
