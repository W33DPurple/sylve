// Freehand lanes: visit every crossed column once, in either direction.
const traitColonnes = (index, pose, centre = (i) => i) => {
const met = (p, avant) => {
const i = index(p), a = avant ? avant.i : i, pas = i > a ? 1 : -1;
if (a != i) for (let j = a + pas; j != i; j += pas) {
const u = (centre(j) - centre(a)) / (centre(i) - centre(a));
pose(j, avant.y + (p.y - avant.y) * u, false);
}
pose(i, p.y, !avant);
return { i, y: p.y };
};
return { v0: (p) => met(p), tire: (dy, dx, d, p) => { d.v0 = met(p, d.v0); } };
};
const TON = { r: 0, nom: "C MINOR" };
const LI = {"familles": {"INSERT": ["--"], "MODFX": ["VIBE", "MEMORY"], "CLASSIC": ["DIM 320", "PHASE 90", "DELAY 2", "PHASER"], "DRIVEFX": ["808", "RAT", "LP 101"], "ECHO": ["RE-201", "ECHOREC", "EP-3", "DUB"], "FILTERS": ["FILTER", "DJ FILT", "AUTO WAH", "VOWEL", "COMB", "SMILE", "MURF", "SHERMAN", "FILTER+", "MORPH", "XONE", "DISPERSE", "SWEEPSYN"], "RHYTHM": ["GATE", "PUMP", "REPEAT"], "LO-FI": ["CRUSH", "FOLD", "RING MOD", "SHIFTER", "VINYL", "RADIO", "BODE", "BISCUIT", "EXCITER", "CODEC", "BIT SEQ"], "SPACE": ["JUNO CH", "ENSEMBLE", "3D"], "DYNAMICS": ["COMP", "EQ", "LIMIT", "API 550B", "LA-2A", "2254", "PULTEC", "1176", "670", "DE-ESS", "DYN EQ", "HAMMER", "FLIP DYN"], "DOWNTEMP": ["BOUNCE", "REVERSE", "GROWL"], "VOICE": ["VOCODER"], "ROTARY": ["LESLIE"], "DESIGN": ["MB DRIVE", "SPECTRAL", "KEY RES", "GRAINS", "PANHARM", "MIST", "STRETCH", "TENSION"], "MOTION": ["TREMOLO", "FLANGER", "ADT", "GRISTLE", "FLYBY"], "PITCH": ["PITCH", "DUOSHIFT", "FORMANT", "DIVE"], "MIXTOOLS": ["TRANSNT", "MULTIBND", "WIDTH", "SPLIT", "RES EQ", "SUBWOOF", "CLEANUP"], "TAPE+AMP": ["TAPE", "AMP", "GENLOSS"], "DELAYS": ["SYNC DLY", "GRAINDLY", "REV DLY", "ECHOPHN", "MEMDRIFT", "TARECHO", "VARICLK", "HOSE", "SPECDLY", "LAST BAR", "TRI ECHO"], "FUZZGATE": ["FUZZ", "HARDGATE", "PLL", "CHAINSAW", "UNSTABLE"], "GLITCH": ["SHUFFLE", "GLITCH", "MICROLP", "WEARLOOP", "TIMEBEND", "REEL"], "CLIP": ["CLIP", "BIASTUBE"], "REVERBS": ["EASEL SP", "CONV REV", "PLATE", "224", "GATED", "RAINMAKR", "GRAMPIAN", "SHIMMER", "ERBE", "SPACE ST", "BLACKHL", "NONLIN", "ROOM 250"], "SCREAM": ["SCREAM", "LARSEN"], "GUITAR": ["GTR AMP", "GTR CAB", "GTR GATE"]}, "params": {"INSERT/--": [], "MODFX/VIBE": ["Speed", "Intensity", "Mode", "Volume"], "MODFX/MEMORY": ["Delay", "Feedback", "Blend", "Depth", "Level", "Mode"], "CLASSIC/DIM 320": ["Mode", "Input"], "CLASSIC/PHASE 90": ["Speed", "Logo"], "CLASSIC/DELAY 2": ["Rate", "Intensity", "Echo"], "DRIVEFX/808": ["Drive", "Tone", "Level"], "DRIVEFX/RAT": ["Distortion", "Filter", "Volume"], "DRIVEFX/LP 101": ["Cutoff", "Resonance", "Amount", "Drive", "Mix", "Poles", "Speed"], "ECHO/RE-201": ["Mode", "Rate", "Intensity", "Echo", "Reverb", "Bass", "Treble", "Instrument"], "FILTERS/FILTER": ["Cutoff", "Resonance", "Model", "Env", "Rate", "Depth", "Shape", "Drive"], "FILTERS/DJ FILT": ["Filter", "Resonance", "Slope"], "FILTERS/AUTO WAH": ["Sens", "Freq", "Range", "Resonance", "Mode", "Attack", "Release", "Direction"], "FILTERS/VOWEL": ["Vowel", "Shift", "Resonance", "Rate", "Depth", "Env"], "FILTERS/COMB": ["Freq", "Feedback", "Damp", "Rate", "Depth", "Spread"], "RHYTHM/GATE": ["Pattern", "Rate", "Depth", "Length", "Smooth"], "RHYTHM/PUMP": ["Rate", "Depth", "Release", "Curve", "Offset"], "RHYTHM/REPEAT": ["Grid", "Interval", "Offset", "Gate", "Chance", "Decay", "Pitch"], "LO-FI/CRUSH": ["Bits", "Rate", "Drive", "Tone", "Model"], "LO-FI/FOLD": ["Fold", "Symmetry", "Shape", "Tone", "Level"], "LO-FI/RING MOD": ["Freq", "Fine", "Wave", "Mode", "Spread", "Rate", "Depth"], "LO-FI/SHIFTER": ["Shift", "Range", "Feedback", "Spread"], "LO-FI/VINYL": ["Age", "Wow", "Flutter", "Stop", "Time"], "SPACE/JUNO CH": ["Mode", "Speed", "Width"], "SPACE/ENSEMBLE": ["Speed", "Tremolo", "Width"], "REVERBS/EASEL SP": ["Reverb", "Dwell", "Tone", "Size"], "DYNAMICS/COMP": ["Threshold", "Ratio", "Attack", "Release", "Knee", "Schp", "Makeup"], "DYNAMICS/EQ": ["Low", "Lowfreq", "Mid", "Midfreq", "Width", "High", "Highfreq", "Slope"], "DYNAMICS/LIMIT": ["Drive", "Ceiling", "Release"], "DOWNTEMP/BOUNCE": ["Rate", "Damp", "Pitch", "Tone", "Spread", "Grain", "Sens"], "DOWNTEMP/REVERSE": ["Length", "Fade", "Mode", "Tone", "Feedback"], "DOWNTEMP/GROWL": ["Vowel", "Rate", "Depth", "Drive", "Tone", "Resonance", "Sub"], "VOICE/VOCODER": ["Mod", "Carrier", "Bands", "Formant", "Sibil", "React", "Mode", "Width"], "ROTARY/LESLIE": ["Speed", "Drive", "Distance", "Balance", "Inertia", "Spread", "Tone", "Lowmode"], "REVERBS/CONV REV": ["Space", "Size", "Damp", "Predelay", "Width", "Tone", "Variant", "Lowcut"], "DESIGN/MB DRIVE": ["Lox", "Hix", "Lotype", "Midtype", "Hitype", "Lodrive", "Middrive", "Hidrive"], "DESIGN/SPECTRAL": ["Freeze", "Blur", "Shift", "Thin", "Fade", "Tilt", "Mode", "Layer"], "DESIGN/KEY RES": ["Notes", "Octave", "Decay", "Damp", "Spread", "Tone"], "DESIGN/GRAINS": ["Size", "Density", "Pitch", "Spray", "Hold", "Reverse", "Spread", "Sync"], "MOTION/TREMOLO": ["Rate", "Speed", "Depth", "Shape", "Mode", "Stereo", "Phase", "Smooth"], "MOTION/FLANGER": ["Manual", "Depth", "Feedback", "Rate", "Speed", "Mode", "Stereo", "Tone"], "PITCH/PITCH": ["Mode", "Shift", "Fine", "Interval", "Formant", "Speed", "Blend", "Algo"], "MIXTOOLS/TRANSNT": ["Attack", "Sustain", "Speed", "Output", "Clip"], "MIXTOOLS/MULTIBND": ["Depth", "Time", "Style", "Lox", "Hix", "Low", "Mid", "High"], "MIXTOOLS/WIDTH": ["Width", "Haas", "Side", "Mono", "Decor"], "TAPE+AMP/TAPE": ["Drive", "Tone", "Bump", "Wow", "Flutter", "Hiss", "Speed", "Bias"], "TAPE+AMP/AMP": ["Model", "Gain", "Bass", "Mid", "Treble", "Presence", "Cab", "Level"], "DELAYS/SYNC DLY": ["Time", "Feedback", "Lowcut", "Highcut", "Wow", "Pingpong", "Mode", "Echo"], "DELAYS/GRAINDLY": ["Time", "Size", "Density", "Pitch", "Spray", "Reverse", "Feedback", "Level"], "FUZZGATE/FUZZ": ["Model", "Fuzz", "Tone", "Bias", "Level"], "FUZZGATE/HARDGATE": ["Thresh", "Range", "Attack", "Hold", "Release", "Schp"], "GLITCH/SHUFFLE": ["Grid", "Chance", "Reverse", "Pitch", "Memory", "Gate", "Lock"], "CLIP/CLIP": ["Type", "Drive", "Tone", "Level", "Tight"], "FILTERS/SMILE": ["Freq", "Q", "Radiate", "Out", "Spread"], "FILTERS/MURF": ["Pattern", "Rate", "Env", "Res", "Shift", "Spread"], "LO-FI/RADIO": ["Freq", "Noise", "Grit", "Band"], "LO-FI/BODE": ["Shift", "Range", "Side", "Feedback", "Delay"], "GLITCH/GLITCH": ["Rate", "Bend", "Break", "Corrupt"], "REVERBS/PLATE": ["Plate", "Decay", "Tone", "Predelay", "Amount", "Bass", "Diffuse", "Mod"], "REVERBS/224": ["Program", "Decay", "Tone", "Predelay", "Amount", "Bass", "Diffuse", "Mod"], "REVERBS/GATED": ["Type", "Size", "Hold", "Release", "Thresh", "Tone", "Amount", "Predelay"], "REVERBS/RAINMAKR": ["Type", "Sync", "Feedback", "Tone", "Pitch", "Combfb", "Combsize", "Amount"], "REVERBS/GRAMPIAN": ["Drive", "Reverb", "Tone", "Size", "Dry"], "ECHO/ECHOREC": ["Time", "Heads", "Swell", "Tone", "Wow", "Amount", "Sync"], "DYNAMICS/API 550B": ["Low", "Lowfreq", "Lomid", "Lomidfreq", "Himid", "Himidfreq", "High", "Highfreq"], "DYNAMICS/LA-2A": ["Peakred", "Gain", "Mode", "Emphasis"], "DYNAMICS/2254": ["Thresh", "Ratio", "Recover", "Makeup", "Limit", "Limiter"], "SCREAM/SCREAM": ["Cutoff", "Resonance", "Drive", "Mode", "Env"], "SCREAM/LARSEN": ["Feed", "Pitch", "Mode", "Tone", "Drive", "Spread"], "CLASSIC/PHASER": ["Stages", "Rate", "Sync", "Depth", "Manual", "Color", "Spread"], "DYNAMICS/PULTEC": ["Lowfreq", "Lowboost", "Lowatten", "Highfreq", "Highboost", "Bandwidth", "Highatten", "Attensel"], "DYNAMICS/1176": ["Input", "Output", "Attack", "Release", "Ratio"], "DYNAMICS/670": ["Input", "Thresh", "Time", "Mode", "Output"], "REVERBS/SHIMMER": ["Decay", "Shimmer", "Interval", "Tone", "Amount", "Predelay", "Mod", "Space"], "ECHO/EP-3": ["Delay", "Repeats", "Echo", "Preamp", "Wow", "Age", "Sync"], "ECHO/DUB": ["Time", "Feedback", "Filter", "Reso", "Drive", "Wobble", "Ping", "Amount"], "MOTION/ADT": ["Delay", "Wobble", "Speed", "Spread", "Tone", "Blend"], "FILTERS/SHERMAN": ["Freq", "Space", "Reso", "Drive", "Env", "Type", "Route", "Lfo"], "LO-FI/BISCUIT": ["Bits", "Mode", "Rate", "Drive", "Cutoff", "Reso", "Filter", "Env"], "DESIGN/PANHARM": ["Voices", "Slice", "Glide", "Freeze", "Octave", "Wave", "Focus", "Feedback"], "GUITAR/GTR AMP": ["Char", "Gain", "Bass", "Mid", "Treble", "Volume", "Cab", "Gate"], "GUITAR/GTR CAB": ["Cab", "Mic", "Axis", "Room", "Level", "Lowcut", "Highcut"], "GUITAR/GTR GATE": ["Thresh", "Release", "Range"], "DYNAMICS/DE-ESS": ["Freq", "Thresh", "Range", "Listen"], "FILTERS/FILTER+": ["Cutoff", "Resonance", "Model", "Mode", "Env", "Rate", "Depth", "Drive"], "FILTERS/MORPH": ["Cutoff", "Resonance", "Morph", "Slope", "Env", "Rate", "Depth", "Drive"], "MIXTOOLS/SPLIT": ["Attack", "Body", "Speed", "Focus", "Tone", "Punch", "Listen", "Partfx"], "DYNAMICS/DYN EQ": ["Freq", "Q", "Thresh", "Range", "Speed", "Listen"], "LO-FI/EXCITER": ["Freq", "Amount", "Drive", "Char"], "DELAYS/REV DLY": ["Time", "Feedback", "Tone", "Blend"], "REVERBS/ERBE": ["Size", "Decay", "Absorb", "Depth", "Amount", "Predly", "Speed", "Reverse"], "REVERBS/SPACE ST": ["Program", "Decay", "Echo", "Motion", "Amount", "Low", "High", "Loop"], "FILTERS/XONE": ["Freq", "Reso", "Type", "Lfo", "Rate"], "DESIGN/MIST": ["Density", "Size", "Pitch", "Pos", "Shape", "Feedback", "Space", "Freeze"], "REVERBS/BLACKHL": ["Gravity", "Size", "Feedback", "Motion", "Amount", "Predly", "Low", "High"], "GLITCH/MICROLP": ["Effect", "Activity", "Repeats", "Time", "Filter", "Shape", "Space", "Hold"], "TAPE+AMP/GENLOSS": ["Model", "Wow", "Flutter", "Satur", "Failure", "Noise", "Spread", "Stop"], "DELAYS/ECHOPHN": ["Time", "Pitch", "Feedback", "Heads", "Tone", "Freeze"], "DESIGN/STRETCH": ["Speed", "Every", "Pitch", "Size", "Algo", "Quality", "Spread", "Freeze"], "GLITCH/WEARLOOP": ["Length", "Keep", "Wear", "Trick", "Amount", "Tone", "Level", "Hold"], "DELAYS/MEMDRIFT": ["Time", "Memory", "Drift", "Cross", "Yield", "Tone", "Level", "Hold"], "DELAYS/TARECHO": ["Time", "Decay", "Taps", "Growl", "Grit", "Filter", "Reso", "Level"], "PITCH/DUOSHIFT": ["Pitchl", "Pitchr", "Time", "Tilt", "Feedback", "Cross", "Tone", "Level"], "CLIP/BIASTUBE": ["Drive", "Bias", "Type", "Choke", "Boost", "Tone", "Level"], "REVERBS/NONLIN": ["Time", "Shape", "Density", "Tone", "Amount", "Predly", "Image", "Lowcut"], "REVERBS/ROOM 250": ["Decay", "Low", "High", "Motion", "Amount", "Predly", "Diffuse", "Tone"], "MOTION/GRISTLE": ["Speed", "Depth", "Bias", "Wave", "Mode", "Grit", "Sync", "Spread"], "MIXTOOLS/RES EQ": ["Low", "B115", "B218", "B411", "B777", "B1500", "High", "Feed"], "LO-FI/CODEC": ["Loss", "Speed", "Mode", "Band", "Drops", "Fill", "Space"], "FUZZGATE/PLL": ["Up", "Down", "Glide", "Chirp", "Fuzz", "Downlvl", "Tone"], "FUZZGATE/CHAINSAW": ["Gain", "Low", "High", "Tight", "Gnash", "Level"], "FUZZGATE/UNSTABLE": ["Gate", "Comp", "Drive", "Stab", "Level", "Key"], "DELAYS/VARICLK": ["Time", "Repeats", "Clock", "Sweep", "Rate", "Shape", "Hold", "Level"], "DELAYS/HOSE": ["Length", "Second", "Echoes", "Ends", "Bore", "Mouth", "Level"], "DYNAMICS/HAMMER": ["Input", "Attack", "Release", "Ratio", "Color", "Detect", "Output"], "MIXTOOLS/SUBWOOF": ["Sublo", "Subhi", "Drive", "Boost", "Keep", "Range"], "FILTERS/DISPERSE": ["Freq", "Amount", "Pinch", "Move", "Spread", "Feed"], "DELAYS/SPECDLY": ["Time", "Shape", "Spread", "Repeats", "Tone", "Level"], "MOTION/FLYBY": ["Every", "Speed", "Near", "Ground", "Air", "Swell", "Way"], "GLITCH/TIMEBEND": ["Curve", "Length", "Depth", "Every", "Chance", "Smooth"], "PITCH/FORMANT": ["Shift", "Width", "Whisper", "Move", "Amount"], "DYNAMICS/FLIP DYN": ["Func", "Cross", "Attack", "Release", "Lift", "Cut", "Bass", "Level"], "DELAYS/LAST BAR": ["Length", "Wait", "Keep", "Yield", "Tone", "Level", "Hold"], "DESIGN/TENSION": ["Tension", "Rate", "Thin", "Room", "Keep"], "GLITCH/REEL": ["Speed", "Snap", "Weight", "Wander", "Smooth", "Note"], "FILTERS/SWEEPSYN": ["Voice", "Blend", "Attack", "Start", "Stop", "Rate", "Reso", "Trig"], "DELAYS/TRI ECHO": ["Time", "Chord", "Walk", "Repeats", "Spiral", "Swell", "Spread", "Level"], "PITCH/DIVE": ["To", "Pedal", "Ride", "Back", "Every", "Way", "Dry"], "LO-FI/BIT SEQ": ["Line", "Step", "Length", "Clock", "Range", "Bits", "Glide", "Sing"], "SPACE/3D": ["Turn", "Height", "Far", "Rate", "Path", "Size", "Room", "Bass"], "MIXTOOLS/CLEANUP": ["Hiss", "Sens", "Learn", "Tail", "Hum", "Clicks", "Listen"]}, "drive": ["SOFT", "HARD", "RECTIFY", "DIGITAL", "SHAPER", "FUZZ", "FOLD", "TUBE", "STACK"], "roulements": ["FLAT", "FADE", "SWELL", "ACCEL", "RIT", "BUILD", "BALL", "DRAG", "FLAM"], "vitesse": ["1/4 TIME", "1/2 TIME", "DOTTED", "1/2 TRIP", "NORMAL", "TRIPLET", "DOUBLE", "QUAD"], "arp": ["Up", "Down", "UpDown", "Random", "Played", "Chord"], "arpVitesse": ["1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T"], "condRacine": ["ALWAYS", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "FILL", "!FILL", "FIRST", "!FIRST", "PRE", "!PRE", "1:5", "2:5", "3:5", "4:5", "5:5", "1:6", "2:6", "3:6", "4:6", "5:6", "6:6", "1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8", "LAST"], "stylesRacine": ["ROLLING", "ACID", "OFFBEAT", "DUB", "FUNK", "TECHNO", "REESE", "TRAP", "FREE", "GALLOP", "RUMBLE", "ELECTRO", "WALKING", "DISCO", "DNB", "GARAGE", "PSYFULL", "DARKPSY", "MINIMAL", "DUBSTEP", "REGGAE", "SYNTH", "HOUSE", "BREAKS", "AMAPIANO", "AFROHOUS", "GQOM", "BOUNCE", "UKFUNKY", "BAILE", "JERSEY", "KWAITO", "HARDSTYL", "DRILL", "PHONK", "HITECH", "GOA", "PSYCHILL", "DOWNTMPO", "EBM", "TEKNO", "HARDTEK", "HARDCORE", "HARDTECH", "TRIBACID", "KICKBASS", "FOREST", "AMBIENT", "MENTAL", "ACIDCORE", "BOOMBAP", "SWING", "TRANCE", "CLASSIC", "LATIN"], "mutRacine": ["MUTATE", "NOTES", "RHYTHM", "ACC/SLIDE", "FILL", "OCTAVES"], "tables": ["BASIC", "FORMANT", "GROWL", "TALK", "SYNC", "FOLD", "FM", "COMB"], "lfoRacine": ["CUTOFF", "PITCH", "PWM/TONE", "DRIVE", "LEVEL"], "lfo2Racine": ["none", "CUTOFF", "PITCH", "PWM/TONE", "DRIVE", "LEVEL", "RESO", "SUB", "A<>B", "FOLD"], "rollRacine": ["1/4", "1/4t", "1/8", "1/8t", "1/16", "1/16t", "1/32", "1/32t"], "xmodRapports": ["x1/4", "x1/2", "x1", "x3/2", "x2", "x3", "x4", "x5", "x7"], "bendForme": ["FIXED", "GLIDE", "RETURN"], "bendTemps": ["1/16", "1/8", "1/4", "3/8", "1/2", "3/4", "1 step"], "stylesForet": ["PSY", "PSYCHILL", "TECHNO", "HOUSE", "DNB", "BREAKS", "DUB", "ORIENT", "TRAP", "AFRO", "GARAGE", "DUBSTEP", "REGGAETN", "BOOMBAP", "LATIN", "FUNK", "TEKNO", "HARDTEK", "HARDTECH", "HARDCORE", "GOA", "FULL-ON", "DARKPSY", "HI-TECH", "AMBIENT", "DOWNTMPO", "TRIBE", "FOREST", "INDUS", "MENTAL", "ACIDCORE", "FREE", "MINIMAL", "DISCO", "JAZZ", "SWING", "DUBTECH", "TRANCE", "CLASSIC", "ELECTRO", "HARDSTYL", "DRILL", "AMAPIANO", "GQOM", "BAILE", "JERSEY", "UKFUNKY", "KWAITO", "BOUNCE", "AFROHOUS", "PHONK", "EBM", "REGGAE"], "filtresForet": ["OFF", "LP 12", "HP 12", "BP", "LP 24", "HP 24", "MS-20", "SEM", "NOTCH", "LADDER", "303", "POLIVOKS", "WASP", "COMB", "VOWEL", "JUPITER", "PROPHET", "POLYSIX", "ODYSSEY", "LOPASS G", "FORMANT", "BANDPASS", "BELGRAD", "SCREAM", "SYNTHI", "MORPH", "COMB-"], "stylesCanopee": ["PSYCHILL", "FOREST", "DUB", "AMBIENT", "TRANCE", "GOA", "DOWNTMPO", "PROG", "TRIBE", "TEKNO", "HARDTEK", "HRDTECHN", "HARDCORE", "FULL-ON", "DARKPSY", "HI-TECH", "MENTAL", "ACIDCORE", "TECHNO", "FREE", "HOUSE", "FUNK", "DISCO", "JAZZ", "SWING", "LOFI", "CLASSIC", "WORLD", "AFRO", "DNB", "BREAKS"], "mutCanopee": ["ALL", "CHORDS", "RHYTHM", "VOICING", "FILL"], "morphCanopee": ["jump", "1/4 bar", "1/2 bar", "1 bar", "2 bars", "4 bars", "8 bars"], "echoCanopee": ["1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "3/4", "1/1"], "famillesRacine": ["SUB 808", "ACID", "MOOG", "REESE", "FM", "TAURUS", "PLONK", "MANGROVE", "SAW", "SQUARE", "TRI", "SYNC", "SUPERSAW", "PPG", "SINE", "BASIC", "CZ PD", "EASEL", "X-MOD", "MS-20", "SEM", "ODYSSEY", "PRO-ONE", "SH-101", "MONOPOLY", "2600", "BASIMIL", "SUBHARM", "DPO", "NEURO", "BASS GTR", "VIRUS", "WASP", "KICKBASS", "PULSAR", "POLIVOKS", "KOBOL", "XPANDER", "MORSING", "ONDE", "SYRINX", "TX81Z", "SID", "OSCAR", "DEVIL", "MONOMACH", "MOTHER32", "SUB 37", "MBRUTE", "MACRO", "LOQUEL", "MANIS", "CURSUS", "TRAVELER", "CS-30", "BUZZER", "FM DAC", "RASP", "CHAIN", "1 BIT", "TB-303"], "filtresRacine": ["303", "LADDER", "MS-20", "POLIVOKS", "SEM", "WASP", "JUPITER", "PROPHET", "POLYSIX", "ODYSSEY", "LOPASS G", "FORMANT", "HP 24", "BANDPASS", "BELGRAD", "SCREAM", "SYNTHI", "LP 12", "LP 24", "HP 12", "BP 12", "NOTCH", "COMB+", "COMB-", "VOWEL", "MORPH"], "suitAccords": ["OFF", "ROOT", "TONES", "PEDAL", "STYLE"], "condCanopee": ["always", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "first", "!first", "1:5", "2:5", "3:5", "4:5", "5:5", "1:6", "2:6", "3:6", "4:6", "5:6", "6:6", "1:7", "2:7", "3:7", "4:7", "5:7", "6:7", "7:7", "1:8", "2:8", "3:8", "4:8", "5:8", "6:8", "7:8", "8:8", "fill", "!fill", "pre", "!pre", "last"], "tons": {"SUB 808": ["Click", "Satur"], "ACID": ["Wave", "Tuning"], "MOOG": ["Detune", "Osc 3"], "REESE": ["Detune", "Mix"], "FM": ["Ratio", "Index"], "TAURUS": ["Beat", "Osc Mix"], "PLONK": ["Position", "Stiff"], "MANGROVE": ["Formant", "Barrel"], "SAW": ["Detune", "Osc 2"], "SQUARE": ["Width", "Sub Sqr"], "TRI": ["Fold", "Sine"], "SYNC": ["Sync", "Osc B"], "SUPERSAW": ["Detune", "Sub Saw"], "PPG": ["Wave", "Table"], "SINE": ["Harm 2", "Oct Up"], "BASIC": ["Wave", "Osc 2"], "CZ PD": ["DCW", "Wave"], "EASEL": ["Timbre", "FM Index"], "X-MOD": ["X-Mod", "Ratio"], "MS-20": ["Wave", "VCO 2"], "SEM": ["Width", "Osc 2"], "ODYSSEY": ["Sync", "Osc Mix"], "PRO-ONE": ["Width", "Osc B"], "SH-101": ["Wave", "Sub"], "MONOPOLY": ["Detune", "Wave"], "2600": ["Detune", "VCO 3"], "BASIMIL": ["Harm", "Morph"], "SUBHARM": ["Sub 1", "Sub 2"], "DPO": ["Fold", "FM B>A"], "NEURO": ["Position", "Table"], "BASS GTR": ["Position", "Pickup"], "VIRUS": ["Shape", "Osc 2"], "WASP": ["Pitch 2", "Osc 2"], "KICKBASS": ["Punch", "Rumble"], "PULSAR": ["Formant", "Duty"], "POLIVOKS": ["Wave 1", "Gen 2"], "KOBOL": ["Wave", "VCO 2"], "XPANDER": ["Width", "VCO 2"], "MORSING": ["Mouth", "Twang"], "ONDE": ["Pos", "Warp"], "SYRINX": ["Peaks", "VCO 2"], "TX81Z": ["Ratio", "Index"], "SID": ["Width", "Voices"], "OSCAR": ["Wave", "Osc 2"], "DEVIL": ["Wave", "Tuning"], "MONOMACH": ["Timbre", "Mod"], "MOTHER32": ["Wave", "Noise"], "SUB 37": ["Wave", "Osc 2"], "MBRUTE": ["Metal", "UltraSaw"], "MACRO": ["Timbre", "Morph"], "LOQUEL": ["Damp", "Morph"], "MANIS": ["Smash", "Saw Mod"], "CURSUS": ["Center", "Width"], "TRAVELER": ["Wave", "Osc 2"], "CS-30": ["Wave", "Osc 2"], "BUZZER": ["Gate", "Sync"], "FM DAC": ["Index", "DAC"], "RASP": ["Beat", "Chan 2"], "CHAIN": ["Drive", "Blend"], "1 BIT": ["Width", "Phaser"], "TB-303": ["Wave", "Tuning"]}, "natifs": {"SUB 808": [["Tone", null, 0.5], ["Sat Gain", null, 0.429]], "ACID": [["Volume", null, 0.75], ["Slow", ["OFF", "RISE", "CLOSE", "RISE VCA", "CLS VCA"], 0], ["Rise", null, 0.66], ["Fall", null, 0.58], ["Curve", null, 0.5], ["Acc Dec", null, 0.376]], "MOOG": [["Osc1 Wav", ["TRI", "SHARK", "SAW", "SQUARE", "WIDE", "NARROW"], 2], ["Osc2 Wav", ["TRI", "SHARK", "SAW", "SQUARE", "WIDE", "NARROW"], 2], ["Osc3 Wav", ["TRI", "SHARK", "SAW", "SQUARE", "WIDE", "NARROW"], 3], ["Osc3 Rng", ["LO", "32'", "16'", "8'", "4'", "2'"], 2], ["Osc3 Frq", null, 0.5], ["Noise", null, 0.0]], "REESE": [], "FM": [["Mod Det", null, 0.5], ["Car Crs", null, 0.143], ["Mod Fine", null, 0.0], ["Vel Sens", null, 0.429], ["Car Rel", null, 0.455]], "TAURUS": [["Osc B", null, 0.5], ["Range", ["LO", "MED", "HI"], 0], ["Pedal", null, 0.5], ["Loudness", null, 1.0], ["Tune", null, 0.5], ["Minitaur", ["OFF", "SAW SQR", "SQR SAW", "SQR SQR", "SYNC", "SYNC SQR"], 0]], "PLONK": [["Object", ["STRING", "BEAM", "MARIMBA", "DRUM", "MEMBRANE", "PLATE"], 0], ["R Tone", null, 0.315], ["Inharm", null, 0.504], ["Noise", null, 0.0], ["Low Cut", null, 0.0], ["P.Env", null, 0.504]], "MANGROVE": [["Air", null, 0.62], ["Air Amt", null, 0.0], ["Constant", ["WAVE", "FORMANT"], 0]], "SAW": [["Det Max", null, 0.5]], "SQUARE": [["PW Max", null, 0.918]], "TRI": [["Sine Lvl", null, 0.8]], "SYNC": [["Sync Oct", null, 0.6]], "SUPERSAW": [["SS Mix", null, 0.787]], "PPG": [], "SINE": [], "BASIC": [["Detune", null, 0.267]], "CZ PD": [], "EASEL": [["Mod Rat", null, 0.143]], "X-MOD": [], "MS-20": [["VCO2 Det", null, 0.153]], "SEM": [["Osc2 Det", null, 0.137]], "ODYSSEY": [["Sync Oct", null, 0.5]], "PRO-ONE": [["B Octave", ["-2", "-1", "0"], 1]], "SH-101": [["Noise", null, 0.0], ["Sub Mode", ["1 OCT", "2 OCT", "2 PULSE"], 0], ["Range", ["16'", "8'", "4'", "2'"], 1]], "MONOPOLY": [["Spread", null, 0.24]], "2600": [["VCO2 Lvl", null, 0.7], ["Det Max", null, 0.2]], "BASIMIL": [["Spread", null, 0.0], ["Fold", null, 0.0], ["Mode", ["SKIN", "LIQUID", "METAL"], 0]], "SUBHARM": [["VCO Lvl", null, 0.6], ["Sub Lvl", null, 0.5], ["Wave", ["SQUARE", "PWM", "SAW"], 2]], "DPO": [["Shape", null, 0.5], ["B Fine", null, 0.5], ["Angle", null, 0.5]], "NEURO": [["Env>Pos", null, 0.5], ["Cut>Pos", null, 0.35], ["Warp", null, 0.0], ["Dist Mid", null, 0.45], ["Dist Hi", null, 0.3], ["Lo Split", null, 0.265]], "BASS GTR": [["Body", ["ELEC", "UPRIGHT"], 0], ["Play", ["FINGER", "PICK", "SLAP"], 0], ["Fret", ["FRETTED", "FRETLESS"], 0], ["Mute", null, 0.0], ["Noise", null, 0.4], ["Bright", null, 0.5]], "VIRUS": [["Semi 2", null, 0.5], ["Detune", null, 0.15], ["Sync", ["OFF", "ON"], 0], ["FM Amt", null, 0.0], ["Punch", null, 0.3], ["Wave", ["SINE", "TRI", "ORGAN", "HOLLOW", "FORMANT", "FIFTH", "GLASS", "SOFT"], 1]], "WASP": [["Wave 1", ["SAW", "PULSE"], 1], ["Wave 2", ["SAW", "SQUARE", "OFF"], 1], ["Width", null, 0.3], ["Foot 2", ["16'", "8'", "4'"], 1], ["Noise", null, 0.0], ["Tuning", ["WASP", "EQUAL"], 0]], "KICKBASS": [["Drive", null, 0.5], ["Sweep", null, 0.243], ["Click", null, 0.4], ["Room", null, 0.5], ["Rmb Cut", null, 0.353], ["Fall", null, 0.0]], "PULSAR": [["Mode", ["PULSAR", "VOSIM"], 0], ["Formant", ["TRACK", "FIXED"], 0], ["Window", ["HANN", "GAUSS", "EXPO", "RECT"], 0], ["Mask", null, 0.0], ["Decay", null, 0.4], ["Env>Fmt", null, 0.5]], "POLIVOKS": [["Wave 2", ["TRI", "SAW", "SQUARE", "PULSE 1", "PULSE 2"], 1], ["Foot 2", ["32'", "16'", "8'", "4'", "2'"], 2], ["Tune 2", null, 0.55], ["X-Mod", null, 0.0], ["Noise", null, 0.0], ["Mix Lvl", null, 0.5]], "KOBOL": [["Wave 2", null, 0.5], ["Semi 2", null, 0.5], ["Detune", null, 0.3], ["Sync", ["OFF", "ON"], 0], ["Env>Wave", null, 0.35], ["Noise", null, 0.0]], "XPANDER": [["Mode", ["LP 1", "LP 2", "LP 3", "LP 4", "HP 1", "HP 2", "HP 3", "BP 2", "BP 4", "NOTCH", "PHASE", "HP2+LP1", "HP3+LP1", "NOT+LP1", "PHS+LP1"], 3], ["Wave 1", ["SAW", "PULSE", "TRI", "SAW+PLS", "SAW+TRI", "TRI+PLS", "ALL"], 0], ["Wave 2", ["SAW", "PULSE", "TRI", "SAW+PLS", "SAW+TRI", "TRI+PLS", "ALL", "NOISE"], 0], ["Detune", null, 0.25], ["Sync", ["OFF", "ON"], 0], ["FM", null, 0.0]], "MORSING": [["Sweep", null, 0.263], ["Wah", null, 0.0], ["Q", null, 0.45], ["Reed", null, 0.6], ["Breath", null, 0.15], ["Decay", null, 0.324]], "ONDE": [["Osc 1", null, 0.8], ["Osc 2", null, 0.0], ["Osc 3", null, 0.0], ["Sub", null, 0.0], ["Noise", null, 0.0], ["MixFold", null, 0.0]], "SYRINX": [["Wire", ["A SERIE", "B PARAL", "C RING", "D SPLIT"], 1], ["Peak Gap", null, 0.5], ["Peak Q", null, 0.5], ["Wave", ["TRI", "SAW", "SQUARE", "PULSE", "SYN SAW", "SYN PLS"], 1], ["Detune", null, 0.25], ["Ring/Noi", null, 0.625]], "TX81Z": [["Algo", ["1", "2", "3", "4", "5", "6", "7", "8"], 4], ["Wave C", ["W1", "W2", "W3", "W4", "W5", "W6", "W7", "W8"], 0], ["Wave M", ["W1", "W2", "W3", "W4", "W5", "W6", "W7", "W8"], 0], ["Feedbk", null, 0.35], ["Ratio 3", ["0.5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15"], 1], ["Env>Idx", null, 0.6]], "SID": [["Wave", ["SAW", "TRI", "PULSE", "NOISE", "SAW+PLS", "TRI+SAW"], 2], ["Mod", ["OFF", "SYNC", "RING", "SYN+RNG"], 0], ["Voice 3", null, 0.25], ["Filter", ["LP", "BP", "HP", "NOTCH"], 0], ["Arp", ["OFF", "OCT", "FIFTH", "MAJOR", "MINOR", "SUS", "2 OCT"], 0], ["Grit", null, 0.3]], "OSCAR": [["Mode", ["LP", "BP", "HP"], 0], ["Separat", null, 0.15], ["Overdrv", null, 0.25], ["Duo", null, 0.5], ["Detune", null, 0.3], ["PWM", null, 0.0]], "DEVIL": [["Overdrv", null, 0.35], ["Sweep", ["NORMAL", "FAST", "SLOW", "OFF"], 0], ["Acc Dec", null, 0.41], ["Muffler", ["OFF", "SOFT", "HARD"], 0], ["HiReso", ["OFF", "ON"], 0], ["Filt FM", null, 0.0]], "MONOMACH": [["Model", ["SW SAW", "SW PULSE", "SW ENS", "SID", "DP WAVE", "DP DDRW", "DP DENS", "FM STAT", "FM PAR", "FM DYN", "VO-6"], 0], ["Width", null, 0.3], ["Extra", null, 0.3], ["Motion", null, 0.15], ["Bits", null, 0.0]], "MOTHER32": [["VCF", ["LP", "HP"], 0], ["Width", null, 0.2], ["LFO Rate", null, 0.35], ["LFO>Frq", null, 0.5], ["LFO>PW", null, 0.65], ["Feedbk", null, 0.0]], "SUB 37": [["MultiDrv", null, 0.25], ["Slope", ["6 DB", "12 DB", "18 DB", "24 DB"], 3], ["Osc2 Frq", null, 0.505], ["Sync", ["OFF", "ON"], 0], ["Sub", null, 0.35], ["Feedbk", null, 0.0]], "MBRUTE": [["Mode", ["LP", "BP", "HP", "NOTCH"], 0], ["Brute", null, 0.15], ["Mix", null, 0.5], ["Overtone", null, 0.4], ["Sub>5th", null, 0.0], ["Width", null, 0.2]], "MACRO": [["Model", ["WSHAPE", "HARMO", "CHORD", "SWARM", "NOISE", "PARTICL", "TERRAIN", "CHIP", "PHASE", "ARP"], 0], ["Harmo", null, 0.4], ["Aux", null, 0.0], ["Env>Tim", null, 0.625], ["Env>Mor", null, 0.5]], "LOQUEL": [["Algo", ["VO", "SS", "PM"], 0], ["Pitch A", null, 0.6], ["Mod", null, 0.2], ["Fold", null, 0.1], ["Sync", ["FREE", "A", "B"], 0], ["Env>Dmp", null, 0.6]], "MANIS": [["Mode", ["S", "L", "M"], 0], ["Profund", null, 0.3], ["Bash", null, 0.5], ["Decay", null, 1.0], ["LPF", null, 1.0]], "CURSUS": [["Set", ["FOURIER", "DAUBECH", "WALSH"], 0], ["Struct", null, 0.5], ["Tilt", null, 0.35], ["Edge", null, 0.3], ["Fold", null, 0.0], ["Env>Cen", null, 0.6]], "TRAVELER": [["HiPass", null, 0.35], ["Osc2 Frq", null, 0.5], ["Ring", null, 0.0], ["Noise", null, 0.0], ["Bend", null, 0.0], ["Speed", null, 0.35]], "CS-30": [["Route", ["PAR", "SPLIT", "SERIES"], 1], ["Mode 1", ["LP", "BP", "HP"], 0], ["Mode 2", ["LP", "BP", "HP"], 1], ["Gap", null, 0.8], ["Env 2", null, 0.15], ["Ring", null, 0.0]], "BUZZER": [["Shape", ["DOWN", "TRI", "UP"], 0], ["Square", ["-12", "0", "+7", "+12", "+19", "+24"], 1], ["Beat", null, 0.3], ["PWM", null, 0.0], ["Env>Syn", null, 0.5], ["Noise", null, 0.0]], "FM DAC": [["Algo", ["1", "2", "3", "4", "5", "6", "7", "8"], 2], ["Ratio", ["1 1 1", "2 1 1", "1 2 1", "3 1 2", "4 1 1", "5 1 3", "1 3 7", "7 1 2", "8 1 4", "3 2 3", "14 1 1", "9 2 5"], 0], ["Feedbk", null, 0.55], ["Mod Dec", null, 0.7], ["SSG", ["OFF", "DOWN", "TRI", "UP"], 0], ["Env>Idx", null, 0.6]], "RASP": [["Shape", ["PURE", "POLY 4", "POLY 5", "4+5", "17+5", "NOISE", "PERIOD"], 1], ["Cycle", ["15", "5", "3"], 0], ["HiPass", ["OFF", "1:1", "1:2", "3:4", "3:2", "2:1"], 1], ["Interval", ["-12", "UNI", "+5", "+7", "+12", "+19"], 1], ["Crush", null, 0.3], ["Env>Pha", null, 0.65]], "CHAIN": [["Algo", ["SHAPER", "SHAPE 2", "WRAP", "SAW SHP", "SAW DST", "SHP MOD", "PWM DST", "RES SHP"], 4], ["Source", ["SINE", "TRI", "SAW", "PULSE", "ORGAN", "REED"], 2], ["Damp", null, 0.25], ["Ratio", ["1/2", "1", "2", "3", "4", "5", "7", "9"], 1], ["Offset", null, 0.1], ["Env>Drv", null, 0.65]], "1 BIT": [["Mode", ["PIN", "XOR", "TURN"], 0], ["Chord", ["UNI", "OCT", "5TH", "SUS", "MIN", "MAJ", "MIN7"], 1], ["Sweep", null, 0.4], ["Detune", null, 0.3], ["Speaker", null, 0.0], ["Env>Wid", null, 0.6]], "TB-303": [["Model", ["REAL", "LONG", "DEEP", "WILD"], 0], ["Volume", null, 0.75], ["Slow", ["OFF", "RISE", "CLOSE", "RISE VCA", "CLS VCA"], 0], ["Rise", null, 0.66], ["Fall", null, 0.58], ["Acc Dec", null, 0.376]]}, "kits": {"FOREST PSY": ["FOREST", "MIXTE", "NIGHT", "TRANCE", "TRIBAL", "GLITCH", "MICRO"], "PSY CHILL": ["PSYCHILL", "DUB", "AMBIENT", "WORLD", "BAZAAR", "DOWNTMPO", "DRUMSYN"], "ACOUSTIC": ["HANDPAN", "RITUEL", "ORIENT", "ORGANIC", "ACOUSTIC", "LATIN", "ORCHSTRA"], "TECHNO": ["TECHNO", "MINIMAL", "DUBTECH", "ACID", "HARDTECH", "HARDSTYL", "FREETEK"], "HOUSE": ["HOUSE", "AFRO", "DISCO", "GARAGE", "BATUCADA", "MENTAL", "ACIDCORE"], "BREAKS/DNB": ["BREAKS", "DNB", "JUNGLE", "ELECTRO", "DFAM", "INIT", "DUBSTEP"], "HIPHOP/LOFI": ["BOOMBAP", "LOFI", "TRAP", "DEMBOW", "JAZZ", "TURNTBL", "SIMMONS"], "HARD/PSY": ["TRIBE", "GABBER", "RUMBLE", "FULLON", "DARKPSY", "HITECH", "INDUS"], "MACHINES": ["VERMONA", "MINIPOPS", "ER-1", "DR-110", "PULSAR23", "KPR-77", "TECHSTAR"], "MACHINES 2": ["MACHDRUM", "RYTM", "NORDDRUM", "VOLCA K", "VOLCA B", "XBASE", "PERKONS"], "WORLD": ["INDIA", "AFRICA", "DESERT", "CAPOEIRA", "CARIBE", "TAIKO", "BRUSHES"], "MACHINES 3": ["DMX", "PLUMBUTT", "HARDCORE", "DISCO BX", "LARSEN", "GATED", "SWARM"], "MACHINES 4": ["TUBES", "BENT", "MOUTH", "VACTROL", "MESH", "MOTORS", "PHONE"], "MATTER": ["WATER", "GLASS", "PAPER", "WIRES", "RADIO", "FAUNA", "PALMAS"], "MATTER/707": ["PREPARED", "SCRAP", "TR-707"]}, "sonsUsine": {"racine": ["Pure Sub", "Trap 808", "808 Dist", "HeldSub", "Dembow", "Dub Sub", "OneDrop", "Deep Sin", "MoogFunk", "Fat Moog", "Disco", "Motown", "Saw Bass", "PWM 101", "Square", "Hollow", "Acid 303", "Acid Sqk", "AcidSlow", "Acid Sq", "PsyRoll", "PsyTight", "Goa", "TechRmbl", "FM Bass", "Rubber", "DX Slap", "Electro", "DeepHous", "Minimal", "PPG Bass", "SyncBass", "Reese", "Neuro", "Dubstep", "Wobble", "Garage", "Growl", "Dist Saw", "Fuzz Sq", "Upright", "Fingered", "Picked", "Wood", "SynthPop", "Trance", "Organ", "Donk", "CZ Bass", "CZ Reso", "West", "Bongo", "X-Growl", "JP Pro", "Talker", "Hi Pass", "MS-20 Sq", "SEM Bass", "OdySync", "ProOne", "101 Sub", "MonoPoly", "2600 Fat", "MonoStck", "BIA Kick", "BIA Boom", "BIA Tom", "BIA Ring", "SubHarm", "DPO Fold", "NeuroTbl", "Yoy Wob", "FingrBas", "BridgBas", "VirusPsy", "WaspDirt", "KickRmbl", "DARKPSY", "FOREST", "HI-TECH", "AMBIENT", "TEKNO", "HARDTEK", "HARDCORE", "HARDSTYL", "GQOM", "JERSEY", "PulsarBs", "Morsing"], "spore": ["DarkCry", "HiTekZap", "GoaRise", "FullOn", "Forest", "PsyScrch", "Squelch", "Trauto", "TeknoAcd", "Tribe", "Hardtek", "Hoover", "Siren", "HardTech", "Indus", "Larsen", "AmbCry", "Ondes", "PsyChill", "Downtmpo", "Glass", "Theremin", "Whale", "DiveBomb"]}, "phrasesUsine": ["SUNRISE", "MORNING", "PSYLEAD1", "PSYLEAD2", "FOREST", "RIFF 1", "RIFF 2", "ARP UP", "ARP WIDE", "SLOWRISE", "MIST", "DRIFT", "CALL 1", "CALL 2", "HOOK 1", "HOOK 2", "TRANCE", "LULLABY", "BIRDSONG", "CHANT", "SLOWBURN", "GOA RIFF", "ACID 303", "TEKNO", "HARDLOOP", "FULL-ON", "DARKROLL", "HITEK", "FLOAT", "TRIBE", "HARDTEK", "HOOVER", "SOUSBOIS", "MENTAL", "ACIDCORE", "FREE", "FUNKRIFF", "BEBOP", "CANTABIL"], "cycles": ["AUTO", "256", "512", "1024", "2048", "ONE"], "tablesUsine": ["01 Vowels", "02 Choir", "03 Yoy Talk", "04 Throat", "05 Bells", "06 Metal FM", "07 Ring Mod", "08 Hard Sync", "09 Acid Sweep", "10 Psy Zap", "11 Fold", "12 Growl"], "accordages": ["12-TET", "JUST", "PYTHAG", "PARTIALS", "19-EDO", "24-EDO", "31-EDO", "RAST", "BAYATI", "SABA", "SIKAH", "HIJAZ", "RAST TR", "USSAK", "HICAZ TR", "BILAWAL", "YAMAN", "KAFI", "BHAIRAV", "BHAIRAVI", "TODI", "SLENDRO", "PELOG"]};
const $ = (s) => document.querySelector(s),
svg = $("#neuf"),
INK = "#EFE6D2",
DIM = "#A3967F",
FAINT = "#6B5F4F";
const lim = (v, a, b) => Math.max(a, Math.min(b, v)),
f1 = (v) => Math.round(v * 10) / 10;
const TH = {
foret: {
acc: "#E89A3C", hi: "#FFC46A", d: ["#FFE0A8", "#E89A3C", "#9A5C1C"], cerne: "#E89A3C", txt: "#FFC98A", p: ["#2E2718", "#1D180E"], bg: ["#211C12", "#1B170E", "#110E08"],
noir: "#0C0A06", bas: "#7C5120", haut: "#E0A050", t: ["#383020", "#241E13"], on: ["#F0B055", "#CC8128"], sel: "#463518", c1: "#262012", c2: "#1A160C", fil: "#7A6844", enc: "#1A1206", bulle: "#2A2315",
},
racine: {
acc: "#D0704A",
hi: "#FF9A5A",
d: ["#FFC08A", "#DC7A4C", "#A2492A"],
cerne: "#E89A3C",
txt: "#FFB56B",
p: ["#33251B", "#20160F"],
bg: ["#241912", "#1E1510", "#120C08"],
noir: "#0D0907",
bas: "#7E3A22",
haut: "#D9774A",
t: ["#3A2E23", "#251C15"],
on: ["#E58A62", "#C4623D"],
sel: "#4A2E1E",
c1: "#261A12",
c2: "#1B120D",
fil: "#7A5C46",
enc: "#1B0F08",
bulle: "#2C2018",
},
canopee: {
acc: "#3FBF95",
hi: "#7BF0C0",
d: ["#C2F8E0", "#4FCBA0", "#1F7F62"],
cerne: "#57D3A6",
txt: "#8FF0C8",
p: ["#1C2E28", "#111D19"],
bg: ["#12221D", "#0F1B17", "#0A1210"],
noir: "#07100D",
bas: "#1F5F4C",
haut: "#4FCBA0",
t: ["#26352F", "#17231F"],
on: ["#6FE0B5", "#37A883"],
sel: "#1F4438",
c1: "#16261F",
c2: "#0F1A16",
fil: "#4B7A69",
enc: "#06140F",
bulle: "#1A2B25",
},
};
const teintes = (c) => ({ acc: c, hi: mel(c, "#FFFFFF", 0.32), d: [mel(c, "#FFFFFF", 0.62), c, mel(c, "#000000", 0.4)], cerne: c, txt: mel(c, "#FFFFFF", 0.42), p: [mel("#1E1A15", c, 0.11), mel("#14110D", c, 0.05)], bg: [mel("#17140F", c, 0.07), mel("#13110D", c, 0.045), "#0D0B09"], noir: mel("#0A0907", c, 0.015), bas: mel(c, "#000000", 0.5), haut: mel(c, "#FFFFFF", 0.08), t: [mel("#2B261F", c, 0.08), mel("#1B1813", c, 0.05)], on: [mel(c, "#FFFFFF", 0.16), mel(c, "#000000", 0.14)], sel: mel("#201C16", c, 0.25), c1: mel("#1A1712", c, 0.07), c2: mel("#13110D", c, 0.045), fil: mel("#5E564B", c, 0.3), enc: mel("#0E0B07", c, 0.05), bulle: mel("#201C17", c, 0.09) });
const NEUVES = {};
const LIGNES_TOUTES = ["PATTERN ▾", ["Copy", "Paste", "Double", "Quantize", "Clear", "Play a ready-made line...", "Stop that line", "Write that line in the pattern", "That line comes in on the beat, or the bar"], null, "The whole pattern: copy, paste, double, clear; 24 lines ready to play over it"]; // RACINE, SPORE
/// A setting of the page that becomes another one (another engine, another effect): its value of origin. Tied to the machine, it
/// keeps the value the machine has: a page that opens writes nothing.
const reglageNeuf = (a, d) => { if (a.lien) a.d = a.vers(a.lien.def); else a.v = a.d = d; };
let K = TH.racine,
Z = [];
const mel = (a, b, t) =>
"#" +
[1, 3, 5]
.map((i) =>
Math.round(
parseInt(a.substr(i, 2), 16) * (1 - t) +
parseInt(b.substr(i, 2), 16) * t,
)
.toString(16)
.padStart(2, "0"),
)
.join("");
const R = (x, y, w, h, r, f, p = "") =>
`<rect x="${f1(x)}" y="${f1(y)}" width="${f1(Math.max(0, w))}" height="${f1(Math.max(0, h))}" rx="${r}" fill="${f}" ${p}/>`;
const C = (x, y, r, f, p = "") =>
`<circle cx="${f1(x)}" cy="${f1(y)}" r="${f1(r)}" fill="${f}" ${p}/>`;
const T = (x, y, t, s, f = INK, a = "start", p = "") =>
`<text x="${f1(x)}" y="${f1(y)}" font-size="${s}" fill="${f}" text-anchor="${a}" pointer-events="none" ${p}>${typeof t == "string" && t.indexOf("<") >= 0 ? t.split("<").join("&lt;") : t}</text>`; // a name may hold any letter
const L = (d, c, w, o = 1, p = "") =>
`<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round" opacity="${o}" pointer-events="none" ${p}/>`;
const arc = (x, y, r, a, b) => {
if (b < a) [a, b] = [b, a];
const q = (t) => [
f1(x + r * Math.sin((t * Math.PI) / 180)),
f1(y - r * Math.cos((t * Math.PI) / 180)),
],
[u, v] = q(a),
[w, z] = q(Math.min(b, a + 359.9));
return `M${u} ${v}A${r} ${r} 0 ${b - a > 180 ? 1 : 0} 1 ${w} ${z}`;
};
const zone = (g, dedans, cls = "b") => {
Z.push(g);
return `<g data-z="${Z.length - 1}" class="${cls}">${dedans}</g>`;
};
let bouton = (x, y, w, h, t, on, clic, o = {}) =>
zone(
{ clic, h: o.h, menu: o.menu },
R(x, y, w, h, 8, on ? "url(#tchOn)" : "url(#tch)") +
T(
x + w / 2,
y + h / 2 + (o.s || 14) * 0.36,
t,
o.s || 14,
on ? K.enc : o.dim ? DIM : INK,
"middle",
),
);
let liste = (x, y, w, h, t, ouvrir, o = {}) =>
zone(
{ clic: ouvrir, h: o.h, menu: o.menu },
R(x, y, w, h, 8, o.fond || K.noir) +
T(x + 11, y + h / 2 + 5, t, o.s || 14, o.c || K.txt) +
T(x + w - 13, y + h / 2 + 5, "▾", 12, DIM, "middle"),
);
function defs() {
const g = (id, c, v = 1) =>
`<linearGradient id="${id}" x1="0" y1="0" x2="${v ? 0 : 1}" y2="${v}">${c.map((q, i) => `<stop offset="${i / (c.length - 1)}" stop-color="${q}"/>`).join("")}</linearGradient>`;
const r = (id, c) =>
`<radialGradient id="${id}" cx=".36" cy=".28" r=".85">${c.map((q, i) => `<stop offset="${[0, 0.58, 1][i]}" stop-color="${q}"/>`).join("")}</radialGradient>`;
return (
"<defs>" +
g("fd", K.bg) +
g("tir", K.p) +
g("tch", K.t) +
g("tchOn", K.on) +
r("cap", ["#5A4A3B", "#33281F", "#1F1711"]) +
r("disq", K.d) +
g("v", [K.d[0], K.d[2]]) +
g("p", ["#FFF4E0", "#A08D76"]) +
`<linearGradient id="nap" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${K.cerne}" stop-opacity=".34"/><stop offset="1" stop-color="${K.cerne}" stop-opacity=".02"/></linearGradient>` +
`<linearGradient id="rai" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${K.hi}" stop-opacity="0"/><stop offset=".45" stop-color="${K.hi}" stop-opacity=".18"/><stop offset="1" stop-color="${K.hi}" stop-opacity=".03"/></linearGradient>` +
`<filter id="om" x="-20%" y="-20%" width="140%" height="150%"><feDropShadow dx="0" dy="8" stdDeviation="10" flood-color="#000" flood-opacity=".7"/></filter><filter id="lu" x="-120%" y="-120%" width="340%" height="340%"><feGaussianBlur stdDeviation="9"/></filter></defs>`
);
}
const fente = (x, y, r, t, c, e) => {
const g = ((-135 + 270 * lim(t, 0, 1)) * Math.PI) / 180;
return L(
`M${f1(x + r * 0.16 * Math.sin(g))} ${f1(y - r * 0.16 * Math.cos(g))}L${f1(x + r * 0.97 * Math.sin(g))} ${f1(y - r * 0.97 * Math.cos(g))}`,
c,
e,
);
};
function tronc(x, y, r, v, pas) {
const n = r > 38 ? 5 : r > 25 ? 4 : 3,
c = r * 0.91,
a = c * 0.3,
b = c * 0.86,
w = f1(((b - a) / n) * 0.46);
let o =
C(x, y + 2, r + 1, "#000", 'opacity=".45"') +
C(x, y, r, "#0C0806") +
C(x, y, c, "url(#cap)");
for (let k = 0; k < n; k++) {
const q = f1(a + ((b - a) * (k + 0.5)) / n),
f = lim(v * n - k, 0, 1);
o +=
C(x, y, q, "none", `stroke="#EFE6D2" stroke-width="${w}" opacity=".09"`) +
(f > 0.01 ? L(arc(x, y, q, -135, -135 + 269.9 * f), K.cerne, w) : "");
}
o +=
fente(x, y, r, v, "#0C0806", f1(r * 0.2)) +
fente(x, y, r, v, pas == null ? INK : DIM, f1(r * 0.1));
return pas == null
? o
: o +
fente(x, y, r, pas, "#0C0806", f1(r * 0.22)) +
fente(x, y, r, pas, "#FFFFFF", f1(r * 0.12));
}
const NOM = ["C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B"],
GAM = [0, 2, 3, 5, 7, 8, 10],
mod = (a, b) => ((a % b) + b) % b;
let nom = (s, oct = 1) => NOM[mod(s, 12)] + (oct + Math.floor(s / 12)),
deg = (d) => GAM[mod(d, GAM.length)] + 12 * Math.floor(d / 7);
const versDeg = (s) => {
let b = -15;
for (let d = -15; d < 22; d++)
if (Math.abs(deg(d) - s) < Math.abs(deg(b) - s)) b = d;
return b;
};
const MOD = [
["", 0, 4, 7],
["m", 0, 3, 7],
["dim", 0, 3, 6],
["maj7", 0, 4, 7, 11],
["m7", 0, 3, 7, 10],
["7", 0, 4, 7, 10],
["ø7", 0, 3, 6, 10],
["maj9", 0, 2, 4, 7, 11],
["m9", 0, 2, 3, 7, 10],
["9", 0, 2, 4, 7, 10],
["m7♭9", 0, 1, 3, 7, 10], ["ø♭9", 0, 1, 3, 6, 10],
["sus2", 0, 2, 7],
["sus4", 0, 5, 7],
["add9", 0, 2, 4, 7],
["m add9", 0, 2, 3, 7],
["6", 0, 4, 7, 9],
["7sus4", 0, 5, 7, 10],
["5", 0, 7],
];
function nomAccord(n) {
if (!n.length) return "–";
if (n.length == 1) return nom(n[0], 3);
const bas = Math.min(...n),
pc = [...new Set(n.map((q) => mod(q, 12)))];
for (const r of [mod(bas, 12), ...pc])
for (const [t, ...iv] of MOD)
if (
iv.length == pc.length &&
iv.every((i) => pc.includes(mod(r + i, 12)))
)
return NOM[r] + t + (r == mod(bas, 12) ? "" : "/" + NOM[mod(bas, 12)]);
return NOM[mod(bas, 12)] + " +" + (n.length - 1);
}
const GENRE = ["TRIAD", "7TH", "9TH", "SUS"],
ROMAIN = ["i", "ii°", "III", "iv", "v", "VI", "VII"];
function accord(d, g, inv = 0, large = 0) {
const iv = [
[0, 2, 4],
[0, 2, 4, 6],
[0, 2, 4, 6, 8],
[0, 3, 4],
][g];
let n = iv.map((i) => deg(d + i));
for (let k = 0; k < inv; k++) n.push(n.shift() + 12);
if (large) n = n.map((q, i) => (i % 2 ? q + 12 : q));
while (Math.min(...n) > 9) n = n.map((q) => q - 12);
return n.sort((a, b) => a - b);
}
const barre = (l) => l.join("|"), FAMS = Object.keys(LI.familles).filter((f) => f != "INSERT");
const INSERT = (n, c = "", pos = 1) => [`InFam${n}${c}~Family=none|${barre(FAMS)}`, `Ins${n}${c}~Effect=none`, ...(pos ? [`InPos${n}${c}~Place=PRE|POST`] : []), `InMix${n}${c}~Mix:1`, ...[1, 2, 3, 4, 5, 6, 7, 8].map((i) => `In${n}P${i}${c}~P${i}:.5`)];
const pagesEffetsVoix = (debut) => Object.fromEntries([1, 2, 3, 4, 5, 6].map((i) => ["FX " + i, [["EFFECT " + i, null, INSERT((i + debut) % 10, "", 0)]]]));
const ENVOIS = (r, e_, g, s) => ["SENDS", null, [`SRev~Reverb:${r}`, `SEcho~Echo:${e_}`, `SGra~Grains:${g}`, `SShi~Shimmer:${s}`]];
const RETOURS = ["THE FOUR EFFECTS OF ALL MACHINES", null, ["RtA*~Reverb=224|PLATE|SPRING|HALL", "RtB*~Echo=ECHO|TAPE|PING", "RtC*~Grains=GRAINS|CLOUDS", "RtD*~Shimmer=SHIMMER|FREEZE", "RvA*~Reverb Level:.8", "RvB*~Echo Level:.8", "RvC*~Grains Level:.8", "RvD*~Shimmer Level:.8"]];
// les réglages propres au moteur choisi, que la page n'a nulle part ailleurs : pont.js range ces places d'après la table de la machine
const PROPRE_ = () => [["ITS OWN SETTINGS", null, ["OwnPage~Page=1", ...Array.from({ length: 24 }, (_, i) => `Own${i + 1}:0`)]]];
const CANARD = (v, r, from = "AUTO|KICK|SC IN") => ["DUCK", "duck", [`DuckFrom~From=${from}`, `Duck~Amount:${v}`, "DuckAtt~Attack:.05", "DuckHold~Hold:0", `DuckRel~Release:${r}`, "DuckCrv~Curve:.4"]];
const ENCHAINE = ["AFTER THIS SCENE", null, ["Next*~Next Scene=none|1|2|3|4|5|6|7|8", "Times*~After=x1|x2|x4|x8|x16", "Fill*!0"]];
const CHANGE = ["WHEN THE SCENE CHANGES", null, [`Morph0*~Glide=${barre(LI.morphCanopee)}`, "AutoStor*~Auto Store!1"]], VITESSE = `Rate*~Machine Speed=${barre(LI.vitesse)}`;
const SENS = "Dir*~Direction=FORWARD|REVERSE|PENDULUM|RANDOM", HUMAIN = ["Human*~Like A Player=AS PUSH CORE|0 %|10 %|20 %|35 %|50 %|75 %|100 %", "Player*~Another Player>Another way to play"], LIBRE = "Liberty*~Freedom:0";
const ONGLETS = {
foret: {
SOURCE: {
VOICE: [["VOICE", "coup", ["InKey~In Key!0", "X1:.5", "X2:.5", "X3:.4", "X4:.5", "X5:.5", "X6:.5", "X7:.5", "X8:.5", "X9:.5", "X10:.5", "SampleSync~Loop Sync=OFF|VARISPEED|STRETCH"]], ["PITCH ENVELOPE", null, ["PEnv~Amount:.5", "PTime~Time:.3"]], ["KICK", null, ["KLen~Linked Length:.5", "KClick~Click / Layer:0"]]],
LAYERS: [["MAIN VOICE", null, ["CLevel~Level:1"]], ["SAMPLE", null, ["SPick~Sample=CLICK|VINYL|WOOD|STICK|NOISE|ROOM", "SLevel~Level:0", "STune~Tune:.5", "SDecay~Decay:1"]], ["BODY", null, ["MBody~Body=SKIN|TOM|BAR|MARIMBA|BELL|PLATE|WOOD|METAL|GLASS|TABLA", "MLevel~Level:0", "MTune~Tune:.5", "MDecay~Decay:.4", "MBright~Bright:.5"]]],
},
FILTER: { FILTER: [["FILTER", "filtre", [`Filter=${barre(LI.filtresForet)}`, "Cutoff:1", "Reso~Resonance:0", "KeyTrk~Key Track:0"]], ["ENVELOPE", null, ["Env~Amount:.5", "FAtt~Attack:0", "FDecay~Decay:.4", "VelF~Velocity:0"]], ["TONE", null, ["Low:.5", "High:.5"]]] },
AMP: {
"ENVELOPE + DRIVE": [["ENVELOPE", "ahd", ["Attack:0", "HoldSync~Hold Sync!0", "Hold:1", "Decay:.5"]], ["DRIVE", "sature", [`DType~Type=${barre(LI.drive)}`, "DrvPos~Place=PRE|POST", "Drive:0"]], ["CRUSH", null, ["Bits:0", "Crush~Rate:0"]]],
FOLD: [["FOLD", null, ["FoldT~Type=TRIANGLE|SINE|HALF|WRAP|STAGES", "FoldPl~Place=PRE|POST", "Fold~Amount:0", "Symm~Symmetry:.5"]], ["WHAT FOLDS IT MORE", null, ["FoldEnv~Its Own Level:.5", "FoldVel~Velocity:0"]]],
"VELOCITY + LEVEL": [["HOW HARD YOU HIT", null, ["VelA~To Volume:.7", "VelT~To Tone:.3"]], ["CUTS", null, ["Choke~Group=AUTO|OFF|1|2|3|4"]], ["LEVEL OF THE TRACK", null, ["TLevel~Level:.8", "TPan~Pan:.5"]]],
},
FX: {
"ECHO + REVERB": [["THIS TRACK", null, ["Echo~To Echo:0", "Reverb~To Reverb:0"]], ["ECHO", "fx", ["EchoTime*~Time=1/32|1/16|1/16D|1/8T|1/8|1/8D|1/4|1/4D|1/2", "EchoFbk*~Feedback:.4", "EchoTone*~Tone:.5", "EcHi*~High Cut:.7", "EcLo*~Low Cut:0", "EcPing*~Ping-Pong:0", "EchoRet*~Level:.8"]], ["REVERB", null, ["MTail*~Rings When Muted!1", "RvSize*~Size:.5", "RvTone*~Tone:.5", "RvPre*~Pre-delay:0", "RvDamp*~Damping:.5", "RvRet*~Level:.8", "FxDuck*~Duck:0"]]],
INSERTS: [["INSERT A", null, INSERT(1, "", 0)], ["INSERT B", null, INSERT(2, "", 0)]],
"DUCK + GATE": [CANARD(0, 0.35, "TRACK 1|TRACK 2|TRACK 3|TRACK 4|TRACK 5|TRACK 6|TRACK 7|TRACK 8"), ["GATE", null, ["GThr~Threshold:0", "GAttT~Attack:.1", "GHoldT~Hold:.2", "GRelT~Release:.3", "GRange~Range:1"]], ["WHAT DUCKS THE OTHER MACHINES", null, ["ScTrk*~Track=TRACK 1|TRACK 2|TRACK 3|TRACK 4|TRACK 5|TRACK 6|TRACK 7|TRACK 8", "ScRel*~Release:.4", "KBass*~Follow RACINE!0"]]],
"WHOLE KIT": [["INSERT", null, INSERT(3, "*")], ["GLUE", "glue", ["GAuto*~Auto Release!1", "Glue*~Amount:.3", "Thresh*~Threshold:.6", "GRatio*~Ratio:.3", "GAtt*~Attack:.2", "GRel*~Release:.3", "GKnee*~Knee:.4", "GHP*~Low Cut:0", "Makeup*:0", "GMix*~Mix:1"]], ["OUTPUT", null, ["Tape*:0", "Master*:.8"]]],
SENDS: [ENVOIS(0.1, 0, 0, 0), RETOURS],
},
MOD: { LFO: [["LFO", "lfo", ["LWave~Wave=SINE|TRI|SAW|RAMP|SQUARE|S&amp;H|SMOOTH", "LSync~Sync=FREE|1/16|1/8|1/4|1/2|1 BAR|2 BARS|4 BARS", "LDest~Moves=TUNE|DECAY|CTRL 1|CTRL 2|CUTOFF|RESO|DRIVE|PAN|LEVEL|ECHO|REVERB", "LRate~Rate:.5", "LDepth~Depth:.5"]], ["START", null, ["LMode~Mode=FREE|TRIG|HOLD|ONE|HALF", "LFade~Fade:.5", "LPhase~Phase:0"]], ["PRESSURE", null, ["PressTo~Moves=CTRL 1|CUTOFF|DECAY|TUNE|DRIVE", "Press~Amount:.4"]]] },
SEQ: {
PLAY: [["THIS TRACK", null, ["TLen~Length:1", "TSpd~Speed=1|1/4|1/2|3/4|3/2|2"]], ["ROLL", null, ["Retrig~Speed=OFF|1/32|1/16T|1/16|1/8T|1/8|1/4", "RLen~Roll Length:.25"]], ["ENERGY", null, ["EMode~This Track=OFF|EUCLID|THIN|GHOST|THIN+GH", "Energy*:.5"]], ["THE WHOLE MACHINE", null, [VITESSE, SENS, ...HUMAIN]]],
EUCLID: [["EUCLID", "euclide", ["Pul~Hits:0", "Rot~Rotate:0", "AccP~Accents:0", "AccR~Accents Rotate:0", "EProb~Chance:1", "EVel~Velocity:.8", "FillP~More In Fills:0"]], ["SECOND EUCLID", null, ["E2M~Joined=OFF|OR|AND|XOR|SUB", "E2P~Hits:0", "E2R~Rotate:0"]]],
GEN: [["WHAT IT WRITES", null, [`Style*=${barre(LI.stylesForet)}`, "Target*=NOTES|SOUND|ALL", "Density*:.5", "Swing*:0", "Ghosts*:.3", "Fills*~Fills (hold Fill):.3", "Complex*~Complexity:.3", LIBRE]], ["THIS TRACK", null, ["GKeep~Keep!0", "GDens~Density Trim:.5", "GLib~Min Freedom:0", "GTgt~Target=FOLLOW|NOTES|SOUND|ALL", "SuGenOne~GEN Track>GEN"]], ["MUTATE", null, ["MutKind*~Changes=ALL|HATS|PERC|FILL|ACCENTS", "Mutate*~Amount:.3"]]],
SCENES: [CHANGE, ENCHAINE, ["FILLS ALONE", null, ["AutoFill*~Every=OFF|2 BEATS|4 BEATS|8 BEATS|16 BEATS|2 BARS|4 BARS|8 BARS|16 BARS"]]],
},
},
racine: {
SOURCE: {
BODY: [["SOURCE", "onde", [`Family=${barre(LI.famillesRacine)}`, "Octave=0|-2|-1|+1", "Formant:.5", "Barrel:.45", "Tune:.5"]], ["PITCH MOVES", null, ["Glide:.12", "Snap:0", "PEnv~Pitch Fall:.5", "PTime~Fall Time:.4"]], ["KEYS", null, ["Voices*=MONO|LEGATO|POLY", "Priority*=LAST|LOW|HIGH", "PhaseR~Phase Reset!1"]]],
SUB: [["SUB", "sub", ["SubShape~Shape=SINE/TRI|SQUARE|SAW|PULSE|808|FOLD", "SubOct~Octave=0|-1", "Sub2~One Lower!0", "SubLvl~Level:.6", "SubWave~Wave:0", "SubDrive~Drive:0", "Click:0"]], ["ENVELOPE OF THE SUB", null, ["SubKey~Follows=NOTE|ROOT", "SubP~Pitch Fall:0", "SubPT~Fall Time:.35", "SubA~Attack:0", "SubD~Decay:0", "SubGlide~Glide:0"]], ["AGAINST THE BODY", null, ["XOver~Crossover:.4", "BodyLvl~Body:.8"]]],
NATIVE: [["ONLY IN THIS SOUND", null, ["N1:.5", "N2:.5", "N3:.5", "N4:.5", "N5:.5", "N6:.5"]], ["ITS WAVETABLE", null, ["Table=FACTORY|FILE|CYCLE"]]],
"ITS OWN": PROPRE_(),
"FM + X-MOD": [["FM", null, ["FMFrom~From=OFF|CANOPÉE|CHANT|ORAGE|SOURCE", "FMRat~Ratio=SOUND|1/2|1|2|3|5|7", "FMNorm~Same Level!0", "FMAmt~Amount:0", "FMTone~Tone:1"]], ["X-MOD", null, ["XMod~Type=OFF|AM|RING|SYNC", `XRat~Ratio=${barre(LI.xmodRapports)}`, "XAmt~Amount:0"]]],
"TWO SOUNDS": [["SOUND A AND SOUND B", "melange", ["Layer*~Together=MORPH|STACK|STAGES", "AB*~A / B:.25"]]],
},
FILTER: {
FILTER: [["FILTER", "filtre", [`Filter=${barre(LI.filtresRacine)}`, "Cutoff:.45", "Reso~Resonance:.45", "KeyTrk~Key Track:.5", "FFM~Filter FM:0"]], ["ENVELOPE", "fenv", ["Env~Amount:.5", "FAtt~Attack:0", "FDecay~Decay:.4", "FSus~Sustain:0", "EnvOwn~Its Stages=ITS OWN|FULL", "FltOwn~Goes Through=ITS OWN|LIST"]]],
},
AMP: {
ENVELOPE: [["ENVELOPE", "env", ["Attack:0", "Decay:.5", "Sustain:.8", "Release:.15"]], ["HOW HARD YOU PLAY", null, ["VelVol~To Volume:.35", "VelAcc~To Accent:.5", "Accent~Accent Force:.5"]], ["LEVEL", null, ["Output=SAFE|RAW", "Level:.8", "Master*:.8"]]],
"DRIVE + FOLD": [["DRIVE", "sature", [`DrvType~Type=${barre(LI.drive)}`, "DrvPos~Place=PRE|POST", "Drive:.15"]], ["FOLD", null, ["FoldT~Type=TRIANGLE|SINE|HALF|WRAP|STAGES", "FoldPl~Place=PRE|POST", "Fold~Amount:0", "Symm~Symmetry:.5", "FoldEnv~Envelope:.5", "FoldVel~Velocity:0"]]],
},
FX: {
"ECHO + SENDS": [["ECHO", "fx", ["EchoTime*~Time=1/16|1/16D|1/8|1/8D|1/4|1/4D|1/2|1/2D", "EchoFbk*~Feedback:.45", "Echo*~Amount:0"]], ENVOIS(0.12, 0, 0, 0), RETOURS],
INSERTS: [["INSERT 1", null, INSERT(1)], ["INSERT 2", null, INSERT(2)]],
"DUCK + GLUE": [CANARD(0.5, 0.35), ["GLUE", "glue", ["Glue*~Amount:.3", "Thresh*~Threshold:.6", "GRatio*~Ratio:.3", "GAtt*~Attack:.2", "GRel*~Release:.3", "GHP*~Low Cut:0", "Makeup*:0", "GMix*~Mix:1"]]],
},
MOD: {
LFO: [["LFO", "lfo", ["LWave~Wave=SINE|TRI|SAW|SQUARE|S&amp;H", "LSync~Sync=FREE|SYNC", `LDest~Moves=${barre(LI.lfoRacine)}`, "LRate~Rate:.35", "LDepth~Depth:.2"]], ["START", null, ["Retrig=FREE|NOTE", "LOne~One Cycle!0", "LInv~Invert!0", "LFast~Fast!0", "LFade~Fade:0", "LPhase~Phase:0"]], ["SECOND TARGET", null, [`LDest2~Moves=${barre(LI.lfo2Racine)}`, "LDepth2~Depth:.5"]], ["PRESSURE", null, ["PressTo*~Moves=CUTOFF|PITCH|DRIVE", "Press~Amount:.5"]]],
},
SEQ: {
PLAY: [["NOTES", null, ["Len~Length:1", "Gate*:.5", "Transp*~Transpose:.5"]], ["ROLL", null, [`Roll*~Speed=${barre(LI.rollRacine)}`, "RollFig*~Figure=ALL 16TH|OFF KICK|OFF BEAT|GALLOP"]], ["FOLLOWS THE CHORDS", null, ["Follow*!1", "From*=AUTO|CANOPÉE|CHORDS", `Chords*~How=${barre(LI.suitAccords)}`]], ["THE WHOLE MACHINE", null, [VITESSE, SENS, ...HUMAIN, "RackNrg*~Session Energy=ENERGY|OFF|A < > B"]]],
GEN: [["WHAT IT WRITES", null, [`Style*=${barre(LI.stylesRacine)}`, "Kick*=AUTO FORÊT|AVOID FORÊT|WITH FORÊT", "Density*:.5", "GAcc*~Accents:.35", "GSlid*~Slides:.25", "Range*:.3", "Swing*:0", LIBRE]], ["MUTATE", null, ["Target*=NOTES|SOUND|ALL", `MutKind*~Changes=ALL|${barre(LI.mutRacine.slice(1))}`, "Mutate*~Amount:.35"]]],
ARP: [["ARPEGGIO", "arp", ["Arp*!0", `ArpMode*~Order=${barre(LI.arp).toUpperCase()}`, `ArpRate*~Speed=${barre(LI.arpVitesse)}`, "ArpPat*~Motif=x x x x x x x x|x . x . x . x .|x x . x x . x .|x . . x . . x .|x 2 x x x 3 x x|dice", "ArpOct*~Octaves=1|2|3|4", "Latch*!0", "ArpGate*~Gate:.5"]], ["YOUR KEYS", null, ["OpLatch*~Held Notes Stay!0", "OpRoll*~They Repeat!0", "OpAccent*~All Accented!0"]]],
SCENES: [CHANGE, ENCHAINE, ["WITH THE OTHER MACHINES", null, ["ChainSon*~Chain=OFF|NOTES|SCENE"]]],
},
},
canopee: {
SOURCE: {
SOUND: [["SOUND", "onde", ["Engine=Juno-106|Prophet-5|Jupiter-8|PPG|DX7|Polysix|Solina|Virus|JP-8000|CZ-101|PS-3100|Mono/Poly|Nord Lead|Tine|Reed|Organ|Choir|Chip|Hoover|Bowed|Winds|Piano|Pluck|Mallet|Drones|Vector|Additive|PolySEM|CS-80|Grains|Vocoder|Speak|Harmonizer|Terrain", "Sound=Strings 1|Pad|Brass|Organ|Pluck", "On~Plays!1"]], ["PITCH", null, ["Octave=+0|-2|-1|+1|+2", "Semi=+0|+3|+5|+7", "Detune:.5", "Fine:.5"]], ["VOICES", null, ["Voices=POLY|MONO|LEGATO", "Prio~Priority=LAST|LOW|HIGH", "GlMode~Glide On=ALWAYS|LEGATO", "Glide:0"]]],
"JUNO-106": [["OSCILLATOR", "onde", ["Range=8'|16'|4'", "Saw!1", "Pulse!1", "PWMMode~PWM From=LFO|MANUAL", "PWM:.3", "SubO~Sub:.35", "Noise:0"]], ["ITS LFO", null, ["JRate~Rate:.5", "JDelay~Delay:.4", "JPitch~To Pitch:0", "JCut~To Filter:0"]]],
"ITS OWN": PROPRE_(),
"TWO SOUNDS": [["THE TWO SOUNDS", "deux", ["Combine*=ONE SOUND|ENSEMBLE|SPLIT|VELOCITY SPLIT|MORPH", "Balance*:.5", "Morph*:.3", "Split*:.5", "VelSplit*~Velocity Split:.6"]], ["LISTEN", null, ["SuSolo~This Sound Alone>Again: both sounds", "SuMute~Mute This Sound>Again: it is back"]]],
},
FILTER: {
FILTER: [["FILTER", "filtre", ["HPF~High Pass=1 FLAT|0|2|3", "Cutoff:.55", "Reso~Resonance:.25", "KeyTrk~Key Track:.5"]], ["ENVELOPE", null, ["EnvPol~Way=NORMAL|INVERTED", "Env~Amount:.4"]], ["SECOND FILTER, ANY MODEL", null, ["Model=OFF|MOOG|SEM|FORMANT|MS-20|303|COMB", "Cut2~Cutoff:.8", "Res2~Resonance:0", "Key2~Key Track:.5", "Env2~Envelope:.5"]], ["SECOND FILTER ENVELOPE", null, ["F2Env~Amount:.5", "F2Att~Attack:0", "F2Dec~Decay:.4", "F2Sus~Sustain:0", "F2Rel~Release:.35"]]],
},
AMP: { ENVELOPE: [["ENVELOPE", "env", ["Attack:.25", "Decay:.5", "Sustain:.75", "Release:.5"]], ["LEVEL", null, ["VCAMode~Follows=ENVELOPE|GATE", "Level:.7", "VCALvl~VCA Level:.6", "Volume:.7", "Pan:.5", "Master*:.8"]]], "DRIVE + FOLD": [["DRIVE", "sature", [`DrvType~Type=${barre(LI.drive)}`, "DrvPos~Place=PRE|POST", "Drive:0"]], ["FOLD", null, ["FoldT~Type=TRIANGLE|SINE|HALF|WRAP|STAGES", "FoldPl~Place=PRE|POST", "Fold~Amount:0", "Symm~Symmetry:.5", "FoldEnv~Envelope:.5", "FoldVel~Velocity:0"]]] },
FX: {
"ECHO + REVERB": [["CHORUS", null, ["ChoMode~Mode=I|II|I+II", "Chorus~Amount:.6"]], ["ECHO", "fx", [`EchoTime~Time=${barre(LI.echoCanopee)}`, "Echo~Amount:.15", "EchoFbk~Feedback:.45", "EcHi~High Cut:.7", "EcLo~Low Cut:0", "EcPing~Ping-Pong:0"]], ["REVERB", null, ["Reverb~Amount:.35", "RvTime~Time:.5", "RvPre~Pre-delay:0", "RvDamp~Damping:.4"]]],
INSERTS: [["INSERT 1", null, INSERT(1)], ["INSERT 2", null, INSERT(2)]],
SENDS: [ENVOIS(0.2, 0.1, 0, 0.1), RETOURS],
DUCK: [CANARD(0.3, 0.4)],
},
MOD: { LFO: [["LFO", "lfo", ["LRate~Rate:.4", "Wheel~Amount:0"]]] },
SEQ: {
CHORD: "accord",
PLAY: [["NOTES", null, ["Len~Length:1", `Step*~Speed=${barre(LI.arpVitesse)}`, "Gate*:.6", "StrumDir*~Strum Way=DOWN|UP|BOTH", "Strum*:.15"]], ["SECOND LINE", null, ["Lines*~Writes=MELODY|BASS|ARP|nothing", "S1Line*~Sound 1 Plays=CHORDS|MELODY|CH+MEL"]], ["CHORDS UNDER THE PADS", null, ["Layout*=CHORDS|KEYS|1 FINGER|KEYS + GESTURES", "Voicing*=CLOSE|SPREAD|DROP 2|OPEN", "Flavour*=TRIAD|7TH|9TH|SUS|WIDE|SPARSE|LOW|HIGH", "VLead*~Smooth Moves!1", "PLatch*~Latch!0"]], ["THE WHOLE MACHINE", null, [VITESSE, SENS, ...HUMAIN, "RackNrg*~Session Energy=ENERGY|OFF|MORPH", "Energy*:.5"]]],
GEN: [["WHAT IT WRITES", null, [`Style*=${barre(LI.stylesCanopee)}`, "Jazz*~Jazz Chords!0", "Target*=NOTES|SOUND|ALL", "Keep*=OFF|SOUND|CHORDS", "Density*:.4", "Mutate*:.35", LIBRE]], ["SOUNDS IT DRAWS", null, ["SndSrc*~From=FACTORY|DRAW", "Engines*=STYLE|ALL", "Natives*~Own Settings:.5"]], ["MUTATE ALONE", null, ["Every*=OFF|1 BAR|2 BARS|4 BARS|8 BARS|16 BARS", "MMode*~Mode=ANCHOR|DRIFT", `MKind*~Changes=${barre(LI.mutCanopee)}`, "Trig*~Now or On The Bar=BAR|NOW", "MChance*~Chance:.5", "Leash*:.4", "Home*:.3"]]],
ARP: [["ARPEGGIO", "arp", ["Arp*!0", `ArpMode*~Order=${barre(LI.arp).toUpperCase()}`, `ArpRate*~Speed=${barre(LI.arpVitesse)}`, "ArpPat*~Motif=x x x x x x x x|x . x . x . x .|x x . x x . x .|x . . x . . x .|x 2 x x x 3 x x|dice", "ArpOct*~Octaves=1|2|3|4", "Latch*!0", "ArpLink*~CHANT Plays In It!0", "ArpGate*~Gate:.5"]], ["YOUR KEYS", null, ["OpRoll*~They Repeat!0", "OpRollRt*~Speed=1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32|1/32T"]]],
SCENES: [CHANGE, ENCHAINE],
},
},
};
const HUIT = { foret: ["X1", "X2", "X3", "Cutoff", "Reso", "Drive", "Echo", "Reverb"], racine: ["Cutoff", "Reso", "Env~Filter Envelope", "FDecay~Filter Decay", "Accent", "Drive", "SubLvl~Sub", "Glide"], canopee: ["Cutoff", "Reso", "Env~Filter Envelope", "Attack", "Release", "PWM", "Chorus", "Reverb"] };
const BANQUE = ["SuKeep*~Keep It>Kept", "SuMine*~Load One Of Mine>Loaded"], DEUX_SONS = ["SuInit*~Start It Again>Back to its start", "SuCopy*~Copy To The Other>Copied", "SuSwap*~Exchange The Two>Exchanged"];
const SETUP = {
foret: {
sons: [["A FACTORY KIT", null, [`SuFam*~Family=${barre(Object.keys(LI.kits))}`, `SuKit*~Kit=${barre(LI.kits["FOREST PSY"])}`, "SuTakes*~Takes=SOUND + PATTERN|SOUND ONLY", "SuLoad*~Load It>Loaded"]], ["MY KITS", null, BANQUE], ["THE SOUND OF THIS TRACK", null, ["SuKeepV*~Keep This Sound>Kept in USER", "SuFile*~Load A Sample>A file window opens", "SuFind*~Find A Sound>The search opens", "SuTune*~Tune It To The Key>Tuned to C", "SuBare*~The Voice Alone>Voice alone", "SuVideP*~Empty This Track>Silent"]], ["MY SAMPLE FOLDER", null, ["SuScan*~Read It Again>Read again"]]],
jeu: [["MUTES", null, ["OpBar*~Land On The Bar!1", "OpTail*~Let The Tail Ring!1", "OpGhost*~Muted Kick Still Ducks!1"]], ["YOUR HANDS", null, ["OpVtone*~Harder Is Brighter!1", "OpStrip*~Strip Waits For You!1", "OpGuard*~Voice Loads On Release!1"]]],
sortie: [["LOUDNESS", null, ["OpLevels*~Level By Family!1", "OpClip*~Cleaner Bus Clip!1"]]],
depart: Object.fromEntries([...Array(8).keys()].map((t) => ["foret" + (t ? t + 1 : "") + ".FoldPl", "POST"])),
},
racine: {
sons: [["A FACTORY SOUND", null, [`SuBank*~Sound=${barre(LI.sonsUsine.racine)}`, "SuTakes*~Takes=SOUND ONLY|SOUND + LINE", "SuLoad*~Load It>Loaded"]], ["THIS SOUND, A OR B", null, [...BANQUE, ...DEUX_SONS]], ["A WAVETABLE FOR NEURO", null, [`SuTable*~Factory Table=${barre(LI.tablesUsine.map((t) => t.slice(3).toUpperCase()))}`, `SuCycle*~One Cycle Is=${barre(LI.cycles)}`, "SuSlot*~My Slot=1|2|3|4|5|6|7|8", "SuWav*~Load A WAV>A file window opens", "SuVide*~Empty This Slot>Empty"]]],
},
canopee: {
sons: [["THIS SOUND, 1 OR 2", null, [...BANQUE, ...DEUX_SONS]], ["A WHOLE PRESET, IN A FILE", null, ["SuSave*~Save It>A file window opens", "SuOpen*~Open One>A file window opens"]], ["WHAT GRAINS AND SPEAK READ", null, ["SuWav*~Load A WAV>A file window opens", "SuFind*~Find A Sound>The search opens", "SuPhrase*~Words Of SPEAK=MY 1|MY 2|MY 3|MY 4|MY 5|MY 6|MY 7|MY 8", "SuWords*~Write These Words>A text box opens"]]],
},
pushcore: {
pages: {
RECORD: [["RECORD WHAT YOU PLAY", null, ["SuRec*~Record The Mix!0", "SuRecF*~File=WAV 24-BIT|WAV 32-BIT", "SuStems*~A File Per Machine Too!0", "SuRecDir*~Show The Recordings>The folder opens"]], ["SETS: THE WHOLE RACK", null, ["SuSetQ*~A Set Lands=NOW|BEAT|1 BAR|2 BARS|4 BARS|8 BARS|16 BARS", "SuSetDir*~Show The Sets>The folder opens"]], ["ON STAGE", null, ["SuConc*~Stop Needs A Long Press!1"]]],
MACROS: [["WHAT ONE MACRO TURNS: UP TO EIGHT KNOBS", "macro", ["SuMac*~Macro=1|2|3|4|5|6|7|8", "SuMacL*~Add The Last Knob Turned>Added", "SuMacN*~Rename It>A text box opens", "SuMacE*~Empty It>Empty"]]],
"PUSH + CLOCK": [["PUSH 1", null, ["SuPuAuto*~Find It Alone!1", "SuPuIn*~Listens To=FOUND ALONE|NONE", "SuPuOut*~Lights Up=FOUND ALONE|NONE", "SuPuPoly*~Pressure Pad By Pad!0", "SuPuUser*~Take It Back From Live!1"]], ["ITS MACHINE BUTTONS", null, ["SuTwin*~Synths CHANT Plays Keep Theirs!0"]], ["THE CLOCK, BY MIDI", null, ["SuSyO*~Sends It To=NONE", "SuSyI*~Takes It From=NONE"]]],
"LAUNCH CONTROL": [["LAUNCH CONTROL XL", null, ["SuXlAuto*~Find It Alone!1", "SuXlMod*~Model=ASK IT|MK2|XL 3", "SuXlUnit*~Which One=THE FIRST FOUND", "SuXlIn*~Listens To=FOUND ALONE|NONE", "SuXlOut*~Lights Up=FOUND ALONE|NONE"]], ["ITS KNOBS", null, ["SuXlTwo*~Second Page Stays!0", "SuXlClr*~Forget What It Learned>Forgotten"]]],
},
depart: { "pushcore.SuSetQ": "1 BAR" },
},
};
const QUI_SETUP = { // ce que chaque machine a, lu dans le code : une sortie à elle, des notes, des machines invitées, des pas
sort: "foret racine spore canopee pollen source rosee brume friche liane epine graine recolte atelier lisiere confluence grain keybed".split(" "), // not CHANT, CHORDS, ORAGE: they give no sound of their own, so no channel, no recording, no freeze
notes: "foret racine spore canopee pollen source rosee brume friche liane epine graine recolte atelier lisiere chant chords grain keybed keys steps turing".split(" "),
touches: "foret racine spore canopee pollen source rosee brume friche epine graine recolte atelier lisiere chant chords grain keybed keys".split(" "),
seul: "pushcore session luciole keys keybed turing chance steps chords grain knobs".split(" "), // takes no machine beside it
hote: "foret racine canopee chant rosee brume orage recolte ecorce spore friche pollen source liane".split(" "),
pas: { foret: "SEQ", racine: "SEQ", spore: "SEQ", atelier: "SEQ", epine: "SEQ", graine: "SEQ", lisiere: "SEQ", recolte: "SEQ", chant: "SEQ", rosee: "SEQ", liane: "SEQ", steps: "LINE" },
};
const SANS_EDITEUR = ["chance", "chords", "confluence", "grain", "keybed", "keys", "knobs", "pushcore", "sentier", "session", "seve", "steps", "turing"]; // leur panneau n'a pas l'éditeur qui suit le Push
function avecSetup(q, O) { // ajoute à la machine q son onglet SETUP, et sa page THIS STEP après la première page de SEQ
if (O.SETUP) return O; const s = SETUP[q] || (NEUVES[q] || {}).setup || {}, a = (l) => QUI_SETUP[l].includes(q), sort = a("sort"), g = ((NEUVES[q] || {}).gestes || {}).qui, P = {};
if (s.sons) P.SOUND = s.sons;
for (const k in s.pages || {}) P[k] = s.pages[k]; // SESSION et PUSH CORE : leurs pages à eux
const qui = g === undefined ? ["Nobody", "CHANT", "CHORDS", "The keys (MIDI)"] : g && /^Qui joue ses notes/.test(g[2]) ? g[1] : null;
const jeu = [...(s.jeu || []), ...(a("notes") ? [["TUNING OF ALL MACHINES", null, [`SuScale*~Notes=${barre(LI.accordages)}|A SCALA FILE`, "SuScl*~Open A Scala File>A file window opens", "SuScls*~Read My Scales Again>Read again"]]] : []), ...(a("touches") ? [["THE KEYBOARD (MIDI)", null, ["SuKeys*~Listens To=ANY KEYBOARD|NONE|THE FIRST ONE", "SuKeyHow*~Notes=AS PLAYED|IN THE SCALE"]]] : []), ...(qui && a("notes") ? [["WHO ELSE PLAYS IT", null, [`SuWho*~Played By=${barre(qui).toUpperCase()}`]]] : [])];
if (jeu.length) P.PLAY = jeu;
const sortie = [...(sort ? [["ITS CHANNEL ON THE MIXER, THE PUSH AND THE XL", "voie", ["SuChan*~Channel=AUTO|1|2|3|4|5|6|7|8|9|10|11|12|13|14|15|16"]], ["WHEN IT PLAYS", null, [`SuDuck*~Every Duck Listens To It!${q == "foret" ? 1 : 0}`]], ["RECORDING", null, ["SuArm*~Armed For Recording!0", "SuAlone*~Record This Machine Only!0"]]] : []), ...(s.sortie || [])];
if (sortie.length) P.OUTPUT = sortie;
P.MACHINE = [...(sort ? [["LESS WORK FOR THE COMPUTER", null, ["SuFreeze*~Freeze=OFF|1 BAR|2 BARS|4 BARS|8 BARS|16 BARS", "SuOff*~Switched Off!0"]]] : /^(chant|chords|orage)$/.test(q) ? [["LESS WORK FOR THE COMPUTER", null, ["SuOff*~Switched Off!0"]]] : []), ...(sort || a("notes") ? [["STUCK NOTE, LONG ECHO", null, ["SuHush*~Silence It Now>Silent"]]] : []), ...(s.machine || []), ["THIS PANEL", null, [...(SANS_EDITEUR.includes(q) ? [] : ["SuPush*~Follow The Push!0"]), "SuEight*~Eight Knobs As Before>As they were", "SuHelp*~Help, With Examples>The help opens (H)"]], ...(a("seul") ? [] : [["PUT A MACHINE BESIDE IT", null, [`SuGuest*~Machine=${a("hote") ? "TURING|CHORDS|KEYS|STEPS|CHANCE|GRAIN|KEYBED|KNOBS" : "KNOBS"}`, "SuAdd*~Add It>Added"]]]), ["THE WHOLE MACHINE", null, ["SuDup*~Duplicate It>Duplicated", "SuFact*~Factory Settings>Factory settings"]], ["TAKE IT AWAY", null, ["SuGone*~Remove It>Undo brings it back"]]];
const pas = QUI_SETUP.pas[q]; if (pas && O[pas]) { const l = Object.entries(O[pas]); O[pas] = Object.fromEntries([l[0], ["THIS STEP", "lePas"], ...l.slice(1)]); }
O.SETUP = P; return O;
}
const PISTES = [
["KICK", "909", "909 BD", ["Tune", "Decay", "Attack", "Depth"], "#E8703A"], ["SNARE", "909", "909 SD", ["Tune", "Decay", "Tone", "Snappy"], "#E3A83A"],
["CLAP", "VARIANTS", "TIGHT CP", ["Tune", "Decay", "Tone", "Spread"], "#CDBF4A"], ["CLOSED HAT", "909", "909 CH", ["Tune", "Decay", "Tone"], "#8FBF5A"],
["OPEN HAT", "909", "909 OH", ["Tune", "Decay", "Tone"], "#57B98A"], ["CONGA", "ACOUSTIC", "CONGA AC", ["Tune", "Decay", "Damp", "Position", "Stroke"], "#4FA9B8"],
["RIDE", "909", "909 RIDE", ["Tune", "Decay", "Tone"], "#6F8FD0"], ["ZAP", "PSY", "PSY ZAP", ["Tune", "Decay", "Sweep", "Speed", "Shape", "Noise"], "#A57FC8"],
];
const FAMILLES = { "808": "808 BD|808 SD|808 LT|808 MT|808 HT|808 RS|808 CP|808 MA|808 CB|808 CY|808 OH|808 CH", "909": "909 BD|909 SD|909 LT|909 MT|909 HT|909 RS|909 CP|909 CH|909 OH|909 RIDE|909 CRSH", "78": "78 BD|78 SD|78 RS|78 CLAV|78 BELL|78 MARA|78 TAMB|78 GUIRO|78 METAL|78 CYM|78 HAT", "606": "606 BD|606 SD|606 LT|606 HT|606 CY|606 OH|606 CH", VARIANTS: "PSY KICK|FOREST K|RUMBLE K|DUB KICK|METAL CH|DARK CH|PSY SNR|DUB SNR|BIG CLAP|TIGHT CP|PSY TOM|RIDE", ACOUSTIC: "AC KICK|AC SNARE|AC TOM H|BRUSH|CONGA AC|BONGO AC|DJEMBE|BENDIR|CAJON|UDU|SHAKER", PSY: "PSY ZAP|FM DRUM|DRUMSYNT|DFAM|BLIP|ZAP|SYNCUSS", SAMPLE: "SAMPLE" };
