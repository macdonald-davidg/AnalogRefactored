# Notices

## No affiliation

AnalogRefactored is an independent project. It is **not** made, sponsored, approved, supported or endorsed by, or connected with, the maker of the GP-200 or any other company, brand, musician or person.

"GP-200" and "Valeton" are used only to say which pedal this firmware runs on. They are names of their owners. The pedal reports the USB number of its hardware's maker, kept so that existing drivers work. The maker has no part in this firmware. All other product, company and format names in this project's documents are used only to describe compatibility, and belong to their owners.

Effects, amplifier voices, captures and cabinets carry descriptive names of our own. They describe a kind of sound. They are no claim to be, to equal, or to replace any product, and none was tested against a physical original. If a name troubles you as a rights holder, please tell us and we will look at it promptly.

## License

Copyright 2026 David G MacDonald.

- **Program** (firmware, boot loader, effects, editor, plugin, tools): GNU General Public License, version 3 or, at your option, any later version. Text: `LICENSE`.
- **Documents and drawings:** Creative Commons Attribution-ShareAlike 4.0 International. Text: `LICENSE-DOCS`.
- **Sound data:** see below.
- **The name** AnalogRefactored is not licensed. A changed version has to take another one.

The program was written with the help of an AI system, under the direction of its author.

## No warranty

AnalogRefactored is provided "as is", without warranty of any kind. You install and use it at your own risk. Changing the firmware can make a pedal unusable and may affect its warranty. The authors are not liable for damage to equipment, loss of data, hearing damage or any other loss, as far as the law allows.

## The original firmware

No file of the pedal's original firmware is part of this project. If you want to go back, get it from the maker under the maker's own terms.

## Third-party material

| Part | Owner | License |
|---|---|---|
| Barlow Condensed (lettering) | The Barlow Project Authors | SIL Open Font License 1.1 |
| Virtuosity Drums (acoustic drum sounds) | Versilian Studios, Karoryfer Samples, Virtuosity Musical Instruments | CC0 1.0 |
| CLAP interface (plugin) | Alexandre Bique and contributors | MIT |
| VST3 C interface (plugin) | Steinberg Media Technologies GmbH | BSD-style, see its license text |
| WebView2 loader (plugin, Windows) | Microsoft Corporation | BSD-style, see its license text |
| WABT runtime (plugin) | WebAssembly Community Group participants | Apache License 2.0 |
| Windows support code of the compiler (plugin) | mingw-w64 project and others; Zig contributors | see their license texts |
| Compiler support routines (libgcc) | Free Software Foundation | GPL with the GCC Runtime Library Exception |

VST is a trademark of Steinberg Media Technologies GmbH, registered in Europe and other countries.

Neural Amp Modeler (NAM) is a project of its authors. AnalogRefactored reads its file format with code of its own and has no connection with that project.

## Circuits

Many effects calculate analog circuits. Code and drawings are our own; part values and connections were learned from what others have published. **Thank you:** [Aion FX](https://aionfx.com), whose build documents taught us most; [PCB Guitar Mania](https://pcbguitarmania.com); [General Guitar Gadgets](https://generalguitargadgets.com); kanengomibako, [EffectsPedals](https://github.com/kanengomibako/EffectsPedals) (Unlicense); Andy Miller, [fx-WahWahWah](https://github.com/z2amiller/fx-WahWahWah) (CERN-OHL-P-2.0); Dataforte, [Why Cry?](https://github.com/dataforte-audio/why-cry) (GPL-2.0-or-later). They have no connection with this project and have not looked at the result; faults are ours. Other circuits follow published manuals and patents, or are designs of our own.

## Sound data

- **Amplifier voices** (`sound/voices.h`): made from recordings of the author's own amplifiers and preamps. Copyright 2026 David G MacDonald, Creative Commons Attribution-ShareAlike 4.0.
- **Amplifier voices of others** (`sound/free_*.h`), changed: small networks of our own kind, trained on what the captures answer; renamed. The tools are in `training/`. The makers have no connection with this project and have not looked at the result. License texts: `sound/licenses/`.
    - *Big clean, Edge clean, Little class A, 70s master low, 70s master more, 80s master, 70s thick, Modern drive, Edge pushed, Singing crunch, Classic high, German high, Dry and tight, Triple clean, Triple warm, Triple crunch, Triple drive, Triple lead, Triple tight, Stage clean, Stage crunch, Stage high, Stage lead, Night clean, Night crunch, Night high, Wide clean, Wide crunch, Wide lead, Dusk clean, Dusk edge, Dusk crunch, Dusk drive, Dusk lead*: captures from [VoLum](https://github.com/guitarlum/VoLum) by Steffen Dangmann (Lum). Copyright 2024-2026 Steffen Dangmann and VoLum contributors. MIT License.
    - *Solid clean, Bass head, Chime combo, Small American, Smooth lead*: captures from [neural-amp-modeler-wasm](https://github.com/tone-3000/neural-amp-modeler-wasm) by TONE3000. MIT License.
    - *Modern clean*: a capture from [Kurisu](https://github.com/retr0type/kurisu-amps) by Chris Hale (retr0type), of his own amplifier. Copyright 2026 Chris Hale. GNU General Public License 3.0. The capture itself, unchanged: `sound/sources/`.
    - *Modern gain*: recordings by Stepan Miklanek, Alec Wright, Vesa Valimaki and Jiri Schimmel, [zenodo.org/records/7970723](https://zenodo.org/records/7970723). [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
- **Captures** (`sound/captures.pack`): 13, of the author's own amplifiers and preamps. Copyright and license as above.
- **Cabinets** (`sound/cabinets/`), changed: shortened, renamed; the build makes them equally loud.
    - Names beginning with *Real*: *Jester's Brutal Pack 1.0* by Bastian Karschewski, [Jester Dyne Productions](https://www.jester-dyne-productions.com/brutal-ir-pack/). [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
    - All others: IR: Darwin's Cat, [darwinscat.com](https://darwinscat.com). Synthesized, not measured on a particular cabinet. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
    - Their authors have no connection with this project.
- **Drums** (`sound/drums/kit.bin`): Virtuosity Drums (CC0 1.0), and sounds made by formula.

## Your files

Captures and impulse responses you load are yours to answer for. Please respect their licenses.
