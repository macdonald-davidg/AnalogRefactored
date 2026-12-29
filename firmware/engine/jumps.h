/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* made by ../plugin/jumps_gen.py: for each effect the knobs that need the dip when a scene moves them (bit: place in the patch). An effect that is not here gets it for all. */
static const struct { uint32_t id, knobs; } JUMPS[] = {
    { 0x010000f4, 0x003f }, /* EQ */
    { 0x010000f5, 0x0007 }, /* GEQ-3 */
    { 0x010000f6, 0x001f }, /* GEQ-5 */
    { 0x010000f7, 0x007e }, /* GEQ-7 */
    { 0x010000f8, 0x03f0 }, /* GEQ-10 */
    { 0x010000f9, 0x0092 }, /* PEQ-3 */
    { 0x010000fa, 0x2492 }, /* PEQ-5 */
    { 0x010000fb, 0x001e }, /* GEQ-5V */
    { 0x010000fc, 0x001f }, /* Stack */
    { 0x010000fd, 0x0001 }, /* Tilt */
    { 0x010000fe, 0x0000 }, /* Dyn EQ */
    { 0x01000101, 0x003b }, /* Sustainer */
    { 0x01000102, 0x0020 }, /* Filter Dist */
    { 0x01000103, 0x001a }, /* Mid Drive */
    { 0x01000104, 0x0033 }, /* Blend Drive */
    { 0x01000105, 0x001f }, /* Touch Amp */
    { 0x01000107, 0x0007 }, /* Round Fuzz */
    { 0x01000108, 0x0013 }, /* Brit Fuzz */
    { 0x01000109, 0x000f }, /* Treble Up */
    { 0x0100010a, 0x001f }, /* Glassy Drive */
    { 0x0100010b, 0x001f }, /* Vocal Drive */
    { 0x0100010c, 0x001f }, /* Clear Boost */
    { 0x0100010d, 0x001f }, /* MOS Drive */
    { 0x0100010e, 0x000f }, /* Three Mode */
    { 0x0100010f, 0x008f }, /* Clear Blues */
    { 0x01000110, 0x00df }, /* Sweet Drive */
    { 0x01000111, 0x001f }, /* 70s Drive */
    { 0x01000112, 0x0023 }, /* Bias Fuzz */
    { 0x01000113, 0x0017 }, /* Wide Fuzz */
    { 0x01000114, 0x0000 }, /* Switch Oct */
    { 0x01000115, 0x001e }, /* Bass Fuzz */
    { 0x01000116, 0x04b1 }, /* Modern Brit */
    { 0x01000117, 0x0023 }, /* Tight Gain */
    { 0x01000118, 0x00bf }, /* Cream Drive */
    { 0x01000119, 0x0007 }, /* Round Drive */
    { 0x0100011a, 0x0007 }, /* Soft Clip */
    { 0x0100011b, 0x000f }, /* Hard Dist */
    { 0x0100011c, 0x0008 }, /* Heavy Dist */
    { 0x0100011d, 0x000f }, /* True Drive */
    { 0x0100011e, 0x000d }, /* Raw Dist */
    { 0x0100011f, 0x0003 }, /* Tape Pre */
    { 0x01000120, 0x0005 }, /* Logic Drive */
    { 0x01000121, 0x001b }, /* Clear Drive */
    { 0x01000122, 0x001f }, /* Amp Drive */
    { 0x01000123, 0x001b }, /* Brit Box */
    { 0x01000124, 0x0005 }, /* Hot Brit */
    { 0x01000125, 0x0015 }, /* Modern Lead */
    { 0x01000126, 0x0002 }, /* Thin Fuzz */
    { 0x01000127, 0x0002 }, /* Plug Fuzz */
    { 0x01000128, 0x0000 }, /* Depth Fuzz */
    { 0x01000129, 0x0007 }, /* Percussive */
    { 0x0100012a, 0x0007 }, /* Light Drive */
    { 0x0100012b, 0x0005 }, /* Three MOS */
    { 0x0100012c, 0x0007 }, /* Warm Boost */
    { 0x0100012d, 0x0007 }, /* Twin Boost */
    { 0x0100012e, 0x0017 }, /* Balance Fuzz */
    { 0x0100012f, 0x001d }, /* 18V Boost */
    { 0x01000130, 0x003f }, /* Mid Preamp */
    { 0x01000131, 0x001d }, /* Contour */
    { 0x01000132, 0x000f }, /* Bloom Drive */
    { 0x01000133, 0x0007 }, /* Glass Pre */
    { 0x01000134, 0x000f }, /* Body Drive */
    { 0x01000135, 0x0003 }, /* Wah */
    { 0x01000136, 0x1407 }, /* Squash */
    { 0x01000137, 0x0038 }, /* Phase */
    { 0x01000138, 0x000c }, /* Vibe */
    { 0x01000139, 0x0004 }, /* Chorus */
    { 0x0100013a, 0x0004 }, /* Trem */
    { 0x0100013b, 0x0000 }, /* Flange */
    { 0x0100013c, 0x0002 }, /* Dark Delay */
    { 0x0100013d, 0x001f }, /* Env Filter */
    { 0x0100013e, 0x0001 }, /* Gate */
    { 0x0100013f, 0x109c }, /* Spring */
    { 0x01000140, 0x0249 }, /* Three Heads */
    { 0x01000141, 0x0350 }, /* Plate */
    { 0x01000142, 0x0c52 }, /* Hall */
    { 0x01000143, 0x0ca0 }, /* Shimmer */
    { 0x01000144, 0x0100 }, /* Rotary */
    { 0x01000145, 0x001c }, /* Harm. Trem */
    { 0x01000146, 0x0008 }, /* Vibrato */
    { 0x01000147, 0x0010 }, /* Widener */
    { 0x01000148, 0x0011 }, /* FET Comp */
    { 0x01000149, 0x0000 }, /* Opto */
    { 0x0100014a, 0x0000 }, /* Octave */
    { 0x0100014b, 0x0060 }, /* Poly */
    { 0x0100014c, 0x0040 }, /* Pitch */
    { 0x0100014d, 0x0000 }, /* Acoustic */
    { 0x0100014e, 0x0010 }, /* Sweep */
    { 0x0100014f, 0x0000 }, /* Volume */
    { 0x01000150, 0x0048 }, /* Delay */
    { 0x01000151, 0x0000 }, /* Cloud */
    { 0x01000154, 0x0000 }, /* American */
    { 0x01000155, 0x0000 }, /* British */
    { 0x01000156, 0x0040 }, /* Class A */
    { 0x01000157, 0x0004 }, /* US Metal */
    { 0x01000158, 0x0060 }, /* Boutique */
    { 0x01000159, 0x0004 }, /* High Gain */
    { 0x0100015a, 0x0004 }, /* Studio Amps */
    { 0x0100015b, 0x0008 }, /* Ring */
    { 0x0100015c, 0x0008 }, /* LoFi */
    { 0x0100015d, 0x0000 }, /* Swell */
    { 0x0100015e, 0x0070 }, /* Bass */
    { 0x01000161, 0x0000 }, /* Warm Echo */
    { 0x01000162, 0x0000 }, /* Tape Echo */
    { 0x01000163, 0x0000 }, /* Phaser */
    { 0x01000164, 0x0050 }, /* Flanger */
    { 0x01000165, 0x0060 }, /* Chorus 4 */
    { 0x01000166, 0x003c }, /* Auto Wah */
    { 0x01000167, 0x0201 }, /* Slicer */
    { 0x01000168, 0x0040 }, /* Synth */
    { 0x01000169, 0x0200 }, /* Burst */
    { 0x0100016a, 0x0027 }, /* Mid Sweep */
    { 0x0100016b, 0x0004 }, /* Trafo Octave */
    { 0x0100016c, 0x0001 }, /* Clean Boost */
    { 0x0100016d, 0x0002 }, /* Octave Up */
    { 0x0100016e, 0x000e }, /* Halo Fuzz */
    { 0x0100016f, 0x0000 }, /* Wall Fuzz */
    { 0x01000170, 0x0004 }, /* Chewy Fuzz */
    { 0x01000171, 0x0007 }, /* Studio Pre */
    { 0x01000172, 0x0003 }, /* Big Clean */
    { 0x01000173, 0x000f }, /* Belt Pre */
    { 0x01000174, 0x000f }, /* Desk Fuzz */
    { 0x01000175, 0x0003 }, /* Turbo Drive */
    { 0x01000176, 0x0018 }, /* Doom Fuzz */
    { 0x01000177, 0x0000 }, /* Hum Out */
    { 0x01000178, 0x0000 }, /* Glitch */
    { 0x01000179, 0x0000 }, /* Hold Pad */
    { 0x0100017a, 0x001b }, /* Sustain */
    { 0x0100017b, 0x007f }, /* Direct */
    { 0x0100017c, 0x0039 }, /* Bass Grind */
    { 0x0100017d, 0x00a3 }, /* Follow Dist */
    { 0x01000182, 0x002f }, /* Full Drive */
    { 0x01000183, 0x001f }, /* Full Drive 2 */
    { 0x0100018f, 0x0018 }, /* 12-Bit */
    { 0x01000190, 0x0060 }, /* Drum */
    { 0x01000191, 0x02a2 }, /* OilCan */
    { 0x01000192, 0x0800 }, /* Taps */
    { 0x01000193, 0x0680 }, /* Climb */
    { 0x01000194, 0x0008 }, /* Dub */
    { 0x01000195, 0x0184 }, /* D-First */
    { 0x01000196, 0x0802 }, /* D-Hall */
    { 0x01000197, 0x0840 }, /* Still */
    { 0x01000198, 0x0408 }, /* Pulse */
    { 0x01000199, 0x0000 }, /* Worn */
    { 0x0100019a, 0x0000 }, /* Voices */
    { 0x0100019b, 0x0000 }, /* Steps */
    { 0x0100019c, 0x0001 }, /* Tube Limit */
    { 0x0100019d, 0x0000 }, /* Bus Comp */
    { 0x0100019e, 0x0018 }, /* 3-Band */
    { 0x0100019f, 0x0003 }, /* One Boost */
    { 0x010001a0, 0x0005 }, /* Big Brit */
    { 0x010001a1, 0x0005 }, /* Small Brit */
    { 0x010001a3, 0x0003 }, /* Bass Combo */
    { 0x010001a4, 0x000f }, /* Tube Stage */
    { 0x010001a5, 0x0000 }, /* First Fuzz */
    { 0x010001a6, 0x0007 }, /* Vocal Wah */
    { 0x010001a7, 0x0000 }, /* Dual Phaser */
    { 0x010001a8, 0x0020 }, /* Touch */
    { 0x010001a9, 0x0000 }, /* Soft Phase */
    { 0x010001aa, 0x0000 }, /* Foam Drum */
    { 0x010001ab, 0x00c6 }, /* Vowel */
    { 0x010001ac, 0x0000 }, /* Two Below */
    { 0x010001ad, 0x000d }, /* Blend Fuzz */
    { 0x010001ae, 0x0001 }, /* Chime */
    { 0x010001af, 0x001f }, /* Bark Brit */
    { 0x010001b0, 0x0000 }, /* Tape */
    { 0x010001b1, 0x0017 }, /* Sparkle */
    { 0x010001b2, 0x0000 }, /* Hiss Filter */
    { 0x010001b3, 0x0019 }, /* Pickup */
    { 0x010001b4, 0x0018 }, /* Barber */
    { 0x010001b5, 0x083e }, /* Organ */
    { 0x010001b6, 0x0010 }, /* 12-String */
    { 0x010001b7, 0x0000 }, /* Micro */
    { 0x010001b8, 0x0000 }, /* Feedback */
    { 0x010001b9, 0x0081 }, /* Sitar */
    { 0x010001ba, 0x0000 }, /* Sound on Sound */
    { 0x010001bd, 0x1007 }, /* Soft Comp */
    { 0x010001be, 0x0407 }, /* One Trans. */
    { 0x010001bf, 0x0022 }, /* Swarm Fuzz */
    { 0x010001c1, 0x0006 }, /* Singing Fuzz */
    { 0x010001c2, 0x0407 }, /* Simple Fuzz */
    { 0x010001c8, 0x002d }, /* Flat Sustain */
    { 0x010001c9, 0x0007 }, /* Doom Sustain */
    { 0x010001ca, 0x001f }, /* Glam Fuzz */
    { 0x010001cb, 0x007f }, /* Focus Fuzz */
    { 0x010001cc, 0x0018 }, /* Heavy Sustn */
    { 0x010001cd, 0x000f }, /* Peak Filter */
    { 0x010001ce, 0x0000 }, /* Vowel Drive */
    { 0x010001cf, 0x000f }, /* Parked Fuzz */
    { 0x010001d0, 0x0012 }, /* Bass Octave */
    { 0x010001d1, 0x0000 }, /* Boost Sustn */
    { 0x010001d2, 0x0018 }, /* Chip Echo */
    { 0x010001d3, 0x04e2 }, /* Free Filter */
    { 0x010001d4, 0x003e }, /* Twin Filter */
    { 0x010001d5, 0x0040 }, /* Dusk Echo */
    { 0x010001d6, 0x0000 }, /* Clarity */
    { 0x010001d7, 0x003f }, /* Bass Direct */
    { 0x010001d8, 0x0077 }, /* Bass Direct2 */
    { 0x010001d9, 0x0007 }, /* Arena */
    { 0x010001da, 0x004b }, /* Passive EQ */
    { 0x010001db, 0x035f }, /* Console */
    { 0x010001dc, 0x0000 }, /* PLL Harmony */
    { 0x010001dd, 0x0019 }, /* Quack */
    { 0x010001de, 0x0037 }, /* Range Wah */
    { 0x010001df, 0x0007 }, /* Film Wah */
    { 0x010001e0, 0x0023 }, /* Gem */
    { 0x010001e1, 0x0000 }, /* Octave Synth */
    { 0x010001e2, 0x0003 }, /* Feed Dist */
    { 0x010001eb, 0x0081 }, /* Band Gate */
    { 0x010001ec, 0x0001 }, /* One Gate */
    { 0x010001ed, 0x00c0 }, /* Bass EQ */
    { 0x010001ee, 0x0027 }, /* Cuts */
    { 0x010001ef, 0x0001 }, /* Pick Shape */
    { 0x010001f0, 0x0110 }, /* Twin Chorus */
    { 0x010001f1, 0x0181 }, /* Echo Flange */
    { 0x010001f2, 0x0050 }, /* Bass Pre */
    { 0x010001f3, 0x0060 }, /* Bass Split */
    { 0x010001f4, 0x0080 }, /* Bass Filter */
    { 0x010001f5, 0x0000 }, /* Bass Comp */
    { 0x010001f6, 0x0000 }, /* Bass Synth */
    { 0x010001f7, 0x0020 }, /* Acoustic Pre */
    { 0x010001f8, 0x0000 }, /* Strings */
    { 0x010001f9, 0x1006 }, /* Grains */
    { 0x010001fa, 0x0000 }, /* Chord Shift */
    { 0x010001fb, 0x017d }, /* Double Grind */
    { 0x010001fc, 0x0050 }, /* Six Bass */
    { 0x010001fd, 0x4000 }, /* Thicken */
};
