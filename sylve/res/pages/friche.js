const DRIVES_ = ["SOFT", "HARD", "RECTIFY", "DIGITAL", "SHAPER", "FUZZ", "FOLD", "TUBE", "STACK"], PLIS_ = ["TRIANGLE", "SINE", "HALF", "WRAP", "STAGES"];
const LM = {"moteurs": ["Mangrove", "Easel", "Solina", "PS-3100", "SMR", "Grains", "Plonk", "3Sisters", "Tape", "Taurus", "FM", "PPG", "Mimeo", "Nature", "Additive", "Drones", "Subharm", "Feedback", "Metal", "Shepard", "Rumble", "Hum", "Lyra", "Spectral", "Storm", "Tanpura", "Chaos", "Xpander", "Binaural", "Synthi", "Baschet", "Scanned", "ANS", "DroneCmd", "Resona", "Fourses", "Weird"], "roles": ["slow oscillators", "complex oscillator", "strings", "resonators", "spectral resonator", "grains", "bowed string", "coloured noise", "tape loop", "bass pedal", "slow FM", "wavetable", "held echo", "landscape", "partials", "breath drone", "subharmonics", "larsen", "sheets and chains", "endless rise", "rolling tail", "mains hum", "feedback pairs", "resynthesis", "storm", "plucked drone", "attractor", "matrix pad", "beating sines", "patchboard", "rubbed glass", "scanned string", "drawn score", "pulsing band-pass", "struck resonator", "bouncing slopes", "toy circuit"], "familles": [["ANALOG", [0, 1, 2, 3, 9, 27, 29]], ["DIGITAL", [10, 11, 14, 23, 28, 31, 32]], ["PHYSICAL", [4, 6, 18, 25, 30, 34]], ["DRONES", [7, 15, 16, 17, 19, 22, 26, 33, 35, 36]], ["SCENES", [13, 20, 21, 24]], ["TREAT", [5, 8, 12]]], "voix": [3, 2, 8, 8, 6, 8, 3, 8, 8, 1, 4, 8, 8, 8, 8, 8, 3, 4, 3, 4, 2, 4, 8, 8, 8, 1, 4, 6, 8, 2, 8, 8, 8, 8, 8, 8, 8], "natifs": {"Mangrove": [{"n": "Pitch", "o": null, "d": 0.5, "s": true}, {"n": "Fine", "o": null, "d": 0.5, "s": true}, {"n": "Formant", "o": null, "d": 0.42, "s": true}, {"n": "Barrel", "o": null, "d": 0.5, "s": true}, {"n": "Air", "o": null, "d": 0.62, "s": true}, {"n": "Air CV", "o": null, "d": 0.5, "s": true}, {"n": "Constant", "o": ["wave", "formant"], "d": 0, "s": true}, {"n": "Phase Reset", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Gate Attack", "o": null, "d": 0.2, "s": true}, {"n": "Gate Decay", "o": null, "d": 0.4, "s": true}, {"n": "Gate Sustain", "o": null, "d": 1.0, "s": true}, {"n": "AC Coupled", "o": ["off", "on"], "d": 1, "s": true}], "Easel": [{"n": "Pitch", "o": null, "d": 0.5, "s": true}, {"n": "Timbre", "o": null, "d": 0.25, "s": true}, {"n": "Shape", "o": null, "d": 0.3, "s": true}, {"n": "Wave", "o": ["spike", "square", "tri"], "d": 2, "s": true}, {"n": "Mod Ratio", "o": null, "d": 0.333, "s": true}, {"n": "Mod Index", "o": null, "d": 0.12, "s": true}, {"n": "Mod Type", "o": ["bal ext", "AM", "FM"], "d": 2, "s": true}, {"n": "Mod Wave", "o": ["saw", "square", "tri"], "d": 2, "s": true}], "Solina": [{"n": "Contrabass", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Cello", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Viola", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Violin", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Trumpet", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Horn", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Bass Volume", "o": null, "d": 0.6, "s": true}, {"n": "Crescendo", "o": null, "d": 0.7, "s": true}, {"n": "Sustain", "o": null, "d": 0.9, "s": true}, {"n": "Volume", "o": null, "d": 0.6, "s": true}, {"n": "Ensemble", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Tuning", "o": null, "d": 0.5, "s": true}], "PS-3100": [{"n": "Cutoff", "o": null, "d": 0.72, "s": true}, {"n": "Peak", "o": null, "d": 0.0, "s": true}, {"n": "Expand", "o": null, "d": 0.0, "s": true}, {"n": "Key Balance", "o": null, "d": 0.5, "s": true}, {"n": "Attack", "o": null, "d": 0.62, "s": true}, {"n": "Decay", "o": null, "d": 0.72, "s": true}, {"n": "Sustain", "o": null, "d": 1.0, "s": true}, {"n": "Release", "o": ["release", "half", "damped"], "d": 0, "s": true}, {"n": "Resonators", "o": null, "d": 0.45, "s": true}, {"n": "Peak 1", "o": null, "d": 0.5, "s": true}, {"n": "Peak 2", "o": null, "d": 0.5, "s": true}, {"n": "Peak 3", "o": null, "d": 0.5, "s": true}, {"n": "Moved By MG2", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Moved Outside", "o": null, "d": 0.0, "s": true}, {"n": "AM Amount", "o": null, "d": 0.0, "s": true}, {"n": "AM", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Wave", "o": ["tri", "saw", "rec 1:1", "rec 1:2", "pulse", "PWM"], "d": 0, "s": true}, {"n": "PWM Amount", "o": null, "d": 0.0, "s": true}, {"n": "Scale", "o": ["16'", "8'", "4'", "2'"], "d": 0, "s": true}, {"n": "Coarse", "o": null, "d": 0.5, "s": true}, {"n": "Fine", "o": null, "d": 0.5, "s": true}, {"n": "MG2 Freq", "o": null, "d": 0.12, "s": true}, {"n": "Ensemble", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Hold", "o": ["off", "on"], "d": 0, "s": true}, {"n": "FM", "o": ["off", "on"], "d": 0, "s": true}, {"n": "FM Polarity", "o": ["off", "on"], "d": 1, "s": true}, {"n": "FM By MG1", "o": null, "d": 0.0, "s": true}, {"n": "FM By Envelope", "o": null, "d": 0.0, "s": true}, {"n": "Mod On", "o": ["off", "on"], "d": 0, "s": true}, {"n": "By MG1", "o": null, "d": 0.0, "s": true}, {"n": "By Envelope", "o": null, "d": 0.0, "s": true}, {"n": "MG1 Freq", "o": null, "d": 0.0, "s": true}, {"n": "MG1 Wave", "o": ["tri", "saw I", "saw II", "rec", "pink", "white"], "d": 0, "s": true}, {"n": "Mod VCA From", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Clock", "o": null, "d": 0.0, "s": true}, {"n": "Sync", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Key Trigger", "o": ["off", "1", "2", "3", "4", "5"], "d": 0, "s": true}, {"n": "Delay", "o": null, "d": 0.0, "s": true}, {"n": "Attack", "o": null, "d": 0.0, "s": true}, {"n": "Release", "o": null, "d": 0.0, "s": true}, {"n": "Auto", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Polarity", "o": ["off", "on"], "d": 1, "s": true}, {"n": "VCA 1", "o": ["off", "on"], "d": 0, "s": true}, {"n": "VCA 2", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Pedal 1 A", "o": null, "d": 0.5, "s": true}, {"n": "Pedal 1 B", "o": null, "d": 0.5, "s": true}, {"n": "Pedal 2 A", "o": null, "d": 0.5, "s": true}, {"n": "Pedal 2 B", "o": null, "d": 0.5, "s": true}, {"n": "Pedal 2 In", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Key Volumes", "o": null, "d": 0.5, "s": true}, {"n": "Final Volume", "o": null, "d": 0.45, "s": true}, {"n": "Phones Volume", "o": null, "d": 0.5, "s": true}, {"n": "Direct Volume", "o": null, "d": 0.5, "s": true}, {"n": "Wheel", "o": null, "d": 0.5, "s": true}, {"n": "Momentary", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Phase Reset", "o": ["off", "on"], "d": 0, "s": true}, {"n": "C", "o": null, "d": 0.5, "s": true}, {"n": "C#", "o": null, "d": 0.5, "s": true}, {"n": "D", "o": null, "d": 0.5, "s": true}, {"n": "D#", "o": null, "d": 0.5, "s": true}, {"n": "E", "o": null, "d": 0.5, "s": true}, {"n": "F", "o": null, "d": 0.5, "s": true}, {"n": "F#", "o": null, "d": 0.5, "s": true}, {"n": "G", "o": null, "d": 0.5, "s": true}, {"n": "G#", "o": null, "d": 0.5, "s": true}, {"n": "A", "o": null, "d": 0.5, "s": true}, {"n": "A#", "o": null, "d": 0.5, "s": true}, {"n": "B", "o": null, "d": 0.5, "s": true}, {"n": "Drift", "o": null, "d": 0.0, "s": true}], "SMR": [{"n": "Res Q", "o": null, "d": 0.78, "s": true}, {"n": "Morph", "o": null, "d": 0.35, "s": true}, {"n": "Nudge 1 3 5", "o": null, "d": 0.0, "s": true}, {"n": "Nudge 2 4 6", "o": null, "d": 0.0, "s": true}, {"n": "Filter", "o": ["maxQ", "BpRe"], "d": 0, "s": true}, {"n": "Passes", "o": ["two", "one"], "d": 0, "s": true}, {"n": "CV Slew", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Input Level", "o": null, "d": 0.6, "s": true}], "Grains": [{"n": "Scan", "o": null, "d": 0.3, "s": true}, {"n": "Spray", "o": null, "d": 0.35, "s": true}, {"n": "Intensity", "o": null, "d": 0.72, "s": true}, {"n": "Length", "o": null, "d": 0.66, "s": true}, {"n": "Pitch", "o": null, "d": 0.5, "s": true}, {"n": "Pitch Random", "o": null, "d": 0.5, "s": true}, {"n": "Window", "o": null, "d": 0.5, "s": true}, {"n": "Direction", "o": null, "d": 0.15, "s": true}, {"n": "Layer", "o": ["0", "1", "2", "3", "4", "5", "6"], "d": 0, "s": false}, {"n": "Dry/Wet", "o": null, "d": 1.0, "s": false}, {"n": "Output Level", "o": null, "d": 0.8, "s": true}, {"n": "Input Level", "o": null, "d": 0.45, "s": true}, {"n": "Dub", "o": null, "d": 0.0, "s": false}, {"n": "Sense", "o": null, "d": 0.5, "s": true}, {"n": "Hold", "o": null, "d": 0.5, "s": true}, {"n": "Mod", "o": null, "d": 0.5, "s": true}, {"n": "Capture", "o": ["0", "1"], "d": 0, "s": false}, {"n": "Strike", "o": ["0", "1"], "d": 0, "s": false}, {"n": "Shift", "o": ["0", "1"], "d": 0, "s": false}, {"n": "Mod Moves", "o": ["pan", "hold", "reverb", "delay"], "d": 0, "s": true}, {"n": "Follow", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Follow Speed", "o": ["uni", "bi", "inv"], "d": 1, "s": true}, {"n": "Follow Loop", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Loop Hold", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Scan CV Moves", "o": ["speed", "offset", "both"], "d": 1, "s": true}, {"n": "InputMod", "o": ["0", "1"], "d": 1, "s": false}, {"n": "Phase", "o": ["0", "1"], "d": 1, "s": false}, {"n": "Analog Sound", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Onset Mode", "o": ["alpha", "beta", "gamma", "delta", "epsilon", "zeta"], "d": 0, "s": true}, {"n": "CapCvMod", "o": ["0", "1", "2"], "d": 0, "s": false}, {"n": "CapBtnMd", "o": ["0", "1"], "d": 0, "s": false}, {"n": "Accumulate", "o": ["off", "on"], "d": 0, "s": true}, {"n": "RecLayer", "o": ["0", "1", "2", "3", "4", "5", "6"], "d": 0, "s": false}, {"n": "Random Time", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Random Level", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Quantize To", "o": ["chroma", "octaves"], "d": 0, "s": true}, {"n": "Wavetable Tune", "o": ["-24", "-23", "-22", "-21", "-20", "-19", "-18", "-17", "-16", "-15", "-14", "-13", "-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+13", "+14", "+15", "+16", "+17", "+18", "+19", "+20", "+21", "+22", "+23", "+24"], "d": 24, "s": true}, {"n": "StrkDly", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50"], "d": 10, "s": false}, {"n": "Strike Trigger", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Track Hold", "o": ["off", "on"], "d": 0, "s": true}, {"n": "On The Beat", "o": ["off", "1/4", "1/8", "1/16", "1/8T"], "d": 0, "s": true}], "Plonk": [{"n": "Pitch", "o": null, "d": 0.5, "s": true}, {"n": "Decay", "o": null, "d": 1.0, "s": true}, {"n": "X", "o": null, "d": 0.5, "s": true}, {"n": "Y", "o": null, "d": 0.5, "s": true}, {"n": "X Amount", "o": null, "d": 1.0, "s": true}, {"n": "Mod Amount", "o": null, "d": 1.0, "s": true}, {"n": "Decay Amount", "o": null, "d": 1.0, "s": true}, {"n": "Y Amount", "o": null, "d": 1.0, "s": true}, {"n": "Mallet To Noise", "o": null, "d": 1.0, "s": true}, {"n": "Mallet Hardness", "o": null, "d": 0.504, "s": true}, {"n": "Attack", "o": null, "d": 0.63, "s": true}, {"n": "Decay", "o": null, "d": 0.709, "s": true}, {"n": "Density", "o": null, "d": 1.0, "s": true}, {"n": "Envelope", "o": ["AR", "AHR"], "d": 1, "s": true}, {"n": "Low Pass", "o": null, "d": 0.724, "s": true}, {"n": "LP Envelope", "o": null, "d": 0.504, "s": true}, {"n": "LP Resonance", "o": null, "d": 0.0, "s": true}, {"n": "High Pass", "o": null, "d": 0.094, "s": true}, {"n": "HP Envelope", "o": null, "d": 0.504, "s": true}, {"n": "HP Resonance", "o": null, "d": 0.0, "s": true}, {"n": "Object", "o": ["string", "beam", "marimba", "drumhead", "membrane", "plate"], "d": 0, "s": true}, {"n": "Decay", "o": null, "d": 0.882, "s": true}, {"n": "Struck At", "o": null, "d": 0.315, "s": true}, {"n": "Tone", "o": null, "d": 0.457, "s": true}, {"n": "Inharmonic", "o": null, "d": 0.504, "s": true}, {"n": "Low Cut", "o": null, "d": 0.0, "s": true}, {"n": "Pitch Envelope", "o": null, "d": 0.504, "s": true}, {"n": "Pitch Decay", "o": null, "d": 0.315, "s": true}, {"n": "Polyphny", "o": ["1", "2"], "d": 0, "s": false}, {"n": "Octave", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8"], "d": 4, "s": false}, {"n": "Quantize", "o": ["0", "1"], "d": 0, "s": false}, {"n": "Output Gain", "o": ["-20", "-19", "-18", "-17", "-16", "-15", "-14", "-13", "-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+13", "+14", "+15", "+16", "+17", "+18", "+19", "+20", "+21", "+22", "+23", "+24", "+25", "+26", "+27", "+28", "+29", "+30", "+31", "+32", "+33", "+34", "+35", "+36", "+37", "+38", "+39", "+40"], "d": 20, "s": true}, {"n": "Saturation", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60"], "d": 0, "s": true}, {"n": "Bitcrush", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"], "d": 0, "s": true}, {"n": "VelMode", "o": ["0", "1", "2"], "d": 0, "s": false}, {"n": "X Dest", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19"], "d": 12, "s": true}, {"n": "X Depth", "o": ["0", "1", "2", "3"], "d": 1, "s": true}, {"n": "Y Dest", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19"], "d": 13, "s": true}, {"n": "Y Depth", "o": ["0", "1", "2", "3"], "d": 1, "s": true}, {"n": "Mod Dest", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25"], "d": 21, "s": true}, {"n": "Mod Depth", "o": ["0", "1", "2", "3"], "d": 1, "s": true}, {"n": "Pst A", "o": null, "d": 0.0, "s": false}, {"n": "Pst B", "o": null, "d": 0.024, "s": false}, {"n": "Morph To", "o": null, "d": 0.008, "s": false}, {"n": "GateDly", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"], "d": 0, "s": false}], "3Sisters": [{"n": "Freq", "o": null, "d": 0.5, "s": true}, {"n": "Span", "o": null, "d": 0.4, "s": true}, {"n": "Quality", "o": null, "d": 0.72, "s": true}, {"n": "FM Amount", "o": null, "d": 0.5, "s": true}, {"n": "Mode", "o": ["crossovr", "formant"], "d": 1, "s": true}, {"n": "Input", "o": ["noise", "source"], "d": 0, "s": true}], "Tape": [{"n": "Length", "o": ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24"], "d": 10, "s": true}, {"n": "Degrade", "o": null, "d": 0.35, "s": true}, {"n": "Saturation", "o": null, "d": 0.4, "s": true}, {"n": "Wow", "o": null, "d": 0.3, "s": true}, {"n": "Hiss", "o": null, "d": 0.15, "s": true}, {"n": "Dropout", "o": null, "d": 0.1, "s": true}, {"n": "Head", "o": null, "d": 0.5, "s": true}], "Taurus": [{"n": "Preset", "o": ["variable", "taurus", "tuba", "bass"], "d": 1, "s": true}, {"n": "Octave", "o": ["16'", "8'"], "d": 0, "s": true}, {"n": "Glide On", "o": ["off", "on"], "d": 1, "s": true}, {"n": "Decay On", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Loudness", "o": null, "d": 1.0, "s": true}, {"n": "Pedal Filter", "o": null, "d": 0.45, "s": true}, {"n": "Tune", "o": null, "d": 0.5, "s": true}, {"n": "Beat", "o": null, "d": 0.5, "s": true}, {"n": "Glide", "o": null, "d": 0.55, "s": true}, {"n": "Range", "o": ["LO", "MED", "HI"], "d": 0, "s": true}, {"n": "B Or A", "o": null, "d": 0.5, "s": true}, {"n": "Osc B", "o": null, "d": 0.105, "s": true}, {"n": "Attack", "o": null, "d": 0.35, "s": true}, {"n": "Sustain", "o": null, "d": 1.0, "s": true}, {"n": "Decay", "o": null, "d": 0.5, "s": true}, {"n": "Cutoff", "o": null, "d": 0.6, "s": true}, {"n": "Emphasis", "o": null, "d": 0.2, "s": true}, {"n": "Contour", "o": null, "d": 0.25, "s": true}, {"n": "Contour Attack", "o": null, "d": 0.4, "s": true}, {"n": "Contour Decay", "o": null, "d": 0.8, "s": true}], "FM": [{"n": "Ratio", "o": ["0.5", "1", "2", "3", "4", "5", "6", "7"], "d": 2, "s": true}, {"n": "Fine", "o": null, "d": 0.0, "s": true}, {"n": "Index", "o": null, "d": 0.55, "s": true}, {"n": "Feedback", "o": ["0", "1", "2", "3", "4", "5", "6", "7"], "d": 2, "s": true}, {"n": "Swell", "o": null, "d": 0.55, "s": true}, {"n": "Bright", "o": null, "d": 0.7, "s": true}, {"n": "Detune", "o": null, "d": 0.6, "s": true}, {"n": "Carrier", "o": ["1", "2", "3"], "d": 0, "s": true}], "PPG": [{"n": "Table", "o": ["ResoSwp", "Sin>Saw", "Drawbar", "Vowels", "Choir", "Bell", "Glass", "PulseW", "Sync", "Hollow", "PhStrng", "Altrnatr", "SubBass", "Grit", "Ladder", "Wild"], "d": 1, "s": true}, {"n": "Wave", "o": null, "d": 0.3, "s": true}, {"n": "Span", "o": null, "d": 0.2, "s": true}, {"n": "Drift", "o": null, "d": 0.35, "s": true}, {"n": "Detune", "o": null, "d": 0.3, "s": true}, {"n": "Osc 2", "o": null, "d": 0.5, "s": true}, {"n": "Sub", "o": null, "d": 0.0, "s": true}, {"n": "Grit", "o": ["smooth", "grit"], "d": 0, "s": true}], "Mimeo": [{"n": "Zone", "o": ["0", "1", "2", "3", "4", "5", "6", "7"], "d": 3, "s": true}, {"n": "Rate", "o": null, "d": 0.5, "s": true}, {"n": "Repeats", "o": null, "d": 0.6, "s": true}, {"n": "Mix", "o": null, "d": 1.0, "s": true}, {"n": "Color", "o": null, "d": 0.6, "s": true}, {"n": "Halo", "o": null, "d": 0.35, "s": true}, {"n": "Flip", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Hold", "o": ["notes", "off"], "d": 0, "s": true}], "Nature": [{"n": "Scene", "o": ["wind", "rain", "sea", "fire", "storm", "stream", "birds", "night", "swamp", "roof", "cicada"], "d": 0, "s": true}, {"n": "Density", "o": null, "d": 0.5, "s": true}, {"n": "Size", "o": null, "d": 0.5, "s": true}, {"n": "Gust", "o": null, "d": 0.5, "s": true}, {"n": "Tone", "o": null, "d": 0.5, "s": true}, {"n": "Wide", "o": null, "d": 0.7, "s": true}, {"n": "Cross", "o": null, "d": 0.375, "s": true}], "Additive": [{"n": "Partials", "o": ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48"], "d": 23, "s": true}, {"n": "Slope", "o": null, "d": 0.4, "s": true}, {"n": "Even", "o": null, "d": 0.5, "s": true}, {"n": "Stretch", "o": null, "d": 0.0, "s": true}, {"n": "Formant", "o": null, "d": 0.45, "s": true}, {"n": "Width", "o": null, "d": 0.5, "s": true}, {"n": "Morph", "o": null, "d": 0.0, "s": true}, {"n": "Shimmer", "o": null, "d": 0.3, "s": true}, {"n": "Drift", "o": null, "d": 0.3, "s": true}, {"n": "Scan", "o": null, "d": 0.0, "s": true}, {"n": "Center", "o": null, "d": 0.286, "s": true}, {"n": "Span", "o": null, "d": 0.3, "s": true}, {"n": "Travel", "o": null, "d": 0.0, "s": true}, {"n": "FM", "o": null, "d": 0.0, "s": true}], "Drones": [{"n": "Mode", "o": ["DIDGE", "THROAT", "PIPES"], "d": 0, "s": true}, {"n": "Vowel", "o": null, "d": 0.3, "s": true}, {"n": "Move", "o": null, "d": 0.35, "s": true}, {"n": "Overtone", "o": ["4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 4, "s": true}, {"n": "Whistle", "o": null, "d": 0.3, "s": true}, {"n": "Buzz", "o": null, "d": 0.5, "s": true}, {"n": "Breath", "o": null, "d": 0.25, "s": true}, {"n": "Pulse", "o": null, "d": 0.35, "s": true}, {"n": "Rate", "o": null, "d": 0.3, "s": true}], "Subharm": [{"n": "Sub 1", "o": ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 1, "s": true}, {"n": "Sub 2", "o": ["1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 2, "s": true}, {"n": "Rhythm 1", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 3, "s": true}, {"n": "Rhythm 2", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 4, "s": true}, {"n": "Cutoff", "o": null, "d": 0.45, "s": true}, {"n": "Reso", "o": null, "d": 0.35, "s": true}, {"n": "Wave", "o": ["saw", "square"], "d": 0, "s": true}, {"n": "Decay", "o": null, "d": 0.4, "s": true}, {"n": "Subs", "o": null, "d": 0.6, "s": true}], "Feedback": [{"n": "Gain", "o": null, "d": 0.6, "s": true}, {"n": "Harmonic", "o": ["1", "2", "3", "4", "5", "6", "7", "8"], "d": 2, "s": true}, {"n": "Grit", "o": null, "d": 0.45, "s": true}, {"n": "Wander", "o": null, "d": 0.3, "s": true}, {"n": "Tone", "o": null, "d": 0.55, "s": true}, {"n": "Squeal", "o": null, "d": 0.4, "s": true}, {"n": "Noise", "o": null, "d": 0.2, "s": true}], "Metal": [{"n": "Material", "o": ["plate", "chain", "pipe", "girder"], "d": 0, "s": true}, {"n": "Strike", "o": null, "d": 0.35, "s": true}, {"n": "Rate", "o": ["1/4", "1/8", "1/8T", "3/16", "1/16", "1/16T", "1/32"], "d": 4, "s": true}, {"n": "Scrape", "o": null, "d": 0.5, "s": true}, {"n": "Decay", "o": null, "d": 0.55, "s": true}, {"n": "Bright", "o": null, "d": 0.5, "s": true}, {"n": "Spread", "o": null, "d": 0.5, "s": true}, {"n": "Clang", "o": null, "d": 0.3, "s": true}], "Shepard": [{"n": "Bars", "o": ["1", "2", "4", "8", "16"], "d": 2, "s": true}, {"n": "Direction", "o": ["up", "down"], "d": 0, "s": true}, {"n": "Width", "o": null, "d": 0.5, "s": true}, {"n": "Bright", "o": null, "d": 0.3, "s": true}, {"n": "Detune", "o": null, "d": 0.4, "s": true}], "Rumble": [{"n": "Rate", "o": ["1/4", "1/8", "1/8T", "3/16", "1/16", "1/16T", "1/32"], "d": 4, "s": true}, {"n": "Decay", "o": null, "d": 0.5, "s": true}, {"n": "Punch", "o": null, "d": 0.35, "s": true}, {"n": "Drive", "o": null, "d": 0.4, "s": true}, {"n": "Rumble", "o": null, "d": 0.3, "s": true}, {"n": "Offbeat", "o": ["on", "off-beat"], "d": 0, "s": true}, {"n": "Tail", "o": null, "d": 0.15, "s": true}], "Hum": [{"n": "Source", "o": ["note", "50 Hz", "60 Hz"], "d": 1, "s": true}, {"n": "Buzz", "o": null, "d": 0.45, "s": true}, {"n": "Crackle", "o": null, "d": 0.25, "s": true}, {"n": "Flicker", "o": null, "d": 0.3, "s": true}, {"n": "Tone", "o": null, "d": 0.5, "s": true}, {"n": "Hiss", "o": null, "d": 0.2, "s": true}, {"n": "Beat", "o": null, "d": 0.3, "s": true}], "Lyra": [{"n": "FM", "o": null, "d": 0.35, "s": true}, {"n": "Sharp", "o": null, "d": 0.25, "s": true}, {"n": "Time", "o": null, "d": 0.4, "s": true}, {"n": "Feedback", "o": null, "d": 0.55, "s": true}, {"n": "Drive", "o": null, "d": 0.4, "s": true}, {"n": "Mod", "o": null, "d": 0.3, "s": true}, {"n": "Rate", "o": null, "d": 0.3, "s": true}, {"n": "Detune", "o": null, "d": 0.3, "s": true}, {"n": "Voices 1 2", "o": ["VOICE", "LFO", "OFF"], "d": 0, "s": true}, {"n": "Voices 3 4", "o": ["VOICE", "LFO", "OFF"], "d": 0, "s": true}, {"n": "Voices 5 6", "o": ["VOICE", "LFO", "OFF"], "d": 0, "s": true}, {"n": "Voices 7 8", "o": ["VOICE", "LFO", "OFF"], "d": 0, "s": true}, {"n": "Structure", "o": ["2 LOOPS", "1 LOOP"], "d": 0, "s": true}, {"n": "Total Feedback", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Vibrato", "o": ["off", "on"], "d": 0, "s": true}, {"n": "LFO B", "o": null, "d": 0.45, "s": true}, {"n": "LFO A And B", "o": ["OR", "AND"], "d": 0, "s": true}, {"n": "Link", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Delay Moved By", "o": ["LFO", "SELF"], "d": 0, "s": true}, {"n": "Mod Wave", "o": ["TRI", "SQUARE"], "d": 0, "s": true}, {"n": "Wet", "o": null, "d": 0.5, "s": true}, {"n": "Hold", "o": null, "d": 0.0, "s": true}, {"n": "Tail", "o": null, "d": 0.0, "s": true}, {"n": "Second Time", "o": null, "d": 0.5, "s": true}, {"n": "Pitch A", "o": ["-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"], "d": 12, "s": true}, {"n": "Pitch B", "o": ["-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"], "d": 12, "s": true}], "Spectral": [{"n": "Blur", "o": null, "d": 0.45, "s": true}, {"n": "Partials", "o": ["4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16"], "d": 8, "s": true}, {"n": "Freeze", "o": ["off", "on"], "d": 0, "s": true}, {"n": "Tilt", "o": null, "d": 0.45, "s": true}, {"n": "Shift", "o": ["-1", "0", "+1", "+2"], "d": 1, "s": true}, {"n": "Sharp", "o": null, "d": 0.35, "s": true}, {"n": "Input", "o": null, "d": 0.4, "s": true}], "Storm": [{"n": "Scene", "o": ["wind", "rain", "sea", "fire", "storm", "stream", "birds", "night", "swamp", "roof", "cicada"], "d": 0, "s": true}, {"n": "Density", "o": null, "d": 0.65, "s": true}, {"n": "Size", "o": null, "d": 0.75, "s": true}, {"n": "Gust", "o": null, "d": 0.6, "s": true}, {"n": "Tone", "o": null, "d": 0.25, "s": true}, {"n": "Wide", "o": null, "d": 0.8, "s": true}, {"n": "Cross", "o": null, "d": 0.375, "s": true}], "Tanpura": [{"n": "Rate", "o": ["1/8", "1/4", "1/2", "1/1"], "d": 2, "s": true}, {"n": "Jawari", "o": null, "d": 0.6, "s": true}, {"n": "String 1", "o": ["PA", "MA", "NI"], "d": 0, "s": true}, {"n": "Damp", "o": null, "d": 0.35, "s": true}, {"n": "Sympathetic", "o": null, "d": 0.4, "s": true}, {"n": "Bright", "o": null, "d": 0.5, "s": true}, {"n": "Spread", "o": null, "d": 0.6, "s": true}, {"n": "Drift", "o": null, "d": 0.3, "s": true}], "Chaos": [{"n": "Attractor", "o": ["ROSSLER", "CHUA", "LOGISTIC"], "d": 0, "s": true}, {"n": "Chaos", "o": null, "d": 0.45, "s": true}, {"n": "Lock", "o": null, "d": 0.8, "s": true}, {"n": "Smooth", "o": null, "d": 0.4, "s": true}, {"n": "Drift", "o": null, "d": 0.3, "s": true}, {"n": "Sub", "o": null, "d": 0.0, "s": true}, {"n": "Drive", "o": null, "d": 0.0, "s": true}, {"n": "Detune", "o": null, "d": 0.3, "s": true}], "Xpander": [{"n": "Mode", "o": ["LP 1", "LP 2", "LP 3", "LP 4", "HP 1", "HP 2", "HP 3", "BP 2", "BP 4", "NOTCH", "PHASE", "HP2+LP1", "HP3+LP1", "NOT+LP1", "PHS+LP1"], "d": 3, "s": true}, {"n": "Wave 1", "o": ["SAW", "PULSE", "TRI", "SAW+PLS", "SAW+TRI", "TRI+PLS", "ALL"], "d": 0, "s": true}, {"n": "Wave 2", "o": ["SAW", "PULSE", "TRI", "SAW+PLS", "SAW+TRI", "TRI+PLS", "ALL", "NOISE"], "d": 1, "s": true}, {"n": "Detune", "o": null, "d": 0.3, "s": true}, {"n": "PW", "o": null, "d": 0.3, "s": true}, {"n": "Sync", "o": ["off", "on"], "d": 0, "s": true}, {"n": "FM", "o": null, "d": 0.0, "s": true}, {"n": "Cutoff", "o": null, "d": 0.5, "s": true}, {"n": "Reso", "o": null, "d": 0.25, "s": true}, {"n": "Envelope", "o": null, "d": 0.3, "s": true}, {"n": "Attack", "o": null, "d": 0.55, "s": true}, {"n": "Decay", "o": null, "d": 0.6, "s": true}, {"n": "LFO 1", "o": null, "d": 0.3, "s": true}, {"n": "LFO 2", "o": null, "d": 0.2, "s": true}, {"n": "1 From", "o": ["LFO 1", "LFO 2", "ENV 1", "VOICE", "KEY", "LEVEL", "LFO 3", "LFO 4", "LFO 5", "ENV 2", "ENV 3", "ENV 4", "ENV 5", "RAMP 1", "RAMP 2", "RAMP 3", "RAMP 4", "LAG", "VEL", "PRESS"], "d": 0, "s": true}, {"n": "1 To", "o": ["CUTOFF", "PW", "PITCH 2", "FM", "RESO", "PAN", "LEVEL", "PITCH", "PITCH 1", "VCO2LVL", "L1 SPD", "L2 SPD", "L3 SPD", "L4 SPD", "L5 SPD", "L1 AMP", "L2 AMP", "L3 AMP", "L4 AMP", "L5 AMP", "E1 AMP", "E2 AMP", "E3 AMP", "E4 AMP", "E5 AMP", "ENVTIME", "LAG SPD"], "d": 0, "s": true}, {"n": "1 Amount", "o": null, "d": 0.6, "s": true}, {"n": "2 From", "o": ["LFO 1", "LFO 2", "ENV 1", "VOICE", "KEY", "LEVEL", "LFO 3", "LFO 4", "LFO 5", "ENV 2", "ENV 3", "ENV 4", "ENV 5", "RAMP 1", "RAMP 2", "RAMP 3", "RAMP 4", "LAG", "VEL", "PRESS"], "d": 1, "s": true}, {"n": "2 To", "o": ["CUTOFF", "PW", "PITCH 2", "FM", "RESO", "PAN", "LEVEL", "PITCH", "PITCH 1", "VCO2LVL", "L1 SPD", "L2 SPD", "L3 SPD", "L4 SPD", "L5 SPD", "L1 AMP", "L2 AMP", "L3 AMP", "L4 AMP", "L5 AMP", "E1 AMP", "E2 AMP", "E3 AMP", "E4 AMP", "E5 AMP", "ENVTIME", "LAG SPD"], "d": 1, "s": true}, {"n": "2 Amount", "o": null, "d": 0.7, "s": true}, {"n": "3 From", "o": ["LFO 1", "LFO 2", "ENV 1", "VOICE", "KEY", "LEVEL", "LFO 3", "LFO 4", "LFO 5", "ENV 2", "ENV 3", "ENV 4", "ENV 5", "RAMP 1", "RAMP 2", "RAMP 3", "RAMP 4", "LAG", "VEL", "PRESS"], "d": 3, "s": true}, {"n": "3 To", "o": ["CUTOFF", "PW", "PITCH 2", "FM", "RESO", "PAN", "LEVEL", "PITCH", "PITCH 1", "VCO2LVL", "L1 SPD", "L2 SPD", "L3 SPD", "L4 SPD", "L5 SPD", "L1 AMP", "L2 AMP", "L3 AMP", "L4 AMP", "L5 AMP", "E1 AMP", "E2 AMP", "E3 AMP", "E4 AMP", "E5 AMP", "ENVTIME", "LAG SPD"], "d": 0, "s": true}, {"n": "3 Amount", "o": null, "d": 0.625, "s": true}], "Binaural": [{"n": "Beat", "o": null, "d": 0.478, "s": true}, {"n": "Pulse", "o": null, "d": 0.3, "s": true}, {"n": "Rate", "o": ["1/2", "1/4", "1/8", "1/16", "1/32"], "d": 3, "s": true}, {"n": "Soft", "o": null, "d": 0.5, "s": true}, {"n": "Width", "o": null, "d": 1.0, "s": true}, {"n": "Harmonics", "o": null, "d": 0.15, "s": true}, {"n": "Noise", "o": null, "d": 0.1, "s": true}, {"n": "Drift", "o": null, "d": 0.2, "s": true}, {"n": "Fold", "o": ["NOTE", "FOLD"], "d": 1, "s": true}], "Synthi": [{"n": "Patch", "o": ["DRONE", "XMOD", "RING", "BLEEP", "WIND", "CHAOS", "TRAPEZ", "RUN"], "d": 0, "s": true}, {"n": "X-Mod", "o": null, "d": 0.5, "s": true}, {"n": "Rate", "o": null, "d": 0.35, "s": true}, {"n": "Cutoff", "o": null, "d": 0.45, "s": true}, {"n": "Resonance", "o": null, "d": 0.45, "s": true}, {"n": "Trapezoid", "o": null, "d": 0.4, "s": true}, {"n": "Spring", "o": null, "d": 0.0, "s": true}, {"n": "Stick X", "o": null, "d": 0.5, "s": true}, {"n": "Stick Y", "o": null, "d": 0.5, "s": true}, {"n": "Pin 1", "o": ["--", "O3T>F1g", "O3T>F2g", "O3T>Ff", "O3T>Mix", "O3T>Dec", "O3T>Lv1", "O3T>Rg2", "O3S>F1g", "O3S>F2g", "O3S>Ff", "O3S>Lv2", "O3S>Flt", "Trp>Ff", "Trp>Ffg", "Trp>F1g", "Trp>F2g", "Trp>F3", "Trp>Lv1", "Trp>Lv2", "Trp>Mix", "Nz>Ffg", "Nz>F3", "Nz>F1g", "Nz>Flt", "Nz>Rg1", "Nz>Rev", "Nz>Env", "O1>F2", "O1>F2g", "O1>F3g", "O1>Rg1", "O1>Rev", "O2>F1g", "O2>Rg2", "O2>Flt", "Flt>F1g", "Flt>Ffg", "Flt>Rg1", "Rg>Flt", "Rg>Ch2", "Rg>Rev", "Rg>Env", "Rev>F1g", "Rev>Flt", "Env>Rev"], "d": 0, "s": true}, {"n": "Pin 2", "o": ["--", "O3T>F1g", "O3T>F2g", "O3T>Ff", "O3T>Mix", "O3T>Dec", "O3T>Lv1", "O3T>Rg2", "O3S>F1g", "O3S>F2g", "O3S>Ff", "O3S>Lv2", "O3S>Flt", "Trp>Ff", "Trp>Ffg", "Trp>F1g", "Trp>F2g", "Trp>F3", "Trp>Lv1", "Trp>Lv2", "Trp>Mix", "Nz>Ffg", "Nz>F3", "Nz>F1g", "Nz>Flt", "Nz>Rg1", "Nz>Rev", "Nz>Env", "O1>F2", "O1>F2g", "O1>F3g", "O1>Rg1", "O1>Rev", "O2>F1g", "O2>Rg2", "O2>Flt", "Flt>F1g", "Flt>Ffg", "Flt>Rg1", "Rg>Flt", "Rg>Ch2", "Rg>Rev", "Rg>Env", "Rev>F1g", "Rev>Flt", "Env>Rev"], "d": 0, "s": true}, {"n": "Pin 3", "o": ["--", "O3T>F1g", "O3T>F2g", "O3T>Ff", "O3T>Mix", "O3T>Dec", "O3T>Lv1", "O3T>Rg2", "O3S>F1g", "O3S>F2g", "O3S>Ff", "O3S>Lv2", "O3S>Flt", "Trp>Ff", "Trp>Ffg", "Trp>F1g", "Trp>F2g", "Trp>F3", "Trp>Lv1", "Trp>Lv2", "Trp>Mix", "Nz>Ffg", "Nz>F3", "Nz>F1g", "Nz>Flt", "Nz>Rg1", "Nz>Rev", "Nz>Env", "O1>F2", "O1>F2g", "O1>F3g", "O1>Rg1", "O1>Rev", "O2>F1g", "O2>Rg2", "O2>Flt", "Flt>F1g", "Flt>Ffg", "Flt>Rg1", "Rg>Flt", "Rg>Ch2", "Rg>Rev", "Rg>Env", "Rev>F1g", "Rev>Flt", "Env>Rev"], "d": 0, "s": true}, {"n": "Pin 4", "o": ["--", "O3T>F1g", "O3T>F2g", "O3T>Ff", "O3T>Mix", "O3T>Dec", "O3T>Lv1", "O3T>Rg2", "O3S>F1g", "O3S>F2g", "O3S>Ff", "O3S>Lv2", "O3S>Flt", "Trp>Ff", "Trp>Ffg", "Trp>F1g", "Trp>F2g", "Trp>F3", "Trp>Lv1", "Trp>Lv2", "Trp>Mix", "Nz>Ffg", "Nz>F3", "Nz>F1g", "Nz>Flt", "Nz>Rg1", "Nz>Rev", "Nz>Env", "O1>F2", "O1>F2g", "O1>F3g", "O1>Rg1", "O1>Rev", "O2>F1g", "O2>Rg2", "O2>Flt", "Flt>F1g", "Flt>Ffg", "Flt>Rg1", "Rg>Flt", "Rg>Ch2", "Rg>Rev", "Rg>Env", "Rev>F1g", "Rev>Flt", "Env>Rev"], "d": 0, "s": true}, {"n": "Osc 3", "o": ["free", "sub", "note"], "d": 0, "s": true}, {"n": "Interval", "o": ["-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+13", "+14", "+15", "+16", "+17", "+18", "+19", "+20", "+21", "+22", "+23", "+24"], "d": 19, "s": true}, {"n": "Detune", "o": null, "d": 0.2, "s": true}, {"n": "Shape", "o": null, "d": 0.5, "s": true}, {"n": "Colour", "o": null, "d": 0.5, "s": true}, {"n": "MtxPatch", "o": null, "d": 0.0, "s": false}, {"n": "Mtx1A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx1I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx2A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx2I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx3A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx3I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx4A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx4I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx5A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx5I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx6A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx6I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx7A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx7I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx8A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx8I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx9A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx9I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx10A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx10I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx11A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx11I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx12A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx12I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx13A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx13I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx14A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx14I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx15A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx15I", "o": null, "d": 0.0, "s": false}, {"n": "Mtx16A", "o": null, "d": 0.0, "s": false}, {"n": "Mtx16I", "o": null, "d": 0.0, "s": false}], "Baschet": [{"n": "Force", "o": null, "d": 0.45, "s": true}, {"n": "Speed", "o": null, "d": 0.4, "s": true}, {"n": "Grip", "o": null, "d": 0.5, "s": true}, {"n": "Ring", "o": null, "d": 0.5, "s": true}, {"n": "Whisker", "o": null, "d": 0.35, "s": true}, {"n": "Whisker Tune", "o": null, "d": 0.571, "s": true}, {"n": "Panel", "o": null, "d": 0.4, "s": true}, {"n": "Hand", "o": null, "d": 0.3, "s": true}], "Scanned": [{"n": "Hammer", "o": ["SINE", "SAW", "NOISE", "PULSES"], "d": 1, "s": true}, {"n": "Strength", "o": null, "d": 0.5, "s": true}, {"n": "Damping", "o": null, "d": 0.3, "s": true}, {"n": "Tension", "o": null, "d": 0.4, "s": true}, {"n": "Centre", "o": null, "d": 0.5, "s": true}, {"n": "Strike", "o": ["NOTE", "4 BARS", "2 BARS", "BAR", "1/2", "1/4", "1/8"], "d": 0, "s": true}, {"n": "Stir", "o": null, "d": 0.35, "s": true}], "ANS": [{"n": "Image", "o": null, "d": 0.071, "s": true}, {"n": "Strokes", "o": null, "d": 0.5, "s": true}, {"n": "Slope", "o": null, "d": 0.3, "s": true}, {"n": "Length", "o": null, "d": 0.6, "s": true}, {"n": "Height", "o": null, "d": 0.5, "s": true}, {"n": "Chord", "o": null, "d": 0.6, "s": true}, {"n": "Speed", "o": null, "d": 0.3, "s": true}], "DroneCmd": [{"n": "Waves", "o": ["sq+sq", "tri+tri", "sq+tri", "tri+sq"], "d": 0, "s": true}, {"n": "Osc 2", "o": ["-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12"], "d": 12, "s": true}, {"n": "Beat", "o": null, "d": 0.25, "s": true}, {"n": "Mix", "o": null, "d": 0.5, "s": true}, {"n": "Rate", "o": ["12 bars", "6 bars", "4 bars", "3 bars", "2 bars", "1 bar", "1/2", "1/4"], "d": 4, "s": true}, {"n": "Shape", "o": null, "d": 0.15, "s": true}, {"n": "Depth", "o": null, "d": 0.5, "s": true}, {"n": "Pulse", "o": ["x2", "x4", "x8", "x16"], "d": 2, "s": true}, {"n": "Pulse Depth", "o": null, "d": 0.3, "s": true}, {"n": "Reso", "o": null, "d": 0.6, "s": true}], "Resona": [{"n": "Model", "o": ["MODAL", "SYMPA", "STRING", "FM", "BOWED"], "d": 0, "s": true}, {"n": "Structure", "o": null, "d": 0.3, "s": true}, {"n": "Damping", "o": null, "d": 0.75, "s": true}, {"n": "Breath", "o": null, "d": 0.35, "s": true}, {"n": "Strike", "o": ["NOTE", "4 BARS", "2 BARS", "BAR", "HALF", "BEAT", "8TH"], "d": 3, "s": true}, {"n": "Wide", "o": null, "d": 0.6, "s": true}], "Fourses": [{"n": "Rates", "o": null, "d": 0.3, "s": true}, {"n": "Bounce", "o": null, "d": 0.7, "s": true}, {"n": "Lock", "o": ["1", "2", "4", "8", "16", "FREE"], "d": 1, "s": true}, {"n": "Pulse", "o": null, "d": 0.2, "s": true}, {"n": "Drift", "o": null, "d": 0.1, "s": true}, {"n": "Wide", "o": null, "d": 0.5, "s": true}], "Weird": [{"n": "Wacky", "o": ["-24", "-23", "-22", "-21", "-20", "-19", "-18", "-17", "-16", "-15", "-14", "-13", "-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+13", "+14", "+15", "+16", "+17", "+18", "+19", "+20", "+21", "+22", "+23", "+24"], "d": 19, "s": true}, {"n": "Meet", "o": ["OFF", "TOO", "HELD", "HELD+TOO"], "d": 3, "s": true}, {"n": "Zany", "o": ["4 BARS", "2 BARS", "BAR", "HALF", "BEAT", "8TH", "16TH", "32ND", "NOTE/2", "NOTE", "NOTE x2"], "d": 4, "s": true}, {"n": "Jump", "o": ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24"], "d": 7, "s": true}, {"n": "Unusual", "o": null, "d": 0.2, "s": true}, {"n": "Odd", "o": null, "d": 0.5, "s": true}, {"n": "Drift", "o": null, "d": 0.1, "s": true}]}, "rangs": {"Mangrove": [["ITS SOUND", [["SLOW OSCILLATORS", [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]]]]], "Easel": [["ITS SOUND", [["COMPLEX OSCILLATOR", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Solina": [["ITS SOUND", [["STRINGS", [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11]]]]], "PS-3100": [["FILTER", [["FILTER", [0, 1, 2, 3, 28, 29, 30]], ["THREE RESONATORS", [8, 9, 10, 11, 12, 13, 21]]]], ["WAVE", [["WAVE", [16, 18, 17, 19, 20, 22, 68, 55]], ["ENVELOPE OF EACH KEY", [7, 4, 5, 6, 23, 36]], ["LEVELS", [50, 51, 52, 49, 42, 43]]]], ["MOVES", [["MODULATION", [32, 33, 24, 25, 15, 31, 26, 27, 14]], ["SECOND ENVELOPE", [40, 41, 37, 38, 39]], ["SAMPLE + HOLD", [35, 34]]]], ["TUNING", [["TUNE EACH NOTE", [56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67]], ["PEDALS", [48, 54, 44, 45, 46, 47, 53]]]]], "SMR": [["ITS SOUND", [["SPECTRAL RESONATOR", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Grains": [["CLOUD", [["THE CLOUD", [40, 0, 1, 2, 3, 7, 6]], ["PITCH", [35, 36, 4, 5]], ["RANDOM", [33, 34, 15, 19]]]], ["LISTEN", [["WHAT IT KEEPS", [31, 27, 11, 10, 14]], ["FOLLOW THE SOUND", [20, 21, 22, 23, 24]], ["WHEN IT STRIKES", [28, 38, 39, 13]]]]], "Plonk": [["OBJECT", [["THE OBJECT", [20, 21, 22, 23, 24, 25, 26, 27]], ["OUTPUT", [0, 1, 31, 32, 33]]]], ["BOW", [["THE BOW", [13, 8, 9, 10, 11, 12]], ["ITS NOISE", [14, 15, 16, 17, 18, 19]]]], ["X + Y", [["TWO FREE KNOBS", [35, 36, 37, 38, 2, 3]], ["MODULATION", [39, 40, 4, 7, 5, 6]]]]], "3Sisters": [["ITS SOUND", [["COLOURED NOISE", [0, 1, 2, 3, 4, 5]]]]], "Tape": [["ITS SOUND", [["TAPE LOOP", [0, 1, 2, 3, 4, 5, 6]]]]], "Taurus": [["PEDALS", [["SOUND", [0, 1, 2, 3, 4, 5, 8]], ["TWO OSCILLATORS", [9, 6, 7, 11, 10]]]], ["CONTOUR", [["VOLUME", [12, 13, 14]], ["FILTER", [15, 16, 17, 18, 19]]]]], "FM": [["ITS SOUND", [["SLOW FM", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "PPG": [["ITS SOUND", [["WAVETABLE", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Mimeo": [["ITS SOUND", [["HELD ECHO", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Nature": [["ITS SOUND", [["LANDSCAPE", [0, 1, 2, 3, 4, 5, 6]]]]], "Additive": [["PARTIALS", [["PARTIALS", [0, 1, 2, 3, 4, 5, 6]], ["MOTION", [7, 8, 13]], ["SCAN", [9, 10, 11, 12]]]]], "Drones": [["ITS SOUND", [["BREATH DRONE", [0, 1, 2, 3, 4, 5, 6, 7, 8]]]]], "Subharm": [["ITS SOUND", [["SUBHARMONICS", [0, 1, 2, 3, 4, 5, 6, 7, 8]]]]], "Feedback": [["ITS SOUND", [["LARSEN", [0, 1, 2, 3, 4, 5, 6]]]]], "Metal": [["ITS SOUND", [["SHEETS AND CHAINS", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Shepard": [["ITS SOUND", [["ENDLESS RISE", [0, 1, 2, 3, 4]]]]], "Rumble": [["ITS SOUND", [["ROLLING TAIL", [0, 1, 2, 3, 4, 5, 6]]]]], "Hum": [["ITS SOUND", [["MAINS HUM", [0, 1, 2, 3, 4, 5, 6]]]]], "Lyra": [["VOICES", [["EIGHT VOICES", [8, 9, 10, 11, 12, 13, 14, 0, 1, 7, 21, 22]], ["TUNING", [24, 25]]]], ["DELAY", [["TWO LINE DELAY", [18, 19, 2, 23, 3, 5, 20, 4]], ["HYPER LFO", [16, 17, 6, 15]]]]], "Spectral": [["ITS SOUND", [["RESYNTHESIS", [0, 1, 2, 3, 4, 5, 6]]]]], "Storm": [["ITS SOUND", [["STORM", [0, 1, 2, 3, 4, 5, 6]]]]], "Tanpura": [["ITS SOUND", [["PLUCKED DRONE", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Chaos": [["ITS SOUND", [["ATTRACTOR", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Xpander": [["VOICE", [["TWO OSCILLATORS", [1, 2, 5, 3, 4, 6]], ["FILTER", [0, 7, 8, 9, 10, 11]]]], ["MATRIX", [["LFOS", [12, 13]], ["MATRIX", [14, 17, 20, 15, 18, 21, 16, 19, 22]]]]], "Binaural": [["ITS SOUND", [["BEATING SINES", [0, 1, 2, 3, 4, 5, 6, 7, 8]]]]], "Synthi": [["PATCH", [["PATCHBOARD", [0, 9, 10, 11, 12, 1]], ["OSCILLATORS", [13, 14, 15, 16, 17, 2]]]], ["VOICE", [["FILTER", [3, 4, 5, 6]], ["JOYSTICK", [7, 8]]]]], "Baschet": [["ITS SOUND", [["RUBBED GLASS", [0, 1, 2, 3, 4, 5, 6, 7]]]]], "Scanned": [["ITS SOUND", [["SCANNED STRING", [0, 1, 2, 3, 4, 5, 6]]]]], "ANS": [["ITS SOUND", [["DRAWN SCORE", [0, 1, 2, 3, 4, 5, 6]]]]], "DroneCmd": [["ITS SOUND", [["PULSING BAND-PASS", [0, 1, 2, 3, 4, 5, 6, 7, 8, 9]]]]], "Resona": [["ITS SOUND", [["STRUCK RESONATOR", [0, 1, 2, 3, 4, 5]]]]], "Fourses": [["ITS SOUND", [["BOUNCING SLOPES", [0, 1, 2, 3, 4, 5]]]]], "Weird": [["ITS SOUND", [["TOY CIRCUIT", [0, 1, 2, 3, 4, 5, 6]]]]]}, "maison": [20, 16, 18, 21, 5, 17, 19, 22], "sons": {"Mangrove": ["Hollow", "Reed", "Bright", "Undertne"], "Easel": ["Flute", "Bell", "Fold", "Ring"], "Solina": ["Strings", "Cellos", "Brass", "Full"], "PS-3100": ["Glass", "Choir", "Organ", "Dark"], "SMR": ["Bells", "Breath", "Glide", "BpRe"], "Grains": ["Cloud", "Dust", "Follow", "Reverse"], "Plonk": ["Bow", "BeamBow", "Glass", "Skin"], "3Sisters": ["Wind", "Choir", "Whistle", "Surf"], "Tape": ["Clean", "Worn", "Ruin", "Short"], "Taurus": ["Taurus", "Tuba", "Bass", "Pedal"], "FM": ["Glass", "Reed", "Bell", "Hollow"], "PPG": ["Vowels", "Choir", "Glass", "Digital"], "Mimeo": ["Loop", "Short", "Long", "Flip"], "Nature": ["Forest", "Rain", "Shore", "Night"], "Additive": ["Organ", "Bell", "Vowel", "Hollow"], "Drones": ["Didge", "Throat", "Pipes", "Monks"], "Subharm": ["Undrtow", "Poly34", "Growl", "Machine"], "Feedback": ["Hold", "Squeal", "Grind", "Wail"], "Metal": ["Sheet", "Chains", "Pipes", "Girder"], "Shepard": ["Rise", "Fall", "Slow", "Siren"], "Rumble": ["Roll16", "Offbeat", "Triplet", "Hardtek"], "Hum": ["Mains", "Transfo", "Neon", "InKey"], "Lyra": ["Organ", "Howl", "Swarm", "Abyss"], "Spectral": ["Smear", "Organ", "Glass", "Held"], "Storm": ["Storm", "Gale", "Draught", "Distant"], "Tanpura": ["Pa", "Ma", "Ni", "Slow"], "Chaos": ["Rossler", "Scroll", "Map", "Swarm"], "Xpander": ["Matrix", "Vowel", "Phaser", "Glass"], "Binaural": ["Delta", "Theta", "Alpha", "Isochro"], "Synthi": ["Drone", "Bleeps", "Wind", "Chaos"], "Baschet": ["Glass", "Whisker", "Breath", "Iron"], "Scanned": ["Ring", "Slow", "Struck", "Rough"], "ANS": ["Plate", "Solaris", "Stars", "Choir"], "DroneCmd": ["Commander", "Clicks", "Engine", "Fifth"], "Resona": ["Glass", "Sitar", "Bow", "Bell FM"], "Fourses": ["Tube", "Hive", "Loose", "Slopes"], "Weird": ["Toy", "Bells", "Siren", "Hollow"]}, "formes": ["sine", "triangle", "ramp", "saw", "trapeze", "drift"], "couche": ["L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8", "all"], "source": ["own", "L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8", "absorb"], "absorbe": ["jack", "slot1", "slot2", "slot3", "slot4", "slot5", "slot6", "slot7", "slot8", "slot9", "slot10", "slot11", "slot12", "slot13", "slot14", "slot15", "slot16", "L1", "L2", "L3", "L4", "L5", "L6", "L7", "L8"], "programmes": ["SmHallB", "VocPlate", "LgHallB", "Chamber", "PercPlt", "SmHallA", "Room A", "CnstPlt"], "sync": ["free", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars"], "energie": ["OFF", "BREATH", "SOFT"], "rangees": ["root", "fifth", "octave", "tenth", "twelfth", "fourteenth", "two octaves", "ninth"], "filtres": ["TONE", "LADDER", "303", "MS-20", "POLIVOKS", "SEM", "WASP", "JUPITER", "PROPHET", "POLYSIX", "ODYSSEY", "LOPASS G", "FORMANT", "HP 24", "BANDPASS", "BELGRAD", "CLEAN 12", "CLEAN 24", "HP 12", "BP 12", "NOTCH", "COMB+", "COMB-", "VOWEL", "MORPH", "SCREAM", "SYNTHI"], "ecSync": ["OFF", "1/8", "1/8D", "1/4", "1/4D", "1/2"], "cible": ["NOTES", "SOUND", "ALL"], "bassin": ["CLASSIC", "ALL"], "niveau": ["OFF", "-31", "-29", "-27", "-25", "-23", "-21", "-19"], "mesures": ["x1/4", "x1/2", "STYLE", "x2", "x4"], "accords": ["OFF", "ROOT", "TONES", "PEDAL"], "pression": ["SWELL", "TONE", "TIMBRE", "SEND", "OFF"], "mut": ["ALL", "HARMONY", "LAYERS", "VOYAGE", "MOTION", "SPACE"], "styles": ["INDUS", "TEKNO", "HARD", "DARKPSY", "HITECH", "GOA", "VOID", "FACTORY", "TRIBE", "HARDTEK", "HARDCORE", "FULL-ON", "FOREST", "PSYCHILL", "AMBIENT", "DOWNTMPO"], "atmos": [{"n": "Factory", "notes": {"0": [0], "1": [0, 1], "2": [2], "3": [0], "5": [2]}, "couches": {"0": [0.69, 0.6, 0.62, 0.36, 0.58, 0.38, 0.44], "1": [0.54, 0.32, 0.75, 0.17, 0.52, 0.17, 0.31], "2": [0.77, 0.57, 0.79, 0.13, 0.47, 0.42, 0.37], "3": [0.47, 0.32, 0.49, 0.13, 0.46, 0.32, 0.34], "5": [0.47, 0.46, 0.7, 0.26, 0.45, 0.33, 0.39]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1], [0, 0, 0, 0.7, 0, 0, 0, 0.7, 0, 0, 0, 0.7, 0, 0, 0, 0.7], [1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 0.7, 0, 1, 0, 0.7, 0, 1, 0, 0.7, 0, 1, 0, 0.7, 0], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0]], "coupe": [[0, 0.629, 0.395, 0], [0, 0.86, 0.397, 0], [0, 0.752, 0.235, 0], [0, 0.901, 0.552, 0], [0, 0.0, 0.0, 0], [0, 0.651, 0.309, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0]], "macro": {"Roll": 3, "Grit": 0.5, "Depth": 0.894, "Metal": 0.381, "Motion": 0.412, "Dark": 0.401}}, {"n": "Hangar", "notes": {"0": [0], "1": [0, 1], "2": [2], "6": [0, 2]}, "couches": {"0": [0.76, 0.69, 0.59, 0.36, 0.46, 0.24, 0.57], "1": [0.57, 0.38, 0.49, 0.24, 0.41, 0.27, 0.48], "2": [0.46, 0.56, 0.78, 0.28, 0.56, 0.43, 0.33], "6": [0.65, 0.31, 0.66, 0.31, 0.56, 0.23, 0.48]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1], [1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0], [1, 0, 0, 0.7, 0, 0, 0.7, 0, 1, 0, 0, 0.7, 0, 0, 0.7, 0], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0], [0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1], [1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0]], "coupe": [[5, 0.827, 0.412, 0], [0, 0.0, 0.0, 0], [5, 0.763, 0.286, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.999, 0.192, 0], [0, 0.0, 0.0, 0]], "macro": {"Roll": 4, "Grit": 0.732, "Depth": 0.9610000000000001, "Metal": 0.137, "Motion": 0.44, "Dark": 0.285}}, {"n": "Foundry", "notes": {"0": [0], "1": [0, 1], "2": [2], "5": [2], "7": [1, 3]}, "couches": {"0": [0.68, 0.58, 0.77, 0.23, 0.56, 0.37, 0.43], "1": [0.78, 0.4, 0.76, 0.36, 0.58, 0.25, 0.31], "2": [0.64, 0.52, 0.61, 0.32, 0.55, 0.34, 0.39], "5": [0.53, 0.32, 0.75, 0.32, 0.59, 0.33, 0.53], "7": [0.74, 0.3, 0.77, 0.25, 0.42, 0.35, 0.45]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1], [1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1], [1, 0.7, 0, 0.7, 1, 0.7, 0, 0.7, 1, 0.7, 0, 0.7, 1, 0.7, 0, 0.7], [1, 0, 1, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0], [1, 0.7, 0, 0.7, 0, 0.7, 0, 0.7, 1, 0, 0.7, 0, 1, 0, 0.7, 0], [1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1]], "coupe": [[5, 0.969, 0.245, 0], [7, 0.976, 0.166, 0], [0, 0.962, 0.068, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.8, 0.204, 0], [0, 0.0, 0.0, 0], [0, 0.911, 0.382, 0]], "macro": {"Roll": 4, "Grit": 0.878, "Depth": 0.986, "Metal": 0.11, "Motion": 0.53, "Dark": 0.134}}, {"n": "Night", "notes": {"0": [0], "1": [0, 1], "3": [0], "6": [0, 2], "7": [1, 3]}, "couches": {"0": [0.51, 0.35, 0.49, 0.26, 0.4, 0.35, 0.2], "1": [0.58, 0.39, 0.53, 0.14, 0.39, 0.39, 0.6], "3": [0.78, 0.41, 0.54, 0.11, 0.33, 0.17, 0.57], "6": [0.71, 0.42, 0.82, 0.38, 0.32, 0.3, 0.52], "7": [0.51, 0.57, 0.81, 0.22, 0.54, 0.36, 0.37]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1], [0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1], [1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0], [0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0], [1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0], [1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0], [0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0], [1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0]], "coupe": [[5, 0.861, 0.491, 0], [5, 0.512, 0.542, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.505, 0.657, 0], [0, 0.795, 0.378, 0]], "macro": {"Roll": 4, "Grit": 0.352, "Depth": 0.511, "Metal": 0.253, "Motion": 0.757, "Dark": 0.391}}, {"n": "Circuit", "notes": {"0": [0], "1": [0, 1], "4": [1, 2], "5": [2]}, "couches": {"0": [0.48, 0.46, 0.54, 0.28, 0.49, 0.24, 0.44], "1": [0.63, 0.38, 0.5, 0.28, 0.44, 0.19, 0.44], "4": [0.68, 0.58, 0.56, 0.3, 0.32, 0.22, 0.27], "5": [0.57, 0.62, 0.77, 0.28, 0.37, 0.34, 0.49]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1], [1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0], [0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0], [1, 0, 0.7, 0.7, 0, 0.7, 0.7, 0, 1, 0.7, 0, 0.7, 1, 0.7, 0, 0.7], [1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0], [0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1]], "coupe": [[0, 0.721, 0.82, 0], [0, 0.569, 0.552, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.887, 0.536, 0], [0, 0.615, 0.262, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0]], "macro": {"Roll": 6, "Grit": 0.371, "Depth": 0.308, "Metal": 0.256, "Motion": 0.791, "Dark": 0.159}}, {"n": "Rust", "notes": {"0": [0], "1": [0, 1], "6": [0, 2], "7": [1, 3]}, "couches": {"0": [0.76, 0.57, 0.77, 0.35, 0.5, 0.16, 0.21], "1": [0.63, 0.65, 0.81, 0.25, 0.54, 0.33, 0.28], "6": [0.73, 0.41, 0.48, 0.31, 0.38, 0.15, 0.34], "7": [0.62, 0.63, 0.77, 0.33, 0.42, 0.2, 0.33]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1], [1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1], [1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1], [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1], [0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 0, 1, 1, 0, 1]], "coupe": [[5, 0.896, 0.154, 0], [0, 0.702, 0.362, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.481, 0.352, 0]], "macro": {"Roll": 1, "Grit": 0.211, "Depth": 0.491, "Metal": 0.099, "Motion": 0.465, "Dark": 0.152}}, {"n": "Void", "notes": {"1": [0, 1], "3": [0], "6": [0, 2], "7": [1, 3]}, "couches": {"1": [0.8, 0.38, 0.8, 0.24, 0.54, 0.43, 0.49], "3": [0.64, 0.49, 0.65, 0.25, 0.5, 0.2, 0.48], "6": [0.63, 0.61, 0.82, 0.18, 0.49, 0.41, 0.31], "7": [0.73, 0.62, 0.49, 0.19, 0.6, 0.27, 0.27]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0], [0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0], [0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1], [0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0], [0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0], [0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0], [0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0], [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0]], "coupe": [[0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.388, 0.375, 0], [0, 0.0, 0.0, 0]], "macro": {"Roll": 0, "Grit": 0.078, "Depth": 0.264, "Metal": 0.198, "Motion": 0.404, "Dark": 0.457}}, {"n": "Workshop", "notes": {"0": [0], "2": [2], "3": [0], "4": [1, 2]}, "couches": {"0": [0.51, 0.35, 0.47, 0.29, 0.54, 0.41, 0.28], "2": [0.61, 0.35, 0.83, 0.37, 0.51, 0.35, 0.35], "3": [0.75, 0.54, 0.67, 0.21, 0.41, 0.39, 0.36], "4": [0.52, 0.6, 0.58, 0.29, 0.43, 0.15, 0.5]}, "moteur": {}, "g": {"REV_DECAY": 0.6, "SHIMMER": 0.0}, "porte": [[0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1], [0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1], [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0], [0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0], [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0], [0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0], [0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1], [0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0]], "coupe": [[4, 0.662, 0.178, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.518, 0.382, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0], [0, 0.0, 0.0, 0]], "macro": {"Roll": 2, "Grit": 0.58, "Depth": 0.364, "Metal": 0.576, "Motion": 0.347, "Dark": 0.483}}], "friche": 1, "formesPorte": [["CLAVE", [1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0], 4], ["RUMBA", [1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0], 4], ["TRESILLO", [1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0], 4], ["BOSSA", [1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0], 4], ["PUMP", [0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0], 4], ["STOMP", [1, 0, 0, 0, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 1, 0], 4], ["GALLOP", [1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1], 4], ["BREAK", [1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 0, 0], 4], ["DOTTED", [1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1], 4], ["METAL", [1, 1, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 0], 4], ["TRIP 1/4", [1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0], 2], ["TRIP 1/8", [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1], 2]], "divs": ["1/4", "1/8", "1/8T", "3/16", "1/16", "1/16T", "1/32"], "divCouche": ["ROLL", "1/4", "1/8", "1/8T", "3/16", "1/16", "1/16T", "1/32"], "teintes": ["#F0A060", "#D9583A", "#B9B2A6", "#E2C24E", "#C98A5A", "#E87C7C", "#9FA8B8", "#B98AC8"]};
{
const NOM = "friche",
FR = !!LM.friche,
NC = 8;
const B = (l) => l.join("|"),
suite = (a, b, f = (i) => i) =>
Array.from({ length: b - a + 1 }, (_, i) => f(a + i)).join("|"),
plus = (i) => (i > 0 ? "+" : "") + i,
barres = (i) => i + (i > 1 ? " BARS" : " BAR");
const cle = (v, k) => NOM + (v ? v + 1 : "") + "." + k,
G = (k) => S[NOM + "." + k],
P_ = (v, k) => S[cle(v, k)];
const moteur_ = (v) => LM.moteurs[P_(v, "Engine").v],
TE = LM.teintes || [
"#E8E4DA",
"#7F96C6",
"#B7A2DC",
"#8FB26E",
"#9AD2D2",
"#D898AC",
"#93C4EC",
"#CBA470",
]; // les couleurs des huit colonnes du Push
const h1 = (a, b = 0) => {
const q = Math.sin(a * 127.1 + b * 311.7) * 43758.5453;
return q - Math.floor(q);
};
const RANG = [0, 7, 12, 15, 19, 22, 24, 14],
RT = ["ROOT", "5TH", "OCT", "10TH", "12TH", "14TH", "2 OCT", "9TH"];
const etat = Array.from({ length: NC }, () => ({
mu: 0,
so: 0,
n: Array(8).fill(null),
}));
const demi = (v, r) =>
etat[v].n[r] === null || etat[v].n[r] === true ? RG_[v][r] : etat[v].n[r],
a = (v, r) => etat[v].n[r] !== null,
joue_ = (v) => etat[v].n.filter((z) => z !== null).length;
const tait = (v) => etat[v].mu || (etat.some((q) => q.so) && !etat[v].so),
dite = (v, r) => nom(demi(v, r) + 12 * (P_(v, "Octave").v - 3), OC_[v]);
const RG_ = Array.from({ length: NC }, () => [...RANG]), OC_ = Array(NC).fill(2), CEL_ = Array.from({ length: NC }, (_, v) => Array.from({ length: 16 }, (_, i) => defsDe({}, { g: { enumerable: true, get: () => (etat[v].p || [])[i] || 0, set: (x) => { if (etat[v].p) etat[v].p[i] = x; } }, no: { enumerable: true, get: () => { const z = etat[v].n[i]; return z === true ? 1000 : z === undefined ? null : z; }, set: (x) => { if (i < 8) etat[v].n[i] = x === 1000 ? true : x; } }, d: { enumerable: true, get: () => RG_[v][i] || 0, set: (x) => { if (i < 8) RG_[v][i] = x; } } })));
const bouge = (v, r) => {
etat[v].n[r] = a(v, r) ? null : true;
};
// A new machine holds no note: nothing sounds, whatever is set. A layer without one takes its root when its gate is drawn or its
// engine chosen: the gesture is heard, and one Undo takes back both. The card of the atmosphere says so until then.
const racine_ = (v) => !joue_(v) && ((etat[v].n[0] = true), true);
const suitMoteur = () => { if (m != NOM || !menu || menu.racine || (menu.o != LM.moteurs && menu.o != S[id("Engine")].o)) return; const f = menu.f; menu.racine = 1; menu.f = (i) => { f(i); if (racine_(e().ed)) rends(); }; };
const muette_ = () => ICI_.t < 0 && !G("Freeze").v && etat.every((q, v) => !joue_(v));
const diMuette = (x, y, c) => (muette_() ? ["No layer has a note yet:", "nothing sounds. Press GEN,", "or a note of the row below."].map((t, i) => T(x, y + 16 * i, t, 12, c)).join("") : "");
// the same, in the middle of the grid and to click: a machine that says nothing looks broken
const reveil = (cx, cy) => (muette_() ? zone({ clic: () => racine_(e().ed) && typeof rends == "function" && rends(), h: "Layer " + (e().ed + 1) + " plays the root of the key: the first note of this machine" }, R(cx - 176, cy - 27, 352, 54, 12, K.noir, `stroke="${K.cerne}" stroke-width="1.6" opacity=".94"`) + T(cx, cy - 4, "SILENT: NO LAYER HAS A NOTE YET", 14.5, INK, "middle") + T(cx, cy + 16, "Click here to give layer " + (e().ed + 1) + " its first one", 13, K.cerne, "middle"), "b") : "");
const note_ = (v, s) => {
const q = etat[v].n,
r = q.findIndex((z, i) => z !== null && demi(v, i) == s);
if (r >= 0) return (q[r] = null);
const l = RG_[v].findIndex((z, i) => z == s && q[i] === null),
i = l >= 0 ? l : q.findIndex((z) => z === null);
if (i >= 0) {
q[i] = RG_[v][i] == s ? true : s;
}
};
const ATM_ = { l: [], N: Array.from({ length: 128 }, () => ({})), L: Array.from({ length: 128 }, () => ({})), P: Array.from({ length: 128 }, () => ({})), recoit() { const deux = (T_, i) => [0, 1, 2, 3].flatMap((j) => [T_[4 * i + j].s || 0, T_[4 * i + j].b || 0]); ATM_.l = Array.from({ length: 32 }, (_, i) => { const n = deux(ATM_.N, i).map((c) => (c ? String.fromCharCode(c) : "")).join(""); if (!n) return null; const A = { n, couches: {}, notes: {} }, po = deux(ATM_.P, i).map((b, v) => b | ((((ATM_.P[4 * i + (v >> 1)].lk || 0) >> (v & 1)) & 1) << 15)); deux(ATM_.L, i).forEach((h, v) => { if (h) { A.couches[v] = [h / 100, 0.5]; A.notes[v] = [0]; } }); if (LM.friche) { A.porte = po.map((b) => Array.from({ length: 16 }, (_, k) => (b ? (b >> k) & 1 : 1))); A.coupe = po.map((b) => [0, b ? 0.8 : 0]); } return A; }); } }, atm_ = (i) => ATM_.l[i] || { n: "empty", couches: {}, notes: {} };
// the voyage: its eight stages, the one it is at (-1: none), "mot" what the machine answered about one of them
const VOY = { i: -1, p: Array.from({ length: 8 }, () => ({ s: -1, b: 16, k: {} })), mot: null };
// what the machine says of itself: the atmosphere that plays (a, its name n), the one it goes to (t), the layer that holds
// the tape (l), if the tape records (r); MO_: where the slow movement of each layer is now, -1..1
let ICI_ = { a: -1, n: "", t: -1, l: -1, r: 0 }, MO_ = Array(NC).fill(0);
const ouVa = () => { const q = suivante(); return ICI_.t >= 0 ? "GOING TO " + nomA_(ICI_.t) : !G("Voyage").v ? "IT STAYS" : q ? "THEN " + nomA_(q.s) : "THE VOYAGE IS EMPTY"; };
const titreA = () => (ICI_.a < 0 ? "ATMOSPHERE" : "ATMOSPHERE " + (ICI_.a + 1)), nomIci = () => propreT(String(ICI_.n || "NOT KEPT YET").toUpperCase());
const dire_ = (i, t) => { if (!t) return; const z = (VOY.mot = { i, t }); dessine(); setTimeout(() => { if (VOY.mot == z) { VOY.mot = null; dessine(); } }, 2500); };
const nomA_ = (i) => (i < 0 ? "SKIP" : atm_(i).n.toUpperCase()),
bars_ = (i) =>
VOY.p.slice(0, i).reduce((s, q) => s + (q.s < 0 ? 0 : q.b), 0),
suivante = () => {
for (let j = 1; j <= 8; j++) {
const q = VOY.p[(VOY.i + j) % 8];
if (q.s >= 0 && ATM_.l[q.s]) return q;
}
return null;
};
const PL = "abcdefghijkl",
place = (k) => {
const q = k.match(/^E(\d)(\d)([a-l])$/);
return q && [q[1] - 1, q[2] - 1, PL.indexOf(q[3])];
};
const natif = (k, v = e().ed) => {
const [p, b, i] = place(k),
m_ = moteur_(v),
bl = ((LM.rangs[m_][p] || [])[1] || [])[b],
j = bl && bl[1][i];
return j == null ? null : [LM.natifs[m_][j], bl[0], m_];
};
const casesE = (p) =>
[1, 2, 3].map((b) => [
"·",
b == 1 && p == 1 ? "moteur" : null,
[...PL].map((k) => `E${p}${b}${k}~-:.5`),
]);
const propres = (ks) =>
ks.filter((k) => {
if (!place(k)) return true;
const q = natif(k),
z = S[id(k)];
if (!q) {
z.n = "";
return false;
}
if (z.f != q[2] + k) {
z.f = q[2] + k;
z.t = q[0].o ? "=" : ":";
if (q[0].o && q[0].o.length == 2 && q[0].o[0] == "off") z.t = "!";
z.o = q[0].o || [];
reglageNeuf(z, q[0].d);
}
z.n = q[0].n;
const [p, b] = place(k);
M().ong.SOURCE["P" + (p + 1)][b][0] = q[1];
return true;
});
const SOURCE_ = {
ENGINE: [
[
"ENGINE OF THIS LAYER",
"onde",
[
`Engine=${B(LM.moteurs)}`,
`Octave=${suite(-3, 3, plus)}`,
"Partials=1-8|9-16",
"Timbre:.5",
"Position:.5",
"Spread:.3",
],
],
[
"WHAT FEEDS IT",
null,
[
`Source~From=${B(
LM.source.map((t) =>
t
.toUpperCase()
.replace(/^L(\d)$/, "LAYER $1")
.replace("OWN", "ITSELF"),
),
)}`,
"Feed~How Much:.4",
],
],
],
...Object.fromEntries([1, 2, 3, 4].map((p) => ["P" + p, casesE(p)])),
"ITS OWN": PROPRE_(),
};
const FILTRE_ = {
FILTER: [
[
"FILTER OF THIS LAYER",
"filtreB",
[
`Model=${B(LM.filtres)}`,
"Tone:.8",
"Reso~Resonance:.3",
"XFM:0",
"FEnv~Follows Its Level:.5",
],
],
[
"FILTER ENVELOPE, AT EACH NOTE" + (FR ? " AND GATE" : ""),
null,
["ShFAmt~Amount:.5", "ShFAtk~Attack:0", "ShFDec~Decay:.4", "ShFSus~Sustain:0", "ShFRel~Release:.35"],
],
],
"DRIVE + FOLD": [
["DRIVE OF THIS LAYER", null, [`ShDType~Type=${B(DRIVES_)}`, "ShDPos~Place=PRE|POST", "ShDrv~Drive:0"]],
[
"FOLD OF THIS LAYER",
null,
[`ShFTyp~Type=${B(PLIS_)}`, "ShFPos~Place=PRE|POST", "ShFold~Amount:0", "ShSym~Symmetry:.5", "ShFLev~Envelope:.5", "ShFVel~Velocity:0"],
],
],
};
const AMP_ = {
SWELL: [
["HOW A NOTE COMES AND GOES", "houle", ["Swell:.5", "ShDec~Decay:.4", "ShSus~Sustain:1", "Release:.55"]],
["LEVEL", null, ["Level:.7", "Pan:.5", "Master*:1"]],
[
"HOW HARD YOU PLAY",
null,
[
"VelTo*~Velocity Moves=LEVEL|SWELL",
`PressTo*~Pressure Moves=${B(LM.pression)}`,
],
],
],
};
const ESPACE = {
REVERB: [
["THIS LAYER", null, ["Space~To Echo And Reverb:.35"]],
[
"REVERB OF " + (FR ? "FRICHE" : "BRUME"),
"reverbe",
[
`Program*=${B(LM.programmes)}`,
"RvTime*~Decay:.6",
"RvPre*~Pre-delay:.127",
"RvTone*~Tone:.555",
"RvDiff*~Diffusion:.323",
"Shimmer*:.2",
"RvCut*~Low Cut:.441",
"RvRet*~Level:.6",
],
],
],
ECHO: [
[
"TAPE ECHO",
"echoB",
[
`EcSync*~On The Beat=${B(LM.ecSync)}`,
"EchoTime*~Time:.35",
"EchoFbk*~Repeats:.35",
"EcWidth*~Width:0",
"Echo*~Level:.25",
],
],
[
"THE LOW END",
null,
["LowCut*~Low Cut:.135", "BassMono*~Bass In The Middle:.486"],
],
],
ABSORB: [
[
"ABSORB: ANOTHER SOUND FEEDS THE LAYERS",
null,
[
"Absorb*!0",
`AbsFrom*~From=${B(LM.absorbe.map((t) => t.toUpperCase().replace("JACK", "OUTSIDE").replace("SLOT", "MACHINE ").replace(/^L/, "LAYER ")))}`,
"AbsLvl*~Level:.5",
],
],
[
"FREEZE: THE DRONE HELD AS A CLOUD",
null,
["Freeze*!0", "FrzGrain*~Grain Size:.5", "FrzRel*~Release:.5"],
],
["TAPE", null, ["Tape*~TAKE ONE LOOP^", "Tails*~CUT THE TAILS^"]],
],
INSERTS: [
["INSERT 1 OF THIS LAYER", null, INSERT(1, "", 1)],
["INSERT 2 OF THIS LAYER", null, INSERT(2, "", 1)],
],
"WHOLE MACHINE": [
["INSERT 1", null, INSERT(3, "*", 1)],
["INSERT 2", null, INSERT(4, "*", 1)],
],
SENDS: [ENVOIS(0, 0, 0, 0), RETOURS],
DUCK: [
[
"DUCK: THE KICK PUSHES IT DOWN",
"duck",
[
"Duck*~Amount:0",
"DuckAtt*~Attack:0",
"DuckHold*~Hold:0",
"DuckRel*~Release:.35",
"DuckCrv*~Curve:0",
],
],
],
};
const CIB = ["Level", "Timbre", "Tone", "Pan", "Space", "Pitch", "Position"];
const MOD_ = {
"SLOW LFO": [
[
"SLOW LFO OF THIS LAYER",
"lent",
[
`MShape~Shape=${B(LM.formes.map((t) => t.toUpperCase()))}`,
`MSync~Sync=${B(LM.sync.map((t) => t.toUpperCase()))}`,
`MLayer~On=${B(LM.couche.map((t) => (t == "all" ? "EVERY LAYER" : "LAYER " + t[1])))}`,
"MRate~Rate:.45",
"MDepth~Depth:.5",
"MOffset~Offset:.5",
"Move~How Much It Takes:.4",
],
],
[
"WHAT IT MOVES",
null,
CIB.map((t, i) => `To${i + 1}~${t}!${i == 0 || i == 2 ? 1 : 0}`),
],
],
};
const SEQ_ = {
VOYAGE: [
[
"THE VOYAGE: ONE ATMOSPHERE TO THE NEXT",
"route",
["Voyage*!0", "Morph*~Morph Time:.5"],
],
["THE STEP IT IS ON", null, ["SuLockV*~Keep This Knob Here>Kept here", "SuFreeV*~Free Its Knobs>Free", "SuNextV*~Copy It To The Next>Copied"]],
[
"WITHOUT THE VOYAGE",
null,
[
"Next*~After This One=none|1|2|3|4|5|6|7|8",
`Times*~After=${suite(1, 64, barres)}`,
"AutoStor*~Auto Store!1",
],
],
],
PLAY: [
[
"NOTES",
null,
[
"Pedal*~Hold Every Note!0",
"Tuning*=SCALE|PARTIALS",
`NotesIn*~Keys Play=${suite(1, 8, (i) => "LAYER " + i)}`,
"Glide*:.3",
],
],
[
"WITH THE OTHER MACHINES",
null,
[
`Chords*~Follow Chords=${B(LM.accords)}`,
`RackNrg*~Session Energy=${B(LM.energie)}`,
],
],
[
FR ? "MENACE" : "ENERGY",
null,
[`Breath*~${FR ? "Menace" : "Energy"}:.5`],
],
],
GEN: [
[
"WHAT IT WRITES",
null,
[
`Style*=${B(LM.styles)}`,
`Target*=${B(LM.cible)}`,
`Pool*~Engines=${B(LM.bassin)}`,
"GVoy*~Voyage Too!1",
`GLevel*~Loudness=${B(LM.niveau)}`,
`GBars*~Steps Last=${B(LM.mesures)}`,
"GDens*~Density:.5",
LIBRE,
],
],
["MUTATE", null, [`MutKind*~Changes=${B(LM.mut)}`, "Mutate*~Amount:.35"]],
],
};
const temps = () => (marche && ac ? ac.currentTime : 7.3);
let vifs = [];
const vivant = (f) => {
vifs.push(f);
return `<g id="bv${vifs.length - 1}" pointer-events="none">${f(temps())}</g>`;
};
if (typeof document != "undefined")
listen("cadre", () => {
const bouge_ = m == NOM && e().vue == "MOVES"; // the drones go on when the clock stops
if (m != NOM || document.hidden || !(marche || bouge_)) return;
if (bouge_) { const r = String(sylve.act("live", "", 0)); if (r[0] == "1" && r.length > 3) MO_ = JSON.parse(r.slice(1)); }
vifs.forEach((f, i) => {
const g = $("#bv" + i);
if (g) g.innerHTML = f(temps());
});
});
const defs = () =>
"<defs>" +
TE.map(
(c, i) =>
`<linearGradient id="gb${i}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${mel(c, "#FFFFFF", 0.25)}" stop-opacity=".95"/><stop offset=".45" stop-color="${c}" stop-opacity=".48"/><stop offset=".94" stop-color="${c}" stop-opacity="0"/></linearGradient><radialGradient id="gd${i}" cx=".36" cy=".28" r=".85"><stop offset="0" stop-color="${mel(c, "#FFFFFF", 0.6)}"/><stop offset=".58" stop-color="${c}"/><stop offset="1" stop-color="${mel(c, "#000000", 0.38)}"/></radialGradient>`,
).join("") +
"</defs>";
const onde8 = (sh, p, g = 0) =>
[
Math.sin(2 * Math.PI * p),
1 - 4 * Math.abs(mod(p + 0.75, 1) - 0.5),
2 * mod(p, 1) - 1,
1 - 2 * mod(p, 1),
lim(3 * Math.sin(2 * Math.PI * p), -1, 1),
0.6 * Math.sin(2 * Math.PI * p * 0.83 + g) +
0.4 * Math.sin(2 * Math.PI * p * 1.87 + 2 * g),
][sh];
const ouvre = (v) => {
e().ed = v;
};
function tetiere(v, x, y, h) {
const q = etat[v],
c = TE[v],
E = P_(v, "Engine"),
cy = y + h / 2,
sel_ = e().ed == v,
menuE = () => {
ouvre(v);
menu = {
x: x + 26,
y: Math.min(y, 420),
w: 130,
o: LM.moteurs,
i: E.v,
f: (i) => {
E.v = i;
},
};
};
return (
zone(
{
clic: () => ouvre(v),
h: `Layer ${v + 1}: its knobs come up below`,
menu: () => {
ouvre(v);
menu = {
x: x + 26,
y: Math.min(y, 420),
w: 230,
o: MENUC,
i: -1,
f: (i) => menuC(v, i),
};
},
},
R(
x,
y + 1,
214,
h - 3,
8,
sel_ ? mel(K.c2, c, 0.2) : K.c2,
sel_ ? `stroke="${c}" stroke-width="1.5"` : "",
),
) +
C(
x + 13,
cy,
5,
tait(v) ? "none" : c,
`stroke="${c}" stroke-width="1.8" pointer-events="none"`,
) +
T(x + 24, cy + 5, "" + (v + 1), 13.5, tait(v) ? FAINT : INK) +
liste(x + 38, cy - 13, 116, 26, LM.moteurs[E.v], menuE, {
s: 13,
c: tait(v) ? DIM : c,
h: LM.moteurs[E.v] == "Binaural" ? "Wear headphones so each ear hears a different pitch." : /^(Grains|Tape|Mimeo)$/.test(LM.moteurs[E.v]) ? "Feed this engine from a playing layer or an audio input." : "The engine of this layer: " + LM.roles[E.v],
}) +
bouton(x + 158, cy - 13, 25, 26, "M", q.mu, () => (q.mu = !q.mu), {
s: 13,
h: "Mute layer " + (v + 1),
}) +
bouton(x + 186, cy - 13, 25, 26, "S", q.so, () => (q.so = !q.so), {
s: 13,
h: "Solo: hear only the layers marked S",
})
);
}
function nappe_(v, x, w, base, H, t) {
const ni = P_(v, "Level").v,
pan = P_(v, "Pan").v,
mv = P_(v, "Move").v,
ti = P_(v, "Timbre").v,
n = joue_(v),
g = v * 1.7,
N = 74,
env = (u) =>
0.42 + 0.58 * Math.exp(-(((u - (0.12 + 0.76 * pan)) / 0.36) ** 2)),
haut = 4 + H * Math.pow(ni, 0.7) * (n ? 1 : 0.1);
const Y = (u, k) =>
base -
haut *
env(u) *
(k ? 0.62 : 1) *
(FR
? 0.74 +
0.26 *
(0.6 * Math.sin(u * 21 + g + t * 0.5) +
0.4 * (2 * mod(u * (6 + 14 * ti) + t * 0.1 * (v + 1), 1) - 1))
: 0.7 +
(0.12 + 0.24 * mv) *
Math.sin(u * (7 + 7 * ti) + g + t * (0.18 + 0.05 * v)) +
0.12 * Math.sin(u * 19 + g * 3 - t * 0.21)),
X = (u) => x + w * u,
L_ = trace(N, X, (u) => Y(u, 0)),
op = tait(v) ? 0.1 : n ? 0.45 + 0.5 * ni : 0.25;
return (
`<g opacity="${f1(op * 100) / 100}">` +
`<path d="${L_}L${x + w} ${base}L${x} ${base}Z" fill="${tait(v) ? "#777" : `url(#gb${v})`}"/>` +
`<path d="${trace(N, X, (u) => Y(u, 1))}L${x + w} ${base}L${x} ${base}Z" fill="${tait(v) ? "none" : `url(#gb${v})`}" opacity=".55"/>` +
"</g>" +
`<path d="${L_}" fill="none" stroke="${tait(v) ? K.fil : mel(TE[v], "#FFFFFF", 0.3)}" stroke-width="${n ? 1.6 : 1}" opacity="${tait(v) ? 0.5 : n ? 0.8 : 0.35}"${n ? "" : ' stroke-dasharray="3 6"'}/>`
);
}
const MENUC = [
"A new chord",
"Clear its notes",
"Copy it to the next layer",
"Empty it: silent",
"Back to the sound before MUTATE",
...(FR ? ["Empty its gate", "Its gate on every layer that plays"] : []),
"Grains: load a WAV",
"Grains: back to what it hears",
];
const menuC = (v, i) => { // the machine does it, on the layer clicked
const w = ["newchord", "clearnotes", "tonext", "silent", "anchor", ...(FR ? ["gatenone", "gateall"] : [])][i];
w ? sylve.act(w, String(v), v) : sylve.line(i == MENUC.length - 1 ? "Grains: back to the living capture" : "Grains: load a WAV", 0);
};
function couches(r) {
const { x, y, w, h } = r,
x0 = x + 198,
he = 17,
rh = (h - he) / NC,
xb = x0 + 222,
xn = x + w - 8 * 37,
wb = xn - xb - 78;
let o =
defs() +
panneauA(r) +
R(xb - 4, y, wb + 8, h, 12, FR ? "url(#four)" : "url(#nuit)");
o +=
`<clipPath id="cnap"><rect x="${xb - 4}" y="${y}" width="${wb + 8}" height="${h}" rx="12"/></clipPath><g clip-path="url(#cnap)">` +
vivant((t) => {
let g = "";
for (let v = 0; v < NC; v++)
g += nappe_(v, xb, wb, y + he + (v + 1) * rh - 3, rh * 1.55, t);
return g;
}) +
"</g>";
RT.forEach(
(t, i) => (o += T(xn + 18 + i * 37, y + 11, t, 10.5, DIM, "middle")),
);
for (let v = 0; v < NC; v++) {
const Y = y + he + v * rh,
q = etat[v],
ni = P_(v, "Level"),
pan = P_(v, "Pan"),
nv = LM.voix[P_(v, "Engine").v];
let rang = 0;
o += tetiere(v, x0, Y, rh);
o += zone(
{
h: `Layer ${v + 1}: drag up or down for its level, sideways for left or right. Wheel: level.`,
v0: () => {
ouvre(v);
return { n: ni.v, p: pan.v };
},
tire: (dy, dx, d) => {
const z = d.v0;
z.s = z.s || (Math.abs(dx) > Math.abs(dy) ? "p" : "n");
if (z.s == "p") pan.v = lim(z.p + dx / 500, 0, 1);
else ni.v = lim(z.n + dy / 130, 0, 1);
q.dit = z.s;
},
fin: () => {
q.dit = 0;
},
roule: (s, maj) =>
(ni.v = lim(ni.v + s * (maj ? 0.002 : 0.02), 0, 1)),
menu: () => ouvreMv("Level", xb + 200, Y + 10),
},
R(xb, Y, wb, rh, 0, "transparent"),
"n",
);
o += T(
xb + wb + 58,
Y + rh / 2 + 4,
q.dit
? q.dit == "n"
? "LEVEL " + Math.round(ni.v * 100) + " %"
: Math.abs(pan.v - 0.5) < 0.01
? "CENTER"
: (pan.v < 0.5 ? "LEFT " : "RIGHT ") +
Math.round(Math.abs(pan.v - 0.5) * 200)
: tait(v)
? "MUTED"
: joue_(v)
? Math.round(ni.v * 100) + " %"
: "NO NOTE",
12,
q.dit ? INK : DIM,
"end",
);
for (let i = 0; i < 8; i++) {
const X = xn + 18 + i * 37,
cy = Y + rh / 2,
on = a(v, i),
att = on && ++rang > nv;
o += zone(
{
clic: () => {
ouvre(v);
bouge(v, i);
},
h:
`${RT[i]}: click, the note sounds and stays; click again, it stops. Wheel or right click: another note.` +
(att
? ` This engine holds ${nv} note${nv > 1 ? "s" : ""}: this one waits.`
: ""),
roule: (s) => {
ouvre(v);
etat[v].n[i] = deg(versDeg(demi(v, i)) + s);
},
menu: () => {
ouvre(v);
const L_ = Array.from({ length: 22 }, (_, j) => deg(j));
menu = {
x: X - 40,
y: Math.min(cy, 380),
w: 92,
o: L_.map((s) => nom(s + 12 * (P_(v, "Octave").v - 3), 2)),
i: L_.indexOf(demi(v, i)),
f: (j) => {
etat[v].n[i] = L_[j];
},
};
},
},
C(X, cy, 17, "transparent") +
(on
? C(
X,
cy,
14.5,
`url(#gd${v})`,
`filter="url(#om)" opacity="${tait(v) ? 0.3 : att ? 0.45 : 1}"`,
) + T(X, cy + 4, dite(v, i), 11.5, "#14110E", "middle")
: C(
X,
cy,
12,
"none",
`stroke="${e().ed == v ? TE[v] : K.fil}" stroke-width="1.3" opacity=".6"`,
)),
);
}
}
return o + reveil((xb + xn - 78) / 2, y + h / 2);
}
function houles(r) {
const { x, y, w, h } = r,
x0 = x,
he = 17,
rh = (h - he) / NC,
xo = x0 + 222,
wo = 620,
xs = xo + wo + 10,
xc = xs + 200,
pc = (x + w - xc - 86) / 7;
let o = defs() + R(xo - 4, y, wo + 8, h, 12, K.c2);
CIB.forEach(
(t, i) =>
(o += T(
xc + (i + 0.5) * pc,
y + 11,
t.toUpperCase(),
10.5,
DIM,
"middle",
)),
);
o +=
T(xo + 4, y + 11, "UP = HOW FAR, SIDE = HOW FAST", 10.5, DIM) +
T(xo + wo - 2, y + 11, "NOW", 10.5, DIM, "end") +
T(xs + 48, y + 11, "SHAPE", 10.5, DIM, "middle") +
T(xs + 146, y + 11, "SYNC", 10.5, DIM, "middle") +
T(x + w - 40, y + 11, "ON", 10.5, DIM, "middle");
for (let v = 0; v < NC; v++) {
const Y = y + he + v * rh,
cy = Y + rh / 2,
ra = P_(v, "MRate"),
de = P_(v, "MDepth"),
sh = P_(v, "MShape"),
sy = P_(v, "MSync"),
la = P_(v, "MLayer"),
nb = 1 + 11 * ra.v;
o +=
tetiere(v, x0, Y, rh) +
L(`M${xo} ${f1(Y + rh)}H${xo + wo}`, K.fil, 1, 0.25);
const am = rh / 2 - 4, ox = xo + wo - 16;
o +=
L(
trace(150, (u) => xo + (wo - 36) * u, (u) => cy - am * (0.08 + 0.92 * de.v) * onde8(sh.v, u * nb, v)),
TE[v],
2.2,
tait(v) ? 0.2 : 0.85,
) +
L(`M${ox} ${f1(cy - am)}V${f1(cy + am)}`, K.fil, 1.2, 0.6) +
vivant(() => C(ox, cy - am * lim(MO_[v], -1, 1), 5, "#FFF", `opacity="${tait(v) ? 0.3 : 1}"`));
o += zone(
{
h: `The slow movement of layer ${v + 1}: drag up for further, sideways for faster`,
v0: () => {
ouvre(v);
return [de.v, ra.v];
},
tire: (dy, dx, d) => {
de.v = lim(d.v0[0] + dy / 120, 0, 1);
ra.v = lim(d.v0[1] + dx / 500, 0, 1);
},
roule: (s) => (ra.v = lim(ra.v + s * 0.02, 0, 1)),
menu: () => ouvreMv("MDepth", xo + 200, Y),
},
R(xo, Y, wo, rh, 0, "transparent"),
"n",
);
o +=
liste(
xs,
cy - 13,
96,
26,
sh.o[sh.v],
MENU(xs, Math.min(Y, 420), 100, sh.o, (i) => (sh.v = i), sh.v),
{ s: 11.5, h: "The shape of the movement" },
) +
liste(
xs + 100,
cy - 13,
92,
26,
sy.o[sy.v],
MENU(xs + 100, Math.min(Y, 420), 100, sy.o, (i) => (sy.v = i), sy.v),
{ s: 11.5, h: "Free, or locked to the bars" },
);
CIB.forEach((t, i) => {
const q = P_(v, "To" + (i + 1)),
X = xc + (i + 0.5) * pc;
o += zone(
{
clic: () => {
ouvre(v);
q.v = q.v ? 0 : 1;
},
h: `This movement changes ${["the level", "the tone", "the brightness", "the place, left or right", "the space", "the pitch", "the position"][i]}`,
},
C(X, cy, 17, "transparent") +
(q.v
? C(X, cy, 11, `url(#gd${v})`, `opacity="${tait(v) ? 0.3 : 1}"`)
: C(
X,
cy,
9.5,
"none",
`stroke="${K.fil}" stroke-width="1.3" opacity=".7"`,
)),
);
});
o += bouton(
x + w - 78,
cy - 13,
76,
26,
la.v == 8 ? "ALL" : "LAYER " + (la.v + 1),
la.v == 8,
() => (la.v = la.v == 8 ? v : 8),
{ s: 11.5, h: "This movement works on its own layer, or on all eight" },
);
}
return o;
}
function voyage(r) {
const { x, y, w, h } = r,
tot = VOY.p.reduce((s, q) => s + (q.s < 0 ? 0 : Math.sqrt(q.b)), 0),
nz = VOY.p.filter((q) => q.s < 0).length,
W_ = w - nz * 62;
let o = defs(),
X = x;
vifs = [];
VOY.p.forEach((q, i) => {
const l = q.s < 0 ? 62 : (W_ * Math.sqrt(q.b)) / tot,
wc = l - 6,
A = atm_(q.s), L_A = ATM_.l.map((z, j) => [j, z]).filter((z) => z[1]),
ici_ = VOY.i == i,
mA = () => {
menu = {
x: Math.min(X_, 1520),
y: y + 40,
w: 140,
o: [...L_A.map((z) => z[1].n.toUpperCase()), "SKIP THIS STEP"],
i: q.s < 0 ? L_A.length : L_A.findIndex((z) => z[0] == q.s),
f: (j) => {
q.s = j < L_A.length ? L_A[j][0] : -1;
},
};
},
X_ = X;
if (q.s < 0) {
o += zone(
{ clic: mA, h: `Stage ${i + 1}, skipped: choose an atmosphere` },
R(
X,
y,
wc,
h,
12,
K.c2,
`stroke="${K.fil}" stroke-opacity=".5" stroke-dasharray="4 5"`,
) +
T(X + wc / 2, y + h / 2 + 8, "+", 24, DIM, "middle") +
T(X + wc / 2, y + 22, "" + (i + 1), 13, FAINT, "middle"),
);
X += l;
return;
}
o += zone(
{
clic: () => {
if (VOY.va) VOY.va(i);
},
h: `Stage ${i + 1}: click to go there. Right click: its own settings.`,
menu: () => {
menu = {
x: Math.min(X_ + 20, 1400),
y: y + 90,
w: 260,
o: [
S[dernier] ? "Lock " + S[dernier].n + " on this step" : "Lock the last knob you turned",
"Clear the locks of this step",
"Copy it to the next step",
],
i: -1,
f: (j) => {
if (j == 0 && VOY.bloque) dire_(i, VOY.bloque(i, (t) => dire_(i, t)));
if (j == 1) q.k = {};
if (j == 2) VOY.p[(i + 1) % 8] = { ...q, k: { ...q.k } };
},
};
},
},
R(
X,
y,
wc,
h,
12,
FR ? "url(#four)" : "url(#nuit)",
`stroke="${ici_ ? K.acc : "none"}" stroke-width="2"`,
),
);
const xx = X,
rows = Object.keys(A.couches || {}),
bh = (h - 128) / 8;
o += `<clipPath id="cv${i}"><rect x="${f1(X)}" y="${y}" width="${f1(wc)}" height="${h}" rx="12"/></clipPath><g clip-path="url(#cv${i})" pointer-events="none">`;
for (let v = 0; v < NC; v++) {
const L_ = (A.couches || {})[v],
b = y + 62 + (v + 1) * bh;
if (!L_ || !(A.notes[v] || []).length) continue;
if (A.porte) {
const nb = 16 * Math.max(1, Math.round(wc / 190)),
lb = (wc - 24) / nb,
fond = 1 - A.coupe[v][1];
for (let k = 0; k < nb; k++) {
const z = A.porte[v][k % 16],
H = 3 + (bh * 1.05 - 3) * (0.35 + 0.65 * L_[0]) * (fond + (1 - fond) * z);
o += R(xx + 12 + k * lb, b - H, lb - 1.6, H, 1.5, z ? `url(#gb${v})` : TE[v], `opacity="${z ? (ici_ ? 1 : 0.6) : 0.18}"`);
}
continue;
}
const H = bh * 2.3 * L_[0] + 6,
f = (u) =>
b - H * (0.7 + 0.3 * Math.sin(u * (6 + 6 * L_[1]) + v * 2 + i));
o += `<path d="${trace(30, (u) => xx + wc * u, f)}L${f1(xx + wc)} ${f1(b + 16)}L${f1(xx)} ${f1(b + 16)}Z" fill="url(#gb${v})" opacity="${ici_ ? 0.9 : 0.5}"/>`;
}
o +=
"</g>" +
T(X + 14, y + 22, "" + (i + 1), 13, ici_ ? K.txt : DIM) +
liste(X + 30, y + 8, Math.min(wc - 40, 150), 26, nomA_(q.s), mA, {
s: 13,
c: ici_ ? K.txt : INK,
h: "The atmosphere of this stage",
}) +
(VOY.mot && VOY.mot.i == i
? T(X + 14, y + 50, VOY.mot.t, 11, INK)
: Object.keys(q.k).length
? C(X + 40, y + 46, 4, K.acc) +
T(X + 50, y + 50, Object.keys(q.k).length + " LOCKED", 11, DIM)
: "");
if (ici_)
o +=
R(X + 14, y + h - 46, wc - 28, 4, 2, K.noir) +
vivant(() =>
R(
xx + 14,
y + h - 46,
(wc - 28) * (G("Voyage").v && VOY.part ? VOY.part() : 0),
4,
2,
K.acc,
),
);
o += zone(
{
h: "How many bars this stage lasts: drag sideways, or wheel",
v0: () => q.b,
tire: (dy, dx, d) =>
(q.b = lim(d.v0 + Math.round((dx + dy) / 8), 1, 64)),
roule: (s) => (q.b = lim(q.b + s, 1, 64)),
},
R(X + 10, y + h - 36, wc - 20, 28, 8, K.noir, 'opacity=".8"') +
T(X + wc / 2, y + h - 17, barres(q.b), 14, INK, "middle"),
"e",
);
X += l;
});
return o;
}
const jeuB = (x, y, w) => {
const v = e().ed,
L_ = Array.from({ length: 22 }, (_, i) => deg(i)),
l = (w - 4) / 22;
return L_.map((s, i) => {
const on = etat[v].n.some((z, r) => z !== null && demi(v, r) == s),
n_ = nom(s + 12 * (P_(v, "Octave").v - 3), 2);
return zone(
{
clic: () => note_(v, s),
h: `${n_}: click, it sounds and stays in layer ${v + 1}; click again, it stops`,
},
R(
x + 4 + i * l,
y,
l - 3,
32,
6,
on ? `url(#tchOn)` : i % 7 ? "url(#tch)" : K.sel,
) +
T(
x + 4 + i * l + (l - 3) / 2,
y + 21,
n_,
11,
on ? K.enc : i % 7 ? DIM : INK,
"middle",
),
);
}).join("");
};
const teteB = (r) => {
const { x, y } = r,
l = 87,
v = e().ed;
let o = "";
for (let i = 0; i < NC; i++)
o += zone(
{ clic: () => ouvre(i), h: `Layer ${i + 1}: open its knobs` },
R(
x + i * l,
y,
l - 5,
32,
8,
i == v ? K.sel : "url(#tch)",
i == v ? `stroke="${TE[i]}" stroke-width="1.6"` : "",
) +
C(x + i * l + 12, y + 16, 4.6, TE[i], tait(i) ? 'opacity=".3"' : "") +
T(
x + i * l + 21,
y + 21,
i + 1 + " " + moteur_(i),
11.5,
i == v ? INK : DIM,
),
);
return (
o +
bouton(
x + NC * l + 6,
y,
112,
32,
"ITS SOUND ▾",
0,
MENU(
x + NC * l + 6,
y,
140,
LM.sons[moteur_(v)].map((t) => t.toUpperCase()),
(i) => demande("sound", v + 16 * i),
-1,
),
{ s: 13, h: "A starting sound for the engine of this layer" },
)
);
};
const barreB = (r, plus_) => {
const { x, y, w } = r,
v = e().ed,
f = x + w,
bt = (X, l, t, k, h) =>
bouton(X, y, l, 28, t, G(k).v, () => (G(k).v = G(k).v ? 0 : 1), {
s: 13,
h,
});
let o =
bouton(
x,
y,
84,
28,
muet[m] ? "SOUND OFF" : "SOUND ON",
!muet[m],
() => {
muet[m] = !muet[m];
},
{ s: 12.5, h: "The whole machine sounds, or is silent" },
) +
liste(
x + 90,
y,
90,
28,
TON.nom, () => sylve.key(),
{ s: 13, h: "The scale of every machine" },
),
X = x + 194;
M().vues.forEach((t) => {
o += bouton(
X,
y,
84,
28,
t,
e().vue == t,
() => {
e().vue = t;
bulle = null;
},
{ s: 13, h: M().ditVues[t] },
);
X += 88;
});
X += 12;
const oc = P_(v, "Octave");
o +=
T(X, y + 19, "LAYER " + (v + 1), 13.5, TE[v]) +
bouton(X + 62, y, 26, 28, "−", 0, () => (oc.v = Math.max(0, oc.v - 1)), {
s: 17,
h: "This layer one octave lower",
}) +
T(X + 128, y + 19, "OCTAVE " + oc.o[oc.v], 13, INK, "middle") +
bouton(X + 168, y, 26, 28, "+", 0, () => (oc.v = Math.min(6, oc.v + 1)), {
s: 17,
h: "This layer one octave higher",
});
X += 210;
o += plus_ ? plus_(X, y) : "";
return (
o +
bt(f - 442, 90, "HOLD", "Pedal", "Every note you play stays") +
bt(
f - 346,
90,
G("Voyage").v ? "TRAVEL ON" : "TRAVEL",
"Voyage",
"The atmospheres follow each other on their own",
) +
bt(
f - 250,
82,
"FREEZE",
"Freeze",
"All that sounds freezes into a cloud, until the next click",
) +
bt(
f - 162,
82,
"ABSORB",
"Absorb",
"Another sound goes into the layers that listen to it",
) +
zone(
{
clic: () => demande("take"),
h: ICI_.l < 0 ? "No layer plays the engine Tape: there is no loop to take" : "The tape loop of layer " + (ICI_.l + 1) + " takes one full round of what sounds",
},
R(f - 74, y, 74, 28, 8, ICI_.r ? "url(#tchOn)" : "url(#tch)") +
T(f - 37, y + 19, "TAPE", 13, ICI_.r ? K.enc : ICI_.l < 0 ? FAINT : INK, "middle"),
)
);
};
const DESSINS = {
moteur(x, y, w, h) {
const v = e().ed,
m_ = moteur_(v),
b = y + h - 5,
n = joue_(v),
gr = LM.familles.findIndex((q) => q[1].includes(P_(v, "Engine").v)),
vk = (k) => {
const z = S[id("E11" + k)];
return z && z.t == ":" ? z.v : 0.5;
},
A = vk("a"),
C_ = vk("c"),
D = vk("d");
const br_ = m_ == "Synthi" ? DESSINS.broches(x, y, w, h) : "";
if (br_) return br_;
let o = "";
if (gr == 4 || gr == 5) {
for (let i = 0; i < 90; i++) {
const u = h1(i, 1),
z = h1(i, 2);
o += C(
x + 8 + (w - 16) * u,
y + 8 + (h - 16) * (0.5 + (z - 0.5) * (0.5 + 0.5 * A)),
1 + 2.6 * h1(i, 3) * (0.5 + C_),
TE[v],
`opacity="${f1((0.25 + 0.7 * h1(i, 4)) * 100) / 100}"`,
);
}
} else if (gr == 2)
for (let i = 0; i < 5; i++) {
const Y = y + 14 + ((h - 28) * i) / 4;
o += L(
trace(
60,
(u) => x + 8 + (w - 16) * u,
(u) =>
Y +
7 *
(0.4 + A) *
Math.sin(Math.PI * (i + 1) * u) *
Math.exp(-u * (2 - 1.6 * C_)),
),
TE[v],
2.2,
0.9 - 0.13 * i,
);
}
else
for (let i = 0; i < 16; i++) {
const H =
(h - 16) *
Math.pow(i + 1, -(1.3 - 1.0 * A)) *
(0.55 + 0.45 * Math.abs(Math.sin((i + 1) * (0.7 + 1.7 * C_)))) *
(1 - 0.3 * D * (i % 2));
o += R(
x + 8 + ((w - 20) * i) / 16,
b - H,
(w - 20) / 16 - 4,
H,
2,
TE[v],
`opacity="${f1((1 - i * 0.045) * 100) / 100}"`,
);
}
return o;
},
filtreB(x, y, w, h, ep) {
const mo = LM.filtres[V("Model")],
hp = /^HP/.test(mo),
bp = /^BP|BAND|FORMANT|VOWEL/.test(mo),
no = mo == "NOTCH",
co = /COMB/.test(mo),
cu = V("Tone"),
re = mo == "TONE" ? Math.max(0, V("Reso") - 0.3) : V("Reso"),
Y = (u) => {
const d = u - cu,
pic = re * 0.42 * Math.exp(-d * d * 260);
if (co)
return (
y + h * (0.5 - (0.12 + 0.3 * re) * Math.sin(u * (20 + 60 * cu)))
);
if (no) return y + h * (0.3 + 0.62 * Math.exp(-d * d * 300));
const p = bp ? Math.abs(d) : hp ? Math.max(0, -d) : Math.max(0, d);
return (
y + h * lim(0.42 - pic + (mo == "TONE" ? 1.4 : 2.9) * p, 0.04, 1)
);
},
X = (u) => x + w * u;
return zone(
{
h: "The filter: drag sideways for Tone, up for Resonance.",
...initAxes([id("Tone"), id("Reso")]), v0: () => [cu, V("Reso")],
tire: (dy, dx, q) => {
ecrire(id("Tone"), lim(q.v0[0] + dx / w, 0, 1));
ecrire(id("Reso"), lim(q.v0[1] + dy / h, 0, 1));
},
},
R(x, y, w, h, 0, "transparent") +
nappe(trace(140, X, Y), y + h, x) +
L(trace(140, X, Y), K.cerne, ep) +
C(X(cu), Y(cu), 8, K.noir, `stroke="${K.txt}" stroke-width="2.6"`),
"n",
);
},
houle(x, y, w, h, ep) {
const sw = V("Swell"),
re = V("Release"),
a_ = 0.05 * Math.pow(600, sw),
r_ = 0.1 * Math.pow(600, re),
dit_ = (q) => (q < 1 ? Math.round(q * 1000) + " ms" : f1(q) + " s"),
b = y + h - 28,
X1 = x + 10 + (w - 30) * (0.06 + 0.36 * sw),
X2 = x + w * 0.58,
X3 = X2 + (w * 0.4 - 8) * (0.08 + 0.92 * re),
ht = y + 10,
d = `M${x + 10} ${b}C${f1(x + 10 + (X1 - x - 10) * 0.6)} ${b} ${f1(x + 10 + (X1 - x - 10) * 0.5)} ${ht} ${f1(X1)} ${ht}H${f1(X2)}C${f1(X2 + (X3 - X2) * 0.35)} ${ht} ${f1(X2 + (X3 - X2) * 0.35)} ${b} ${f1(X3)} ${b}`,
p = (X, Y, f) =>
zone(
{ ...initDial(f.key), v0: f.v0, tire: f.tire, h: f.h },
C(X, Y, 14, "transparent") +
C(X, Y, 7, K.noir, `stroke="${K.txt}" stroke-width="2.4"`),
"e",
);
return (
`<path d="${d}Z" fill="url(#nap)"/>` +
L(d, K.cerne, ep) +
p(X1, ht, {
h: "Drag to set the rise of the next note. Play it again to hear the change.",
key: id("Swell"), v0: () => V("Swell"),
tire: (dy, dx, q) =>
ecrire(id("Swell"), lim(q.v0 + dx / (w * 0.36), 0, 1)),
}) +
p(X3, b, {
h: "Drag to set the fade next time you let go.",
key: id("Release"), v0: () => V("Release"),
tire: (dy, dx, q) =>
ecrire(id("Release"), lim(q.v0 + dx / (w * 0.36), 0, 1)),
}) +
T(x + 10, y + h - 3, "UP IN " + dit_(a_), 11.5, DIM) +
T(x + w - 6, y + h - 3, "GONE IN " + dit_(r_), 11.5, DIM, "end")
);
},
reverbe(x, y, w, h) {
const r = V("RvTime"),
pr = V("RvPre") * 46,
b = y + h - 5,
sh = V("Shimmer"),
Y = (u) =>
b -
(h - 18) *
V("RvRet") *
Math.exp(-u * (7 - 6.6 * r)) *
(0.82 + 0.18 * Math.sin(u * (60 + 90 * V("RvDiff"))));
let o = "";
for (let i = 0; i < 26 * sh; i++)
o += C(
x + 20 + pr + (w - 50) * h1(i, 1),
y + 6 + (h - 40) * h1(i, 2),
1.4 + 1.4 * h1(i, 3),
"#FFFFFF",
'opacity=".55"',
);
return (
o +
R(x + 6, y + 10, 5, h - 15, 2.5, K.txt) +
nappe(
trace(110, (u) => x + 14 + pr + (w - 22 - pr) * u, Y),
b,
x + 14 + pr,
) +
L(
trace(110, (u) => x + 14 + pr + (w - 22 - pr) * u, Y),
K.cerne,
2.2,
)
);
},
echoB(x, y, w, h) {
const f = V("EchoFbk"),
sy = V("EcSync"),
p =
14 +
(w / 3.4) *
(sy ? [0, 0.25, 0.37, 0.5, 0.75, 1][sy] : 1.1 - V("EchoTime")) *
0.9,
la = V("EcWidth"),
H = h - 14;
let o = L(`M${x + 6} ${y + h / 2}H${x + w - 6}`, K.fil, 1, 0.4);
for (
let q = 0, z = 1, i = 0;
q < w - 22 && z > 0.04;
q += p, z *= i ? f : 0.9 * (0.4 + 0.6 * V("Echo")), i++
) {
const d = i ? (i % 2 ? -1 : 1) * la * (h / 4) : 0;
o += R(
x + 9 + q,
y + h / 2 - (H * z) / 2 + d * z,
6,
H * z,
3,
i ? K.cerne : K.txt,
);
}
return o;
},
lent(x, y, w, h, ep) {
const n = 1 + 5 * V("MRate");
return (
L(`M${x + 6} ${y + h / 2}H${x + w - 6}`, K.fil, 1, 0.4) +
L(
trace(
200,
(u) => x + 6 + (w - 12) * u,
(u) =>
y +
h / 2 -
(h / 2 - 9) *
(0.06 + 0.94 * V("MDepth")) *
onde8(V("MShape"), u * n, 1),
),
K.cerne,
ep,
)
);
},
route(x, y, w, h) {
const tot = VOY.p.reduce((s, q) => s + (q.s < 0 ? 0 : q.b), 0) || 1,
mo = V("Morph"),
dit_ = mo <= 0.005 ? "JUMP" : f1(Math.pow(2, 8 * mo - 2)) + " BARS";
let X = x + 8,
o = "";
VOY.p.forEach((q, i) => {
if (q.s < 0) return;
const l = ((w - 16) * q.b) / tot, // as high as its loudest layer
H = 8 + (h - 48) * Math.max(0, ...Object.values(atm_(q.s).couches).map((c) => c[0]));
o +=
`<path d="M${f1(X)} ${y + h - 22}C${f1(X + l * 0.3)} ${y + h - 22} ${f1(X + l * 0.3)} ${f1(y + h - 22 - H)} ${f1(X + l / 2)} ${f1(y + h - 22 - H)}S${f1(X + l * 0.7)} ${y + h - 22} ${f1(X + l)} ${y + h - 22}Z" fill="${TE[q.s % NC]}" opacity="${i == VOY.i ? 0.95 : 0.4}"/>` +
T(
X + l / 2,
y + h - 7,
"" + (i + 1),
11,
i == VOY.i ? K.txt : DIM,
"middle",
);
X += l;
});
return o + T(x + w - 8, y + 14, "MORPH " + dit_, 11.5, DIM, "end");
},
broches(x, y, w, h) { // the pins the machine has in its matrix: the four settings Pin 1..4 of the layer
const v = e().ed, L_ = [];
for (let p = 1; p < 7; p++) for (let b = 1; b < 4; b++) for (const c of PL) { const z = S[cle(v, "E" + p + b + c)]; if (z && z.o && z.lien && /^Pin \d/.test(z.n || "")) L_.push(z); }
return L_.map((z, i) => { const Y = y + (h * (i + 0.5)) / L_.length + 4, t = z.o[z.v] || "--", mis = t != "--"; return C(x + 14, Y - 4, 5, mis ? K.txt : K.fil) + T(x + 28, Y, z.n.toUpperCase(), 11.5, DIM) + T(x + w - 10, Y, mis ? t.replace(">", "  >  ") : "NO PIN", 13, mis ? INK : FAINT, "end"); }).join("");
},
};
const VISIBLES = (ks) =>
propres(
ks.filter((k) => {
const mo = moteur_(e().ed);
if (k == "Partials") return V("Tuning") == 1 || S[id(k)].vu;
if (mo == "PS-3100" && HORS_COUCHE.PS3100.includes(k)) return false;
if ((mo == "Plonk" || mo == "Grains") && HORS_COUCHE[mo].includes(k)) return false;
if (k == "Position" || k == "Spread") return !HORS_COUCHE[k].includes(mo);
if (k == "Feed") return HORS_COUCHE.fed.includes(mo);
if (k == "Source") return V("XFM") > 0 || HORS_COUCHE.fed.includes(mo) || HORS_COUCHE.listens.includes(mo);
return true;
}),
);
const PAGE_ = (t) => {
const q = /^P\d$/.test(t) && LM.rangs[moteur_(e().ed)][t[1] - 1];
return q ? q[0] : t;
};
const FORME = (t) => {
const q = moteur_(e().ed),
a_ = V("Timbre"),
p = V("Position"),
si = Math.sin,
w = 2 * Math.PI * t,
g = LM.familles.findIndex((z) => z[1].includes(V("Engine")));
if (/Mangrove|Fourses|DroneCmd/.test(q))
return 1 - 4 * Math.abs(mod(t * (1 + 2 * a_) + 0.25, 1) - 0.5);
if (g == 1 || /FM/.test(q))
return si(w + (1 + 4 * a_) * si(w * 2 + p)) * 0.95;
if (g == 4 || g == 5)
return (
si(w) * (1 - a_) * 0.6 +
(h1(Math.floor(t * 46), 3) * 2 - 1) * (0.25 + 0.55 * a_)
);
if (/Solina|PS|Taurus|Xpander/.test(q))
return (
0.6 * (1 - 2 * t) + 0.4 * (1 - 2 * mod(t * (2 + 2 * a_) + 0.2 * p, 1))
);
if (/Feedback|Lyra|Chaos|Weird|Metal/.test(q))
return lim(1.6 * si(w + 3 * a_ * si(3 * w + 4 * p)), -1, 1);
return (si(w) + a_ * si(2 * w + p) + 0.6 * a_ * si(5 * w)) * 0.62;
};
const COMMUNS = {
n: NC, voies: () => etat, voyage_: VOY, atmos_: ATM_, cellules_: CEL_, octs_: OC_,
son: LM.maison.map((i) => LM.moteurs[i].slice(0, 9)),
lo: 0,
hi: 24,
oct: 2,
sansBend: 1,
xJeu: 868,
sansDefil: () => true,
enRangs: () => false,
jeu: jeuB,
tete: teteB,
dessins: DESSINS,
visibles: VISIBLES,
depart: Object.fromEntries(etat.map((_, v) => [cle(v, "ShFPos"), 1])),
nomPage: PAGE_,
forme: FORME,
ligne: () => SEQ.B,
lignes: () => [SEQ.B],
cycle: () => 64,
joueNote: (d) => note_(e().ed, deg(d)),
touche(k) {
ouvre(k);
return true;
},
etat_: (o) => { ICI_ = o; },
prepareB() {
listen("pointerdown", suitMoteur); listen("pointerup", suitMoteur); // before the click that takes a line of the menu
const k = NOM + ".tour";
SEQ.B = ecrits([[0, 0, 96]], 128);
SEQ.B.cle = k;
S[k] = { n: "", t: "x", o: [], d: 0.5, v: 63 / 127, mv: [] };
},
};
COMMUNS.gestes = {
motif: [
"LAYER ▾",
MENUC,
null,
"The open layer: another chord, copy, empty",
],
sons: [
"ATMOSPHERES ▾",
[...LM.atmos.map((q) => q.n), "Keep this one", "My atmospheres"],
null,
"A whole atmosphere: the eight layers, their notes, the echo and the reverb",
],
qui: [
"The pads and keys play it",
["The keys (MIDI)", "CHANT", "Nobody"],
"On the Push, one column per layer; on the keyboard, the layer chosen in PLAY",
],
};
const NIV = [1, 0.7, 0.45, 0.25],
FILLS = ["-", ...Array.from({ length: 16 }, (_, i) => i + 1 + " OF 16"), ...LM.formesPorte.map((z) => z[0])];
const ici16 = (v) => (joue < 0 || !(v < PLACES_.length) ? -1 : PLACES_[v]); // the place of its gate, as the machine says it
function panneauA(r) {
const { x, y, h } = r,
w = 190,
u = G("Breath").v,
sol = y + h - 54;
vifs = [];
let o =
`<defs><linearGradient id="ciel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${mel("#15100D", "#3A1A10", u)}"/><stop offset=".6" stop-color="${mel("#2A1A12", "#8E3A17", u)}"/><stop offset="1" stop-color="${mel("#4A2A18", "#F0A04A", u)}"/></linearGradient><clipPath id="cciel"><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="12"/></clipPath></defs>` +
fours() +
R(x, y, w, h, 12, "url(#ciel)") +
`<g clip-path="url(#cciel)" pointer-events="none">` +
vivant((t) => {
let g = "";
for (let c = 0; c < 2; c++) for (let i = 0; i < 9; i++) { const z = mod(i / 9 + t * 0.035, 1), X = x + [46, 132][c] + 46 * z * z + 5 * Math.sin(i * 2 + t * 0.5), Y = sol - [86, 118][c] - (h * 0.42) * z; g += C(X, Y, 5 + 19 * z, mel("#5A4A40", "#C9764A", u * (1 - z)), `opacity="${f1((1 - z) * (0.1 + 0.22 * u) * 100) / 100}"`); }
for (let i = 0; i < 6 + 34 * u; i++) { const z = mod(h1(i, 5) + t * (0.05 + 0.1 * h1(i, 6)), 1); g += C(x + 10 + (w - 20) * h1(i, 7) + 8 * Math.sin(t * 0.7 + i), sol - (h - 90) * z * (0.3 + 0.7 * u), 1 + 1.3 * h1(i, 8), "#FFC98A", `opacity="${f1((1 - z) * 90) / 100}"`); }
return g;
}) +
`<path d="M${x} ${y + h}V${sol - 20}h22v-14h10v-52h22v52h12v-22l22 -12v22l22 -12v22h8v-84h28v84h14v16h30v${54 + 32}Z" fill="#0E0A08"/>` +
[0, 1, 2, 3, 4].map((i) => R(x + 14 + i * 36, sol + 8, 14, 9, 1.5, mel("#3A2114", "#FFB35C", 0.25 + 0.75 * u), `opacity="${h1(i, 9) > 0.3 ? 0.9 : 0.25}"`)).join("") +
"</g>";
return (
o +
T(x + 14, y + 22, titreA(), 11.5, "#E8CDB8", "start", 'letter-spacing="1.4"') +
T(x + 14, y + 45, nomIci(), 19, INK, "start", 'letter-spacing="1"') +
T(x + 14, y + 64, ouVa(), 11.5, "#E8CDB8") +
diMuette(x + 14, y + 90, INK) +
T(x + 14, y + h - 12, "MENACE  " + Math.round(u * 100) + " %", 13, INK) +
zone(
{ h: "The menace: drag up for louder, dirtier, tighter gates; down, all opens", v0: () => G("Breath").v, tire: (dy, dx, d) => (G("Breath").v = lim(d.v0 + dy / (h * 0.8), 0, 1)), roule: (s) => (G("Breath").v = lim(G("Breath").v + s * 0.02, 0, 1)), menu: () => ouvreMv("Breath", x + 90, y + h) },
R(x, y, w, h, 12, "transparent"),
"n",
)
);
}
const fours = () => `<defs><linearGradient id="four" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#120D0A"/><stop offset=".75" stop-color="#1E130D"/><stop offset="1" stop-color="#2C190F"/></linearGradient></defs>`;
const lame = (X, base, l, H, v, chaud, op) => R(X, base - H, l, H, 2.5, `url(#gl${v})`, `opacity="${f1(op * 100) / 100}"`) + (chaud ? R(X, base - H, l, H, 2.5, "#FFE9C8", 'opacity=".75"') : R(X, base - H, l, Math.min(2.5, H), 1.2, mel(TE[v], "#FFFFFF", 0.55), `opacity="${f1(op * 100) / 100}"`));
const lames = () => "<defs>" + TE.map((c, v) => `<linearGradient id="gl${v}" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${mel(c, "#FFFFFF", 0.12)}"/><stop offset="1" stop-color="${mel(c, "#1A0F0A", 0.72)}"/></linearGradient>`).join("") + "</defs>";
function seize(r) {
const { x, y, w, h } = r,
x0 = x + 198,
he = 17,
rh = (h - he) / NC,
xd = x0 + 220,
xs = xd + 84,
xf = x + w - 100,
xk = xf - 3 * 62,
ls = (xk - xs - 12) / 16;
let o = panneauA(r) + lames() + R(xs - 6, y, 16 * ls + 12, h, 12, "url(#four)");
for (let k = 0; k < 16; k += 4) o += T(xs + k * ls + 6, y + 12, "" + (k / 4 + 1), 11, DIM) + (k ? L(`M${f1(xs + k * ls - 1.5)} ${y + 16}V${y + h}`, K.fil, 1, 0.35) : "");
o += T(xd + 37, y + 12, "BEAT", 10.5, DIM, "middle") + ["GATE", "FILTER", "DRIFT"].map((t, i) => T(xk + 26 + i * 62, y + 12, t, 10.5, DIM, "middle")).join("") + T(xf + 50, y + 12, "FILL", 10.5, DIM, "middle");
for (let v = 0; v < NC; v++) o += tetiere(v, x0, y + he + v * rh, rh);
o += vivant((t) => {
let g = "";
for (let v = 0; v < NC; v++) {
const base = y + he + (v + 1) * rh - 3, hm = rh - 6, q = etat[v], ga = P_(v, "Gate").v * (0.7 + 0.6 * G("Breath").v), vie = joue_(v) ? 1 : 0.4, mu = tait(v), fl = P_(v, "Filt").v, dr = P_(v, "Drift").v, la = ici16(v), pl = 1 - Math.min(1, ga);
for (let k = 0; k < 16; k++) {
const z = q.p[k], X = xs + k * ls + 1.5, vo = 0.7 + 0.3 * Math.sin(t * 0.8 - k * 0.45 + v) * (0.3 + 0.7 * G("Motion").v) * (0.3 + 0.7 * fl), H = Math.max(3, hm * (pl + (1 - pl) * z));
g += lame(X, base, ls - 3, H, v, !mu && la == k && z && joue_(v), mu ? 0.13 : (z ? 0.95 * vo : 0.3) * vie);
if (!z && dr > 0.02 && (q.p[(k + 1) % 16] || q.p[(k + 15) % 16])) g += R(X, base - hm * 0.55, ls - 3, hm * 0.55, 2.5, "none", `stroke="${TE[v]}" stroke-width="1" stroke-dasharray="3 3" opacity="${f1((0.2 + 0.6 * dr) * 100) / 100}"`);
if (la == k && !z) g += R(X, base - 3, ls - 3, 3, 1.5, INK, 'opacity=".5"');
}
}
return g;
});
for (let v = 0; v < NC; v++) {
const Y = y + he + v * rh, cy = Y + rh / 2, q = etat[v], dv = P_(v, "Div");
o += liste(xd, cy - 13, 74, 26, dv.v ? dv.o[dv.v] : "ROLL", MENU(xd, Math.min(Y, 420), 90, dv.o, (i) => { ouvre(v); dv.v = i; }, dv.v), { s: 12, c: dv.v ? INK : DIM, h: "How long a step of this layer lasts: ROLL follows the machine, the others are its own" });
for (let k = 0; k < 16; k++) {
const z = q.p[k];
o += zone(
{
h: `Layer ${v + 1}, step ${k + 1}: click to open or close, drag for its level, drag sideways to paint several, wheel for the level, right click to choose`,
v0: () => { ouvre(v); return { p: [...q.p], z: q.p[k] }; },
tire: (dy, dx, d, p) => { d.m = d.m || (Math.abs(dx) > Math.abs(dy) ? "x" : "y"); if (d.m == "x") { const b = lim(Math.floor((p.x - xs) / ls), 0, 15), n = d.v0.z ? 0 : 1; for (let i = Math.min(k, b); i <= Math.max(k, b); i++) q.p[i] = n; racine_(v); } else { const i0 = d.v0.z ? 3 - NIV.indexOf(d.v0.z) : 0, i = lim(Math.round(i0 + dy / 14), -1, 3); q.p[k] = i < 0 ? 0 : NIV[3 - i]; racine_(v); } },
fin: (b) => { if (!b) { q.p[k] = z ? 0 : 1; racine_(v); } },
roule: (s) => { const i = q.p[k] ? 3 - NIV.indexOf(q.p[k]) : -1, n = lim(i + s, -1, 3); q.p[k] = n < 0 ? 0 : NIV[3 - n]; racine_(v); },
menu: () => { ouvre(v); menu = { x: xs + k * ls, y: Math.min(cy, 400), w: 110, o: ["100 %", "70 %", "45 %", "25 %", "CLOSED"], i: z ? NIV.indexOf(z) : 4, f: (i) => { q.p[k] = NIV[i] || 0; racine_(v); } }; },
},
R(xs + k * ls, Y, ls, rh, 0, "transparent"),
);
}
["Gate", "Filt", "Drift"].forEach((k, i) => {
const z = P_(v, k), X = xk + i * 62;
o += zone(
{ h: ["GATE: how much the gate cuts the drone", "FILTER: how far the filter opens on the steps", "DRIFT: the gate strays three rounds out of four, then comes back"][i], v0: () => { ouvre(v); return z.v; }, tire: (dy, dx, d) => (z.v = lim(d.v0 + (dx + dy) / 110, 0, 1)), roule: (s) => (z.v = lim(z.v + s * 0.03, 0, 1)), menu: () => ouvreMv(k, X + 26, Y) },
R(X, cy - 11, 54, 22, 6, K.c2) + R(X, cy - 11, Math.max(5, 54 * z.v), 22, 6, tait(v) ? K.fil : TE[v], `opacity="${z.v < 0.01 ? 0.15 : 0.55}"`) + T(X + 27, cy + 4.5, z.v < 0.01 ? "OFF" : Math.round(z.v * 100) + "", 11.5, z.v < 0.01 ? DIM : INK, "middle"),
"e",
);
});
const fi = P_(v, "Fill"), f = fi.v;
o += liste(xf, cy - 13, 100, 26, f ? FILLS[f] : "MY OWN", MENU(xf, Math.min(Y, 300), 100, ["EMPTY", ...FILLS.slice(1)], (i) => { ouvre(v); fi.v = i; if (racine_(v)) rends(); }, f), { s: 11.5, c: f ? INK : DIM, h: "Fill the gate: spread steps, or a shape (clave, pump, stomp...)" });
}
return o + reveil(xs + 8 * ls, y + he + (h - he) / 2);
}
const porteDessin = (x, y, w, h) => {
const v = e().ed, q = etat[v], ga = P_(v, "Gate").v, l = (w - 14) / 16, b = y + h - 8, hm = h - 18;
return lames() + q.p.map((z, k) => lame(x + 7 + k * l, b, l - 2, Math.max(3, hm * (1 - ga + ga * z)), v, 0, z ? 0.95 : 0.35)).join("") + L(trace(80, (u) => x + 7 + (w - 14) * u, (u) => b - hm * (0.5 + 0.42 * G("Motion").v * Math.sin(u * 6.3))), INK, 1.6, 0.25 + 0.5 * P_(v, "Filt").v);
};
const saleDessin = (x, y, w, h, ep) => {
const gr = V("Grit"), me = V("Metal"), lo = V("Depth"), da = V("Dark"), f = (u) => { const a_ = Math.sin(u * 12.6) * (0.4 + 0.5 * lo) + (1 - 0.8 * da) * (0.28 * Math.sin(u * 37.7) + 0.6 * me * Math.sin(u * 151) * Math.exp(-mod(u * 2, 1) * 3)); return lim(a_ * (1 + 5 * gr * gr), -1, 1) * (0.62 + 0.3 * lo); };
return L(`M${x + 6} ${y + h / 2}H${x + w - 6}`, K.fil, 1, 0.4) + L(trace(260, (u) => x + 6 + (w - 12) * u, (u) => y + h / 2 - (h / 2 - 7) * f(u)), K.cerne, ep);
};
const ONG_ = { SOURCE: SOURCE_, FILTER: { ...FILTRE_, DIRT: [["THE WHOLE MIX: DIRT AND METAL", "sale", ["Grit*:.3", "Metal*:0", "Depth*:.3", "Dark*:.2"]]] }, AMP: AMP_, FX: ESPACE, MOD: MOD_, SEQ: { GATES: [["THE GATE OF THIS LAYER", "porte", [`Div~One Step Is=${B(LM.divCouche)}`, `Fill=${B(FILLS)}`, "Gate:0", "Filt~Filter Opens:0", "Drift:0"]], ["EVERY LAYER", null, [`Roll*=${B(LM.divs)}`, "Motion*:.4"]]], ...SEQ_ } };
for (let v = 0; v < NC; v++) etat[v].p = Array(16).fill(0);
NEUVES.friche = {
...COMMUNS, nom: "FRICHE", teinte: "#C8602E", vues: ["GATES", "DRONES", "MOVES", "VOYAGE"], huit: ["Roll", "Grit", "Depth~Depth", "Metal", "Motion", "Space~Space", "Dark", "Level~Layer Level"], mv: {},
ditVues: { GATES: "The sixteen-step gates that cut the eight drones", DRONES: "The eight drones: their level, their notes, mute and solo", MOVES: "What moves on its own in each layer", VOYAGE: "The path from one atmosphere to the next" },
aide: { SOURCE: "the engine of the layer and all its knobs", FILTER: "the filter of the layer, the dirt and the metal of the whole mix", AMP: "how a note rises and fades", FX: "the echo and the reverb of FRICHE, what it takes in and freezes", MOD: "the slow movement of the layer", SEQ: "the gates, the voyage, the notes, GEN" },
fait: {
SuLockV(x, y, w, k) { return VOY.bloque ? VOY.bloque(VOY.i, (t) => repond(k, t)) : ""; },
SuFreeV() { const q = VOY.p[VOY.i]; if (!q) return "No stage plays"; if (!Object.keys(q.k || {}).length) return "It keeps none"; q.k = {}; return "Free"; },
SuNextV() { const q = VOY.p[VOY.i]; if (!q) return "No stage plays"; VOY.p[(VOY.i + 1) % 8] = { ...q, k: { ...q.k } }; return "Copied"; },
},
setup: { sons: [["THIS ATMOSPHERE", null, BANQUE], ["WHAT THE GRAINS READ", null, ["SuWav*~Load A WAV (10 s)>A file window opens", "SuLive*~Back To What Plays>Living capture", "SuFind*~Find A Sound>The search opens"]]] },
ong: ONG_, dessins: { ...DESSINS, porte: porteDessin, sale: saleDessin },
prepare: COMMUNS.prepareB,
seq: (r, vue) => { vifs = []; return vue == "VOYAGE" ? fours() + lames() + voyage(r) : vue == "MOVES" ? houles(r) : vue == "DRONES" ? couches(r) : seize(r); },
barre: (r) => barreB(r, (X, y) => T(X + 14, y + 19, "ROLL", 13, INK) + liste(X + 50, y, 84, 28, G("Roll").o[G("Roll").v], MENU(X + 50, y, 90, G("Roll").o, (i) => (G("Roll").v = i), G("Roll").v), { s: 13, h: "How long a step of the gates lasts, for the whole machine" })),
};
}
